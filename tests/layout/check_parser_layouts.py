#!/usr/bin/env python3
"""Check the layouts subc's parser gives the measured layout fixtures.

Usage: check_parser_layouts.py --subc SUBC [--expected FILE] [--keep DIR] [--jobs N]

Each fixture of tests/layout/expected.txt (written by utils/measure-layout.py from the layouts GCC
and Clang give it) becomes, for each target it has expectations for, a C file: the fixture's
declarations as measure-layout.py writes them, then a `_Static_assert` on the size and one on the
alignment of each structure, union, enumeration and typedef the expectations name. subc compiles
each file with `-fsyntax-only --target=TARGET`: a fixture expected to be an error must give an
error, any other none. (Member offsets and objects need `__builtin_offsetof` and `sizeof` of an
expression, which the parser does not support yet; the type table's own test,
test_record_layout.c, checks every expectation.)

Prints one line per failure and a summary; exits 1 if anything failed.
"""

import argparse
import concurrent.futures
import importlib.util
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))

sys.path.append(os.path.join(ROOT, "utils"))
from subc_status import abnormal_end, set_sanitizer_status


def load_measure_layout():
    """The module utils/measure-layout.py, whose fixture parser and C writer are reused."""
    path = os.path.join(ROOT, "utils", "measure-layout.py")
    spec = importlib.util.spec_from_file_location("measure_layout", path)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def read_expectations(text):
    """{fixture name: [(targets, None for an error or [(kind, name, size, align)])]}."""
    by = {}
    current = None
    for raw in text.splitlines():
        line = raw.split("#", 1)[0].strip()
        if not line:
            continue
        toks = line.split()
        if toks[0] == "fixture":
            current = toks[1]
            by[current] = []
        elif toks[0] == "expect":
            targets = toks[1].split(",")
            if toks[2] == "error":
                by[current].append((targets, None))
                continue
            kind, name = toks[2].split(":", 1)
            fields = dict(t.split("=", 1) for t in toks[3:])
            by[current].append((targets, [(kind, name, int(fields["size"]),
                                           int(fields["align"]))]))
    return by


def type_name(kind, name):
    """The C type of an expectation, or None for one the parser cannot measure (an object)."""
    if kind in ("struct", "union", "enum"):
        return f"{kind} {name}"
    if kind == "typedef":
        return name
    return None


def sources(mod, fixtures, expectations):
    """[(fixture, target, C source, assertion count, whether an error is expected)]."""
    out = []
    for fx in fixtures:
        decls = mod.gen_c(fx)[0].split(mod.MEASURE_START, 1)[0]
        per_target = {}
        for targets, items in expectations.get(fx.name, []):
            for t in targets:
                per_target.setdefault(t, []).append(items)
        for target, lists in sorted(per_target.items()):
            if any(items is None for items in lists):
                out.append((fx.name, target, decls, 0, True))
                continue
            asserts = []
            for items in lists:
                for kind, name, size, align in items:
                    ty = type_name(kind, name)
                    if ty is None:
                        continue
                    asserts.append(f'_Static_assert(sizeof({ty}) == {size}, "{ty} size");')
                    asserts.append(f'_Static_assert(_Alignof({ty}) == {align}, "{ty} align");')
            out.append((fx.name, target, decls + "\n".join(asserts) + "\n", len(asserts), False))
    return out


def check(subc, workdir, job):
    """Compile one source; return None if it behaves as expected, else the reason."""
    name, target, text, _, error = job
    path = os.path.join(workdir, f"{name}.{target}.c")
    with open(path, "w") as f:
        f.write(text)
    proc = subprocess.run([subc, "-fsyntax-only", "-ferror-limit=0", f"--target={target}", path],
                          capture_output=True, text=True)
    how = abnormal_end(proc.returncode)
    if how:
        return f"{how}\n{proc.stderr.strip()}"
    errors = [l for l in proc.stderr.splitlines() if ": error: " in l or ": fatal error: " in l]
    if error:
        return None if errors and proc.returncode != 0 else "no error where one is expected"
    if errors or proc.returncode != 0:
        return "; ".join(errors) if errors else f"exit status {proc.returncode}"
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--subc", required=True, help="the subc executable")
    ap.add_argument("--expected", default=os.path.join(HERE, "expected.txt"),
                    help="the fixtures with their expectations")
    ap.add_argument("--keep", help="write the C files to this directory and keep them")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 1)
    args = ap.parse_args()

    set_sanitizer_status(os.environ)
    mod = load_measure_layout()
    with open(args.expected) as f:
        text = f.read()
    fixtures = mod.parse_fixtures(text)
    jobs = sources(mod, fixtures, read_expectations(text))

    with tempfile.TemporaryDirectory(prefix="subc-layouts-") as tmp:
        workdir = args.keep or tmp
        os.makedirs(workdir, exist_ok=True)
        with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
            results = list(pool.map(lambda j: check(args.subc, workdir, j), jobs))

    failures = [(j, r) for j, r in zip(jobs, results) if r]
    for (name, target, _, _, _), reason in failures:
        print(f"FAIL {name} --target={target}: {reason}")
    assertions = sum(j[3] for j in jobs)
    errors = sum(1 for j in jobs if j[4])
    print(f"{len(jobs)} files ({len(fixtures)} fixtures), {assertions} assertions, "
          f"{errors} expected errors: {'FAILED' if failures else 'OK'}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
