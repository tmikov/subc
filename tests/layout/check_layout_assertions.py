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
assertions whose message starts with `clang: ` go to Clang alone.

The inputs: each fixture of the expectation file, as utils/measure-layout.py writes its C (its
declarations, without the measurements), on each target it has expectations for; and each C
file of --inputs, on the target its `RUN:` lines name with `--target=`.
- A negative input (a fixture expected to be an error; a file whose `RUN:` line runs `! %subc`)
  must give an error from subc and no assertion. Nothing is compiled.
- A positive input must give no error from subc, and assertions: for a fixture, the `sizeof` and
  `_Alignof` of each structure, union, enumeration and typedef its expectations name and the
  `offsetof` of each member they give an offset; for a file, at least one.

The compilers are chosen by what they are, not by their names: each candidate (`gcc`, `cc`,
`aarch64-linux-gnu-gcc`, `x86_64-linux-gnu-gcc`, `clang --target=TARGET` for each target, and on a
Mac `cc -arch arm64` and `cc -arch x86_64`) is asked for its predefined macros, which tell its
architecture, its system and whether it is Clang, and so the target it serves. Each target is
compiled by the first candidate of each family, GCC and Clang, that serves it. GCC is the
reference of the Linux targets, Clang of the macOS ones: a target without its reference is checked
by the other compiler alone, and said so; none of the targets of the host system with its
reference is a failure.

Every assertion must hold, except where the other compiler than the target's reference differs
from it on a layout as the expectation file records it (its comment `# TARGET: GCC and Clang
disagree; Clang gives ...`) or a file of --inputs does (its lines `LAYOUT-DIFFERS: TARGET
MESSAGE`): such a failed assertion is reported as a disagreement. Any other failure, an error
outside the assertions (in the preprocessed text), a line of subc's output that is no
assertion, a process that fails or exceeds its time limit, fails the check.

Each process runs with a time limit and, on Linux, an address space of 4 GB at most; but a subc
built with a sanitizer, which reserves terabytes of address space, runs without that limit.
Prints the compilers of each target, one line per disagreement and per failure, and a summary;
exits 1 if anything failed, 2 on bad arguments.
"""

import argparse
import concurrent.futures
import glob
import importlib.util
import os
import platform
import re
import subprocess
import sys
import tempfile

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
    """Runs processes with the time limit and, on Linux, the address space limit."""

    def __init__(self, timeout):
        self.timeout = timeout
        self.limit = limit_child if resource is not None and sys.platform.startswith("linux") \
            else None
        self.env = dict(os.environ)
        self.env.pop("MACOSX_DEPLOYMENT_TARGET", None)
        self.env["SDKROOT"] = TEST_SDK

    def run(self, cmd, limit_memory=True):
        """Run cmd; return (status, stdout, stderr), status None if it could not run or ran out
        of time, with the reason in stderr. Without limit_memory, its address space is not
        limited."""
        try:
            p = subprocess.run(cmd, capture_output=True, text=True, errors="replace",
                               timeout=self.timeout, env=self.env,
                               preexec_fn=self.limit if limit_memory else None)
        except FileNotFoundError:
            return None, "", f"cannot run {cmd[0]!r}"
        except subprocess.TimeoutExpired:
            return None, "", f"`{' '.join(cmd)}` ran out of time ({self.timeout} s)"
        except OSError as e:
            return None, "", f"cannot run {cmd[0]!r}: {e}"
        if p.returncode < 0:
            return None, p.stdout, f"`{' '.join(cmd)}` was killed by signal {-p.returncode}" + \
                (f"\n{p.stderr.strip()}" if p.stderr.strip() else "")
        return p.returncode, p.stdout, p.stderr


# ---------------------------------------------------------------------------------------------
# Compilers


class Compiler:
    def __init__(self, cmd, family, target):
        self.cmd = cmd
        self.family = family  # "gcc" or "clang"
        self.target = target

    def name(self):
        return " ".join(self.cmd)


def candidates(host_os):
    """The commands that may be reference compilers, in the order of preference."""
    out = [["gcc"], ["cc"]]
    if host_os == "darwin":
        out += [["cc", "-arch", "arm64"], ["cc", "-arch", "x86_64"]]
    out += [["aarch64-linux-gnu-gcc"], ["x86_64-linux-gnu-gcc"]]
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
    ok = any(any(c.family == reference_family(t) for c in chosen[t]) for t in host_targets(host_os))
    return lines, ok


# ---------------------------------------------------------------------------------------------
# Inputs


class Input:
    """A C source to check on one target."""

    def __init__(self, name, target, source, negative, required, differs):
        self.name = name  # for the messages
        self.target = target  # None if a file names none
        self.source = source  # the C text of a fixture, or the path of a file
        self.negative = negative  # whether subc must report an error
        self.required = required  # a fixture's messages that must be among the assertions
        self.differs = differs  # messages the other compiler than the reference may fail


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


def file_inputs(paths):
    """The Inputs of the C files of --inputs."""
    out = []
    for path in paths:
        with open(path) as f:
            text = f.read()
        runs = re.findall(r"RUN:(.*)", text)
        targets = []
        for r in runs:
            for t in re.findall(r"--target=(\S+)", r):
                if t not in targets:
                    targets.append(t)
        negative = any(re.search(r"!\s*%subc", r) for r in runs)
        differs = {}
        for t, msg in re.findall(r"LAYOUT-DIFFERS:\s*(\S+)\s+(.*?)\s*$", text, re.M):
            differs.setdefault(t, set()).add(msg)
        inside = os.path.abspath(path).startswith(ROOT + os.sep)
        name = os.path.relpath(path, ROOT) if inside else path
        for t in targets:
            out.append(Input(name, t, path, negative, None, differs.get(t, set())))
        if not targets:
            out.append(Input(name, None, path, negative, None, set()))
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


def compile_with(runner, c, inp, preprocessed, asserts, workdir, tag):
    """Compile the preprocessed text and the assertions for c; return ([disagreements],
    [failures])."""
    mine = [(line, msg) for line, msg in asserts
            if c.family == "clang" or not msg.startswith("clang: ")]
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
            if msg in inp.differs and c.family != reference_family(inp.target):
                agreed.append(f"{who}: {msg}")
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
    status, _, err = runner.run([subc, "-fsyntax-only", "--target=x86_64-linux-gnu", empty])
    return status != 0 and "Sanitizer" in err and \
        runner.run([subc, "-fsyntax-only", "--target=x86_64-linux-gnu", empty], False)[0] == 0


def check_input(runner, subc, limit_subc, chosen, inp, workdir, index):
    """Check one input on its target; return ([disagreements], [failures], assertion count).
    Without limit_subc, subc runs without the address space limit."""
    if inp.target is None:
        return [], [f"{inp.name}: no --target= on its RUN: lines"], 0
    tag = f"{index}"
    src = inp.source
    if inp.required is not None:  # a fixture: its C is written to a file
        src = os.path.join(workdir, f"{tag}.c")
        with open(src, "w") as f:
            f.write(inp.source)
    who = f"{inp.name} --target={inp.target}"
    status, out, err = runner.run([subc, "-fsyntax-only", "-Xsubc-layout-asserts",
                                   f"--target={inp.target}", src], limit_subc)
    if status is None:
        return [], [f"{who}: subc: {err}"], 0
    errors = errors_of(err)
    if inp.negative:
        if status == 0 or not errors:
            return [], [f"{who}: subc reports no error where one is expected"], 0
        if out.strip():
            return [], [f"{who}: subc writes assertions after an error"], 0
        return [], [], 0
    if status != 0 or errors:
        detail = "; ".join(errors) if errors else f"status {status}"
        return [], [f"{who}: subc: {detail}"], 0
    asserts, bad = parse_assertions(out)
    if asserts is None:
        return [], [f"{who}: subc's output does not start with {MARKER!r}: {bad[0]!r}"], 0
    failures = [f"{who}: a line of subc's output is no assertion: {l!r}" for l in bad]
    messages = {msg for _, msg in asserts}
    if inp.required is not None:
        failures += [f"{who}: no assertion {m!r}" for m in sorted(inp.required - messages)]
    elif not asserts:
        failures.append(f"{who}: no assertion")
    if failures:
        return [], failures, len(asserts)
    status, preprocessed, err = runner.run([subc, "-E", f"--target={inp.target}", src],
                                           limit_subc)
    if status != 0:
        return [], [f"{who}: subc -E: {err.strip() or f'status {status}'}"], len(asserts)
    agreed = []
    for c in chosen[inp.target]:
        a, f = compile_with(runner, c, inp, preprocessed, asserts, workdir, tag)
        agreed += a
        failures += f
    return agreed, failures, len(asserts)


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
        lines, ok = compiler_report(chosen, args.host_os)
        for l in lines:
            print(l)
        if not ok:
            print(f"FAIL: no target of the host ({', '.join(host_targets(args.host_os))}) has "
                  f"its reference compiler")
            return 1
        limit_subc = not sanitized(runner, args.subc, workdir)
        if not limit_subc:
            print("subc is built with a sanitizer: it runs without the address space limit")
        with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
            results = list(pool.map(
                lambda ij: check_input(runner, args.subc, limit_subc, chosen, ij[1], workdir,
                                       ij[0]),
                enumerate(inputs)))

    agreed = [a for r in results for a in r[0]]
    failures = [f for r in results for f in r[1]]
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
