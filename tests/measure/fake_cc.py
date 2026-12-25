#!/usr/bin/env python3
"""
fake_cc.py - a compiler that stands in for Clang and GCC in the tests of
utils/measure-layout.py, so that they need no compiler.

Usage: fake_cc.py --fake-name=NAME <compiler options>

NAME is the compiler it plays (clang, gcc or aarch64-linux-gnu-gcc). It understands
--target=TARGET, -dumpmachine, -S, -o FILE, -fsyntax-only (the run that dumps Clang's record
layouts) and the source file, the last argument, and ignores the other options. Whatever the
source, it answers for one fixture, `struct S { int a : 3; }`: 4/4 with `a` at bits 0-2; but in
the modes `nested`, `trailing` and `via-tag`, for the fixtures NESTED_FIXTURE, TRAILING_FIXTURE
and VIA_TAG_FIXTURE of test_measure.py.

The environment variable FAKE_CC_MODE chooses what it does (the default is `good`):
  good            the right data and, for Clang, the right layout dump;
  reject          an error for the source, status 1;
  reject-gcc      the same, but only if it plays GCC; Clang answers as `good`;
  reject-follow   an error in the fixture's declarations and one in the measurements after
                  them, status 1;
  reject-measure  an error in the measurements only, status 1;
  reject-driver   an error in the fixture's declarations and one of the driver, status 1;
  fatal-source    a fatal error located in the source, as when the assembler file cannot be
                  written, status 1;
  silent          prints and writes nothing, status 0, also for -dumpmachine;
  no-output       answers -dumpmachine, then writes no assembler file;
  empty-output    writes an empty assembler file;
  fail-quiet      status 1 without an error for the source;
  crash-signal    kills itself with SIGKILL;
  crash-message   prints what Clang prints when it crashes, status 1;
  wrong-arch      -dumpmachine names another architecture when it plays GCC;
  noncontiguous   the field set to -1 has bits 0 and 2;
  not-lowest      the field set to 1 has bit 1;
  short-data      m__ has one value less;
  no-bitfield     no data for the bit-field objects;
  dump-mismatch   Clang's layout dump places `a` at bits 1-3;
  dump-missing    Clang's layout dump does not show `a`;
  nested          the right data and dump for NESTED_FIXTURE, two nested records with a
                  bit-field `x` each;
  trailing        the right data for TRAILING_FIXTURE, a nested record that is packed after its
                  closing brace, and the dump Clang gives for it, wrong for both bit-fields;
  gcc-lower       as `good`, but when it plays GCC, _Alignof(struct S) is 1;
  gcc-lower-arm   the same, only as aarch64-linux-gnu-gcc;
  via-tag         the right data for VIA_TAG_FIXTURE, a record that uses such a record by its
                  tag, and the dump Clang gives for it, wrong for the user's bit-field.
"""

import os
import signal
import sys

GOOD_DATA = {
    "m__": ["\t.quad\t4", "\t.quad\t4", "\t.quad\t0"],
    "bfa0__": ["\t.byte\t7", "\t.zero\t3"],
    "bfb0__": ["\t.byte\t1", "\t.zero\t3"],
    "bfs0__": ["\t.long\t1"],
}

DUMP = """
*** Dumping AST Record Layout
         0 | struct S
     {bits} |   int a
           | [sizeof=4, dsize=4, align=4,
           |  nvsize=4, nvalign=4]
"""


# struct S { struct { unsigned x:3; } a; struct { char pad; unsigned x:5; } b; }: 8/4, a at 0,
# b at 4, b.pad at 4, a.x at bits 0-2, b.x at bits 40-44.
NESTED_DATA = {
    "m__": ["\t.quad\t8", "\t.quad\t4", "\t.quad\t0", "\t.quad\t4", "\t.quad\t4",
            "\t.quad\t0"],
    "bfa0__": ["\t.byte\t7", "\t.zero\t7"],
    "bfb0__": ["\t.byte\t1", "\t.zero\t7"],
    "bfs0__": ["\t.long\t0"],
    "bfa1__": ["\t.zero\t5", "\t.byte\t31", "\t.zero\t2"],
    "bfb1__": ["\t.zero\t5", "\t.byte\t1", "\t.zero\t2"],
    "bfs1__": ["\t.long\t0"],
}

NESTED_DUMP = """
*** Dumping AST Record Layout
         0 | struct S::(unnamed at f.c:3:3)
     0:0-2 |   unsigned int x
           | [sizeof=4, align=4]

*** Dumping AST Record Layout
         0 | struct S
         0 |   struct S::(unnamed at f.c:3:3) a
     0:0-2 |     unsigned int x
         4 |   struct S::(unnamed at f.c:6:3) b
         4 |     char pad
     5:0-4 |     unsigned int x
           | [sizeof=8, align=4]
"""

# struct S { struct { unsigned x:3; } __attribute__((packed)) n; unsigned y:5; }: 4/4, n at 0,
# n.x at bits 0-2, y at bits 8-12. The dump, as Clang writes it, has y at bit 32.
TRAILING_DATA = {
    "m__": ["\t.quad\t4", "\t.quad\t4", "\t.quad\t0", "\t.quad\t0"],
    "bfa0__": ["\t.byte\t7", "\t.zero\t3"],
    "bfb0__": ["\t.byte\t1", "\t.zero\t3"],
    "bfs0__": ["\t.long\t0"],
    "bfa1__": ["\t.zero\t1", "\t.byte\t31", "\t.zero\t2"],
    "bfb1__": ["\t.zero\t1", "\t.byte\t1", "\t.zero\t2"],
    "bfs1__": ["\t.long\t0"],
}

TRAILING_DUMP = """
*** Dumping AST Record Layout
         0 | struct S
         0 |   struct S::(unnamed at f.c:3:3) n
     0:1-3 |     unsigned int x
     4:0-4 |   unsigned int y
           | [sizeof=8, align=4]
"""


# struct S { struct { unsigned x:3; } __attribute__((packed)) n; }: 1/1, n at 0, n.x at bits
# 0-2; struct T { struct S s; unsigned y:5; }: 4/4, s at 0, y at bits 8-12. The dump, as Clang
# writes it, has y at bit 32: it keeps the layout of S from before the attribute.
VIA_TAG_DATA = {
    "m__": ["\t.quad\t1", "\t.quad\t1", "\t.quad\t0", "\t.quad\t4", "\t.quad\t4",
            "\t.quad\t0", "\t.quad\t0"],
    "bfa0__": ["\t.byte\t7"],
    "bfb0__": ["\t.byte\t1"],
    "bfs0__": ["\t.long\t0"],
    "bfa1__": ["\t.zero\t1", "\t.byte\t31", "\t.zero\t2"],
    "bfb1__": ["\t.zero\t1", "\t.byte\t1", "\t.zero\t2"],
    "bfs1__": ["\t.long\t0"],
}

VIA_TAG_DUMP = """
*** Dumping AST Record Layout
         0 | struct S
         0 |   struct S::(unnamed at f.c:3:3) n
     0:0-2 |     unsigned int x
           | [sizeof=4, align=4]

*** Dumping AST Record Layout
         0 | struct T
         0 |   struct S s
         0 |     struct S::(unnamed at f.c:3:3) n
     0:0-2 |       unsigned int x
     4:0-4 |   unsigned int y
           | [sizeof=8, align=4]
"""


def data_for(mode, name):
    clang = name == "clang"
    data = dict({"nested": NESTED_DATA, "trailing": TRAILING_DATA,
                 "via-tag": VIA_TAG_DATA}.get(mode, GOOD_DATA))
    if not clang:
        data = {k: v for k, v in data.items() if not k.startswith("bfs")}
    if mode == "noncontiguous":
        data["bfa0__"] = ["\t.byte\t5", "\t.zero\t3"]
    elif mode == "not-lowest":
        data["bfb0__"] = ["\t.byte\t2", "\t.zero\t3"]
    elif mode == "short-data":
        data["m__"] = data["m__"][:2]
    elif mode == "gcc-lower" and not clang or \
            mode == "gcc-lower-arm" and name.startswith("aarch64"):
        data["m__"] = ["\t.quad\t4", "\t.quad\t1", "\t.quad\t0"]
    elif mode == "no-bitfield":
        del data["bfa0__"]
        del data["bfb0__"]
    return data


def main(argv):
    name = argv[0].split("=", 1)[1]
    args = argv[1:]
    mode = os.environ.get("FAKE_CC_MODE", "good")
    clang = name == "clang"
    if mode == "reject-gcc":
        mode = "good" if clang else "reject"
    target = next((a.split("=", 1)[1] for a in args if a.startswith("--target=")), None)
    if target is None:
        target = "aarch64-linux-gnu" if name.startswith("aarch64") else "x86_64-linux-gnu"
    if mode == "silent":
        return 0
    if "-dumpmachine" in args:
        print("mips-linux-gnu" if mode == "wrong-arch" and not clang else target)
        return 0
    source = args[-1]
    if mode == "reject":
        print(f"{source}:3:7: error: fake rejection", file=sys.stderr)
        return 1
    if mode in ("reject-follow", "reject-measure", "reject-driver"):
        if mode != "reject-measure":
            print(f"{source}:3:7: error: fake rejection", file=sys.stderr)
        if mode == "reject-driver":
            print(f"{name}: error: unable to open output file", file=sys.stderr)
        else:
            print(f"{source}:6:3: error: initializer element is not a compile-time constant",
                  file=sys.stderr)
        return 1
    if mode == "fatal-source":
        print(f"{source}:3:86: fatal error: error closing x.s: File too large", file=sys.stderr)
        return 1
    if mode == "fail-quiet":
        return 1
    if mode == "crash-signal":
        os.kill(os.getpid(), signal.SIGKILL)
    if mode == "crash-message":
        print("PLEASE submit a bug report to https://example.org and include the crash "
              "backtrace.", file=sys.stderr)
        return 1
    if "-fsyntax-only" in args:
        if mode == "nested":
            sys.stdout.write(NESTED_DUMP)
        elif mode == "trailing":
            sys.stdout.write(TRAILING_DUMP)
        elif mode == "via-tag":
            sys.stdout.write(VIA_TAG_DUMP)
        elif mode != "dump-missing":
            sys.stdout.write(DUMP.format(bits="0:1-3" if mode == "dump-mismatch" else "0:0-2"))
        return 0
    if mode == "no-output":
        return 0
    out = args[args.index("-o") + 1]
    prefix = "_" if "apple" in target else ""
    lines = []
    if mode != "empty-output":
        lines.append("\t.data")
        for sym, directives in data_for(mode, name).items():
            lines.append(f"\t.globl\t{prefix}{sym}")
            lines.append(f"{prefix}{sym}:")
            lines.extend(directives)
    with open(out, "w") as f:
        f.write("".join(line + "\n" for line in lines))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
