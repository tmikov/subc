#!/usr/bin/env python3
"""Parse subc's own sources with subc: each .c file of a directory but the templates, on the
headers of the host, must give the exit status 0 and no diagnostic, and be parsed to its end, the
bodies of its functions and of those in the headers too.

Usage: own_sources.py --subc SUBC --dir DIR [-I DIR]...

  --subc SUBC  the subc executable
  --dir DIR    the directory of the sources
  -I DIR       a directory that the build searches for them

One warning is expected, that of Clang on `INFINITY` in ConstFloatHost.c: glibc makes it the
constant `1e10000f` for a compiler that does not say it is GCC.

What is parsed is a copy of each file, in a temporary directory, with the declaration of END after
its text. It must be in subc's dump of the declarations: a parser that stops early does not see it.
"""

import argparse
import glob
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

# Fewer files than these are not all of them.
MIN_FILES = 100
TIMEOUT = 120  # seconds, for one file
# The declaration after each file, and its line of the dump.
END = "own_sources_end"
END_RE = re.compile(rf"^var {END} 'int' ", re.MULTILINE)
# A warning on a constant out of range, with what follows it up to the next warning or error.
RANGE_RE = re.compile(r"^.*: warning: magnitude of floating-point constant too large .*\n"
                      r"(?:(?!.*: (?:warning|error): ).*\n)*", re.MULTILINE)


def check(cmd, path, tmp):
    """Parse a copy of a file, in the directory tmp; return what is wrong, or None."""
    copy = os.path.join(tmp, os.path.basename(path))
    with open(path, encoding="utf-8") as f:
        text = f.read()
    with open(copy, "w", encoding="utf-8") as f:
        f.write(f'#line 1 "{path}"\n{text}\nextern int {END};\n')
    try:
        p = subprocess.run(cmd + [copy], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, encoding="utf-8", errors="replace",
                           timeout=TIMEOUT)
    except subprocess.TimeoutExpired:
        return f"{path}: out of time ({TIMEOUT} s)"
    out = p.stderr
    if os.path.basename(path) == "ConstFloatHost.c":
        out = RANGE_RE.sub(lambda m: "" if "macro 'INFINITY'" in m.group() else m.group(), out)
    if p.returncode != 0 or out:
        return f"{path}: status {p.returncode}\n{out}"
    return None if END_RE.search(p.stdout) else f"{path}: not parsed to its end"


def main():
    ap = argparse.ArgumentParser(description=__doc__.split(":")[0])
    ap.add_argument("--subc", required=True, help="the subc executable")
    ap.add_argument("--dir", required=True, help="the directory of the sources")
    ap.add_argument("-I", dest="include", action="append", default=[], metavar="DIR",
                    help="a directory that the build searches")
    args = ap.parse_args()

    files = sorted(f for f in glob.glob(os.path.join(glob.escape(args.dir), "*.c"))
                   if not f.endswith(".templ.c"))
    # `-iquote`, as the copies are not beside the headers.
    cmd = [args.subc, "-fsyntax-only", "-Xsubc-dump-decls", "-iquote", args.dir]
    cmd += [f"-I{d}" for d in args.include]
    with tempfile.TemporaryDirectory(prefix="subc-own-sources-") as tmp:
        with ThreadPoolExecutor(max_workers=min(4, os.cpu_count() or 1)) as pool:
            failures = [f for f in pool.map(lambda path: check(cmd, path, tmp), files) if f]
    for f in failures:
        print(f"FAIL {f}")
    if len(files) < MIN_FILES:
        failures.append("files")
        print(f"FAIL: only {len(files)} files in {args.dir}, at least {MIN_FILES} expected")
    print(f"{len(files)} files: {'FAILED' if failures else 'OK'}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
