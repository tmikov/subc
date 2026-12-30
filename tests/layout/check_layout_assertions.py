#!/usr/bin/env python3
"""Compile subc's layout assertions and bit-field objects with the reference compilers.

Usage: check_layout_assertions.py --subc SUBC [--expected FILE] [--inputs FILE...] [--keep DIR]
                                  [--jobs N] [--timeout SECONDS] [--host-os {linux,darwin}]

  --subc SUBC      the subc executable
  --expected FILE  the layout fixtures with their expectations (tests/layout/expected.txt)
  --inputs FILE    C files to check besides the fixtures (by default the FileCheck tests
                   tests/filecheck/layout-asserts*.check.c); give none to check only the fixtures
  --keep DIR       write the files compiled to DIR and keep them
  --jobs N         run N inputs at once
  --timeout SECS   the time limit of each process (60 s by default)
  --host-os OS     the system to choose compilers for (by default the one it runs on)

subc writes, with `-fsyntax-only -Xsubc-layout-asserts -Xsubc-bit-field-objects
--target=TARGET`, `_Static_assert`s on the layout it gives each type and on the value and type of
each enumeration constant, and constant objects that show where the bit-fields are (see
src/LayoutAssert.h). For each input and target, they are appended to the input's text
preprocessed by `subc -E --target=TARGET` and compiled by each reference compiler available for
the target as `-x cpp-output -std=gnu11 -w -fsyntax-only`, every error reported, with one more
assertion that must fail, which shows that the compiler got to the end; the assertions whose
message starts with `clang: ` or `clang23: ` go to Clang alone, those with `c23: ` or `clang23: `
only to the compilers with C23's typing of enumeration constants (below). The objects, if there are
any, are appended to the same text apart and compiled with `-O0 -S`: of the bits that subc says a
bit-field has, the data of `subc_ones_N` must have all set, and those of `subc_bit_N_I` the I-th
alone.

The inputs: each fixture of the expectation file, as utils/measure-layout.py writes its C (its
declarations, without the measurements), on each target it has expectations for; and each C
file of --inputs, once for each `%subc` of its `RUN:` lines, on the target it names with
`--target=` and with the options of it that can change a layout passed on to both runs of subc
(`-D`, `-U`, `-I`, `-iquote`, `-isystem`, `-idirafter`, `-isysroot` and `--sysroot`, each with
its argument joined or separate, `--sysroot=`, `-nostdinc`, `-nostdlibinc`, `-undef`,
`-mmacosx-version-min=`; `%S` is the file's directory). Its options
that change nothing the check sees (`-fsyntax-only`, `-c`, `-Xsubc-layout-asserts`,
`-Xsubc-bit-field-objects`, `-w`, `-pedantic`, `-Wsystem-headers`, `-ferror-limit=`) are left
out; any other fails the check.
- A negative input (a fixture expected to be an error; a `%subc` of a `RUN:` line run as
  `! %subc`, each `%subc` of a file on its own) must give an error from subc and no assertion.
  Nothing is compiled.
- A positive input must give no error from subc, and assertions: for a fixture, the `sizeof` and
  `_Alignof` of each structure, union, enumeration and typedef its expectations name, the
  `offsetof` of each member they give an offset and the objects of each bit-field, one for each
  bit of its width; for a file, at least one assertion.

The compilers are chosen by what they are, not by their names: each candidate (on a Mac first
`cc -arch arm64` and `cc -arch x86_64`, the platform compiler; then `gcc`, `cc`,
`aarch64-linux-gnu-gcc`, `x86_64-linux-gnu-gcc`, and `clang --target=TARGET` for each target) is
asked for its predefined macros, which tell its architecture, its system and whether it is Clang,
and so the target it serves. Each target is compiled by the first candidate of each family, GCC
and Clang, that serves it. GCC is the reference of the Linux targets, Clang of the macOS ones: a
target without its reference is checked by the other compiler alone, and said so; none of the
targets of the host system with its reference is a failure.

subc types enumeration constants as C23, GCC 13 and Apple clang 21 do, also under `-std=c11`: when
some value does not fit in `int`, every constant has the enumeration's type. Clang 18 gives `int` to
each one that fits. Each compiler chosen is asked, all of them at once, by two probes on a constant
whose type tells the two apart (`int` for Clang 18, `unsigned int` for C23), exactly one of which
must hold, and without C23's typing it does not get the assertions that say so (`c23: type ...`,
`clang23: type ...`). The report says how many those were. A compiler that does not answer
(out of time, killed, or neither or both probes holding) fails the check, with what it printed.

Every assertion must hold, except where the other compiler than the target's reference differs
from it on a layout as the expectation file records it (its comment `# TARGET: GCC and Clang
disagree; Clang gives ...`) or a file of --inputs does (its lines `LAYOUT-DIFFERS: TARGET
MESSAGE`): such a failed assertion is reported as a disagreement, and so is a bit-field that is
elsewhere, whose MESSAGE is `bit-field TYPE PATH`. An assertion for Clang alone has no reference
to differ from: its failure is never excused. On the Linux targets subc lays out two things as Clang
does, the arrays of atomic elements and what is declared with `noreturn` by an aligned typedef name
of a pointer to a function that has it already: there GCC, though the reference, may fail what the
expectation file records as its difference (the comment `# TARGET: GCC and Clang disagree; GCC gives
...` of a fixture with an `arrays clang` line) or a file of --inputs does (its lines
`LAYOUT-FOLLOWS-CLANG: TARGET MESSAGE`), and nothing else. Any other failure, an error
outside the assertions (in the preprocessed text), a line of subc's output that is no
assertion or object, an object without data, a process that fails or exceeds its time limit,
fails the check; so does a `LAYOUT-DIFFERS:` or a `LAYOUT-FOLLOWS-CLANG:` line that excused no
failure of the compiler it is about in any run of its file on its target, when that compiler is
there, a `LAYOUT-FOLLOWS-CLANG:` line for a target whose reference is Clang, and a message in lines
of both kinds for one target, which would leave no compiler to check it. An assertion must be in
one of the forms of src/LayoutAssert.h, with the message that says what it asserts.

Each process runs with a time limit, in a session of its own that is killed whole when the limit
is exceeded or the process exits (so that no `cc1` outlives its driver), and, on Linux, with an
address space of 4 GB at most; but a subc built with a sanitizer, which reserves terabytes of
address space, runs without that limit. The inputs are checked by worker processes, each with
one thread, which start the processes. subc runs with SDKROOT set to the constructed SDK of the
FileCheck tests and without MACOSX_DEPLOYMENT_TARGET, as the FileCheck tests run it; the
compilers get the caller's environment.
Prints the compilers of each target, one line per disagreement and per failure, and a summary;
exits 1 if anything failed, 2 on bad arguments.
"""

import argparse
import glob
import importlib.util
import os
import platform
import re
import shlex
import sys
import tempfile

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
# On the path of this script and of its worker processes, which read the shared classes there.
sys.path.append(os.path.join(ROOT, "utils"))

from reference_compilers import (C23_MARKS, CLANG_MARKS, DIAG_RE, TARGETS, Runner, TextCompiler,
                                 ask_enum_typing, parse_output, probe, reference_family,
                                 run_tasks, sanitized)
from subc_status import abnormal_end, set_sanitizer_status

# The constructed SDK the FileCheck tests give subc, so that it looks for no SDK of the host.
TEST_SDK = os.path.join(ROOT, "tests", "filecheck", "Inputs", "macos-bare-sdk")


def load_module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


# check_parser_layouts.py tells the negative fixtures apart and loads utils/measure-layout.py.
CPL = load_module("check_parser_layouts", os.path.join(HERE, "check_parser_layouts.py"))


# ---------------------------------------------------------------------------------------------
# Compilers


def subc_environment():
    """The environment of subc: the one of the FileCheck tests, with a status of their own for the
    sanitizers."""
    env = dict(os.environ)
    env.pop("MACOSX_DEPLOYMENT_TARGET", None)
    env["SDKROOT"] = TEST_SDK
    set_sanitizer_status(env)
    return env


def candidates(host_os):
    """The commands that may be reference compilers, in the order of preference."""
    out = []
    if host_os == "darwin":
        out += [["cc", "-arch", "arm64"], ["cc", "-arch", "x86_64"]]
    out += [["gcc"], ["cc"], ["aarch64-linux-gnu-gcc"], ["x86_64-linux-gnu-gcc"]]
    out += [["clang", f"--target={t}"] for t in TARGETS]
    return out


def choose_compilers(runner, host_os, empty):
    """{target: [Compiler]}: the first of each family that serves each target. empty is an empty
    C file."""
    chosen = {t: [] for t in TARGETS}
    for cmd in candidates(host_os):
        c = probe(runner, cmd, empty)
        if c is not None and all(o.family != c.family for o in chosen[c.target]):
            chosen[c.target].append(c)
    return chosen


def host_targets(host_os):
    return [t for t in TARGETS if ("apple" in t) == (host_os == "darwin")]


def compiler_report(chosen, host_os):
    """(lines describing the compilers of each target, whether a target of the host has its
    reference compiler)."""
    lines = []
    for t in TARGETS:
        cs = chosen[t]
        ref = reference_family(t)
        if not cs:
            lines.append(f"{t}: no compiler: not checked")
            continue
        text = f"{t}: " + ", ".join(c.name() for c in cs)
        if all(c.family != ref for c in cs):
            text += f" (no {'Clang' if ref == 'clang' else 'GCC'}, the reference: checked by " \
                    f"{'Clang' if ref == 'gcc' else 'GCC'} alone)"
        lines.append(text)
    return lines, has_reference(chosen, host_os)


def c23_report(chosen, inputs, results):
    """A line for each compiler that does not type enumeration constants as C23: the number of
    assertions of that typing it was not given, over the results of the inputs."""
    kept = {t: 0 for t in TARGETS}
    for inp, r in zip(inputs, results):
        if inp.target in kept:
            kept[inp.target] += r[4]
    return [f"{t}: {c.name()} types enumeration constants as Clang 18: not given {kept[t]} "
            f"assertions of C23's typing"
            for t in TARGETS for c in chosen[t] if not c.c23_enums]


def has_reference(chosen, host_os):
    """Whether a target of the host has its reference compiler."""
    return any(any(c.family == reference_family(t) for c in chosen[t])
               for t in host_targets(host_os))


# ---------------------------------------------------------------------------------------------
# Inputs


class Input:
    """A C source to check on one target."""

    def __init__(self, name, target, source, negative, required, differs, options=(),
                 problem=None, stale_check=False, follows_clang=()):
        self.name = name  # for the messages
        self.target = target  # None if a file names none
        self.source = source  # the C text of a fixture, or the path of a file
        self.negative = negative  # whether subc must report an error
        self.required = required  # a fixture's messages that must be among the assertions
        self.differs = differs  # messages the other compiler than the reference may fail
        self.follows_clang = set(follows_clang)  # messages the reference, GCC, may fail
        self.options = list(options)  # passed to both runs of subc
        self.problem = problem  # why the input cannot be checked, or None
        self.stale_check = stale_check  # whether each of differs must excuse a failure


def parse_fields(tokens):
    return dict(t.split("=", 1) for t in tokens)


def read_layouts(text):
    """{fixture: {target: (the expected {object: fields}, the compiler that gives others by the
    comment that GCC and Clang disagree, "GCC" or "Clang", or None, and its {object: fields})}},
    object being `struct:S`, `typedef:T`, ..."""
    by = {}
    current = None
    for raw in text.splitlines():
        line = raw.strip()
        m = re.match(r"^# (\S+): GCC and Clang disagree; (GCC|Clang) gives (.*)$", line)
        if m and current is not None:
            other = {}
            if m.group(3) != "an error":
                for part in m.group(3).split("; "):
                    toks = part.split()
                    other[toks[0]] = parse_fields(toks[1:])
            expected = by[current].setdefault(m.group(1), ({}, None, {}))[0]
            by[current][m.group(1)] = (expected, m.group(2), other)
            continue
        toks = line.split("#", 1)[0].split()
        if not toks:
            continue
        if toks[0] == "fixture":
            current = toks[1]
            by[current] = {}
        elif toks[0] == "expect" and toks[2] != "error":
            for t in toks[1].split(","):
                by[current].setdefault(t, ({}, None, {}))[0][toks[2]] = parse_fields(toks[3:])
    return by


def object_type(obj):
    """The C type of an object of the expectations (`struct:S`), or None for an object."""
    kind, name = obj.split(":", 1)
    return CPL.type_name(kind, name)


def messages_of(obj, fields):
    """{key: message} of the assertions of the fields of an object, and of its bit-fields."""
    ty = object_type(obj)
    if ty is None:
        return {}
    out = {}
    for key, value in fields.items():
        if key == "size":
            out[key] = f"sizeof {ty}"
        elif key == "align":
            out[key] = f"_Alignof {ty}"
        else:
            out[key] = f"{'bit-field' if value.startswith('b') else 'offsetof'} {ty} {key}"
    return out


def fixture_inputs(mod, text):
    """The Inputs of the fixtures of an expectation file."""
    expectations = CPL.read_expectations(text)
    layouts = read_layouts(text)
    out = []
    for fx in mod.parse_fixtures(text):
        decls = mod.gen_c(fx)[0].split(mod.MEASURE_START, 1)[0]
        targets = sorted({t for ts, _ in expectations.get(fx.name, []) for t in ts},
                         key=TARGETS.index)
        for t in targets:
            negative = any(items is None and t in ts for ts, items in expectations[fx.name])
            expected, compiler, other = layouts.get(fx.name, {}).get(t, ({}, None, {}))
            required = set()
            for obj, fields in expected.items():
                required.update(messages_of(obj, fields).values())
            # The assertions whose values the other compiler's layout, if any, does not give.
            differs = set()
            for obj in set(expected) | set(other) if compiler is not None else ():
                ours, theirs = expected.get(obj, {}), other.get(obj, {})
                msgs = messages_of(obj, {**ours, **theirs})
                differs.update(msg for key, msg in msgs.items()
                               if ours.get(key) != theirs.get(key))
            by_gcc = compiler == "GCC"
            out.append(Input(f"fixture {fx.name}", t, decls, negative, required,
                             set() if by_gcc else differs,
                             follows_clang=differs if by_gcc else ()))
    return out


# The options of a `%subc` of a RUN: line that are passed on, with their argument in the next
# token; those that are passed on as one token, exactly or by their prefix; and those left out.
PASSED_WITH_ARG = {"-D", "-U", "-I", "-iquote", "-isystem", "-idirafter", "-isysroot",
                   "--sysroot"}
PASSED_EXACT = {"-nostdinc", "-nostdlibinc", "-undef"}
PASSED_PREFIX = ("-D", "-U", "-I", "-iquote", "-isystem", "-idirafter", "-isysroot", "--sysroot=",
                 "-mmacosx-version-min=")
IGNORED_EXACT = {"-fsyntax-only", "-c", "-Xsubc-layout-asserts",
                 "-Xsubc-bit-field-objects", "-w", "-pedantic", "-Wsystem-headers"}
IGNORED_PREFIX = ("-ferror-limit=",)


def end_of_command(token):
    """Whether a token of a RUN: line ends the command it is in."""
    return token in ("|", "||", "&&", ";", "}", ")") or token.startswith((">", "2>", "<")) or \
        token.endswith(";")


def subc_commands(run, directory):
    """[(target or None, [options passed on], problem or None, negative)] of each `%subc` of a
    RUN: line, `%S` replaced by directory; negative if it runs as `! %subc`."""
    try:
        tokens = shlex.split(run.replace("%S", directory))
    except ValueError as e:
        return [(None, [], f"the RUN: line cannot be read: {e}", False)]
    out = []
    for i, tok in enumerate(tokens):
        if tok not in ("%subc", "!%subc"):
            continue
        negative = tok == "!%subc" or (i > 0 and tokens[i - 1] == "!")
        target, options, problem = None, [], None
        j = i + 1
        while j < len(tokens) and not end_of_command(tokens[j]) and problem is None:
            t = tokens[j]
            j += 1
            if t == "%s":
                continue
            if t.startswith("--target="):
                target = t.split("=", 1)[1]
            elif t in PASSED_WITH_ARG:
                if j == len(tokens) or end_of_command(tokens[j]):
                    problem = f"the RUN: option {t!r} has no argument"
                else:
                    options += [t, tokens[j]]
                    j += 1
            elif t in PASSED_EXACT or t.startswith(PASSED_PREFIX):
                options.append(t)
            elif t in IGNORED_EXACT or t.startswith(IGNORED_PREFIX):
                pass
            else:
                problem = f"the RUN: option {t!r} is not one the check passes on or leaves out"
        out.append((target, options, problem, negative))
    return out


def file_inputs(paths):
    """The Inputs of the C files of --inputs."""
    out = []
    for path in paths:
        with open(path) as f:
            text = f.read()
        runs = re.findall(r"RUN:(.*)", text)
        directory = os.path.dirname(os.path.abspath(path))
        commands = []
        for r in runs:
            for c in subc_commands(r, directory):
                if c not in commands:
                    commands.append(c)
        differs, follows_clang = {}, {}
        for kind, t, msg in re.findall(
                r"LAYOUT-(DIFFERS|FOLLOWS-CLANG):\s*(\S+)\s+(.*?)\s*$", text, re.M):
            (differs if kind == "DIFFERS" else follows_clang).setdefault(t, set()).add(msg)
        inside = os.path.abspath(path).startswith(ROOT + os.sep)
        name = os.path.relpath(path, ROOT) if inside else path
        targeted = [c for c in commands if c[0] is not None or c[2] is not None]
        # A negative run compiles no assertion: it excuses nothing, nor keeps the others of its
        # target from being checked for stale entries.
        for t, options, problem, negative in targeted:
            if problem is None and t in follows_clang and reference_family(t) == "clang":
                problem = f"LAYOUT-FOLLOWS-CLANG: {t}: Clang is the reference of the target"
            both = sorted(differs.get(t, set()) & follows_clang.get(t, set()))
            if problem is None and both:
                problem = (f"{t} {both[0]}: in a LAYOUT-DIFFERS: line and in a "
                           f"LAYOUT-FOLLOWS-CLANG: line")
            out.append(Input(name, t, path, negative, None, differs.get(t, set()), options,
                             problem, stale_check=not negative,
                             follows_clang=follows_clang.get(t, ())))
        if not targeted:
            out.append(Input(name, None, path, any(c[3] for c in commands), None, set()))
    return out


# ---------------------------------------------------------------------------------------------
# Checking


def may_differ(c, inp, msg):
    """Whether a failure of c on what the message msg names is a recorded difference."""
    if c.family == reference_family(inp.target):
        return msg in inp.follows_clang
    return msg in inp.differs and not msg.startswith(CLANG_MARKS)


def compile_with(runner, c, inp, preprocessed, asserts, fields, workdir, tag):
    """Compile the assertions for c after the preprocessed text and, if there are bit-fields,
    their objects after it; return ([(who, message) of each disagreement], [failures])."""
    who = f"{inp.name} --target={inp.target}, {c.name()}"
    compiling = TextCompiler(runner, c, preprocessed, os.path.join(workdir, f"{tag}.{c.family}"))
    failed, others, broken = compiling.compile_assertions(asserts)
    elsewhere, wrong = compiling.compile_bit_fields(fields)
    refuted = [(m, f"assertion failed: {m}") for m in failed] + elsewhere
    agreed = [(who, m) for m, _ in refuted if may_differ(c, inp, m)]
    failures = [reason for m, reason in refuted if not may_differ(c, inp, m)]
    failures += [f"an error outside the assertions: {e.group(0)}" for e in others]
    failures += ([broken] if broken is not None else []) + wrong
    return agreed, [f"{who}: {f}" for f in failures]


def check_input(runner, subc, limit_subc, chosen, inp, workdir, index):
    """Check one input on its target; return ([disagreements], [failures], assertion count, the
    set of (compiler, message) its recorded differences excused, or None if its assertions were not
    compiled, the number of assertions of C23's typing, bit-field count). Without
    limit_subc, subc runs without the address space limit."""
    if inp.problem is not None:
        return [], [f"{inp.name}: {inp.problem}"], 0, None, 0, 0
    if inp.target is None:
        return [], [f"{inp.name}: no --target= on its RUN: lines"], 0, None, 0, 0
    tag = f"{index}"
    src = inp.source
    if inp.required is not None:  # a fixture: its C is written to a file
        src = os.path.join(workdir, f"{tag}.c")
        with open(src, "w") as f:
            f.write(inp.source)
    who = f"{inp.name} --target={inp.target}"
    status, out, err = runner.run([subc, "-fsyntax-only", "-Xsubc-layout-asserts",
                                   "-Xsubc-bit-field-objects", f"--target={inp.target}"]
                                  + inp.options + [src], limit_subc, subc=True)
    if status is None:
        return [], [f"{who}: subc: {err}"], 0, None, 0, 0
    if abnormal_end(status):
        return [], [f"{who}: subc: {abnormal_end(status)}\n{err.strip()}"], 0, None, 0, 0
    errors = [l for l in err.splitlines() if DIAG_RE.match(l)]
    if inp.negative:
        if status == 0 or not errors:
            return [], [f"{who}: subc reports no error where one is expected"], 0, None, 0, 0
        if out.strip():
            return [], [f"{who}: subc writes assertions after an error"], 0, None, 0, 0
        return [], [], 0, None, 0, 0
    if status != 0 or errors:
        detail = "; ".join(errors) if errors else f"status {status}"
        return [], [f"{who}: subc: {detail}"], 0, None, 0, 0
    asserts, fields, wrong = parse_output(out, "subc's", repr)
    wrong += [f"no object of the value 1 << {b.missing_bits()[0]} of the {b.message()}"
              for b in fields if b.missing_bits()]
    failures = [f"{who}: {w}" for w in wrong]
    messages = {msg for _, msg in asserts} | {b.message() for b in fields}
    if inp.required is not None:
        failures += [f"{who}: no {'objects:' if m.startswith('bit-field') else 'assertion'} {m!r}"
                     for m in sorted(inp.required - messages)]
    elif not asserts:
        failures.append(f"{who}: no assertion")
    if failures:
        return [], failures, len(asserts), None, 0, len(fields)
    status, preprocessed, err = runner.run([subc, "-E", f"--target={inp.target}"] +
                                           inp.options + [src], limit_subc, subc=True)
    if status != 0:
        return [], [f"{who}: subc -E: {err.strip() or f'status {status}'}"], \
            len(asserts), None, 0, len(fields)
    agreed, excused = [], set()
    for c in chosen[inp.target]:
        a, f = compile_with(runner, c, inp, preprocessed, asserts, fields, workdir, tag)
        agreed += a
        excused |= {(c.family, m) for _, m in a}
        failures += f
    return [f"{w}: {msg}" for w, msg in agreed], failures, len(asserts), \
        excused, sum(m.startswith(C23_MARKS) for _, m in asserts), len(fields)


def stale_differences(inputs, results, chosen):
    """The failures of the `LAYOUT-DIFFERS:` and `LAYOUT-FOLLOWS-CLANG:` entries that excused no
    failure: per file and target, over all its runs on that target (each may have its own options),
    when every one of them was compiled and the compiler that the entry is about is there."""
    groups = {}
    for inp, r in zip(inputs, results):
        if inp.stale_check:
            groups.setdefault((inp.name, inp.target), (inp, []))[1].append(r[3])
    out = []
    for (name, target), (inp, excused) in groups.items():
        if any(e is None for e in excused):
            continue
        done = set().union(*excused)
        for c in chosen.get(target, []):
            reference = c.family == reference_family(target)
            kind = "FOLLOWS-CLANG" if reference else "DIFFERS"
            out += [f"{name} --target={target}, {c.name()}: LAYOUT-{kind}: {target} {msg}: "
                    f"excused no failure"
                    for msg in sorted(inp.follows_clang if reference else inp.differs)
                    if (c.family, msg) not in done]
    return out


def check_task(task):
    """check_input() of a tuple of its arguments, for the worker processes."""
    return check_input(*task)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--subc", required=True, help="the subc executable")
    ap.add_argument("--expected", default=os.path.join(HERE, "expected.txt"),
                    help="the fixtures with their expectations")
    ap.add_argument("--inputs", nargs="*",
                    default=sorted(glob.glob(os.path.join(ROOT, "tests", "filecheck",
                                                          "layout-asserts*.check.c"))),
                    help="C files to check besides the fixtures")
    ap.add_argument("--keep", help="write the files compiled to this directory and keep them")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 1)
    ap.add_argument("--timeout", type=float, default=60, help="the time limit of each process")
    ap.add_argument("--host-os", choices=["linux", "darwin"],
                    default="darwin" if platform.system() == "Darwin" else "linux",
                    help="the system to choose compilers for")
    args = ap.parse_args(argv)

    mod = CPL.load_measure_layout()
    with open(args.expected) as f:
        text = f.read()
    inputs = fixture_inputs(mod, text) + file_inputs(args.inputs)
    runner = Runner(args.timeout, subc_environment())

    with tempfile.TemporaryDirectory(prefix="subc-layout-asserts-") as tmp:
        workdir = args.keep or tmp
        os.makedirs(workdir, exist_ok=True)
        empty = os.path.join(workdir, "empty.c")
        with open(empty, "w"):
            pass
        chosen = choose_compilers(runner, args.host_os, empty)
        asked = ask_enum_typing(runner, chosen, workdir) if has_reference(chosen, args.host_os) \
            else []
        lines, ok = compiler_report(chosen, args.host_os)
        for l in lines:
            print(l)
        if not ok:
            print(f"FAIL: no target of the host ({', '.join(host_targets(args.host_os))}) has "
                  f"its reference compiler")
            return 1
        if asked:
            for f in asked:
                print(f"FAIL {f}")
            return 1
        limit_subc = not sanitized(runner, args.subc, empty)
        if not limit_subc:
            print("subc is built with a sanitizer: it runs without the address space limit")
        tasks = [(runner, args.subc, limit_subc, chosen, inp, workdir, i)
                 for i, inp in enumerate(inputs)]
        results = run_tasks(check_task, tasks, args.jobs)

    agreed = [a for r in results for a in r[0]]
    failures = [f for r in results for f in r[1]] + stale_differences(inputs, results, chosen)
    for l in c23_report(chosen, inputs, results):
        print(l)
    for a in agreed:
        print(f"DISAGREE (recorded) {a}")
    for f in failures:
        print(f"FAIL {f}")
    count = sum(r[2] for r in results)
    bit_fields = sum(r[5] for r in results)
    negatives = sum(1 for i in inputs if i.negative)
    print(f"{len(inputs)} inputs ({negatives} expected errors), {count} assertions, "
          f"{bit_fields} bit-fields, {len(agreed)} recorded disagreements: "
          f"{'FAILED' if failures else 'OK'}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
