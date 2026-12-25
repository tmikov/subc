#!/usr/bin/env python3
"""Parse subc's own sources with subc: each .c file of a directory but the templates, on the
headers of the host, must give the exit status 0 and no output.

Usage: own_sources.py --subc SUBC --dir DIR [-I DIR]...

  --subc SUBC  the subc executable
  --dir DIR    the directory of the sources
  -I DIR       a directory that the build searches for them

One warning is expected, that of Clang on `INFINITY` in ConstFloatHost.c: glibc makes it the
constant `1e10000f` for a compiler that does not say it is GCC.
"""

import argparse
import glob
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

# Fewer files than these are not all of them.
MIN_FILES = 100
TIMEOUT = 120  # seconds, for one file
# A warning on a constant out of range, with what follows it up to the next warning or error.
RANGE_RE = re.compile(r"^.*: warning: magnitude of floating-point constant too large .*\n"
                      r"(?:(?!.*: (?:warning|error): ).*\n)*", re.MULTILINE)


def check(cmd, path):
    """Parse a file; return what is wrong, or None."""
    cmd = cmd + [path]
    try:
        p = subprocess.run(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, encoding="utf-8", errors="replace",
                           timeout=TIMEOUT)
    except subprocess.TimeoutExpired:
        return f"{path}: out of time ({TIMEOUT} s)"
    out = p.stdout
    if os.path.basename(path) == "ConstFloatHost.c":
        out = RANGE_RE.sub(lambda m: "" if "macro 'INFINITY'" in m.group() else m.group(), out)
    return f"{path}: status {p.returncode}\n{out}" if p.returncode != 0 or out else None


def main():
    ap = argparse.ArgumentParser(description=__doc__.split(":")[0])
    ap.add_argument("--subc", required=True, help="the subc executable")
    ap.add_argument("--dir", required=True, help="the directory of the sources")
    ap.add_argument("-I", dest="include", action="append", default=[], metavar="DIR",
                    help="a directory that the build searches")
    args = ap.parse_args()

    files = sorted(f for f in glob.glob(os.path.join(glob.escape(args.dir), "*.c"))
                   if not f.endswith(".templ.c"))
    cmd = [args.subc, "-fsyntax-only"] + [f"-I{d}" for d in args.include]
    with ThreadPoolExecutor(max_workers=min(4, os.cpu_count() or 1)) as pool:
        failures = [f for f in pool.map(lambda path: check(cmd, path), files) if f]
    for f in failures:
        print(f"FAIL {f}")
    if len(files) < MIN_FILES:
        failures.append("files")
        print(f"FAIL: only {len(files)} files in {args.dir}, at least {MIN_FILES} expected")
    print(f"{len(files)} files: {'FAILED' if failures else 'OK'}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
