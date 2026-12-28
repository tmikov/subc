#!/usr/bin/env python3
"""Parse subc's own sources with subc: each .c file of a directory but the templates, on the
headers of the host, must give the exit status 0 and no diagnostic, and be parsed to its end, the
bodies of its functions and of those in the headers too.

Usage: own_sources.py --subc SUBC --dir DIR [-I DIR]... [--unsupported-outside DIR]

  --subc SUBC  the subc executable
  --dir DIR    the directory of the sources
  -I DIR       a directory that the build searches for them
  --unsupported-outside DIR
               an error `... not supported yet` at a place outside of DIR, in a header of the
               system, is known: the output names each such place, and nothing fails for it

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
from collections import Counter
from concurrent.futures import ThreadPoolExecutor

sys.path.append(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "utils"))
from subc_status import set_sanitizer_status, split_diagnostics

# Fewer files than these are not all of them.
MIN_FILES = 100
TIMEOUT = 120  # seconds, for one file
# The declaration after each file, and its line of the dump.
END = "own_sources_end"
END_RE = re.compile(rf"^var {END} 'int' ", re.MULTILINE)
# The errors that may be known, and the warning that is expected in one file, for this macro.
UNSUPPORTED_RE = re.compile(r"(.*?):\d+:\d+: error: .* not supported yet")
RANGE_RE = re.compile(r".*: warning: magnitude of floating-point constant too large .*")
RANGE_FILE = "ConstFloatHost.c"
RANGE_MACRO = "macro 'INFINITY'"


def known_errors(stderr, path, own):
    """Take the warnings expected in the file path and the known errors out of what subc wrote to
    stderr: the errors of what is not supported yet, at places outside of the directory own, if that
    is not None. Return (the rest of the text, the first lines of the known errors)."""
    rest, known = "", []
    for head, lines in split_diagnostics(stderr):
        if head is not None:
            m = UNSUPPORTED_RE.fullmatch(head) if own else None
            if m and os.path.commonpath([own, os.path.realpath(m.group(1))]) != own:
                known.append(head)
                continue
            if os.path.basename(path) == RANGE_FILE and RANGE_RE.fullmatch(head) \
                    and any(RANGE_MACRO in line for line in lines):
                continue
        rest += "".join(line + "\n" for line in lines)
    return rest, known


def check(cmd, path, tmp, own):
    """Parse a copy of a file, in the directory tmp; return (what is wrong, or None, the known
    errors), see known_errors()."""
    copy = os.path.join(tmp, os.path.basename(path))
    with open(path, encoding="utf-8") as f:
        text = f.read()
    with open(copy, "w", encoding="utf-8") as f:
        f.write(f'#line 1 "{path}"\n{text}\nextern int {END};\n')
    env = dict(os.environ)
    set_sanitizer_status(env)
    try:
        p = subprocess.run(cmd + [copy], stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, encoding="utf-8", errors="replace",
                           timeout=TIMEOUT, env=env)
    except subprocess.TimeoutExpired:
        return f"{path}: out of time ({TIMEOUT} s)", []
    out, known = known_errors(p.stderr, path, own)
    if p.returncode != (1 if known else 0) or out:
        return f"{path}: status {p.returncode}\n{out}", known
    return None if END_RE.search(p.stdout) else f"{path}: not parsed to its end", known


def main():
    ap = argparse.ArgumentParser(description=__doc__.split(":")[0])
    ap.add_argument("--subc", required=True, help="the subc executable")
    ap.add_argument("--dir", required=True, help="the directory of the sources")
    ap.add_argument("-I", dest="include", action="append", default=[], metavar="DIR",
                    help="a directory that the build searches")
    ap.add_argument("--unsupported-outside", metavar="DIR",
                    help="errors of what is not supported yet are known outside of DIR")
    args = ap.parse_args()

    files = sorted(f for f in glob.glob(os.path.join(glob.escape(args.dir), "*.c"))
                   if not f.endswith(".templ.c"))
    # `-iquote`, as the copies are not beside the headers.
    cmd = [args.subc, "-fsyntax-only", "-Xsubc-dump-decls", "-iquote", args.dir]
    cmd += [f"-I{d}" for d in args.include]
    own = args.unsupported_outside and os.path.realpath(args.unsupported_outside)
    with tempfile.TemporaryDirectory(prefix="subc-own-sources-") as tmp:
        with ThreadPoolExecutor(max_workers=min(4, os.cpu_count() or 1)) as pool:
            results = list(pool.map(lambda path: check(cmd, path, tmp, own), files))
    failures = [failure for failure, _ in results if failure]
    # In how many files each of the known errors is.
    known = Counter(error for _, errors in results for error in set(errors))
    for error, count in sorted(known.items()):
        print(f"known, in {count} files: {error}")
    for f in failures:
        print(f"FAIL {f}")
    if len(files) < MIN_FILES:
        failures.append("files")
        print(f"FAIL: only {len(files)} files in {args.dir}, at least {MIN_FILES} expected")
    print(f"{len(files)} files, {len(known)} known errors: {'FAILED' if failures else 'OK'}")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
