"""
sweep_parse.py - the --parse mode of utils/sweep-system-headers.py: subc parses each header, and
GCC and Clang check the layouts, the bit-fields, the declared types and the enumeration constants it
gives it.

Used by utils/sweep-system-headers.py; not a program. It needs Python 3.8 or later.

A header is checked if its preprocessing ended in `same`. The reference compilers, GCC and Clang
for a Linux target and Clang for a macOS one, get the text as the reference of --cc preprocessed
it, each with `-x cpp-output -std=gnu11 -w`:
1. alone, with -fsyntax-only: accepted or rejected;
2. if all accept it, with subc's layout assertions for that compiler after it, -fsyntax-only, and
   one more assertion that must fail, which shows that the compiler got to the end; an object or a
   function declared once more is an assertion too, which fails if its type conflicts with that of
   the declaration in the text;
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
                for a macOS one and in what is for Clang alone; or a declared type is not that of
                the AST, though it may be compatible with it;
  omitted       subc's output lacks something of the inventory, or gives a bit-field another width;
  disagreement  for a Linux target, Clang refutes what GCC confirms;
  clean         none of these.

A file of rejections has a line for each header that a reference rejects, with the first error as
the reason, and one for the totals of the run that wrote it, with `*` as the header, all the
compilers as the compiler and the numbers of TOTALS as the reason. A rejection for another reason
fails the run, wherever in the header the error is; so do totals that are worse than the recorded
ones, which show that headers, or what was checked of them, have gone missing.
"""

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
# The file name of the questions about what subc's output lacks.
QUESTION_FILE = "subc-questions"
# What comes before the questions: they need one warning as an error, whatever the text has said
# of warnings with pragmas of its own.
QUESTION_PRAGMAS = ('#pragma clang diagnostic ignored "-Weverything"\n'
                    '#pragma clang diagnostic error "-Wpointer-arith"\n')
# The totals of a run, in the order of their line in a file of rejections, and for each whether
# fewer than recorded is a failure, or else more.
TOTALS = {"clean": True, "assertions": True, "bit-fields": True, "disagreements": False,
          "unnameable": False}
# What the line of the totals has as its header.
TOTALS_HEADER = "*"
TOTALS_RE = re.compile(" ".join(rf"{name}=(\d+)" for name in TOTALS))
# What a run of some of the headers says of them.
PARTIAL_LINE = "totals: neither judged nor recorded: the run is --partial"
# The place in the reason for a rejection: the file, and the line and the column.
PLACE_RE = re.compile(r"^(.*?):\d+:(?:\d+:)? ")
# How many reasons of one header are printed.
SHOWN = 10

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


def without_directory(error):
    """The text of an error, from its match, without the directory of its file."""
    text = error.group(0)
    return os.path.basename(error.group(1)) + text[len(error.group(1)):]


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

    def compiling(self, c, text=None):
        """What compiles a text of this header with c, the preprocessed one by default."""
        return rc.TextCompiler(self.runner, c, self.text if text is None else text,
                               os.path.join(self.directory, c.family),
                               (lambda t: rename(t, self.renamed)) if c.family == "gcc" else None)

    def write(self, name, text):
        """Write a file of this header."""
        with open(os.path.join(self.directory, name), "w", encoding="utf-8",
                  errors="surrogateescape") as f:
            f.write(text)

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
        refuted = {c.family: self.compile_output(c, asserts, bit_fields)
                   for c in self.context.compilers}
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
        _, errors, broken = self.compiling(c).compile("alone")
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
        asserts, bit_fields, wrong = rc.parse_output(out)
        for w in wrong:
            self.add("refused", w)
        return None if wrong else (asserts, bit_fields)

    def compile_output(self, c, asserts, bit_fields):
        """Compile the assertions for c and the bit-field objects after the text, each apart;
        return [(message, reason)] of what c refutes. Anything else than a failed assertion or a
        bit elsewhere is a failure of the oracle."""
        compiling = self.compiling(c)
        failed, others, broken = compiling.compile_assertions(asserts)
        if broken is None and others:
            broken = f"with the assertions: {without_directory(others[0])}"
        if broken is not None:
            self.add("oracle", broken, c)
        elsewhere, wrong = compiling.compile_bit_fields(bit_fields)
        for w in wrong:
            self.add("oracle", w, c)
        return [(m, f"assertion failed: {m}") for m in failed] + elsewhere

    def take_inventory(self, clang, asserts, bit_fields):
        """Compare subc's output with Clang's AST of the text."""
        text = sweep_inventory.renumbered(self.text)
        out, errors, broken = self.compiling(clang, text).compile(
            "ast", options=["-fsyntax-only", "-Xclang", "-ast-dump=json"])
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
        missing, wrong, different, unknown = inventory.compare(
            {message: rc.type_of(line) for line, message in asserts}, bit_fields)
        for what in different:
            self.add("layout", what)
        for what in unknown:
            self.add("oracle", f"subc names what its AST has not: {what}", clang)
        for what in wrong + (self.not_excused(clang, missing) if missing else []):
            self.add("omitted", what)

    def not_excused(self, clang, missing):
        """The texts of the Missing that Clang can name at the end of the text. It is asked with
        -pedantic-errors, for which it must report warnings, and with QUESTION_PRAGMAS: GNU C
        gives a function type and `void` a size."""
        _, errors, broken = self.compiling(clang).compile(
            "questions", f'{QUESTION_PRAGMAS}# 1 "{QUESTION_FILE}"',
            [m.question for m in missing] + [rc.END_LINE],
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
    """({(target, compiler, header): reason}, [comment lines]) of a file of rejections. The totals
    are among them, as in the file."""
    records, comments = {}, []
    with open(path, encoding="utf-8") as f:
        for n, line in enumerate(f, 1):
            line = line.rstrip("\n")
            if line.lstrip().startswith("#"):
                comments.append(line)
            elif line.strip():
                parts = [p.strip() for p in line.split("\t")]
                if len(parts) != 4 or not all(parts):
                    raise SetupError(f"{path}:{n}: expected "
                                     "`TARGET<TAB>COMPILER<TAB>HEADER<TAB>REASON`",
                                     "bad list of rejections")
                if parts[2] == TOTALS_HEADER and not TOTALS_RE.fullmatch(parts[3]):
                    raise SetupError(f"{path}:{n}: expected the totals as `"
                                     + " ".join(f"{name}=N" for name in TOTALS) + "`",
                                     "bad list of rejections")
                records[tuple(parts[:3])] = parts[3]
    return records, comments


def write_rejected(path, records, replaces):
    """Write records, {(target, compiler, header): reason}, to a file of rejections, in the place
    of those for whose key replaces(key) is true; keep the others and the comments."""
    old, comments = read_rejected(path) if os.path.exists(path) else ({}, [])
    records = {**{k: r for k, r in old.items() if not replaces(k)}, **records}
    lines = comments + ["\t".join(k + (r,)) for k, r in sorted(records.items())]
    with open(path + ".new", "w", encoding="utf-8", errors="replace") as f:
        f.write("".join(line + "\n" for line in lines))
    os.replace(path + ".new", path)


def compare_totals(recorded, totals):
    """[(name, new, old, whether that is worse)] of the totals, {name: number}, that are not the
    recorded ones, the text of their line."""
    olds = map(int, TOTALS_RE.fullmatch(recorded).groups())
    return [(name, totals[name], old, (totals[name] < old) == fewer_is_worse)
            for (name, fewer_is_worse), old in zip(TOTALS.items(), olds) if totals[name] != old]


# ---------------------------------------------------------------------------------------------
# The whole run


class Outcome:
    """What the mode found in a run."""

    def __init__(self):
        self.lines = []  # to print
        self.failed = set()  # the headers that fail the run
        self.totals_failed = False  # whether the totals do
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
        self.limit_subc = not rc.sanitized(self.runner, args.subc, empty)
        self.target = self.subc_target(subc_base, empty)
        self.compilers = self.choose_compilers(empty)
        self.versions = [c.version for c in self.compilers]
        # Where the totals of these compilers are in a file of rejections.
        self.totals_key = (self.target, " + ".join(self.versions), TOTALS_HEADER)
        # The rejections recorded for these compilers, {(compiler, header): reason}, and the
        # line of the totals, or None.
        self.recorded = {}
        self.recorded_totals = None
        if args.rejected:
            try:
                records = read_rejected(args.rejected)[0]
                self.recorded = {k[1:]: r for k, r in records.items() if self.is_mine(k)}
                self.recorded_totals = records.get(self.totals_key)
            except OSError as e:
                raise SetupError(
                    f"--rejected: cannot read {args.rejected}: {e.strerror}; "
                    f"--write-rejected {args.rejected} records the rejections of a run",
                    "no list of rejections")
        if args.write_rejected and os.path.exists(args.write_rejected):
            read_rejected(args.write_rejected)  # stop now, not at the end, if it is malformed

    def is_mine(self, key):
        """Whether the key of a file of rejections is of a rejection by one of these compilers
        for this target."""
        return key[0] == self.target and key[1] in self.versions and key[2] != TOTALS_HEADER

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
            + (")" if c.c23_enums else ", which types enumeration constants as Clang 18)")
            for c in self.compilers)

    def recorded_headers(self):
        """The headers with a recorded rejection, which are swept as well."""
        return set() if self.args.write_rejected else {header for _, header in self.recorded}

    def run(self, headers):
        """Check the headers, [(name, preprocessed text, command of subc)]; return their
        Verdicts."""
        context = Context(self.runner, self.compilers, self.work, self.args.keep, self.limit_subc)
        tasks = [(context, i) + tuple(h) for i, h in enumerate(headers)]
        return rc.run_tasks(check_task, tasks, self.args.jobs)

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
        members, bits = (sum(len(v.unnameable[i]) for v in verdicts) for i in (0, 1))
        if members or bits:
            out.lines.append(f"unnameable: {members} members and {bits} bit-fields are in records "
                             "that nothing names")
        bit_fields = sum(v.bit_fields for v in verdicts)
        totals = dict(zip(TOTALS, (counts["clean"], assertions, bit_fields,
                                   counts["disagreement"], members + bits)))
        if self.args.write_rejected:
            self.write(out, verdicts, totals, bool(failed_before), set(swept))
        else:
            self.judge_rejections(out, verdicts, promised)
            self.judge_totals(out, totals)
        others = sum(v.other_assertions for v in verdicts)
        out.summary = (
            f"parsed: {counts['clean']} clean, {counts['rejected']} rejected, "
            f"{counts['refused']} refused, {counts['layout']} layout, {counts['oracle']} oracle, "
            f"{counts['omitted']} omitted, {counts['disagreement']} disagreements; "
            f"{assertions} assertions{f' ({others} for other compilers)' if others else ''}, "
            f"{bit_fields} bit-fields")
        return out

    @staticmethod
    def fail(out, name, what, reasons):
        """Report a header that fails the run."""
        out.failed.add(name)
        out.lines += [f"FAIL {name}: {what}: {r}" for r in reasons[:SHOWN]]
        if len(reasons) > SHOWN:
            out.lines.append(f"FAIL {name}: {what}: and {len(reasons) - SHOWN} more")

    @staticmethod
    def rejections(verdicts):
        """The rejections of a run: {(compiler, header): reason}."""
        return {(version, v.name): reason for v in verdicts
                for version, reason in v.rejections.items()}

    def write(self, out, verdicts, totals, failed_before, swept):
        """Record the rejections and, unless the run is partial, the totals, if nothing failed."""
        path = self.args.write_rejected
        if failed_before or out.failed or out.empty:
            out.lines.append(f"nothing written to {path}: the run failed")
            return
        records = {(self.target,) + k: r for k, r in self.rejections(verdicts).items()}
        if self.args.partial:
            out.lines.append(PARTIAL_LINE)
        else:
            records[self.totals_key] = " ".join(f"{name}={n}" for name, n in totals.items())
            old = read_rejected(path)[0].get(self.totals_key) if os.path.exists(path) else None
            if old and any(worse for _, _, _, worse in compare_totals(old, totals)):
                out.lines.append(f"note totals: written though worse than those recorded: {old} "
                                 f"-> {records[self.totals_key]}")
        # The rejections of headers that were not swept stay, unless the header is gone.
        write_rejected(path, records, lambda key: self.is_mine(key) and
                       (key[2] in swept or not self.exists(key[2])))

    def judge_rejections(self, out, verdicts, promised):
        """Compare the rejections with the recorded ones."""
        rejections = self.rejections(verdicts)
        for (version, name), reason in rejections.items():
            recorded = self.recorded.get((version, name))
            if name in promised:
                continue  # it has failed for that
            if recorded is None:
                self.fail(out, name, "rejected, but not recorded", [f"{version}: {reason}"])
            elif PLACE_RE.sub(r"\1: ", recorded) != PLACE_RE.sub(r"\1: ", reason):
                self.fail(out, name, "rejected for another reason than recorded",
                          [f"{version}: {reason}; recorded: {recorded}"])
        for version, name in self.recorded:
            if (version, name) not in rejections:
                self.fail(out, name, "recorded as rejected, but not rejected", [version])
        for version in self.versions:
            if any(v == version for v, _ in rejections) and \
                    all(v != version for v, _ in self.recorded):
                out.lines.append(f"no rejection by {version} for {self.target} is recorded: "
                                 "record them with --write-rejected FILE, and give FILE with "
                                 "--rejected")

    def judge_totals(self, out, totals):
        """Compare the totals of the run with the recorded ones."""
        if self.args.partial:
            out.lines.append(PARTIAL_LINE)
            return
        if not self.args.rejected:
            out.lines.append("totals: not judged: there is no --rejected FILE")
            return
        if out.empty:
            return  # that is the failure
        if self.recorded_totals is None:
            out.totals_failed = True
            out.lines.append(f"FAIL totals: not recorded for {self.target} and "
                             f"{self.totals_key[1]}: record them with --write-rejected FILE")
            return
        for name, new, old, worse in compare_totals(self.recorded_totals, totals):
            out.totals_failed |= worse
            out.lines.append(f"{'FAIL' if worse else 'note'} totals: {name} {new}, "
                             f"{'fewer' if new < old else 'more'} than the {old} recorded")
