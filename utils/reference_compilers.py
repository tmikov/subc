"""
reference_compilers.py - running subc and the reference compilers, GCC and Clang, telling what
a compiler is by its predefined macros, reading what subc writes for them to check, the layout
assertions and the bit-field objects (src/LayoutAssert.h), and compiling it after a text.

Shared by tests/layout/check_layout_assertions.py, utils/compare-trees.py and the --parse mode of
utils/sweep-system-headers.py; not a program. It needs Python 3.8 or later.
"""

import concurrent.futures
import importlib.util
import itertools
import multiprocessing
import os
import re
import select
import signal
import subprocess
import sys
import tempfile
import threading
import time

try:
    import resource
except ImportError:  # not a POSIX system
    resource = None

# The targets of subc, by the names it has for them.
TARGETS = ["x86_64-linux-gnu", "aarch64-linux-gnu", "arm64-apple-macos", "x86_64-apple-macos"]
# The target of each (architecture, system) a compiler's macros tell.
TARGET_OF = {
    ("x86_64", "linux"): "x86_64-linux-gnu",
    ("aarch64", "linux"): "aarch64-linux-gnu",
    ("aarch64", "apple"): "arm64-apple-macos",
    ("x86_64", "apple"): "x86_64-apple-macos",
}
# The first line of subc's assertions, and of its bit-field objects.
ASSERT_MARKER = '# 1 "subc-assertions"'
OBJECT_MARKER = '# 1 "subc-bit-fields"'
# The file name the compilers give the lines of the assertions.
ASSERT_FILE = "subc-assertions"
# The start of the messages of the assertions that are not for every compiler: for Clang alone, and
# for the compilers that type enumeration constants as C23 alone (`clang23: ` is both).
CLANG_MARKS = ("clang: ", "clang23: ")
C23_MARKS = ("c23: ", "clang23: ")
# The last of the assertions that a compiler gets: it must fail, which shows that the compiler
# got to the end.
END_LINE = '_Static_assert(0, "subc-end");'
# The options of every compilation of a preprocessed text.
REFERENCE_OPTIONS = ["-x", "cpp-output", "-std=gnu11", "-w"]
# An error a compiler reports at a line of its input: the file, the line, the kind, the message.
DIAG_RE = re.compile(r"^(.*?):(\d+):(?:\d+:)? (error|fatal error): (.*)$")
# An error that a compiler does not report at a line of its input, and one with which it stops.
BROKEN_RE = re.compile(r"^(?:[\w./+-]+: )?"
                       r"(?:fatal error|error|internal compiler error|out of memory)\b"
                       r"|^.*?:\d+: (?:fatal error|internal compiler error): "
                       r"|^virtual memory exhausted|^LLVM ERROR")
# An assertion of subc, in the forms of src/LayoutAssert.h: what is asserted and the message.
ASSERT_RE = re.compile(r'_Static_assert\((.*), "([^"]*)"\);')
# The two of them for the assertions but those of offsets and declared types: the message repeats
# what is asserted.
SIMPLE_RE = re.compile(
    r'(sizeof|_Alignof)\((.+)\) == \d+, \1 \2'
    r'|\(\((enum \S+)\)-1 < 0\) == [01], (?:clang: )?signedness \3'
    r'|\(unsigned long long\)\((\S+)\) == 0x[0-9a-f]+ULL && \(\(\4\) <= 0\) == [01], '
    r'(?:clang: )?value \4'
    r'|_Generic\((\S+), [A-Za-z_0-9 ]+: 1, default: 0\), (?:(?:clang|c23|clang23): )?type \5')
# An object or a function declared once more, which is an assertion of its type: the type, the name,
# the message and what the type is, if that is more: a function type with `noreturn`.
DECLARED_RE = re.compile(r"extern (?:_Thread_local )?__typeof__\((.+)\) (\S+); "
                         r"/\* (type \2)(?:: (.+))? \*/")
# One whose type cannot be written, and the assertion of such a typedef name: the name, the message
# and what the type is.
PRESENT_RE = re.compile(r"extern (?:_Thread_local )?__typeof__\((\S+)\) \1; "
                        r"/\* (name \1): (.+) \*/")
PRESENT_NAME_RE = re.compile(r'_Static_assert\(__builtin_types_compatible_p\((\S+), \1\), '
                             r'"(name \1)"\); /\* (.+) \*/')
# The type in an assertion of a declared type; before it is a typedef name or the `__typeof__` of a
# member, whose `->` is the last one. What the type is may come after that of a typedef name, as
# above.
TYPE_RE = re.compile(r'_Static_assert\(__builtin_types_compatible_p\('
                     r'(?:__typeof__\(.+->[^ ,]+\)|[^ ,]+), (.+)\), "type [^"]+"\);'
                     r'(?: /\* (.+) \*/)?')
# What GCC and Clang say of one whose type is not that of the declaration before it.
CONFLICT_RE = re.compile(r"conflicting type|redeclar.* as different kind|with a different type"
                         r"|as different kind of symbol|thread-local declaration of ")
# The start of a path that leads from a typedef name or an object to a structure or union without
# a tag: elements, targets and the values of atomic types.
STEPS_RE = re.compile(r"((?:\*|\[0\]|@)+)\.(.+)")
# The address space of a process, in bytes, on Linux.
ADDRESS_SPACE_LIMIT = 4 * 1000 * 1000 * 1000


def reference_family(target):
    """The family of the reference compiler of a target."""
    return "clang" if "apple" in target else "gcc"


def load_measure_layout():
    """The module utils/measure-layout.py, whose reader of assembler output is used here."""
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "measure-layout.py")
    spec = importlib.util.spec_from_file_location("measure_layout", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


MEASURE_LAYOUT = load_measure_layout()


# ---------------------------------------------------------------------------------------------
# Processes


def limit_child():
    """Run in the child before it executes the command: limit its address space."""
    resource.setrlimit(resource.RLIMIT_AS, (ADDRESS_SPACE_LIMIT, ADDRESS_SPACE_LIMIT))


class Runner:
    """Runs processes with the time limit and, on Linux, the address space limit; subc and the
    compilers each with an environment of its own. The limit is set between fork and exec, so
    only a process with one thread may run anything with it."""

    def __init__(self, timeout, subc_env=None, compiler_env=None):
        """timeout is in seconds; an environment that is None is the caller's."""
        self.timeout = timeout
        self.limit = limit_child if resource is not None and sys.platform.startswith("linux") \
            else None
        self.subc_env = subc_env
        self.compiler_env = compiler_env

    def run(self, cmd, limit_memory=True, subc=False):
        """Run cmd; return (status, stdout, stderr), status None if it could not run or ran out
        of time, with the reason in stderr. Without limit_memory, its address space is not
        limited; with subc, it gets subc's environment. On a timeout its whole session is
        killed."""
        return self.run_all([cmd], limit_memory, subc)[0]

    def run_all(self, cmds, limit_memory=True, subc=False):
        """Run the commands at once, each as run() does, within one time limit; return their
        results in order. Their output goes to files, so that none waits for its pipe to be
        read. Once a command has exited, its session is killed, so that nothing it started
        outlives it."""
        started = []
        for cmd in cmds:
            out, err = tempfile.TemporaryFile(), tempfile.TemporaryFile()
            try:
                p = subprocess.Popen(cmd, stdin=subprocess.DEVNULL, stdout=out, stderr=err,
                                     env=self.subc_env if subc else self.compiler_env,
                                     start_new_session=True,
                                     preexec_fn=self.limit if limit_memory else None)
            except FileNotFoundError:
                p = f"cannot run {cmd[0]!r}"
            except OSError as e:
                p = f"cannot run {cmd[0]!r}: {e}"
            started.append((cmd, p, out, err))
        deadline = time.monotonic() + self.timeout
        results = []
        for cmd, p, out, err in started:
            with out, err:
                if isinstance(p, str):
                    results.append((None, "", p))
                    continue
                try:
                    p.wait(timeout=max(0.0, deadline - time.monotonic()))
                except subprocess.TimeoutExpired:
                    kill_session(p)
                    p.wait()
                    results.append((None, "", f"`{' '.join(cmd)}` ran out of time "
                                                f"({self.timeout} s)"))
                    continue
                kill_session(p)  # whatever it started and left running
                text = []
                for f in (out, err):
                    f.seek(0)
                    text.append(f.read().decode(errors="replace"))
                o, e = text
                if p.returncode < 0:
                    results.append((None, o, f"`{' '.join(cmd)}` was killed by signal "
                                             f"{-p.returncode}" +
                                    (f"\n{e.strip()}" if e.strip() else "")))
                else:
                    results.append((p.returncode, o, e))
        return results

    def stream(self, cmd, consume, limits, limit_memory=True, subc=False):
        """Run cmd and give its stdout to consume() as it comes, an iterator of its lines (bytes,
        without the newline); return (status, what consume() returned, stderr), status None if it
        could not run, ran out of time, was killed or went over one of the StreamLimits limits,
        with the reason in the place of stderr. Nothing of stdout is kept, and of stderr no more
        than the limit. The time limit is that of the process and of consume() together, which is
        not interrupted: that it is over is seen when it asks for more, and at its end. The whole
        session is killed at the end, whatever that is. consume() reads to the end; an exception it
        raises goes to the caller, once the process is dead."""
        shown, late = " ".join(cmd), f"ran out of time ({self.timeout} s)"
        try:
            p = subprocess.Popen(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                 stderr=subprocess.PIPE, bufsize=0,
                                 env=self.subc_env if subc else self.compiler_env,
                                 start_new_session=True,
                                 preexec_fn=self.limit if limit_memory else None)
        except FileNotFoundError:
            return None, None, f"cannot run {cmd[0]!r}"
        except OSError as e:
            return None, None, f"cannot run {cmd[0]!r}: {e}"
        deadline = time.monotonic() + self.timeout
        errors = StderrThread(p.stderr.fileno(), limits.stderr)
        result, wrong = None, None
        try:
            errors.start()
            lines = LineReader(p.stdout.fileno(), deadline, late, limits)
            result = consume(itertools.chain.from_iterable(lines.blocks()))
            if not lines.ended:
                raise StreamError("has more output than was read")
            if time.monotonic() > deadline:
                raise StreamError(late)
            p.wait(timeout=max(0.0, deadline - time.monotonic()))
        except StreamError as e:
            wrong = f"`{shown}` {e}"
        except subprocess.TimeoutExpired:
            wrong = f"`{shown}` {late}"
        finally:
            kill_session(p)  # with whatever it started and left running
            p.wait()
            errors.finish()
            p.stdout.close()
            p.stderr.close()
        err = errors.text()
        if wrong is None and p.returncode < 0:
            wrong = f"`{shown}` was killed by signal {-p.returncode}" + \
                (f"\n{err.strip()}" if err.strip() else "")
        if wrong is not None:
            return None, None, wrong
        return p.returncode, result, err


class StreamLimits:
    """The limits of Runner.stream(), in bytes: those of the whole output, of one line of it, and
    of what is kept of stderr (the rest is dropped)."""

    def __init__(self, output=2 * 1000 ** 3, line=64 * 1000 ** 2, stderr=1000 ** 2):
        self.output = output
        self.line = line
        self.stderr = stderr


class StreamError(Exception):
    """Why a process whose output is read as it comes had to be stopped."""


class LineReader:
    """The lines of the output of a process, read as it comes."""

    def __init__(self, fd, deadline, late, limits):
        self.fd = fd
        self.deadline = deadline  # of time.monotonic()
        self.late = late  # the message once it is past
        self.limits = limits
        self.ended = False  # whether the end of the output has been read

    def blocks(self):
        """Yield lists of lines, each without its newline; raise a StreamError when the time is out
        or a limit is reached."""
        total, rest, held = 0, [], 0
        while True:
            left = self.deadline - time.monotonic()
            if left <= 0 or not select.select([self.fd], [], [], left)[0]:
                raise StreamError(self.late)
            data = os.read(self.fd, 1 << 20)
            if not data:
                break
            total += len(data)
            if total > self.limits.output:
                raise StreamError("has more output than the limit of "
                                  f"{self.limits.output} bytes")
            first, newline, others = data.partition(b"\n")
            rest.append(first)
            held += len(first)
            if newline:
                lines = others.split(b"\n")
                lines.insert(0, b"".join(rest))
                last = lines.pop()
                rest, held = [last], len(last)
            if held > self.limits.line:
                raise StreamError("has a line of output over the limit of "
                                  f"{self.limits.line} bytes")
            if newline:
                yield lines
        self.ended = True
        if held:
            yield [b"".join(rest)]


class StderrThread(threading.Thread):
    """Reads the stderr of a process, so that it never waits for that, and keeps its start."""

    def __init__(self, fd, limit):
        super().__init__(daemon=True)
        self.fd = fd
        self.limit = limit
        self.kept = b""
        self.dropped = False
        self.over = threading.Event()  # the process is dead: read what is there and stop

    def run(self):
        while True:
            last = self.over.is_set()
            if not select.select([self.fd], [], [], 0 if last else 0.05)[0]:
                if last:
                    return
                continue
            data = os.read(self.fd, 1 << 16)
            if not data:
                return
            self.dropped = self.dropped or len(self.kept) + len(data) > self.limit
            self.kept += data[:self.limit - len(self.kept)]

    def finish(self):
        """Once the process is dead, wait for the thread; what a process that left the session may
        still write is not waited for."""
        self.over.set()
        if self.ident is not None:
            self.join()

    def text(self):
        """What was kept."""
        return self.kept.decode(errors="replace") + ("\n[cut]" if self.dropped else "")


def kill_session(p):
    """Kill the process p and every process of its session (p leads it)."""
    try:
        os.killpg(p.pid, signal.SIGKILL)
    except (ProcessLookupError, PermissionError, AttributeError):
        p.kill()


def sanitized(runner, subc, empty):
    """Whether subc is built with a sanitizer, which reserves more address space than the
    limit and so does not start under it. empty is an empty C file."""
    if runner.limit is None:
        return False
    cmd = [subc, "-fsyntax-only", "--target=x86_64-linux-gnu", empty]
    status, _, err = runner.run(cmd, subc=True)
    return status != 0 and "Sanitizer" in err and runner.run(cmd, False, subc=True)[0] == 0


def run_tasks(function, tasks, jobs):
    """The results, in order, of the function for each of the tasks, in at most jobs worker
    processes. They are processes, not threads: each has one thread, so that the limit of the
    address space is set safely between fork and exec. On Linux they are forked, all before the
    pool starts its own thread, so the caller must have one thread too; elsewhere they are
    started afresh."""
    if not tasks:
        return []
    method = "fork" if sys.platform.startswith("linux") else "spawn"
    with concurrent.futures.ProcessPoolExecutor(
            max_workers=max(1, min(jobs, len(tasks))),
            mp_context=multiprocessing.get_context(method)) as pool:
        return list(pool.map(function, tasks))


# ---------------------------------------------------------------------------------------------
# Compilers


class Compiler:
    """A reference compiler: its command, what it is and the target it serves."""

    def __init__(self, cmd, family, target, version):
        self.cmd = cmd
        self.family = family  # "gcc" or "clang"
        self.target = target
        self.version = version  # `gcc 13.3.0`, `clang 18.1.3` or `apple-clang 21.0.0`
        self.c23_enums = False  # whether it types enumeration constants as C23

    def name(self):
        """The command, for the messages."""
        return " ".join(self.cmd)

    def clang_version(self):
        """(the major version, whether it is Apple's) of a Clang, None for a GCC."""
        name, _, number = self.version.partition(" ")
        return (int(number.split(".")[0]), name == "apple-clang") if self.family == "clang" \
            else None

    def no_error_limit(self):
        """The option that makes it report every error."""
        return "-ferror-limit=0" if self.family == "clang" else "-fmax-errors=0"

    def gets(self, msg):
        """Whether the assertion with the message msg is for this compiler."""
        return (self.family == "clang" or not msg.startswith(CLANG_MARKS)) and \
            (self.c23_enums or not msg.startswith(C23_MARKS))


def read_macros(text):
    """{name: replacement} of the object-like macros in the output of -dM."""
    found = (l.split(None, 2)[1:] for l in text.splitlines() if l.startswith("#define "))
    return {m[0]: m[1] if len(m) > 1 else "" for m in found if m}


def target_of(macros):
    """The target of subc that predefined macros tell, or None."""
    arch = "x86_64" if "__x86_64__" in macros else "aarch64" if "__aarch64__" in macros else None
    system = "linux" if "__linux__" in macros else "apple" if "__APPLE__" in macros else None
    return TARGET_OF.get((arch, system))


def version_of(macros):
    """The compiler and its version that the predefined macros of a GCC or a Clang tell."""
    if "__clang__" in macros:
        name = "apple-clang" if "__apple_build_version__" in macros else "clang"
        parts = ("__clang_major__", "__clang_minor__", "__clang_patchlevel__")
    else:
        name, parts = "gcc", ("__GNUC__", "__GNUC_MINOR__", "__GNUC_PATCHLEVEL__")
    return f"{name} " + ".".join(macros.get(p, "0") for p in parts)


def probe(runner, cmd, empty):
    """The Compiler cmd is, from its predefined macros, or None if it does not run or serves no
    target."""
    status, out, _ = runner.run(cmd + ["-dM", "-E", "-x", "c", empty])
    if status != 0:
        return None
    macros = read_macros(out)
    target = target_of(macros)
    if target is None or "__GNUC__" not in macros:
        return None
    return Compiler(cmd, "clang" if "__clang__" in macros else "gcc", target, version_of(macros))


# Clang 18 gives G0 the type `int`; C23, and a compiler that follows it (GCC 13, Apple clang 21),
# the enumeration's, `unsigned int`: the probe asks each in turn, and exactly one must hold.
ENUM_TYPING_PROBE = """enum G { G0 = 0, G1 = 0x80000000 };
_Static_assert(_Generic(G0, %s: 1, default: 0), "");
"""


def ask_enum_typing(runner, chosen, workdir):
    """Ask each compiler chosen, all at once, how it types enumeration constants: Clang 18's way
    (the probe for `int` holds) or C23's (the probe for `unsigned int` holds); set its
    c23_enums. Return the failures: a compiler that did not answer (out of time, killed, or not
    exactly one probe holding), with what it printed."""
    probes = []
    for t in ("int", "unsigned int"):
        probes.append(os.path.join(workdir, f"enum-typing-{t.replace(' ', '-')}.c"))
        with open(probes[-1], "w") as f:
            f.write(ENUM_TYPING_PROBE % t)
    compilers = [c for cs in chosen.values() for c in cs]
    results = runner.run_all([c.cmd + ["-x", "c", "-std=c11", "-fsyntax-only", "-w", p]
                              for c in compilers for p in probes])
    failures = []
    for c, (as18, as23) in zip(compilers, zip(results[0::2], results[1::2])):
        what = f"{c.name()}: asked how it types enumeration constants"
        if as18[0] is None or as23[0] is None:
            failures.append(f"{what}: {as18[2] if as18[0] is None else as23[2]}")
        elif (as18[0] == 0) == (as23[0] == 0):
            printed = "\n".join(dict.fromkeys(e.strip() for _, _, e in (as18, as23) if e.strip()))
            failures.append(f"{what}: no answer, the probes for `int` and `unsigned int` both "
                            f"{'hold' if as18[0] == 0 else 'fail'}" +
                            (f"\n{printed}" if printed else ""))
        else:
            c.c23_enums = as23[0] == 0
    return failures


# ---------------------------------------------------------------------------------------------
# The output of subc

ONES_RE = re.compile(r"^const .* subc_ones_(\d+) = .*; /\* (\d+) (\d+) (.*?) ([^\s:]+)"
                     r": (.+) \*/$")
BIT_RE = re.compile(r"^const .* subc_bit_(\d+)_(\d+) = .*;$")


def reached(name, steps, is_typedef):
    """The type in C of what the steps, `[0]`, `*` and `@`, reach from a typedef name or an object,
    as src/LayoutAssert.h writes it; without steps, that of the object."""
    expr, unary = name, False
    if is_typedef:
        expr, unary = f"({name})0" if steps.startswith("*") else f"*({name} *)0", True
    for step in re.findall(r"\*|\[0\]|@", steps):
        if step == "*":
            expr, unary = "*" + expr, True
        elif step == "@":
            expr, unary = f"(0, {expr})", False
        else:
            expr, unary = (f"({expr})" if unary else expr) + step, False
    return f"__typeof__({expr})"


def places(name, path):
    """[(type in C, the path of a member in it)]: what a name and a path of subc's messages may
    stand for. They do not say whether the name is a typedef name or an object."""
    m = STEPS_RE.fullmatch(path)
    if "@." in (m.group(2) if m else path):
        # The rest of the path is in the value of the last atomic member.
        member, _, rest = path.rpartition("@.")
        return [(f"__typeof__((0, (({ty} *)0)->{p}))", rest) for ty, p in places(name, member)]
    if m:
        return [(reached(name, m.group(1), t), m.group(2)) for t in (True, False)]
    return [(name, path)] + ([] if " " in name else [(reached(name, "", False), path)])


def message_of(line):
    """The message of an assertion of subc or of a declaration that is one, or None if the line
    is not in one of the forms of src/LayoutAssert.h or asserts something else than it says."""
    m = DECLARED_RE.fullmatch(line)
    if m:
        return m.group(3)
    m = PRESENT_RE.fullmatch(line) or PRESENT_NAME_RE.fullmatch(line)
    if m:
        return m.group(2)
    m = TYPE_RE.fullmatch(line)
    if m and m.group(2):
        line = line[:line.rindex(" /*")]
    m = ASSERT_RE.fullmatch(line)
    if not m:
        return None
    asserted, message = m.groups()
    if SIMPLE_RE.fullmatch(f"{asserted}, {message}"):
        return message
    kind, _, what = message.partition(" ")
    name, _, path = what.rpartition(" ")
    compatible = "__builtin_types_compatible_p("
    if kind == "offsetof" and name:
        starts = [f"__builtin_offsetof({ty}, {p}) == " for ty, p in places(name, path)]
        end = r"\d+"
    elif kind == "type" and name:
        starts = [f"{compatible}__typeof__((({ty} *)0)->{p}), " for ty, p in places(name, path)]
        end = r".+\)"
    elif kind == "type":
        starts, end = [f"{compatible}{what}, "], r".+\)"
    else:
        return None
    ok = any(asserted.startswith(s) and re.fullmatch(end, asserted[len(s):]) for s in starts)
    return message if ok else None


def type_of(line):
    """The declared type that an assertion of subc gives, or None if it is not about one."""
    for pattern, group in ((DECLARED_RE, 4), (TYPE_RE, 2), (PRESENT_RE, 3), (PRESENT_NAME_RE, 3)):
        m = pattern.fullmatch(line)
        if m:
            return m.group(group) or m.group(1)
    return None


class BitField:
    """A bit-field subc writes a group of objects for."""

    def __init__(self, number, offset, width, record, path, type, place=None):
        self.number = number  # of the group
        self.offset = offset  # of its lowest bit from the start of the object declared
        self.width = width
        self.record = record  # the name: `struct S`, a typedef name or an object
        self.path = path
        self.type = type  # as subc spells it
        self.place = place or places(record, path)[0]  # the type in C and the path in it
        self.bits = []  # the bits of the value that have an object

    def message(self):
        """What the messages call it."""
        return f"bit-field {self.record} {self.path}"

    def missing_bits(self):
        """The bits of its value that have no object."""
        return [i for i in range(self.width) if i not in self.bits]

    def symbol(self, bit):
        """The name of the object of a bit of the value, or of all ones for None."""
        return f"subc_ones_{self.number}" if bit is None else f"subc_bit_{self.number}_{bit}"

    def line(self, bit):
        """The line of that object, as src/LayoutAssert.h describes it."""
        ty, designator = self.place
        if "[0]." in designator:
            element, designator = designator.rsplit("[0].", 1)
            ty = f"__typeof__((({ty} *)0)->{element}[0])"
        value = "-1" if bit is None else f"(unsigned __int128)1 << {bit}"
        comment = f" /* {self.offset} {self.width} {self.record} {self.path}: {self.type} */" \
            if bit is None else ""
        return f"const {ty} {self.symbol(bit)} = {{.{designator} = {value}}};{comment}"


def parse_bit_fields(lines):
    """([BitField], [malformed lines]) of the lines after the marker of subc's objects. Each line
    must be the one that the comment of its group implies, and the groups must be in the order of
    their numbers."""
    fields, bad = [], []
    for line in lines:
        first, bit = ONES_RE.match(line), BIT_RE.match(line)
        if first:
            number, offset, width = (int(first.group(i)) for i in (1, 2, 3))
            name, path, declared = first.group(4, 5, 6)
            groups = [BitField(number, offset, width, name, path, declared, place)
                      for place in places(name, path)]
            field = next((g for g in groups if g.line(None) == line), None)
            if field and (not fields or number > fields[-1].number):
                fields.append(field)
                continue
        elif bit and fields:
            index = int(bit.group(2))
            if index < fields[-1].width and index not in fields[-1].bits and \
                    line == fields[-1].line(index):
                fields[-1].bits.append(index)
                continue
        bad.append(line)
    return fields, bad


def parse_output(text, whose="its", show=str):
    """([(line, message)] of the assertions in subc's output, [BitField], [what is wrong with the
    output]). What is wrong calls it `WHOSE output`, and has its lines as show() gives them."""
    lines = text.splitlines()
    if not lines or lines[0] != ASSERT_MARKER:
        found = f": its first line is {show(lines[0])}" if lines else ": it is empty"
        return [], [], [f"{whose} output does not start with {show(ASSERT_MARKER)}{found}"]
    if OBJECT_MARKER not in lines:
        return [], [], [f"{whose} output has no line {show(OBJECT_MARKER)}"]
    end = lines.index(OBJECT_MARKER)
    asserts, wrong = [], []
    for line in lines[1:end]:
        message = message_of(line)
        if message is not None:
            asserts.append((line, message))
        else:
            wrong.append(f"a line of {whose} output is no assertion: {show(line)}")
    fields, malformed = parse_bit_fields(lines[end + 1:])
    wrong += [f"a line of {whose} output is no object of a bit-field: {show(l)}"
              for l in malformed]
    return asserts, fields, wrong


def check_bit_field(field, symbols, target):
    """Compare the objects of a bit-field with where subc says it is. Return (what is wrong with
    the objects themselves or None, how they refute subc or None). Only the bits of the field are
    looked at: all of them are set in the object of all ones, and in that of `1 << i` the i-th
    alone."""
    blobs = {}
    for bit in [None] + field.bits:
        name = field.symbol(bit)
        blobs[bit] = MEASURE_LAYOUT.sym(symbols, name, "apple" in target)
        if not blobs[bit]:
            return f"{field.message()}: no data for {name} in the assembler output", None
        if len(blobs[bit]) != len(blobs[None]):
            return (f"{field.message()}: {name} has {len(blobs[bit])} bytes, "
                    f"{field.symbol(None)} has {len(blobs[None])}"), None
    every = (1 << field.width) - 1
    for bit, blob in blobs.items():
        if int.from_bytes(blob, "little") >> field.offset & every != \
                (every if bit is None else 1 << bit):
            value = "all ones" if bit is None else f"1 << {bit}"
            found = MEASURE_LAYOUT.bits_of(blob)
            shown = " ".join(map(str, found[:8])) + (" ..." if len(found) > 8 else "")
            return None, (f"{field.message()}: {field.width} bits at bit {field.offset}, but "
                          f"{value} sets {'bits ' + shown if found else 'no bit'}")
    return None, None


# ---------------------------------------------------------------------------------------------
# Compiling a text


def errors_of(status, err):
    """(the matches of DIAG_RE for each error a compiler reported in its input, how it failed
    otherwise or None), from its exit status, None if it did not end by itself, and its stderr."""
    if status is None:
        return [], err
    lines = err.splitlines()
    broken = next((l for l in lines if BROKEN_RE.match(l)), None)
    errors = [m for m in map(DIAG_RE.match, lines) if m]
    if broken is None and (status not in (0, 1) or (status == 1) != bool(errors)):
        broken = f"exit status {status} " + ("after an error" if errors else "without an error")
    return errors, broken


class TextCompiler:
    """A compiler that compiles a preprocessed text, alone or with something after it."""

    def __init__(self, runner, compiler, text, base, change=None):
        """The files compiled are named after base, a path. change, if given, is applied to
        everything before the compiler gets it."""
        self.runner = runner
        self.compiler = compiler
        self.text = text
        self.base = base
        self.change = change

    def compile(self, what, marker="", lines=(), options=("-fsyntax-only",), warnings=False):
        """Compile the text, with the line or lines marker and lines after it if there is a
        marker, to check what; the compiler gets REFERENCE_OPTIONS, with warnings all but -w, and
        the options. Return (its stdout, the errors and the failure that errors_of() gives)."""
        text = "\n".join([self.text, marker, *lines]) + "\n" if marker else self.text
        path = f"{self.base}-{what}.i"
        with open(path, "w", encoding="utf-8", errors="surrogateescape") as f:
            f.write(self.change(text) if self.change else text)
        base = [o for o in REFERENCE_OPTIONS if o != "-w" or not warnings]
        status, out, err = self.runner.run(
            self.compiler.cmd + base + [self.compiler.no_error_limit(), *options, path])
        return (out,) + errors_of(status, err)

    def compile_assertions(self, asserts, what="assertions"):
        """Compile the assertions, [(line, message)], that are for the compiler, and END_LINE, to
        check what, as in compile(). Return ([the message of each that fails, a declaration that
        does being one whose type conflicts with the one before it], [the match of each other
        error], how the compiler failed otherwise, or that it did not get to the end though it
        reports no other error, or None)."""
        mine = [(line, message) for line, message in asserts if self.compiler.gets(message)]
        _, errors, broken = self.compile(what, ASSERT_MARKER,
                                         [line for line, _ in mine] + [END_LINE])
        failed, others, ended = [], [], False
        for e in errors:
            n = int(e.group(2))
            line, message = (mine + [(END_LINE, None)])[n - 1] if \
                os.path.basename(e.group(1)) == ASSERT_FILE and 1 <= n <= len(mine) + 1 else \
                (None, None)
            if line is None or not (CONFLICT_RE.search(e.group(4)) if line.startswith("extern ")
                                    else "static assertion failed" in e.group(4)):
                others.append(e)
            elif message is None:
                ended = True
            elif message not in failed[-1:]:  # one line may have two errors
                failed.append(message)
        if not ended and not others and broken is None:
            broken = "it did not get to the end of the assertions"
        return failed, others, broken

    def compile_bit_fields(self, fields):
        """Compile the objects of the bit-fields to assembler output and look at their bits.
        Return ([(message, how it is refuted)] of the bit-fields that are not where subc says,
        [what is wrong with the output])."""
        if not fields:
            return [], []
        asm = f"{self.base}-objects.s"
        _, errors, broken = self.compile("objects", OBJECT_MARKER,
                                         [b.line(bit) for b in fields for bit in [None] + b.bits],
                                         ["-O0", "-S", "-o", asm])
        symbols = {}
        if broken is None and errors:
            broken = errors[0].group(0)
        if broken is None:
            try:
                with open(asm, errors="replace") as f:
                    symbols = MEASURE_LAYOUT.read_symbols(
                        f.read(), MEASURE_LAYOUT.target_arch(self.compiler.target))
            except (OSError, ValueError, IndexError) as e:
                broken = f"malformed assembler output: {e}"
        if broken is not None:
            return [], [f"with the bit-field objects: {broken}"]
        refuted, wrong = [], []
        for b in fields:
            malformed, how = check_bit_field(b, symbols, self.compiler.target)
            if malformed is not None:
                wrong.append(malformed)
            elif how is not None:
                refuted.append((b.message(), how))
        return refuted, wrong
