#!/usr/bin/env python3
"""Compile the text that `subc -E` makes of probe_atomic.c with Clang: a check of subc's
<stdatomic.h>, with the types of subc's own macros, beside the C library's <stdint.h>.

Usage: check_probe_atomic.py --subc SUBC [--target TARGET] --cc COMMAND

  --subc SUBC      the subc executable
  --target TARGET  its --target (by default the host's); its headers must be on the host
  --cc COMMAND     a Clang for that target, with options: `clang`, `cc -arch arm64`

Both must exit 0 without a word, and the text must have the last declaration of the probe.
"""

import argparse
import os
import shlex
import subprocess
import sys
import tempfile

PROBE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "probe_atomic.c")
END = "extern int probe_atomic_end;"
TIMEOUT = 60


def run(cmd):
    """Run cmd; return what it wrote to stdout. If it fails or writes to stderr, stop the check."""
    p = subprocess.run(cmd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, encoding="utf-8", errors="replace", timeout=TIMEOUT)
    if p.returncode != 0 or p.stderr:
        sys.exit(f"FAIL: `{shlex.join(cmd)}`: status {p.returncode}\n{p.stderr}")
    return p.stdout


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--subc", required=True, help="the subc executable")
    ap.add_argument("--target", help="the --target of subc")
    ap.add_argument("--cc", required=True, help="a Clang for that target")
    args = ap.parse_args()
    cc = shlex.split(args.cc)

    if "#define __clang__ " not in run(cc + ["-dM", "-E", "-x", "c", os.devnull]):
        sys.exit(f"FAIL: `{args.cc}` is not Clang")
    text = run([args.subc] + ([f"--target={args.target}"] if args.target else []) + ["-E", PROBE])
    if END not in text.splitlines():
        sys.exit(f"FAIL: the preprocessed text has no line `{END}`")
    with tempfile.TemporaryDirectory(prefix="subc-probe-atomic-") as tmp:
        path = os.path.join(tmp, "probe_atomic.i")
        with open(path, "w", encoding="utf-8", errors="replace") as f:
            f.write(text)
        run(cc + ["-x", "cpp-output", "-std=c11", "-fsyntax-only", "-Werror", path])
    print("OK")


if __name__ == "__main__":
    main()
