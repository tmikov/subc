#!/usr/bin/env python3
"""Compile subc's layout assertions with the reference compilers.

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

subc writes, with `-fsyntax-only -Xsubc-layout-asserts --target=TARGET`, `_Static_assert`s on the
layout it gives each type and on the value and type of each enumeration constant (see
src/LayoutAssert.h). For each input and target, they are appended to the input's text
preprocessed by `subc -E --target=TARGET` and compiled by each reference compiler available for
the target as `-std=c11 -fsyntax-only -x cpp-output -w` (Clang also `-ferror-limit=0`); the
assertions whose message starts with `clang: `, `clang18: ` or `clang23: ` go to Clang alone,
those with `clang18: ` or `clang23: ` to the Clangs of that typing rule (below).

The inputs: each fixture of the expectation file, as utils/measure-layout.py writes its C (its
declarations, without the measurements), on each target it has expectations for; and each C
file of --inputs, once for each `%subc` of its `RUN:` lines, on the target it names with
`--target=` and with the options of it that can change a layout passed on to both runs of subc
(`-D`, `-U`, `-I`, `-iquote`, `-isystem`, `-idirafter`, `-isysroot` and `--sysroot`, each with
its argument joined or separate, `--sysroot=`, `-nostdinc`, `-nostdlibinc`, `-undef`,
`-mmacosx-version-min=`; `%S` is the file's directory). Its options
that change nothing the check sees (`-fsyntax-only`, `-c`, `-Xsubc-layout-asserts`, `-w`,
`-pedantic`, `-Wsystem-headers`, `-ferror-limit=`) are left out; any other fails the check.
- A negative input (a fixture expected to be an error; a `%subc` of a `RUN:` line run as
  `! %subc`, each `%subc` of a file on its own) must give an error from subc and no assertion.
  Nothing is compiled.
- A positive input must give no error from subc, and assertions: for a fixture, the `sizeof` and
  `_Alignof` of each structure, union, enumeration and typedef its expectations name and the
  `offsetof` of each member they give an offset; for a file, at least one.

The compilers are chosen by what they are, not by their names: each candidate (on a Mac first
`cc -arch arm64` and `cc -arch x86_64`, the platform compiler; then `gcc`, `cc`,
`aarch64-linux-gnu-gcc`, `x86_64-linux-gnu-gcc`, and `clang --target=TARGET` for each target) is
asked for its predefined macros, which tell its architecture, its system and whether it is Clang,
and so the target it serves. Each target is compiled by the first candidate of each family, GCC
and Clang, that serves it. GCC is the reference of the Linux targets, Clang of the macOS ones: a
target without its reference is checked by the other compiler alone, and said so; none of the
targets of the host system with its reference is a failure.

subc types enumeration constants as Clang 18 does. A newer Clang (Apple clang 21) gives every
constant the enumeration's type when some value does not fit in `int`, as C23 does, also under
`-std=c11`. For a constant whose type the two rules differ on, subc writes both assertions,
`clang18: type ...` and `clang23: type ...`. Each Clang chosen is asked, all of them at once, by
two probes on a constant whose type tells the two apart (`int` for Clang 18, `unsigned int` for
C23), exactly one of which must hold, and gets the assertions of its rule. The report says how
many `clang23: type` lines each Clang with C23's typing was given. A Clang that does not answer
(out of time, killed, or neither or both probes holding) fails the check, with what it printed.

Every assertion must hold, except where the other compiler than the target's reference differs
from it on a layout as the expectation file records it (its comment `# TARGET: GCC and Clang
disagree; Clang gives ...`) or a file of --inputs does (its lines `LAYOUT-DIFFERS: TARGET
MESSAGE`): such a failed assertion is reported as a disagreement. An assertion for Clang alone
has no reference to differ from: its failure is never excused. Any other failure, an error
outside the assertions (in the preprocessed text), a line of subc's output that is no
assertion, a process that fails or exceeds its time limit, fails the check; so does a
`LAYOUT-DIFFERS:` line that excused no failure of the other compiler in any run of its file on
its target, when that compiler is there.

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
import concurrent.futures
import glob
import importlib.util
import multiprocessing
import os
import platform
import re
import shlex
import signal
import subprocess
import sys
import tempfile
import time

try:
    import resource
except ImportError:  # not a POSIX system
    resource = None

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))

TARGETS = ["x86_64-linux-gnu", "aarch64-linux-gnu", "arm64-apple-macos", "x86_64-apple-macos"]
# The target of each (architecture, system) a compiler's macros tell.
TARGET_OF = {
    ("x86_64", "linux"): "x86_64-linux-gnu",
    ("aarch64", "linux"): "aarch64-linux-gnu",
    ("aarch64", "apple"): "arm64-apple-macos",
    ("x86_64", "apple"): "x86_64-apple-macos",
}
# The first line of subc's assertions.
MARKER = '# 1 "subc-assertions"'
# The file name the compilers give the lines of the assertions.
ASSERT_FILE = "subc-assertions"
ASSERT_RE = re.compile(r'^_Static_assert\((.*), "([^"\\]*)"\);$')
DIAG_RE = re.compile(r"^(.*?):(\d+):(?:\d+:)? (error|fatal error): (.*)$")
# The start of the messages of the assertions for Clang alone: for every Clang, for those that
# type enumeration constants as Clang 18, and for those that do as C23.
CLANG_MARKS = ("clang: ", "clang18: ", "clang23: ")
# The constructed SDK the FileCheck tests give subc, so that it looks for no SDK of the host.
TEST_SDK = os.path.join(ROOT, "tests", "filecheck", "Inputs", "macos-bare-sdk")
ADDRESS_SPACE_LIMIT = 4 * 1000 * 1000 * 1000


def load_module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


# check_parser_layouts.py tells the negative fixtures apart and loads utils/measure-layout.py.
CPL = load_module("check_parser_layouts", os.path.join(HERE, "check_parser_layouts.py"))


def reference_family(target):
    """The family of the reference compiler of a target."""
    return "clang" if "apple" in target else "gcc"


# ---------------------------------------------------------------------------------------------
# Processes


def limit_child():
    """Run in the child before it executes the command: limit its address space."""
    resource.setrlimit(resource.RLIMIT_AS, (ADDRESS_SPACE_LIMIT, ADDRESS_SPACE_LIMIT))


class Runner:
    """Runs processes with the time limit and, on Linux, the address space limit; subc with the
    environment of the FileCheck tests, the compilers with the caller's."""

    def __init__(self, timeout):
        self.timeout = timeout
        self.limit = limit_child if resource is not None and sys.platform.startswith("linux") \
            else None
        self.subc_env = dict(os.environ)
        self.subc_env.pop("MACOSX_DEPLOYMENT_TARGET", None)
        self.subc_env["SDKROOT"] = TEST_SDK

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
                                     env=self.subc_env if subc else None,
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


# ---------------------------------------------------------------------------------------------
# Compilers


class Compiler:
    def __init__(self, cmd, family, target):
        self.cmd = cmd
        self.family = family  # "gcc" or "clang"
        self.target = target
        self.c23_enums = False  # a Clang that types enumeration constants as C23

    def name(self):
        return " ".join(self.cmd)


def candidates(host_os):
    """The commands that may be reference compilers, in the order of preference."""
    out = []
    if host_os == "darwin":
        out += [["cc", "-arch", "arm64"], ["cc", "-arch", "x86_64"]]
    out += [["gcc"], ["cc"], ["aarch64-linux-gnu-gcc"], ["x86_64-linux-gnu-gcc"]]
    out += [["clang", f"--target={t}"] for t in TARGETS]
    return out


def probe(runner, cmd, empty):
    """The Compiler cmd is, from its predefined macros, or None if it does not run or serves no
    target."""
    status, out, _ = runner.run(cmd + ["-dM", "-E", "-x", "c", empty])
    if status != 0:
        return None
    macros = {l.split()[1] for l in out.splitlines() if l.startswith("#define ") and
              len(l.split()) >= 2}
    arch = "x86_64" if "__x86_64__" in macros else "aarch64" if "__aarch64__" in macros else None
    system = "linux" if "__linux__" in macros else "apple" if "__APPLE__" in macros else None
    target = TARGET_OF.get((arch, system))
    if target is None or "__GNUC__" not in macros:
        return None
    return Compiler(cmd, "clang" if "__clang__" in macros else "gcc", target)


# Clang 18 gives G0 the type `int`; C23, and a Clang that follows it, the enumeration's,
# `unsigned int`: the probe asks each in turn, and exactly one must hold.
ENUM_TYPING_PROBE = """enum G { G0 = 0, G1 = 0x80000000 };
_Static_assert(_Generic(G0, %s: 1, default: 0), "");
"""


def choose_compilers(runner, host_os, workdir):
    """{target: [Compiler]}: the first of each family that serves each target."""
    empty = os.path.join(workdir, "empty.c")
    with open(empty, "w"):
        pass
    chosen = {t: [] for t in TARGETS}
    for cmd in candidates(host_os):
        c = probe(runner, cmd, empty)
        if c is not None and all(o.family != c.family for o in chosen[c.target]):
            chosen[c.target].append(c)
    return chosen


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
    """A line for each Clang that types enumeration constants as C23: the number of
    `clang23: type` lines it was given, over the results of the inputs."""
    given = {t: 0 for t in TARGETS}
    for inp, r in zip(inputs, results):
        if inp.target in given:
            given[inp.target] += r[4]
    return [f"{t}: {c.name()} types enumeration constants as C23: given {given[t]} "
            f"`clang23: type` lines instead of `clang18: type` ones"
            for t in TARGETS for c in chosen[t] if c.c23_enums]


def has_reference(chosen, host_os):
    """Whether a target of the host has its reference compiler."""
    return any(any(c.family == reference_family(t) for c in chosen[t])
               for t in host_targets(host_os))


# ---------------------------------------------------------------------------------------------
# Inputs


class Input:
    """A C source to check on one target."""

    def __init__(self, name, target, source, negative, required, differs, options=(),
                 problem=None, stale_check=False):
        self.name = name  # for the messages
        self.target = target  # None if a file names none
        self.source = source  # the C text of a fixture, or the path of a file
        self.negative = negative  # whether subc must report an error
        self.required = required  # a fixture's messages that must be among the assertions
        self.differs = differs  # messages the other compiler than the reference may fail
        self.options = list(options)  # passed to both runs of subc
        self.problem = problem  # why the input cannot be checked, or None
        self.stale_check = stale_check  # whether each of differs must excuse a failure


def parse_fields(tokens):
    return dict(t.split("=", 1) for t in tokens)


def read_layouts(text):
    """{fixture: {target: (the expected {object: fields}, Clang's {object: fields} if the comment
    says GCC and Clang disagree, else None)}}, object being `struct:S`, `typedef:T`, ..."""
    by = {}
    current = None
    for raw in text.splitlines():
        line = raw.strip()
        m = re.match(r"^# (\S+): GCC and Clang disagree; Clang gives (.*)$", line)
        if m and current is not None:
            clang = {}
            if m.group(2) != "an error":
                for part in m.group(2).split("; "):
                    toks = part.split()
                    clang[toks[0]] = parse_fields(toks[1:])
            expected = by[current].setdefault(m.group(1), ({}, None))[0]
            by[current][m.group(1)] = (expected, clang)
            continue
        toks = line.split("#", 1)[0].split()
        if not toks:
            continue
        if toks[0] == "fixture":
            current = toks[1]
            by[current] = {}
        elif toks[0] == "expect" and toks[2] != "error":
            for t in toks[1].split(","):
                by[current].setdefault(t, ({}, None))[0][toks[2]] = parse_fields(toks[3:])
    return by


def object_type(obj):
    """The C type of an object of the expectations (`struct:S`), or None for an object."""
    kind, name = obj.split(":", 1)
    return CPL.type_name(kind, name)


def messages_of(obj, fields):
    """{key: message} of the assertions of the fields of an object (bit-fields have none)."""
    ty = object_type(obj)
    if ty is None:
        return {}
    out = {}
    for key, value in fields.items():
        if key == "size":
            out[key] = f"sizeof {ty}"
        elif key == "align":
            out[key] = f"_Alignof {ty}"
        elif not value.startswith("b"):
            out[key] = f"offsetof {ty} {key}"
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
            expected, clang = layouts.get(fx.name, {}).get(t, ({}, None))
            required = set()
            for obj, fields in expected.items():
                required.update(messages_of(obj, fields).values())
            # The assertions whose values Clang's layout, where it differs, does not give.
            differs = set()
            for obj in set(expected) | set(clang) if clang is not None else ():
                ours, theirs = expected.get(obj, {}), clang.get(obj, {})
                msgs = messages_of(obj, {**ours, **theirs})
                differs.update(msg for key, msg in msgs.items()
                               if ours.get(key) != theirs.get(key))
            out.append(Input(f"fixture {fx.name}", t, decls, negative, required, differs))
    return out


# The options of a `%subc` of a RUN: line that are passed on, with their argument in the next
# token; those that are passed on as one token, exactly or by their prefix; and those left out.
PASSED_WITH_ARG = {"-D", "-U", "-I", "-iquote", "-isystem", "-idirafter", "-isysroot",
                   "--sysroot"}
PASSED_EXACT = {"-nostdinc", "-nostdlibinc", "-undef"}
PASSED_PREFIX = ("-D", "-U", "-I", "-iquote", "-isystem", "-idirafter", "-isysroot", "--sysroot=",
                 "-mmacosx-version-min=")
IGNORED_EXACT = {"-fsyntax-only", "-c", "-Xsubc-layout-asserts", "-w", "-pedantic",
                 "-Wsystem-headers"}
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
        differs = {}
        for t, msg in re.findall(r"LAYOUT-DIFFERS:\s*(\S+)\s+(.*?)\s*$", text, re.M):
            differs.setdefault(t, set()).add(msg)
        inside = os.path.abspath(path).startswith(ROOT + os.sep)
        name = os.path.relpath(path, ROOT) if inside else path
        targeted = [c for c in commands if c[0] is not None or c[2] is not None]
        # A negative run compiles no assertion: it excuses nothing, nor keeps the others of its
        # target from being checked for stale entries.
        for t, options, problem, negative in targeted:
            out.append(Input(name, t, path, negative, None, differs.get(t, set()), options,
                             problem, stale_check=not negative))
        if not targeted:
            out.append(Input(name, None, path, any(c[3] for c in commands), None, set()))
    return out


# ---------------------------------------------------------------------------------------------
# Checking


def parse_assertions(text):
    """([(line of subc's output, message)], [malformed lines]) of subc's assertions."""
    lines = text.splitlines()
    if not lines or lines[0] != MARKER:
        return None, [lines[0] if lines else "(no output)"]
    asserts, bad = [], []
    for line in lines[1:]:
        m = ASSERT_RE.match(line)
        if m:
            asserts.append((line, m.group(2)))
        else:
            bad.append(line)
    return asserts, bad


def errors_of(stderr):
    return [l for l in stderr.splitlines() if DIAG_RE.match(l)]


def is_for(c, msg):
    """Whether the assertion with the message msg is for the compiler c."""
    if not msg.startswith(CLANG_MARKS):
        return True
    return c.family == "clang" and \
        not msg.startswith("clang18: " if c.c23_enums else "clang23: ")


def compile_with(runner, c, inp, preprocessed, asserts, workdir, tag):
    """Compile the preprocessed text and the assertions for c; return ([(who, message) of each
    disagreement], [failures])."""
    mine = [(line, msg) for line, msg in asserts if is_for(c, msg)]
    path = os.path.join(workdir, f"{tag}.{c.family}.i")
    with open(path, "w") as f:
        f.write(preprocessed)
        if not preprocessed.endswith("\n"):
            f.write("\n")
        f.write(MARKER + "\n")
        f.write("".join(line + "\n" for line, _ in mine))
    cmd = c.cmd + ["-std=c11", "-fsyntax-only", "-x", "cpp-output", "-w"]
    if c.family == "clang":
        cmd.append("-ferror-limit=0")
    status, _, err = runner.run(cmd + [path])
    who = f"{inp.name} --target={inp.target}, {c.name()}"
    if status is None:
        return [], [f"{who}: {err}"]
    agreed, failures = [], []
    seen_error = False
    for l in err.splitlines():
        m = DIAG_RE.match(l)
        if not m:
            continue
        seen_error = True
        line = int(m.group(2))
        if (os.path.basename(m.group(1)) == ASSERT_FILE and "static assertion failed" in m.group(4)
                and 1 <= line <= len(mine)):
            msg = mine[line - 1][1]
            if msg in inp.differs and not msg.startswith(CLANG_MARKS) and \
                    c.family != reference_family(inp.target):
                agreed.append((who, msg))
            else:
                failures.append(f"{who}: assertion failed: {msg}")
        else:
            failures.append(f"{who}: an error outside the assertions: {l}")
    if status != 0 and not seen_error:
        failures.append(f"{who}: status {status} without an error\n{err.strip()}")
    return agreed, failures


def sanitized(runner, subc, workdir):
    """Whether subc is built with a sanitizer, which reserves more address space than the
    limit and so does not start under it."""
    if runner.limit is None:
        return False
    empty = os.path.join(workdir, "empty.c")
    cmd = [subc, "-fsyntax-only", "--target=x86_64-linux-gnu", empty]
    status, _, err = runner.run(cmd, subc=True)
    return status != 0 and "Sanitizer" in err and runner.run(cmd, False, subc=True)[0] == 0


def check_input(runner, subc, limit_subc, chosen, inp, workdir, index):
    """Check one input on its target; return ([disagreements], [failures], assertion count, the
    set of messages its recorded differences excused, or None if its assertions were not
    compiled, the number of `clang23: type` lines given to a Clang). Without limit_subc, subc
    runs without the address space limit."""
    if inp.problem is not None:
        return [], [f"{inp.name}: {inp.problem}"], 0, None, 0
    if inp.target is None:
        return [], [f"{inp.name}: no --target= on its RUN: lines"], 0, None, 0
    tag = f"{index}"
    src = inp.source
    if inp.required is not None:  # a fixture: its C is written to a file
        src = os.path.join(workdir, f"{tag}.c")
        with open(src, "w") as f:
            f.write(inp.source)
    who = f"{inp.name} --target={inp.target}"
    status, out, err = runner.run([subc, "-fsyntax-only", "-Xsubc-layout-asserts",
                                   f"--target={inp.target}"] + inp.options + [src], limit_subc,
                                  subc=True)
    if status is None:
        return [], [f"{who}: subc: {err}"], 0, None, 0
    errors = errors_of(err)
    if inp.negative:
        if status == 0 or not errors:
            return [], [f"{who}: subc reports no error where one is expected"], 0, None, 0
        if out.strip():
            return [], [f"{who}: subc writes assertions after an error"], 0, None, 0
        return [], [], 0, None, 0
    if status != 0 or errors:
        detail = "; ".join(errors) if errors else f"status {status}"
        return [], [f"{who}: subc: {detail}"], 0, None, 0
    asserts, bad = parse_assertions(out)
    if asserts is None:
        return [], [f"{who}: subc's output does not start with {MARKER!r}: {bad[0]!r}"], 0, None, 0
    failures = [f"{who}: a line of subc's output is no assertion: {l!r}" for l in bad]
    messages = {msg for _, msg in asserts}
    if inp.required is not None:
        failures += [f"{who}: no assertion {m!r}" for m in sorted(inp.required - messages)]
    elif not asserts:
        failures.append(f"{who}: no assertion")
    if failures:
        return [], failures, len(asserts), None, 0
    status, preprocessed, err = runner.run([subc, "-E", f"--target={inp.target}"] +
                                           inp.options + [src], limit_subc, subc=True)
    if status != 0:
        return [], [f"{who}: subc -E: {err.strip() or f'status {status}'}"], len(asserts), None, 0
    agreed = []
    c23_lines = 0
    for c in chosen[inp.target]:
        a, f = compile_with(runner, c, inp, preprocessed, asserts, workdir, tag)
        agreed += a
        failures += f
        if c.c23_enums:
            c23_lines += sum(1 for _, m in asserts if m.startswith("clang23: type "))
    return [f"{w}: {msg}" for w, msg in agreed], failures, len(asserts), \
        {m for _, m in agreed}, c23_lines


def stale_differences(inputs, results, chosen):
    """The failures of the `LAYOUT-DIFFERS:` entries that excused no failure: per file and
    target, over all its runs on that target (each may have its own options), when every one of
    them was compiled and the other compiler than the reference is there."""
    groups = {}
    for inp, r in zip(inputs, results):
        if inp.stale_check:
            groups.setdefault((inp.name, inp.target), (inp.differs, []))[1].append(r[3])
    out = []
    for (name, target), (differs, excused) in groups.items():
        others = [c for c in chosen.get(target, []) if c.family != reference_family(target)]
        if not others or any(e is None for e in excused):
            continue
        done = set().union(*excused)
        out += [f"{name} --target={target}, {others[0].name()}: LAYOUT-DIFFERS: {target} {msg}: "
                f"excused no failure" for msg in sorted(differs - done)]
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
    runner = Runner(args.timeout)

    with tempfile.TemporaryDirectory(prefix="subc-layout-asserts-") as tmp:
        workdir = args.keep or tmp
        os.makedirs(workdir, exist_ok=True)
        chosen = choose_compilers(runner, args.host_os, workdir)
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
        limit_subc = not sanitized(runner, args.subc, workdir)
        if not limit_subc:
            print("subc is built with a sanitizer: it runs without the address space limit")
        # Processes, not threads: each worker has one thread, so that the address space limit
        # is set safely between fork and exec. On Linux they are forked, all before the pool
        # starts its own thread; elsewhere started afresh.
        tasks = [(runner, args.subc, limit_subc, chosen, inp, workdir, i)
                 for i, inp in enumerate(inputs)]
        context = "fork" if sys.platform.startswith("linux") else "spawn"
        with concurrent.futures.ProcessPoolExecutor(
                max_workers=max(1, min(args.jobs, len(tasks))),
                mp_context=multiprocessing.get_context(context)) as pool:
            results = list(pool.map(check_task, tasks))

    agreed = [a for r in results for a in r[0]]
    failures = [f for r in results for f in r[1]] + stale_differences(inputs, results, chosen)
    for l in c23_report(chosen, inputs, results):
        print(l)
    for a in agreed:
        print(f"DISAGREE (recorded) {a}")
    for f in failures:
        print(f"FAIL {f}")
    count = sum(r[2] for r in results)
    negatives = sum(1 for i in inputs if i.negative)
    print(f"{len(inputs)} inputs ({negatives} expected errors), {count} assertions, "
          f"{len(agreed)} recorded disagreements: {'FAILED' if failures else 'OK'}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
