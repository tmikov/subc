"""
reference_compilers.py - running subc and the reference compilers, GCC and Clang, telling what
a compiler is by its predefined macros, and reading what subc writes for them to check: the
layout assertions and the bit-field objects (src/LayoutAssert.h).

Shared by tests/layout/check_layout_assertions.py and the --parse mode of
utils/sweep-system-headers.py; not a program. It needs Python 3.8 or later.
"""

import importlib.util
import os
import re
import signal
import subprocess
import sys
import tempfile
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
# The start of the messages of the assertions for Clang alone: for every Clang, for those that
# type enumeration constants as Clang 18, and for those that do as C23.
CLANG_MARKS = ("clang: ", "clang18: ", "clang23: ")
# An error a compiler reports at a line of its input: the file, the line, the kind, the message.
DIAG_RE = re.compile(r"^(.*?):(\d+):(?:\d+:)? (error|fatal error): (.*)$")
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


def kill_session(p):
    """Kill the process p and every process of its session (p leads it)."""
    try:
        os.killpg(p.pid, signal.SIGKILL)
    except (ProcessLookupError, PermissionError, AttributeError):
        p.kill()


def sanitized(runner, subc, workdir):
    """Whether subc is built with a sanitizer, which reserves more address space than the
    limit and so does not start under it."""
    if runner.limit is None:
        return False
    empty = os.path.join(workdir, "empty.c")
    cmd = [subc, "-fsyntax-only", "--target=x86_64-linux-gnu", empty]
    status, _, err = runner.run(cmd, subc=True)
    return status != 0 and "Sanitizer" in err and runner.run(cmd, False, subc=True)[0] == 0


# ---------------------------------------------------------------------------------------------
# Compilers


class Compiler:
    """A reference compiler: its command, what it is and the target it serves."""

    def __init__(self, cmd, family, target, version):
        self.cmd = cmd
        self.family = family  # "gcc" or "clang"
        self.target = target
        self.version = version  # `gcc 13.3.0`, `clang 18.1.3` or `apple-clang 21.0.0`
        self.c23_enums = False  # a Clang that types enumeration constants as C23

    def name(self):
        """The command, for the messages."""
        return " ".join(self.cmd)

    def no_error_limit(self):
        """The option that makes it report every error."""
        return "-ferror-limit=0" if self.family == "clang" else "-fmax-errors=0"

    def gets(self, msg):
        """Whether the assertion with the message msg is for this compiler."""
        if not msg.startswith(CLANG_MARKS):
            return True
        return self.family == "clang" and \
            not msg.startswith("clang18: " if self.c23_enums else "clang23: ")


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


# Clang 18 gives G0 the type `int`; C23, and a Clang that follows it, the enumeration's,
# `unsigned int`: the probe asks each in turn, and exactly one must hold.
ENUM_TYPING_PROBE = """enum G { G0 = 0, G1 = 0x80000000 };
_Static_assert(_Generic(G0, %s: 1, default: 0), "");
"""


def ask_enum_typing(runner, chosen, workdir):
    """Ask each Clang chosen, all at once, how it types enumeration constants: Clang 18's way
    (the probe for `int` holds) or C23's (the probe for `unsigned int` holds); set its
    c23_enums. Return the failures: a Clang that did not answer (out of time, killed, or not
    exactly one probe holding), with what it printed."""
    probes = []
    for t in ("int", "unsigned int"):
        probes.append(os.path.join(workdir, f"enum-typing-{t.replace(' ', '-')}.c"))
        with open(probes[-1], "w") as f:
            f.write(ENUM_TYPING_PROBE % t)
    clangs = [c for cs in chosen.values() for c in cs if c.family == "clang"]
    results = runner.run_all([c.cmd + ["-x", "c", "-std=c11", "-fsyntax-only", "-w", p]
                              for c in clangs for p in probes])
    failures = []
    for c, (as18, as23) in zip(clangs, zip(results[0::2], results[1::2])):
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
# The bit-field objects

ONES_RE = re.compile(r"^const .* subc_ones_(\d+) = .*; /\* (\d+) (\d+) (.*) (\S+) \*/$")
BIT_RE = re.compile(r"^const .* subc_bit_(\d+)_(\d+) = .*;$")


class BitField:
    """A bit-field subc writes a group of objects for."""

    def __init__(self, number, offset, width, record, path):
        self.number = number  # of the group
        self.offset = offset  # of its lowest bit from the start of the object declared
        self.width = width
        self.record = record  # the type named: `struct S` or a typedef name
        self.path = path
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
        ty, designator = self.record, self.path
        if "[0]." in self.path:
            element, designator = self.path.rsplit("[0].", 1)
            ty = f"__typeof__((({self.record} *)0)->{element}[0])"
        value = "-1" if bit is None else f"(unsigned __int128)1 << {bit}"
        comment = f" /* {self.offset} {self.width} {self.record} {self.path} */" \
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
            field = BitField(number, offset, width, first.group(4), first.group(5))
            if line == field.line(None) and (not fields or number > fields[-1].number):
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


def compile_objects(runner, c, path):
    """Compile the file path, a preprocessed text with subc's objects after it, to assembler
    output with the compiler c; return ({symbol: bytes}, None), or (None, what went wrong)."""
    asm = path + ".s"
    status, _, err = runner.run(c.cmd + ["-x", "cpp-output", "-std=gnu11", "-w",
                                         c.no_error_limit(), "-O0", "-S", "-o", asm, path])
    if status is None:
        return None, err
    if status != 0:
        errors = [l for l in err.splitlines() if "error" in l]
        return None, errors[0] if errors else f"status {status} without an error"
    try:
        with open(asm, errors="replace") as f:
            text = f.read()
        return MEASURE_LAYOUT.read_symbols(text, MEASURE_LAYOUT.target_arch(c.target)), None
    except (OSError, ValueError, IndexError) as e:
        return None, f"malformed assembler output: {e}"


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
