#!/usr/bin/env python3
"""
fake_consteval_cc.py - a compiler that stands in for Clang in the tests of
utils/measure-consteval.py, so that they need no compiler.

Usage: fake_consteval_cc.py --fake-name=clang <compiler options>

It understands --target=TARGET, -dumpmachine, -dumpversion, -S with -o FILE (the value probe),
-fsyntax-only (the probe of the problem and of undefined behaviour) and the source file, the
last argument, and ignores the other options. It answers from CASES, by the name of each case
in the generated C (`r_NAME`, `e_NAME`, `a_NAME`); a name it does not know is an error located
in the source.

The environment variable FAKE_CC_MODE chooses what it does (the default is `good`):
  good            the answers of CASES;
  silent          prints and writes nothing, status 0, also for -dumpmachine;
  old-version     -dumpversion says 17.0.6;
  crash-signal    kills itself with SIGKILL when it compiles;
  crash-message   prints what Clang prints when it crashes, status 1;
  unlocated       the value probe fails with an error of the driver, not located in the source;
  fatal-source    the value probe fails with a fatal error located in the source;
  short-data      the value of every `int` case is written as a .short;
  no-data         the value probe writes no data for its first case;
  unknown-note    every problem probe carries a note the script cannot map;
  no-note         no problem probe carries a note;
  late-error      the value probe succeeds, then prints an error of the driver;
  error-status0   the value probe succeeds with an error located in the source;
  exit-70         the value probe exits with 70 instead of 1 when it refuses a case;
  exit-70-problem the problem probe exits with 70 instead of 1;
  bad-error       the value probe refuses a case with an error the script does not expect;
  unknown-warning every problem probe carries a warning the script does not know.
"""

import os
import re
import signal
import sys

GF = ("warning: expression is not an integer constant expression; folding it to a constant is "
      "a GNU extension [-Wgnu-folding-constant]")
ICEE = "error: expression is not an integer constant expression"
VLAF = ("warning: variable length array folded to constant array as an extension "
        "[-Wgnu-folding-constant]")
VLAE = "error: variable length array declaration not allowed at file scope"
INITE = "error: initializer element is not a compile-time constant"
SHOVF = ("warning: signed shift result (0x100000000) requires 34 bits to represent, but 'int' "
         "only has 32 bits [-Wshift-overflow]")

X87 = ("x86_64-linux-gnu", "x86_64-apple-macos")

# name: (the C type the script must declare, the data: directives or {target: directives},
#        the note of the problem probe, whether the fold of the enumerator fails, whether the
#        fold of the array fails, whether the value probe is refused, whether -Wshift-overflow
#        warns)
CASES = {
    "ovf": ("int", ["\t.long\t2147483648"],
            "value 2147483648 is outside the range of representable values of type 'int'",
            False, True, False, False),
    "d2i": ("int", ["\t.long\t1"], None, False, False, False, False),
    "i2d": ("double", ["\t.quad\t0x4008000000000000"], None, False, False, False, False),
    "div0": ("int", None, "division by zero", True, True, True, False),
    "ldnan": ("long double", {
        "x86_64-linux-gnu": ["\t.quad\t0xc000000000000000", "\t.short\t0x7fff", "\t.zero\t6"],
        "x86_64-apple-macos": ["\t.quad\t0xc000000000000000", "\t.short\t0x7fff", "\t.zero\t6"],
        "aarch64-linux-gnu": ["\t.xword\t0x0000000000000000", "\t.xword\t0x7fff800000000000"],
        "arm64-apple-macos": ["\t.quad\t0x7ff8000000000000"],
    }, "division by zero", False, True, False, False),
    "shovf": ("int", ["\t.long\t0"], "signed left shift discards bits", False, False, False,
              True),
    "cint": ("_Complex int", ["\t.long\t11", "\t.long\t2"], None, False, False, False, False),
    "mixed": ("_Complex double", ["\t.quad\t0x4000000000000000", "\t.quad\t0x8000000000000000"],
              None, False, False, False, False),
    "tochar": ("char", ["\t.byte\t200"], None, False, False, False, False),
    "half": ("_Float16", ["\t.short\t0x3c02"], None, False, False, False, False),
}

MACHINES = {
    "x86_64-linux-gnu": "x86_64-unknown-linux-gnu",
    "aarch64-linux-gnu": "aarch64-unknown-linux-gnu",
    "arm64-apple-macos": "arm64-apple-macos",
    "x86_64-apple-macos": "x86_64-apple-macos",
}


def report(diags, errors, status=1):
    """Print the diagnostics and Clang's count line; return the status: `status` if there are
    errors."""
    for d in diags:
        print(d, file=sys.stderr)
    nw = sum(1 for d in diags if ": warning: " in d)
    parts = []
    if nw:
        parts.append(f"{nw} warning{'s' if nw > 1 else ''}")
    if errors:
        parts.append(f"{errors} error{'s' if errors > 1 else ''}")
    if parts:
        print(" and ".join(parts) + " generated.", file=sys.stderr)
    return status if errors else 0


def value_probe(mode, target, source, lines, out):
    if mode == "unlocated":
        print("clang: error: unable to open output file 'x.s': 'No space left on device'",
              file=sys.stderr)
        return 1
    if mode == "fatal-source":
        print(f"{source}:1:1: fatal error: error closing x.s: File too large", file=sys.stderr)
        return 1
    diags = []
    errors = 0
    data = []
    for n, line in enumerate(lines, 1):
        m = re.match(r"^(.+?) r_(\w+) = .*;$", line)
        if not m:
            continue
        ctype, name = m.group(1), m.group(2)
        case = CASES.get(name)
        if case is None or case[0] != ctype:
            diags.append(f"{source}:{n}:1: error: fake: no case {name} of type {ctype}")
            errors += 1
            continue
        if case[5]:
            error = "error: fake: an unexpected error" if mode == "bad-error" else INITE
            diags.append(f"{source}:{n}:{len(ctype) + len(name) + 6}: {error}")
            errors += 1
            continue
        directives = case[1][target] if isinstance(case[1], dict) else case[1]
        if mode == "short-data" and ctype == "int":
            directives = [d.replace(".long", ".short") for d in directives]
        if mode == "no-data" and not data:
            continue
        data.append((name, directives))
    if errors:
        return report(diags, errors, 70 if mode == "exit-70" else 1)
    prefix = "_" if "apple" in target else ""
    text = ["\t.data"]
    for name, directives in data:
        text.append(f"\t.globl\t{prefix}r_{name}")
        text.append(f"{prefix}r_{name}:")
        text.extend(directives)
    with open(out, "w") as f:
        f.write("".join(t + "\n" for t in text))
    if mode == "late-error":
        print("clang: error: injected infrastructure failure", file=sys.stderr)
    if mode == "error-status0":
        print(f"{source}:1:1: error: injected error", file=sys.stderr)
    return 0


def problem_probe(mode, source, lines):
    diags = []
    errors = 0
    for n, line in enumerate(lines, 1):
        m = re.match(r"^enum \{ e_(\w+) = ", line) or re.match(r"^int a_(\w+)\[", line)
        if not m:
            continue
        name = m.group(1)
        case = CASES.get(name)
        if case is None:
            diags.append(f"{source}:{n}:1: error: fake: no case {name}")
            errors += 1
            continue
        _, _, note, enum_fails, array_fails, _, shovf = case
        if shovf:
            diags.append(f"{source}:{n}:30: {SHOVF}")
        if mode == "unknown-warning":
            diags.append(f"{source}:{n}:1: warning: a warning nobody has seen [-Wfake]")
        if line.startswith("enum"):
            diags.append(f"{source}:{n}:13: {ICEE if enum_fails else GF}")
            errors += enum_fails
            if mode == "unknown-note":
                note = "a note nobody has seen"
            elif mode == "no-note":
                note = None
            if note:
                diags.append(f"{source}:{n}:30: note: {note}")
        else:
            diags.append(f"{source}:{n}:5: {VLAE if array_fails else VLAF}")
            errors += array_fails
    return report(diags, errors, 70 if mode == "exit-70-problem" else 1)


def main(argv):
    args = argv[1:]
    mode = os.environ.get("FAKE_CC_MODE", "good")
    target = next((a.split("=", 1)[1] for a in args if a.startswith("--target=")),
                  "x86_64-linux-gnu")
    if mode == "silent":
        return 0
    if "-dumpmachine" in args:
        print(MACHINES.get(target, target))
        return 0
    if "-dumpversion" in args:
        print("17.0.6" if mode == "old-version" else "18.1.3")
        return 0
    if mode == "crash-signal":
        os.kill(os.getpid(), signal.SIGKILL)
    if mode == "crash-message":
        print("PLEASE submit a bug report to https://example.org and include the crash "
              "backtrace.", file=sys.stderr)
        return 1
    source = args[-1]
    with open(source) as f:
        lines = f.read().splitlines()
    if "-S" in args:
        return value_probe(mode, target, source, lines, args[args.index("-o") + 1])
    return problem_probe(mode, source, lines)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
