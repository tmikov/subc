"""
sweep_parse.py - the --parse mode of utils/sweep-system-headers.py: subc parses each header, and
GCC and Clang check the layouts, the bit-fields and the enumeration constants it gives it.

Used by utils/sweep-system-headers.py; not a program. It needs Python 3.8 or later.

A header is checked if its preprocessing ended in `same`. The reference compilers, GCC and Clang
for a Linux target and Clang for a macOS one, get the text as the reference of --cc preprocessed
it, each with `-x cpp-output -std=gnu11 -w`:
1. alone, with -fsyntax-only: accepted or rejected;
2. if all accept it, with subc's layout assertions for that compiler after it, -fsyntax-only, and
   one more assertion that must fail, which shows that the compiler got to the end;
3. with subc's bit-field objects after it, if there are any, to assembler output, whose data show
   which bits each value sets.
subc runs once per header, with -Xsubc-layout-asserts and -Xsubc-bit-field-objects
(src/LayoutAssert.h). What its output must have comes from Clang's JSON AST of the text
(utils/sweep_inventory.py).

GCC gets a text of its own: where the text declares one of GCC's keywords FLOAT_KEYWORDS as a
typedef name, as the C library does for a compiler that is not GCC, the name is changed in the
text and in what is appended to it, outside literals.

Each header ends in one result, the first of these that applies:
  oracle        a reference crashes, is killed, is out of time or fails without an error in the
                text, at any step; or it accepts the text alone, but reports an error that is no
                failed assertion with what is appended, or gives an object no data; or Clang's
                AST cannot be read or has not what subc names;
  rejected      a reference rejects the text alone: its first error is the reason;
  refused       subc fails, writes to stderr, or its output is not in the form it must have;
  layout        a reference refutes an assertion or a bit-field: GCC for a Linux target, Clang
                for a macOS one and in what is for Clang alone;
  omitted       subc's output lacks something of the inventory, or gives a bit-field another width;
  disagreement  for a Linux target, Clang refutes what GCC confirms;
  clean         none of these.
"""

import concurrent.futures
import multiprocessing
import os
import re
import shlex
import shutil
import sys

import reference_compilers as rc
import sweep_inventory

# The results, in the order in which they are judged; `clean` is none of them.
KINDS = ["oracle", "rejected", "refused", "layout", "omitted", "disagreement"]
# The keywords of GCC that a text may declare as typedef names. `_Float16` is not among them: it
# is a keyword to subc too.
FLOAT_KEYWORDS = ("_Float32", "_Float64", "_Float128", "_Float32x", "_Float64x", "_Float128x")
RENAMED_PREFIX = "subc_renamed"
# The options of every compilation of a reference.
REFERENCE_OPTIONS = ["-x", "cpp-output", "-std=gnu11", "-w"]
# The file name of the questions about what subc's output lacks.
QUESTION_FILE = "subc-questions"
# What comes before the questions: they need one warning as an error, whatever the text has said
# of warnings with pragmas of its own.
QUESTION_PRAGMAS = ('#pragma clang diagnostic ignored "-Weverything"\n'
                    '#pragma clang diagnostic error "-Wpointer-arith"\n')
# The last line of the assertions, and of the questions: it must fail.
END_LINE = '_Static_assert(0, "subc-end");'
# How many reasons of one header are printed.
SHOWN = 10

# An error that a compiler does not report at a line of its input, and one with which it stops.
BROKEN_RE = re.compile(r"^(?:[\w./+-]+: )?"
                       r"(?:fatal error|error|internal compiler error|out of memory)\b"
                       r"|^.*?:\d+: (?:fatal error|internal compiler error): "
                       r"|^virtual memory exhausted|^LLVM ERROR")
# An assertion of subc, in the forms of src/LayoutAssert.h: the message repeats what is asserted.
ASSERT_RE = re.compile(
    r'_Static_assert\((?:'
    r'(sizeof|_Alignof)\((.+)\) == \d+, "\1 \2"'
    r'|__builtin_offsetof\((.+), (\S+)\) == \d+, "offsetof \3 \4"'
    r'|\(unsigned long long\)\((\S+)\) == 0x[0-9a-f]+ULL && \(\(\5\) <= 0\) == [01], '
    r'"(?:clang: )?value \5"'
    r'|_Generic\((\S+), [A-Za-z_0-9 ]+: 1, default: 0\), "clang(?:18|23)?: type \6"'
    r')\);')
TOKEN_RE = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|[^\W\d][\w$]*|\.?\d[\w.$]*|\S')


class SetupError(Exception):
    """The mode cannot start: the message is printed before the run stops, with the reason."""

    def __init__(self, message, reason):
        super().__init__(message)
        self.reason = reason


# ---------------------------------------------------------------------------------------------
# GCC's keywords


def declared_keywords(text):
    """The FLOAT_KEYWORDS that a text declares as typedef names."""
    if not any(k in text for k in FLOAT_KEYWORDS):
        return set()
    found = set()
    in_typedef, depth, last, before_last = False, 0, "", ""
    tokens = TOKEN_RE.findall("\n".join(l for l in text.split("\n") if not l.startswith("#")))
    for token, following in zip(tokens, tokens[1:] + [""]):
        if token == "typedef":
            in_typedef, depth = True, 0
        elif token in "([{":
            depth += 1
        elif token in ")]}":
            depth -= 1
        elif token == ";" and depth <= 0:
            in_typedef = False
        elif in_typedef and token in FLOAT_KEYWORDS:
            # A declarator's name comes after the specifiers, or after `*` in parentheses.
            plain = depth == 0 and last not in ("typedef", "const", "volatile") and \
                following in (";", ",", "[", "(", "__attribute__", "__asm__")
            if plain or (last == "*" and before_last == "(" and following == ")"):
                found.add(token)
        before_last, last = last, token
    return found


def rename(text, names):
    """The text with each of names changed, outside string and character literals."""
    if not names:
        return text
    return re.sub(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|(?<![\w$])(?:'
                  + "|".join(sorted(names)) + r")(?![\w$])",
                  lambda m: RENAMED_PREFIX + m.group() if m.group() in names else m.group(), text)


# ---------------------------------------------------------------------------------------------
# One header. These functions run in worker processes.


class Context:
    """What the check of every header needs."""

    def __init__(self, runner, compilers, work, keep, limit_subc):
        self.runner = runner
        self.compilers = compilers  # the reference compilers, GCC first
        self.work = work  # a directory
        self.keep = keep  # a directory for the files of the headers that fail, or None
        self.limit_subc = limit_subc  # whether subc runs with the address space limit


class Verdict:
    """The result of one header."""

    def __init__(self, name):
        self.name = name
        self.found = {k: [] for k in KINDS}  # the reasons for each result
        self.rejections = {}  # {the version of a compiler: its first error}
        self.assertions = 0  # those of subc that a reference checked
        self.other_assertions = 0  # those that are for none of the references
        self.bit_fields = 0
        self.unnameable = ([], [])  # the members and the bit-fields that nothing can name

    def kind(self):
        """The result."""
        return next((k for k in KINDS if self.found[k]), "clean")

    def reasons(self):
        """The reasons for the result."""
        return self.found.get(self.kind(), [])


def errors_of(status, err):
    """(the matches of rc.DIAG_RE for each error a compiler reported in its input, how it failed
    otherwise or None), from its exit status, None if it did not end by itself, and its stderr."""
    if status is None:
        return [], err
    lines = err.splitlines()
    broken = next((l for l in lines if BROKEN_RE.match(l)), None)
    errors = [m for m in map(rc.DIAG_RE.match, lines) if m]
    if broken is None and (status not in (0, 1) or (status == 1) != bool(errors)):
        broken = f"exit status {status} " + ("after an error" if errors else "without an error")
    return errors, broken


def without_directory(error):
    """The text of an error, from its match, without the directory of its file."""
    text = error.group(0)
    return os.path.basename(error.group(1)) + text[len(error.group(1)):]


def appended(text, marker, lines):
    """A text with a marker and lines after it."""
    return "\n".join([text, marker] + lines) + "\n"


class HeaderCheck:
    """The check of one header."""

    def __init__(self, context, name, text, subc_cmd, directory):
        self.context = context
        self.runner = context.runner
        self.text = text  # preprocessed
        self.subc_cmd = subc_cmd
        self.directory = directory
        self.verdict = Verdict(name)
        self.renamed = declared_keywords(text) \
            if any(c.family == "gcc" for c in context.compilers) else set()

    def add(self, kind, reason, c=None):
        """Add a reason for a result, found by the compiler c."""
        self.verdict.found[kind].append(f"{c.version}: {reason}" if c is not None else reason)

    def for_compiler(self, c, text):
        """A text as the compiler c gets it."""
        return rename(text, self.renamed) if c.family == "gcc" else text

    def write(self, name, text):
        """Write a file of this header; return its path."""
        path = os.path.join(self.directory, name)
        with open(path, "w", encoding="utf-8", errors="surrogateescape") as f:
            f.write(text)
        return path

    def compile(self, c, what, text, options=("-fsyntax-only",), warnings=False):
        """Compile a text with c; return (stdout, errors_of() it)."""
        path = self.write(f"{c.family}-{what}.i", text)
        base = [o for o in REFERENCE_OPTIONS if o != "-w" or not warnings]
        status, out, err = self.runner.run(c.cmd + base + [c.no_error_limit()] + list(options)
                                           + [path])
        return out, errors_of(status, err)

    def run(self):
        """Check the header; return its Verdict."""
        for c in self.context.compilers:
            self.compile_alone(c)
        if self.verdict.kind() != "clean":
            return self.verdict
        output = self.run_subc()
        if output is None:
            return self.verdict
        asserts, bit_fields = output
        self.verdict.assertions = sum(
            1 for _, message in asserts if any(c.gets(message) for c in self.context.compilers))
        self.verdict.other_assertions = len(asserts) - self.verdict.assertions
        self.verdict.bit_fields = len(bit_fields)
        refuted = {c.family: self.compile_assertions(c, asserts)
                   + self.compile_bit_fields(c, bit_fields) for c in self.context.compilers}
        for c in self.context.compilers:
            for message, reason in refuted[c.family]:
                decides = c.family == rc.reference_family(c.target) or \
                    message.startswith(rc.CLANG_MARKS)
                if decides:
                    self.add("layout", reason, c)
                elif all(message != m for m, _ in refuted.get("gcc", [])):
                    self.add("disagreement", reason, c)
        self.take_inventory(next(c for c in self.context.compilers if c.family == "clang"),
                            asserts, bit_fields)
        return self.verdict

    def compile_alone(self, c):
        """Ask c whether it accepts the text alone."""
        _, (errors, broken) = self.compile(c, "alone", self.for_compiler(c, self.text))
        if broken is not None:
            self.add("oracle", broken, c)
        elif errors:
            reason = " ".join(without_directory(errors[0]).split())
            self.verdict.rejections[c.version] = reason
            self.add("rejected", reason, c)

    def run_subc(self):
        """Run subc; return ([(line, message)] of its assertions, [BitField]), or None if they
        cannot be checked."""
        status, out, err = self.runner.run(self.subc_cmd, self.context.limit_subc, subc=True)
        self.write("subc.txt", out)
        self.write("subc.err", err)
        if status is None or status != 0 or err.strip():
            lines = [l for l in err.splitlines() if l.strip()]
            # How it ended, unless a diagnostic explains it, and then its first diagnostic.
            how = []
            if status is None:
                how = [lines.pop(0)]
            elif status not in (0, 1) or not lines:
                how = [f"exit status {status}"]
            shown = [l for l in lines if rc.DIAG_RE.match(l)] or lines
            self.add("refused", ": ".join(how + shown[:1]))
            return None
        lines = out.splitlines()
        if not lines or lines[0] != rc.ASSERT_MARKER:
            self.add("refused", f"its output does not start with {rc.ASSERT_MARKER}")
            return None
        if rc.OBJECT_MARKER not in lines:
            self.add("refused", f"its output has no line {rc.OBJECT_MARKER}")
            return None
        end = lines.index(rc.OBJECT_MARKER)
        bad = [l for l in lines[1:end] if not ASSERT_RE.fullmatch(l)]
        bit_fields, bad_objects = rc.parse_bit_fields(lines[end + 1:])
        for l in bad:
            self.add("refused", f"a line of its output is no assertion: {l}")
        for l in bad_objects:
            self.add("refused", f"a line of its output is no object of a bit-field: {l}")
        if bad or bad_objects:
            return None
        return [(l, l.split('"')[1]) for l in lines[1:end]], bit_fields

    def compile_assertions(self, c, asserts):
        """Compile the assertions for c after the text; return [(message, reason)] of those that
        fail."""
        mine = [(line, message) for line, message in asserts if c.gets(message)]
        if not mine:
            return []
        lines = [line for line, _ in mine] + [END_LINE]
        errors = self.compile_appended(c, "assertions", rc.ASSERT_FILE, lines)
        return [(mine[n][1], f"assertion failed: {mine[n][1]}") for n, _ in errors]

    def compile_appended(self, c, what, file, lines):
        """Compile lines after the text, the last of which is END_LINE, in a file of their own;
        return [(index, message)] of the assertions that fail but the last. Anything else than a
        failed assertion is a failure of the oracle."""
        text = appended(self.text, f'# 1 "{file}"', lines)
        _, (errors, broken) = self.compile(c, what, self.for_compiler(c, text))
        failed = []
        ended = False
        for e in errors:
            n = int(e.group(2))
            if os.path.basename(e.group(1)) != file or not 1 <= n <= len(lines) or \
                    "static assertion failed" not in e.group(4):
                broken = broken or f"with the {what}: {without_directory(e)}"
            elif n == len(lines):
                ended = True
            else:
                failed.append((n - 1, e.group(4)))
        if broken is not None or not ended:
            self.add("oracle", broken or f"it did not get to the end of the {what}", c)
        return failed

    def compile_bit_fields(self, c, bit_fields):
        """Compile the bit-field objects after the text with c; return [(message, reason)] of the
        bit-fields that are not where subc says."""
        if not bit_fields:
            return []
        lines = [b.line(bit) for b in bit_fields for bit in [None] + b.bits]
        path = self.write(f"{c.family}-objects.i", self.for_compiler(
            c, appended(self.text, rc.OBJECT_MARKER, lines)))
        symbols, broken = rc.compile_objects(self.runner, c, path)
        if symbols is None:
            self.add("oracle", f"with the bit-field objects: {broken}", c)
            return []
        refuted = []
        for b in bit_fields:
            malformed, wrong = rc.check_bit_field(b, symbols, c.target)
            if malformed is not None:
                self.add("oracle", malformed, c)
            elif wrong is not None:
                refuted.append((b.message(), wrong))
        return refuted

    def take_inventory(self, clang, asserts, bit_fields):
        """Compare subc's output with Clang's AST of the text."""
        text = sweep_inventory.renumbered(self.text)
        out, (errors, broken) = self.compile(
            clang, "ast", text, ["-fsyntax-only", "-Xclang", "-ast-dump=json"])
        if broken is not None or errors:
            self.add("oracle", "asked for its AST: " + (broken or errors[0].group(0)), clang)
            return
        try:
            inventory = sweep_inventory.Inventory(
                out, text.encode("utf-8", errors="surrogateescape"))
        except sweep_inventory.InventoryError as e:
            self.add("oracle", f"its AST cannot be read: {e}", clang)
            return
        self.verdict.unnameable = inventory.unnameable()
        missing, wrong, unknown = inventory.compare([m for _, m in asserts], bit_fields)
        for what in unknown:
            self.add("oracle", f"subc names what its AST has not: {what}", clang)
        for what in wrong + (self.not_excused(clang, missing) if missing else []):
            self.add("omitted", what)

    def not_excused(self, clang, missing):
        """The texts of the Missing that Clang can name at the end of the text. It is asked with
        -pedantic-errors, for which it must report warnings, and with QUESTION_PRAGMAS: GNU C
        gives a function type and `void` a size."""
        text = appended(self.text, f'{QUESTION_PRAGMAS}# 1 "{QUESTION_FILE}"',
                        [m.question for m in missing] + [END_LINE])
        _, (errors, broken) = self.compile(clang, "questions", text,
                                           ["-fsyntax-only", "-pedantic-errors"], warnings=True)
        said = {}
        for e in errors:
            if os.path.basename(e.group(1)) == QUESTION_FILE:
                said.setdefault(int(e.group(2)) - 1, []).append(e.group(4))
        if broken is None and not any("static assertion failed" in s
                                      for s in said.get(len(missing), [])):
            broken = "it did not get to the end"
        if broken is not None:
            self.add("oracle", f"asked about what subc's output lacks: {broken}", clang)
            return []
        return [m.text for i, m in enumerate(missing)
                if not any(m.excuse.search(s) for s in said.get(i, []))]


def check_task(task):
    """Check one header, in a worker process: task is (Context, index, name, text, the command of
    subc). Return its Verdict."""
    context, index, name, text, subc_cmd = task
    directory = os.path.join(context.work, f"parse-{index}")
    os.mkdir(directory)
    verdict = HeaderCheck(context, name, text, subc_cmd, directory).run()
    if context.keep and verdict.kind() not in ("clean", "rejected"):
        kept = os.path.join(context.keep, f"{index}-{name.replace('/', '__')}.parse")
        shutil.rmtree(kept, ignore_errors=True)
        shutil.copytree(directory, kept)
    shutil.rmtree(directory)
    return verdict


# ---------------------------------------------------------------------------------------------
# The recorded rejections


def read_rejected(path):
    """({(target, compiler, header): reason}, [comment lines]) of a file of rejections."""
    records, comments = {}, []
    with open(path, encoding="utf-8") as f:
        for n, line in enumerate(f, 1):
            line = line.rstrip("\n")
            if line.lstrip().startswith("#"):
                comments.append(line)
            elif line.strip():
                parts = line.split("\t")
                if len(parts) != 4 or not all(p.strip() for p in parts):
                    raise SetupError(f"{path}:{n}: expected "
                                     "`TARGET<TAB>COMPILER<TAB>HEADER<TAB>REASON`",
                                     "bad list of rejections")
                records[tuple(p.strip() for p in parts[:3])] = parts[3].strip()
    return records, comments


def write_rejected(path, target, versions, rejections, keeps):
    """Replace the lines of a target and compilers in a file of rejections by rejections,
    {(target, compiler, header): reason}, but for those of the headers for which keeps(header)
    is true, and keep the others."""
    records, comments = read_rejected(path) if os.path.exists(path) else ({}, [])
    records = {k: r for k, r in records.items()
               if k[0] != target or k[1] not in versions or keeps(k[2])}
    records.update(rejections)
    lines = comments + ["\t".join(k + (r,)) for k, r in sorted(records.items())]
    with open(path + ".new", "w", encoding="utf-8", errors="replace") as f:
        f.write("".join(line + "\n" for line in lines))
    os.replace(path + ".new", path)


# ---------------------------------------------------------------------------------------------
# The whole run


class Outcome:
    """What the mode found in a run."""

    def __init__(self):
        self.lines = []  # to print
        self.failed = set()  # the headers that fail the run
        self.empty = None  # why the run checked nothing, or None
        self.summary = ""


class ParseSweep:
    """The mode, set up for one run: the reference compilers and the recorded rejections."""

    def __init__(self, args, subc_base, empty, work):
        """args are the options of the run, subc_base subc and the arguments of its every run,
        empty an empty C file and work a directory. Raise SetupError if the mode cannot start."""
        env = dict(os.environ, LC_ALL="C")  # the messages are read
        self.runner = rc.Runner(args.timeout, compiler_env=env)
        self.args = args
        self.work = work
        self.limit_subc = not rc.sanitized(self.runner, args.subc, work)
        self.target = self.subc_target(subc_base, empty)
        self.compilers = self.choose_compilers(empty)
        self.versions = [c.version for c in self.compilers]
        # The rejections recorded for these compilers: {(compiler, header): reason}.
        self.recorded = {}
        if args.rejected:
            try:
                self.recorded = self.mine(read_rejected(args.rejected)[0])
            except OSError as e:
                raise SetupError(
                    f"--rejected: cannot read {args.rejected}: {e.strerror}; "
                    f"--write-rejected {args.rejected} records the rejections of a run",
                    "no list of rejections")
        if args.write_rejected and os.path.exists(args.write_rejected):
            read_rejected(args.write_rejected)  # stop now, not at the end, if it is malformed

    def mine(self, records):
        """The records of a file of rejections that are for this target and these compilers."""
        return {k[1:]: r for k, r in records.items()
                if k[0] == self.target and k[1] in self.versions}

    def subc_target(self, subc_base, empty):
        """The target subc compiles for, from its predefined macros."""
        cmd = subc_base + ["-E", "-dM", empty]
        status, out, err = self.runner.run(cmd, self.limit_subc, subc=True)
        target = rc.target_of(rc.read_macros(out)) if status == 0 else None
        if target is None:
            raise SetupError(f"--parse: the target of `{shlex.join(cmd)}` is not known"
                             + (f": {err.strip()}" if err.strip() else ""), "no target")
        return target

    def choose_compilers(self, empty):
        """The reference compilers, GCC first: those of --parse-cc, and that of --cc if none of
        them is of its family."""
        chosen = {}
        for cmd in self.args.parse_cc_cmds + [self.args.cc_cmd]:
            default = cmd is self.args.cc_cmd
            what = f"--parse: `{shlex.join(cmd)}`"
            c = rc.probe(self.runner, cmd, empty)
            if c is None:
                raise SetupError(f"{what} is no GCC nor Clang for a target of subc, or does not "
                                 "run", "no reference compiler")
            if c.family in chosen:
                if default:
                    continue
                raise SetupError(f"{what} is a second {c.version.split()[0]}",
                                 "too many reference compilers")
            if c.target != self.target:
                raise SetupError(f"{what} is for {c.target}, not for subc's target {self.target}",
                                 "wrong reference compiler")
            chosen[c.family] = c
        needed = ["clang"] if "apple" in self.target else ["gcc", "clang"]
        names = {"gcc": "GCC", "clang": "Clang"}
        for family in needed:
            if family not in chosen:
                raise SetupError(
                    f"--parse needs {' and '.join(names[f] for f in needed)} for {self.target}: "
                    f"there is no {names[family]}; give its command with --parse-cc",
                    "no reference compiler")
        compilers = [chosen[f] for f in needed]
        failures = rc.ask_enum_typing(self.runner, {self.target: compilers}, self.work)
        if failures:
            raise SetupError("\n".join(failures), "no reference compiler")
        return compilers

    def describe(self):
        """A line that says what checks what."""
        return f"parse: {self.target}: " + ", ".join(
            f"{c.version} (`{shlex.join(c.cmd)}`"
            + (", which types enumeration constants as C23)" if c.c23_enums else ")")
            for c in self.compilers)

    def recorded_headers(self):
        """The headers with a recorded rejection, which are swept as well."""
        return set() if self.args.write_rejected else {header for _, header in self.recorded}

    def run(self, headers):
        """Check the headers, [(name, preprocessed text, command of subc)]; return their
        Verdicts."""
        context = Context(self.runner, self.compilers, self.work, self.args.keep, self.limit_subc)
        tasks = [(context, i) + tuple(h) for i, h in enumerate(headers)]
        if not tasks:
            return []
        # Processes, not threads: each worker has one thread, so that the address space limit is
        # set safely between fork and exec. The threads of the sweep have ended here.
        method = "fork" if sys.platform.startswith("linux") else "spawn"
        with concurrent.futures.ProcessPoolExecutor(
                max_workers=max(1, min(self.args.jobs, len(tasks))),
                mp_context=multiprocessing.get_context(method)) as pool:
            return list(pool.map(check_task, tasks))

    def exists(self, header):
        """Whether a header is in a directory that is scanned or searched."""
        return any(os.path.isfile(os.path.join(d, header))
                   for d in self.args.dir + (self.args.scan or []))

    def judge(self, verdicts, promised, failed_before, swept):
        """Judge the Verdicts of a run that swept the headers swept, of which failed_before have
        failed already; write the rejections if that is asked for. Return the Outcome."""
        out = Outcome()
        counts = {k: 0 for k in KINDS + ["clean"]}
        for v in verdicts:
            kind = v.kind()
            counts[kind] += 1
            if self.args.verbose:
                out.lines.append(f"parse {kind:12} {v.name}")
                names = v.unnameable[0] + [f"{n} (bit-field)" for n in v.unnameable[1]]
                if names:
                    out.lines.append(f"unnameable in {v.name}: {', '.join(names)}")
            if kind == "disagreement":
                out.lines += [f"DISAGREE {v.name}: {r}" for r in v.reasons()]
            elif kind not in ("clean", "rejected"):
                self.fail(out, v.name, kind, v.reasons())
            elif kind == "rejected" and v.name in promised:
                self.fail(out, v.name, "promised, but rejected", v.reasons())
        assertions = sum(v.assertions for v in verdicts)
        if counts["clean"] == 0:
            out.empty = "no header is clean"
        elif assertions == 0:
            out.empty = "no assertion was checked"
        self.judge_rejections(out, verdicts, promised, bool(failed_before), set(swept))
        members, bits = (sum(len(v.unnameable[i]) for v in verdicts) for i in (0, 1))
        if members or bits:
            out.lines.append(f"unnameable: {members} members and {bits} bit-fields are in records "
                             "that nothing names")
        others = sum(v.other_assertions for v in verdicts)
        out.summary = (
            f"parsed: {counts['clean']} clean, {counts['rejected']} rejected, "
            f"{counts['refused']} refused, {counts['layout']} layout, {counts['oracle']} oracle, "
            f"{counts['omitted']} omitted, {counts['disagreement']} disagreements; "
            f"{assertions} assertions{f' ({others} for other compilers)' if others else ''}, "
            f"{sum(v.bit_fields for v in verdicts)} bit-fields")
        return out

    @staticmethod
    def fail(out, name, what, reasons):
        """Report a header that fails the run."""
        out.failed.add(name)
        out.lines += [f"FAIL {name}: {what}: {r}" for r in reasons[:SHOWN]]
        if len(reasons) > SHOWN:
            out.lines.append(f"FAIL {name}: {what}: and {len(reasons) - SHOWN} more")

    def judge_rejections(self, out, verdicts, promised, failed_before, swept):
        """Compare the rejections with the recorded ones, or record them."""
        rejections = {(version, v.name): reason for v in verdicts
                      for version, reason in v.rejections.items()}
        path = self.args.write_rejected
        if path:
            if failed_before or out.failed or out.empty:
                out.lines.append(f"nothing written to {path}: the run failed")
                return
            write_rejected(path, self.target, self.versions,
                           {(self.target,) + k: r for k, r in rejections.items()},
                           lambda header: header not in swept and self.exists(header))
            return
        for (version, name), reason in rejections.items():
            if (version, name) not in self.recorded and name not in promised:
                self.fail(out, name, "rejected, but not recorded", [f"{version}: {reason}"])
        for version, name in self.recorded:
            if (version, name) not in rejections:
                self.fail(out, name, "recorded as rejected, but not rejected", [version])
        for version in self.versions:
            if any(v == version for v, _ in rejections) and \
                    all(v != version for v, _ in self.recorded):
                out.lines.append(f"no rejection by {version} for {self.target} is recorded: "
                                 "record them with --write-rejected FILE, and give FILE with "
                                 "--rejected")
