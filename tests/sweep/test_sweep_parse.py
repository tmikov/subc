#!/usr/bin/env python3
"""
test_sweep_parse.py - tests of the --parse mode of utils/sweep-system-headers.py.

subc and the reference compilers are played by tests/sweep/fake_pp.py, so no compiler is needed.
Each case builds a tree of headers in a temporary directory and says, in the JSON file that the
fakes read, what subc writes for each header, what Clang's AST of it is and what each compiler
does with it; then it runs the script and checks its status and what it printed.

Usage: test_sweep_parse.py [PATTERN]   (runs the cases whose names contain PATTERN)
"""

import copy
import json
import os
import re
import shlex
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from typing import Dict, List, Optional, Tuple

sys.dont_write_bytecode = True
os.environ["PYTHONDONTWRITEBYTECODE"] = "1"

HERE = os.path.dirname(os.path.abspath(__file__))
UTILS = os.path.join(os.path.dirname(os.path.dirname(HERE)), "utils")
SCRIPT = os.path.join(UTILS, "sweep-system-headers.py")
FAKE = os.path.join(HERE, "fake_pp.py")
sys.path.append(UTILS)

import sweep_inventory
import sweep_parse

STD = "#define __STDC__ 1\n"
LINUX = "#define __x86_64__ 1\n#define __linux__ 1\n"
ARM_LINUX = "#define __aarch64__ 1\n#define __linux__ 1\n"
MACOS = "#define __aarch64__ 1\n#define __APPLE__ 1\n"
GCC = "#define __GNUC__ 13\n#define __GNUC_MINOR__ 3\n#define __GNUC_PATCHLEVEL__ 0\n"
CLANG = ("#define __GNUC__ 4\n#define __clang__ 1\n#define __clang_major__ 18\n"
         "#define __clang_minor__ 1\n#define __clang_patchlevel__ 3\n")
APPLE = CLANG.replace("18", "21").replace("minor__ 1", "minor__ 0").replace(
    "level__ 3", "level__ 0") + "#define __apple_build_version__ 21000099\n"
C23 = "#define FAKE_C23 1\n"
X86 = "x86_64-linux-gnu"

FAILED: List[str] = []


def check(name: str, cond: bool, context: str = "") -> None:
    """Report one check; remember it if it failed and show the context."""
    text = ("PASS " if cond else "FAIL ") + name
    if not cond:
        FAILED.append(name)
        if context:
            text += "\n  | " + context.rstrip("\n").replace("\n", "\n  | ")
    sys.stdout.write(text + "\n")  # at once: the cases run in threads


# --------------------------------------------------------------------------------------------
# What subc writes.

def size(name: str) -> List[str]:
    """Return the assertions on the size and the alignment of a type."""
    return [f'_Static_assert({op}({name}) == 4, "{op} {name}");' for op in ("sizeof", "_Alignof")]


def offset(name: str, path: str) -> str:
    """Return the assertion on the offset of a member."""
    return (f'_Static_assert(__builtin_offsetof({name}, {path}) == 0, '
            f'"offsetof {name} {path}");')


def value(name: str, mark: str = "") -> str:
    """Return the assertion on the value of an enumeration constant."""
    return (f'_Static_assert((unsigned long long)({name}) == 0x1ULL && (({name}) <= 0) == 0, '
            f'"{mark}value {name}");')


def typed(name: str, mark: str = "clang: ") -> str:
    """Return an assertion on the type of an enumeration constant."""
    return f'_Static_assert(_Generic({name}, int: 1, default: 0), "{mark}type {name}");'


def group(n: int, ty: str, path: str, at: int, width: int, declared: str = "",
          designator: str = "") -> List[str]:
    """Return the objects of a bit-field, of the type declared if that is not ty."""
    start, end = f"const {declared or ty} subc_", f" = {{.{designator or path} = "
    return ([f"{start}ones_{n}{end}-1}}; /* {at} {width} {ty} {path} */"]
            + [f"{start}bit_{n}_{i}{end}(unsigned __int128)1 << {i}}};" for i in range(width)])


# --------------------------------------------------------------------------------------------
# Clang's AST.

def field(name: Optional[str], ty: str = "int") -> dict:
    """Return the node of a member; without a name, of an anonymous one."""
    node = {"kind": "FieldDecl", "type": {"qualType": ty}}
    return {**node, "name": name} if name else {**node, "isImplicit": True}


def bits(name: Optional[str], width: int) -> dict:
    """Return the node of a bit-field."""
    return {**field(name or "x"), "isBitfield": True, "name": name,
            "inner": [{"kind": "ConstantExpr", "value": str(width)}]} if name else \
        {"kind": "FieldDecl", "isBitfield": True, "type": {"qualType": "int"},
         "inner": [{"kind": "ConstantExpr", "value": str(width)}]}


def record(name: Optional[str], members: List[dict], at: str = "h_", ty: str = "struct") -> dict:
    """Return the node of the definition of a record; without a name, it is at the word at."""
    node = {"id": name or at, "kind": "RecordDecl", "tagUsed": ty, "completeDefinition": True,
            "at": at, "inner": members}
    return {**node, "name": name} if name else node


def enum(name: Optional[str], constants: List[str]) -> dict:
    """Return the node of an enumeration."""
    node = {"id": f"enum {name}", "kind": "EnumDecl",
            "inner": [{"kind": "EnumConstantDecl", "name": c, "type": {"qualType": "int"}}
                      for c in constants]}
    return {**node, "name": name} if name else node


def typedef(name: str, ty: Optional[dict] = None) -> dict:
    """Return the node of a typedef name of the type with the node ty."""
    return {"kind": "TypedefDecl", "name": name, "type": {"qualType": "?"},
            "inner": [ty or {"kind": "BuiltinType"}]}


def of(ident: str) -> dict:
    """Return the node of the type of the record with the id ident."""
    return {"kind": "ElaboratedType", "inner": [{"kind": "RecordType", "decl": {"id": ident}}]}


def array(ty: dict) -> dict:
    """Return the node of the type of an array."""
    return {"kind": "ConstantArrayType", "inner": [ty]}


# A header with one of each thing that subc asserts, and what the fakes say of it. The words u1,
# u2 mark the places of the records without a tag.
A_H = """int h_a;
struct S { int a; int b : 3; struct /*u1*/ { int c; int : 2; int d : 4; } m[2]; };
typedef struct /*u2*/ { int e; } T;
enum E { C1 };
enum { W1, W2 = 0x80000000 };
"""
A = {
    "asserts": size("struct S") + [offset("struct S", "a"), offset("struct S", "m"),
                                   offset("struct S", "m[0].c")]
    + size("T") + [offset("T", "e")] + size("enum E") + [value("C1"), typed("C1")]
    + [value("W1"), typed("W1", "clang18: "), typed("W1", "clang23: "),
       value("W2", "clang: "), typed("W2")],
    "objects": group(0, "struct S", "b", 32, 3)
    + group(1, "struct S", "m[0].d", 34, 4, "__typeof__(((struct S *)0)->m[0])", "d"),
    "ast": [
        {"kind": "TypedefDecl", "isImplicit": True, "name": "__int128_t"},
        record("S", [field("a"), bits("b", 3),
                     record(None, [field("c"), bits(None, 2), bits("d", 4)], "u1"),
                     field("m", "struct (unnamed struct at @u1@)[2]")]),
        record(None, [field("e")], "u2"), typedef("T", of("u2")),
        enum("E", ["C1"]), enum(None, ["W1", "W2"]),
        {"kind": "FunctionDecl", "name": "f", "inner": [record("Local", [field("l")])]}],
}
A_ASSERTS = len(A["asserts"]) - 1  # but the one for the Clangs of the other typing rule
CLEAN = ("parsed: 1 clean, 0 rejected, 0 refused, 0 layout, 0 oracle, 0 omitted, "
         f"0 disagreements; {A_ASSERTS} assertions (1 for other compilers), 2 bit-fields")
# A header with one constant, clean everywhere, and what the fakes say of it.
B_H = "int h_b;\nenum { K };\n"
B = {"asserts": [value("K"), typed("K")], "objects": [], "ast": [enum(None, ["K"])]}
# An error of the fakes, as a recorded reason.
OOPS = "h.h:3:1: error: unknown type name 'oops'"


def config(base: dict, **changes) -> dict:
    """Return a copy of what the fakes say of a header, with some of it changed."""
    return {**copy.deepcopy(base), **changes}


def dropped(lines: List[str], text: str) -> List[str]:
    """Return the lines without those that contain text; there must be some."""
    kept = [line for line in lines if text not in line]
    assert len(kept) < len(lines), text
    return kept


class Case:
    """A temporary directory with headers, the fakes and what they say."""

    def __init__(self, tmp: str):
        self.tmp = tmp
        self.kept = os.path.join(tmp, "kept")
        os.mkdir(self.kept)
        os.mkdir(os.path.join(tmp, "inc"))
        self.header("a.h", A_H)

    def file(self, rel: str, text: str) -> str:
        """Write a file under the case's directory and return its path."""
        path = os.path.join(self.tmp, rel)
        with open(path, "w") as f:
            f.write(text)
        return path

    def header(self, name: str, text: str) -> None:
        """Write a header."""
        self.file(os.path.join("inc", name), text)

    def fake(self, name: str, mode: str, macros: str) -> str:
        """Return the command of a fake with the given macros."""
        return shlex.join([sys.executable, "-B", FAKE, f"--fake-mode={mode}",
                           "--fake-std=" + self.file(f"{name}.std", STD),
                           "--fake-target=" + self.file(f"{name}.target", macros)])

    def subc(self, macros: str) -> str:
        """Write the program that plays subc and return its path."""
        path = self.file("subc", f"#!/bin/sh\nexec {self.fake('subc', 'subc', macros)} \"$@\"\n")
        os.chmod(path, 0o755)
        return path

    def run(self, headers: Optional[Dict[str, dict]] = None, extra: Optional[List[str]] = None,
            subc: str = LINUX, cc: str = LINUX + GCC,
            parse_cc: Optional[List[str]] = None, parse: bool = True) -> Tuple[int, str]:
        """Run the script; headers says what the fakes do with each. Return its status and its
        output."""
        ccs = [LINUX + CLANG] if parse_cc is None else parse_cc
        args = ["--subc", self.subc(subc), "--cc", self.fake("cc", "ref", cc),
                "--predef-from-subc", "--dir", os.path.join(self.tmp, "inc"), "--jobs", "2"]
        if parse:
            args.append("--parse")
            for i, macros in enumerate(ccs):
                args += ["--parse-cc", self.fake(f"cc{i}", "ref", macros)]
        env = dict(os.environ, FAKE_KEEP=self.kept, FAKE_PARSE=self.file(
            "parse.json", json.dumps({"h_a": A} if headers is None else headers)))
        p = subprocess.run([sys.executable, "-B", SCRIPT] + args + (extra or []),
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env)
        return p.returncode, p.stdout

    def compiled(self, name: str) -> str:
        """Return a file that a fake compiled, or "" if it did not."""
        path = os.path.join(self.kept, name)
        if not os.path.exists(path):
            return ""
        with open(path) as f:
            return f.read()


def expect(what: str, result: Tuple[int, str], status: int, *lines: str,
           absent: Tuple[str, ...] = ()) -> None:
    """Check the status of a run and that it printed each of the lines, whole, and no line that
    contains one of absent."""
    st, out = result
    printed = out.splitlines()
    check(f"{what}: status {status}", st == status, out)
    check(f"{what}: says {'OK' if status == 0 else 'FAILED'}",
          bool(printed) and printed[-1].startswith("SWEEP: OK" if status == 0
                                                   else "SWEEP: FAILED"), out)
    for line in lines:
        check(f"{what}: prints {line!r}", line in printed, out)
    for text in absent:
        check(f"{what}: does not print {text!r}", text not in out, out)


def totals(kind: str) -> str:
    """Return the start of the summary of a run of one header that ends in kind."""
    kinds = ["clean", "rejected", "refused", "layout", "oracle", "omitted", "disagreements"]
    return "parsed: " + ", ".join(f"{int(k == kind)} {k}" for k in kinds) + ";"


def expect_kind(what: str, result: Tuple[int, str], kind: str, *lines: str) -> None:
    """Check a run of one header that ends in kind, which fails the run, and prints the lines."""
    expect(what, result, 1, *lines)
    check(f"{what}: counted as {kind}", totals(kind) in result[1], result[1])


# --------------------------------------------------------------------------------------------
# The cases.

def case_clean(c: Case) -> None:
    """A clean header, with GCC and Clang."""
    st, out = c.run(extra=["-v"])
    expect("clean", (st, out), 0, CLEAN, "parse clean        a.h",
           "same: 1, different: 0, skipped: 0, absent: 0, crashed: 0, reference timed out: 0",
           absent=("FAIL ", "DISAGREE", "unnameable"))
    check("clean: the parse summary follows the other", "reference timed out: 0\nparsed: " in out,
          out)
    check("clean: the compilers are named", f"parse: {X86}: gcc 13.3.0 (`" in out
          and "), clang 18.1.3 (`" in out, out)
    gcc, clang = (c.compiled(f"{f}-assertions-h_a.i") for f in ("gcc", "clang"))
    check("clean: GCC gets no line of Clang's", "clang" not in gcc and "value C1" in gcc, gcc)
    check("clean: Clang gets the lines of its rule", "clang18: type W1" in clang
          and "clang: type C1" in clang and "clang23" not in clang, clang)
    argv = c.compiled("argv").splitlines()
    check("clean: subc runs once", sum(l.startswith("subc") for l in argv) == 1, "\n".join(argv))
    alone = [l for l in argv if " alone " in l]
    options = "-x cpp-output -std=gnu11 -w {} -fsyntax-only"
    check("clean: the options of GCC", any(options.format("-fmax-errors=0") in l for l in alone),
          "\n".join(alone))
    check("clean: the options of Clang", any(options.format("-ferror-limit=0") in l
                                             for l in alone), "\n".join(alone))
    objects = [l for l in argv if " objects " in l]
    check("clean: the options for the objects",
          len(objects) == 2 and all("-O0 -S -o" in l for l in objects), "\n".join(objects))


def case_apple(c: Case) -> None:
    """Apple clang alone, for a macOS target."""
    apple = MACOS + APPLE
    expect("Apple clang", c.run(subc=MACOS, cc=apple, parse_cc=[]), 0, CLEAN)
    expect("Apple clang with C23's typing", c.run(subc=MACOS, cc=apple + C23, parse_cc=[]), 0,
           CLEAN)
    clang = c.compiled("clang-assertions-h_a.i")
    check("Apple clang with C23's typing: gets the lines of its rule",
          "clang23: type W1" in clang and "clang18" not in clang, clang)
    # It decides there.
    expect_kind("Apple clang refutes",
                c.run({"h_a": config(A, clang={"refutes": ["sizeof struct S"]})}, subc=MACOS,
                      cc=apple, parse_cc=[]), "layout",
                "FAIL a.h: layout: apple-clang 21.0.0: assertion failed: sizeof struct S")
    expect_kind("Apple clang refutes a bit-field",
                c.run({"h_a": config(A, clang={"bits": {"subc_ones_0": [33, 34, 35]}})},
                      subc=MACOS, cc=apple, parse_cc=[]), "layout")


def case_no_parse(c: Case) -> None:
    """Without --parse nothing of the mode runs."""
    st, out = c.run(parse=False)
    expect("without --parse", (st, out), 0, absent=("parse",))
    check("without --parse: nothing is compiled", os.listdir(c.kept) == [],
          repr(os.listdir(c.kept)))
    for option in (["--rejected", "x"], ["--write-rejected", "x"], ["--parse-cc", "x"]):
        st, out = c.run(parse=False, extra=option)
        check(f"without --parse: {option[0]} is an error", st == 2 and "--parse" in out, out)


def case_only_same(c: Case) -> None:
    """A header whose preprocessing is not `same` is not parsed."""
    c.header("d.h", "int h_d;\n#fake subc-token x\n")
    c.header("s.h", "int h_s;\n#error no\n")
    expect("only the same ones", c.run(extra=["--expected", c.file("e", "d.h\twhy\n")]), 0, CLEAN)


def case_layout(c: Case) -> None:
    """What the references refute."""
    def run(**changes) -> Tuple[int, str]:
        return c.run({"h_a": config(A, **changes)})

    expect_kind("GCC refutes", run(gcc={"refutes": ["offsetof struct S m[0].c"]}), "layout",
                "FAIL a.h: layout: gcc 13.3.0: assertion failed: offsetof struct S m[0].c")
    st, out = run(gcc={"refutes": ["sizeof T"]}, clang={"refutes": ["sizeof T"]})
    expect_kind("both refute", (st, out), "layout",
                "FAIL a.h: layout: gcc 13.3.0: assertion failed: sizeof T")
    for message in ("clang: type C1", "clang: value W2", "clang18: type W1"):
        expect_kind(f"Clang refutes `{message}`", run(clang={"refutes": [message]}), "layout",
                    f"FAIL a.h: layout: clang 18.1.3: assertion failed: {message}")
    expect_kind("a Clang of C23's rule refutes its line",
                c.run({"h_a": config(A, clang={"refutes": ["clang23: type W1"]})},
                      parse_cc=[LINUX + CLANG + C23]), "layout",
                "FAIL a.h: layout: clang 18.1.3: assertion failed: clang23: type W1")
    expect("Clang alone refutes", run(clang={"refutes": ["_Alignof struct S"]}), 1,
           "DISAGREE a.h: clang 18.1.3: assertion failed: _Alignof struct S", "no header is clean",
           "SWEEP: FAILED (no header is clean)",
           absent=("FAIL ",))
    c.header("b.h", B_H)
    expect("a disagreement beside a clean header",
           c.run({"h_a": config(A, clang={"refutes": ["_Alignof struct S"]}), "h_b": B}), 0,
           "DISAGREE a.h: clang 18.1.3: assertion failed: _Alignof struct S",
           "parsed: 1 clean, 0 rejected, 0 refused, 0 layout, 0 oracle, 0 omitted, "
           f"1 disagreements; {A_ASSERTS + 2} assertions (1 for other compilers), 2 bit-fields")


def case_bits(c: Case) -> None:
    """Where the references put the bits."""
    def run(family: str, found: dict) -> Tuple[int, str]:
        return c.run({"h_a": config(A, **{family: {"bits": found}})})

    moved = {"subc_ones_0": [33, 34, 35], "subc_bit_0_0": [33], "subc_bit_0_1": [34],
             "subc_bit_0_2": [35]}
    expect_kind("a bit-field elsewhere", run("gcc", moved), "layout",
                "FAIL a.h: layout: gcc 13.3.0: bit-field struct S b: 3 bits at bit 32, but "
                "all ones sets bits 33 34 35")
    expect_kind("reversed bits", run("gcc", {"subc_bit_0_0": [34], "subc_bit_0_2": [32]}),
                "layout", "FAIL a.h: layout: gcc 13.3.0: bit-field struct S b: 3 bits at bit 32, "
                          "but 1 << 0 sets bits 34")
    expect_kind("the last bit alone", run("gcc", {"subc_bit_1_3": [36]}), "layout")
    expect_kind("no bit", run("gcc", {"subc_bit_1_3": []}), "layout",
                "FAIL a.h: layout: gcc 13.3.0: bit-field struct S m[0].d: 4 bits at bit 34, but "
                "1 << 3 sets no bit")
    expect("bits outside the field", run("gcc", {"subc_ones_0": [0, 31, 32, 33, 34, 35, 60],
                                                 "subc_bit_0_1": [33, 36, 127]}), 0, CLEAN)
    st, out = run("clang", moved)
    expect("Clang alone has it elsewhere", (st, out), 1,
           "DISAGREE a.h: clang 18.1.3: bit-field struct S b: 3 bits at bit 32, but all ones "
           "sets bits 33 34 35", absent=("FAIL ",))
    for family, version in (("gcc", "gcc 13.3.0"), ("clang", "clang 18.1.3")):
        expect_kind(f"{family}: an object missing", run(family, {"subc_bit_0_1": None}), "oracle",
                    f"FAIL a.h: oracle: {version}: bit-field struct S b: no data for subc_bit_0_1 "
                    "in the assembler output")


def case_oracle(c: Case) -> None:
    """The failures of a reference, at each step; none of them is a rejection."""
    rejected = c.file("r.txt", "")
    for family, version in (("gcc", "gcc 13.3.0"), ("clang", "clang 18.1.3")):
        for step in ("alone", "assertions", "objects"):
            for action in ("kill", "fatal", "tool", "quiet"):
                st, out = c.run({"h_a": config(A, **{family: {step: action}})},
                                extra=["--write-rejected", rejected])
                what = f"{family}, {step}: {action}"
                expect_kind(what, (st, out), "oracle",
                            f"nothing written to {rejected}: the run failed")
                check(f"{what}: the compiler is named", f"FAIL a.h: oracle: {version}: " in out,
                      out)
        expect_kind(f"{family}: fails after an error",
                    c.run({"h_a": config(A, **{family: {"alone": "late"}})}), "oracle")
    for action in ("kill", "tool", "quiet", "garbage", "early"):
        expect_kind(f"clang, ast: {action}", c.run({"h_a": config(A, clang={"ast": action})}),
                    "oracle")
    expect_kind("an error with the assertions that is no failed assertion",
                c.run({"h_a": config(A, gcc={"assertions": "stray"})}), "oracle",
                "FAIL a.h: oracle: gcc 13.3.0: with the assertions: subc-assertions:1:1: error: "
                "attempt to use a poisoned name")
    expect_kind("an error in the text, with the assertions",
                c.run({"h_a": config(A, clang={"assertions": "reject"})}), "oracle")
    expect_kind("the assertions not read",
                c.run({"h_a": config(A, gcc={"assertions": "early"})}), "oracle",
                "FAIL a.h: oracle: gcc 13.3.0: it did not get to the end of the assertions")
    expect_kind("malformed assembler output",
                c.run({"h_a": config(A, gcc={"objects": "garbage"})}), "oracle")
    # It is judged before a rejection.
    expect_kind("GCC crashes where Clang rejects",
                c.run({"h_a": config(A, gcc={"alone": "kill"}, clang={"alone": "reject"})}),
                "oracle")
    expect_kind("Clang crashes where GCC rejects",
                c.run({"h_a": config(A, gcc={"alone": "reject"}, clang={"alone": "kill"})}),
                "oracle")


def case_hang(c: Case) -> None:
    """Processes that run out of time. The time is enough for the others on a busy machine."""
    for step in ("alone", "assertions", "objects", "ast"):
        st, out = c.run({"h_a": config(A, clang={step: "hang"})}, extra=["--timeout", "6"])
        expect_kind(f"clang, {step}: hangs", (st, out), "oracle")
        check(f"clang, {step}: says so", "ran out of time (6.0 s)" in out, out)
    st, out = c.run({"h_a": config(A, subc={"do": "hang"})}, extra=["--timeout", "6"])
    expect_kind("subc hangs", (st, out), "refused")


def case_refused(c: Case) -> None:
    """The failures of subc."""
    def run(**own) -> Tuple[int, str]:
        return c.run({"h_a": config(A, subc=own)})

    text = "\n".join(['# 1 "subc-assertions"'] + A["asserts"] + ['# 1 "subc-bit-fields"']
                     + A["objects"]) + "\n"
    expect("subc's output as it is", run(stdout=text), 0, CLEAN)
    expect_kind("subc reports an error",
                run(status=1, stderr="note\n/x/a.h:3:2: error: bad\nmore\n", stdout=""), "refused",
                "FAIL a.h: refused: /x/a.h:3:2: error: bad")
    expect_kind("subc fails silently", run(status=3), "refused",
                "FAIL a.h: refused: exit status 3")
    expect_kind("subc warns", run(stderr="/x/a.h:3:2: warning: hm\n"), "refused",
                "FAIL a.h: refused: /x/a.h:3:2: warning: hm")
    for stderr, more in (("", ""), ("/x/a.h:3:2: error: bad\n", ": /x/a.h:3:2: error: bad")):
        st, out = run(do="kill", stderr=stderr)
        expect_kind(f"subc crashes{more}", (st, out), "refused")
        check(f"subc crashes{more}: says how it ended", re.search(
            f"^FAIL a.h: refused: `.*` was killed by signal 9{re.escape(more)}$", out, re.M)
            is not None, out)
    expect_kind("subc ends with another status after an error",
                run(status=4, stderr="/x/a.h:3:2: error: bad\n"), "refused",
                "FAIL a.h: refused: exit status 4: /x/a.h:3:2: error: bad")
    expect_kind("no marker of the assertions",
                run(stdout=text.replace('# 1 "subc-assertions"\n', "")), "refused",
                'FAIL a.h: refused: its output does not start with # 1 "subc-assertions": its '
                f'first line is {A["asserts"][0]}')
    expect_kind("no marker of the objects",
                run(stdout=text.replace('# 1 "subc-bit-fields"\n', "")), "refused",
                'FAIL a.h: refused: its output has no line # 1 "subc-bit-fields"')
    expect_kind("no output", run(stdout=""), "refused",
                'FAIL a.h: refused: its output does not start with # 1 "subc-assertions": it '
                'is empty')
    for line in ("int x;", '_Static_assert(1, "sizeof struct S");',
                 '_Static_assert(sizeof(struct S) == 4, "sizeof struct R");'):
        expect_kind(f"`{line}` among the assertions",
                    run(stdout=text.replace("\n", f"\n{line}\n", 1)), "refused",
                    f"FAIL a.h: refused: a line of its output is no assertion: {line}")
    for old, new in ((".b = -1", ".a = -1"), ("bit_0_1 =", "bit_0_2 ="),
                     ("const struct S subc_ones_0", "const T subc_ones_0")):
        expect_kind(f"`{new}` for `{old}` in the objects", run(stdout=text.replace(old, new)),
                    "refused")


def case_omitted(c: Case) -> None:
    """What subc's output lacks."""
    def run(asserts: Optional[List[str]] = None, objects: Optional[List[str]] = None):
        return c.run({"h_a": config(A, asserts=A["asserts"] if asserts is None else asserts,
                                    objects=A["objects"] if objects is None else objects)})

    for message in ("sizeof struct S", "_Alignof struct S", "sizeof T", "_Alignof T",
                    "sizeof enum E", "_Alignof enum E", "offsetof struct S a",
                    "offsetof struct S m", "offsetof struct S m[0].c", "offsetof T e", "value C1",
                    "clang: type C1", "clang18: type W1", "clang23: type W1", "clang: type W2"):
        expect_kind(f"no `{message}`", run(dropped(A["asserts"], f'"{message}"')), "omitted",
                    f"FAIL a.h: omitted: no assertion {message}")
    expect_kind("no value for Clang alone", run(dropped(A["asserts"], '"clang: value W2"')),
                "omitted", "FAIL a.h: omitted: no assertion value W2")
    for n, name in ((0, "struct S b"), (1, "struct S m[0].d")):
        kept = [l for l in A["objects"] if f"_{n} =" not in l and f"bit_{n}_" not in l]
        expect_kind(f"no group of {name}", run(objects=kept), "omitted",
                    f"FAIL a.h: omitted: no objects of the bit-field {name}")
    expect_kind("no object of the last value", run(objects=dropped(A["objects"], "bit_1_3 ")),
                "omitted",
                "FAIL a.h: omitted: bit-field struct S m[0].d: no object of its value 1 << 3")
    expect_kind("no object of the first value", run(objects=dropped(A["objects"], "bit_0_0 ")),
                "omitted")
    for width in (2, 4):
        objects = group(0, "struct S", "b", 32, width) + A["objects"][4:]
        expect_kind(f"a width of {width} for 3", run(objects=objects), "omitted",
                    f"FAIL a.h: omitted: bit-field struct S b: subc gives it {width} bits, "
                    "Clang's AST 3")
    expect_kind("nothing at all", run([], []), "omitted")
    # A layout that is wrong as well is the result.
    expect_kind("a refuted assertion and one missing",
                c.run({"h_a": config(A, asserts=dropped(A["asserts"], '"sizeof T"'),
                                     gcc={"refutes": ["_Alignof T"]})}), "layout")
    # Something that the AST does not have is a failure of the check itself.
    expect_kind("an assertion of an unknown type", run(A["asserts"] + size("struct Unknown")),
                "oracle", "FAIL a.h: oracle: clang 18.1.3: subc names what its AST has not: "
                          "sizeof struct Unknown")
    expect_kind("an assertion of an unknown member",
                run(A["asserts"] + [offset("struct S", "zz")]), "oracle")


def case_excused(c: Case) -> None:
    """What nothing can name at the end of the text needs no assertion, if Clang says so."""
    ast = A["ast"] + [typedef("Inc", of("no such record")), typedef("Fn"),
                      record("Proto", [field("p"), bits("q", 2)]), enum("Hidden", ["H1"])]
    unknown = {"sizeof(Inc)": "invalid application of 'sizeof' to an incomplete type 'Inc'",
               "sizeof(Fn)": "invalid application of 'sizeof' to a function type",
               "sizeof(struct Proto)": "invalid application of 'sizeof' to an incomplete type 'x'",
               "offsetof(struct Proto": "offsetof of incomplete type 'struct Proto'",
               "sizeof(enum Hidden)": "invalid application of 'sizeof' to an incomplete type 'x'",
               "(H1)": "use of undeclared identifier 'H1'"}
    expect("incomplete types and names of prototypes",
           c.run({"h_a": config(A, ast=ast, clang={"unknown": unknown})}), 0, CLEAN)
    argv = [l for l in c.compiled("argv").splitlines() if " questions " in l]
    check("the questions: with -pedantic-errors and without -w",
          len(argv) == 1 and "-pedantic-errors" in argv[0] and " -w " not in argv[0],
          "\n".join(argv))
    for state in ('ignored "-Wpointer-arith"', 'ignored "-Weverything"'):
        c.header("a.h", A_H + f"#pragma clang diagnostic {state}\n")
        expect(f"the header leaves {state}",
               c.run({"h_a": config(A, ast=ast, clang={"unknown": unknown})}), 0, CLEAN)
    c.header("a.h", A_H)
    lacking = {"sizeof(Inc)": "no assertion sizeof Inc", "sizeof(Fn)": "no assertion _Alignof Fn",
               "sizeof(struct Proto)": "no assertion sizeof struct Proto",
               "offsetof(struct Proto": "no objects of the bit-field struct Proto q",
               "sizeof(enum Hidden)": "no assertion sizeof enum Hidden",
               "(H1)": "no assertion clang: type H1"}
    for word, line in lacking.items():
        some = {k: v for k, v in unknown.items() if k != word}
        expect_kind(f"Clang can name {word}",
                    c.run({"h_a": config(A, ast=ast, clang={"unknown": some})}), "omitted",
                    f"FAIL a.h: omitted: {line}")
        some[word] = "attempt to use a poisoned identifier"
        expect_kind(f"another error for {word}",
                    c.run({"h_a": config(A, ast=ast, clang={"unknown": some})}), "omitted")
    for action in ("kill", "tool", "early", "quiet"):
        expect_kind(f"the questions: {action}", c.run({"h_a": config(
            A, ast=ast, clang={"unknown": unknown, "questions": action})}), "oracle")


def case_unnameable(c: Case) -> None:
    """The members of records that nothing names are counted."""
    ast = A["ast"] + [record(None, [field("x"), field("y"), bits("z", 2)], "h_a"),
                      {"kind": "VarDecl", "name": "v"}]
    total = "unnameable: 2 members and 1 bit-fields are in records that nothing names"
    expect("records nothing names", c.run({"h_a": config(A, ast=ast)}), 0, CLEAN, total,
           absent=("unnameable in",))
    c.header("b.h", B_H)
    expect("records nothing names, with -v",
           c.run({"h_a": config(A, ast=ast), "h_b": B}, extra=["-v"]), 0, total,
           "unnameable in a.h: x, y, z (bit-field)", absent=("unnameable in b.h",))


def case_nothing(c: Case) -> None:
    """A run that checks nothing fails."""
    c.header("a.h", "int h_e;\n")
    empty = {"asserts": [], "objects": [], "ast": []}
    expect("no assertions at all", c.run({"h_e": empty}), 1, "no assertion was checked",
           "SWEEP: FAILED (no assertion was checked)",
           "parsed: 1 clean, 0 rejected, 0 refused, 0 layout, 0 oracle, 0 omitted, "
           "0 disagreements; 0 assertions, 0 bit-fields")
    expect("assertions for other compilers only",
           c.run({"h_e": {"asserts": [value("K"), typed("K", "clang18: "), typed("K", "clang23: ")],
                          "objects": [], "ast": [enum(None, ["K"])]}}), 0,
           "parsed: 1 clean, 0 rejected, 0 refused, 0 layout, 0 oracle, 0 omitted, "
           "0 disagreements; 2 assertions (1 for other compilers), 0 bit-fields")
    line = f"{X86}\tgcc 13.3.0\ta.h\t{OOPS}\n"
    expect("every header rejected", c.run({"h_e": {**empty, "gcc": {"alone": "reject"}}},
                                          extra=["--rejected", c.file("r.txt", line)]), 1,
           "no header is clean", absent=("FAIL ",))


def totals_line(clean: int = 1, assertions: int = A_ASSERTS, bit_fields: int = 2,
                disagreements: int = 0, unnameable: int = 0, target: str = X86,
                compilers: str = "gcc 13.3.0 + clang 18.1.3") -> str:
    """Return the line of the totals of a run, by default of one of a.h."""
    return (f"{target}\t{compilers}\t*\tclean={clean} assertions={assertions} "
            f"bit-fields={bit_fields} disagreements={disagreements} unnameable={unnameable}\n")


def rejecting(c: Case, *families: str) -> Dict[str, dict]:
    """Add a header r.h that the families reject; return what the fakes say of a.h and r.h."""
    c.header("r.h", "int h_r;\n")
    return {"h_a": A, "h_r": {f: {"alone": "reject"} for f in families}}


def case_rejected(c: Case) -> None:
    """The recorded rejections."""
    both = rejecting(c, "gcc", "clang")
    gcc, clang = (f"{X86}\t{v}\tr.h\t{OOPS}\n" for v in ("gcc 13.3.0", "clang 18.1.3"))
    summary = CLEAN.replace("0 rejected", "1 rejected")

    def run(says: Dict[str, dict], text: str, *extra: str) -> Tuple[int, str]:
        return c.run(says, extra=["--partial", "--rejected", c.file("r.txt", text)] + list(extra))

    expect("rejected and recorded", run(both, "# why\n\n" + gcc + clang), 0, summary,
           absent=("FAIL ",))
    check("rejected: subc does not parse it", c.compiled("subc-parse-h_r.i") == "")
    expect("rejected by GCC alone", run(rejecting(c, "gcc"), gcc), 0, summary)
    says = f"FAIL r.h: rejected, but not recorded: {{}}: {OOPS}"
    hint = (f"no rejection by {{}} for {X86} is recorded: record them with --write-rejected FILE, "
            "and give FILE with --rejected")
    expect("no list", c.run(both), 1, says.format("gcc 13.3.0"), says.format("clang 18.1.3"),
           hint.format("gcc 13.3.0"), hint.format("clang 18.1.3"), summary)
    expect("recorded for one compiler", run(both, clang), 1, says.format("gcc 13.3.0"),
           hint.format("gcc 13.3.0"), absent=("FAIL r.h: rejected, but not recorded: clang",))
    expect("recorded for another version", run(both, gcc.replace("13.3", "13.2") + clang), 1,
           says.format("gcc 13.3.0"))
    expect("recorded for another target",
           run(both, gcc.replace("x86_64", "aarch64") + clang), 1, says.format("gcc 13.3.0"))
    expect("another version's line is not judged",
           run({"h_a": A, "h_r": both["h_r"]}, gcc + clang + gcc.replace("13.3", "14.1").replace(
               "r.h", "gone.h")), 0, summary)
    expect("recorded but accepted", run(both, gcc + clang + gcc.replace("r.h", "a.h", 1)), 1,
           "FAIL a.h: recorded as rejected, but not rejected: gcc 13.3.0")
    expect("recorded for both, rejected by one", run(rejecting(c, "gcc"), gcc + clang), 1,
           "FAIL r.h: recorded as rejected, but not rejected: clang 18.1.3")
    expect("recorded but absent", run(both, gcc + clang + gcc.replace("\tr.h", "\tgone.h")), 1,
           "FAIL gone.h: recorded as rejected, but not rejected: gcc 13.3.0")
    another = f"{X86}\tgcc 13.3.0\tr.h\th.h:3:1: error: unknown type name 'size_t'\n"
    expect("rejected for another reason", run(both, another + clang), 1,
           "FAIL r.h: rejected for another reason than recorded: gcc 13.3.0: "
           f"{OOPS}; recorded: h.h:3:1: error: unknown type name 'size_t'", summary,
           absent=("clang 18.1.3: h.h",))
    for old, new, status in (("h.h:3:1:", "h.h:77:12:", 0), ("h.h:3:1:", "h.h:77:", 0),
                             ("h.h:3:1:", "i.h:3:1:", 1), (" error:", " fatal error:", 1)):
        st, out = run(both, gcc.replace(old, new) + clang)
        expect(f"recorded with `{new}` for `{old}`", (st, out), status, summary)
        check(f"recorded with `{new}` for `{old}`: said to be another reason or not",
              ("for another reason" in out) == bool(status), out)
    expect("recorded and outside the patterns", run(both, gcc + clang, "--glob", "a.h"), 0,
           summary)
    expect("recorded and promised",
           run(both, gcc + clang, "--promised", c.file("p", "r.h\na.h\n")), 1,
           f"FAIL r.h: promised, but rejected: gcc 13.3.0: {OOPS}", summary)
    st, out = run(both, f"{X86} gcc 13.3.0 r.h {OOPS}\n")
    expect("a malformed list", (st, out), 1, "SWEEP: FAILED (bad list of rejections)")
    gone = os.path.join(c.tmp, "none.txt")
    st, out = c.run(both, extra=["--rejected", gone])
    expect("no such list", (st, out), 1, "SWEEP: FAILED (no list of rejections)",
           f"--rejected: cannot read {gone}: No such file or directory; --write-rejected {gone} "
           "records the rejections of a run", absent=("Traceback",))
    # What subc says of a rejected header is not judged, nor is a rejection a failure of subc.
    broken = config(both["h_r"], subc={"status": 1, "stderr": "x\n"})
    expect("rejected, and subc fails", run({"h_a": A, "h_r": broken}, gcc + clang), 0, summary)


def case_write_rejected(c: Case) -> None:
    """Recording the rejections."""
    both = rejecting(c, "gcc", "clang")
    gcc, clang = (f"{X86}\t{v}\tr.h\t{OOPS}\n" for v in ("gcc 13.3.0", "clang 18.1.3"))
    path = os.path.join(c.tmp, "new.txt")
    extra = ["--write-rejected", path]

    def read() -> str:
        with open(path) as f:
            return f.read()

    expect("a list created", c.run(both, extra=extra), 0, absent=("FAIL ",))
    totals = totals_line()
    check("a list created: its lines", read() == clang + gcc + totals, read())
    expect("a list created: the next run", c.run(both, extra=["--rejected", path]), 0)
    others = [gcc.replace("13.3.0", "12.1.0"), gcc.replace("x86_64", "aarch64"),
              "arm64-apple-macos\tapple-clang 21.0.0\tz.h\twhy\n"]
    c.file("new.txt", "# comment\n" + others[2] + gcc.replace("r.h", "old.h") + others[0]
           + others[1])
    expect("a list replaced", c.run(both, extra=extra), 0)
    check("a list replaced: its own lines alone",
          read() == "# comment\n" + "".join(sorted(others + [gcc, clang, totals])), read())
    # A run of some headers keeps the lines of the others, unless they are gone.
    c.header("b.h", B_H)
    kept = "".join(gcc.replace("r.h", h) for h in ("q.h", "sub/p.h"))
    c.header("q.h", "int h_q;\n")
    os.mkdir(os.path.join(c.tmp, "inc", "sub"))
    c.header("sub/p.h", "int h_p;\n")
    c.file("new.txt", kept + gcc.replace("r.h", "b.h") + gcc.replace("r.h", "gone.h") + others[0])
    expect("a list written by a run of some headers",
           c.run({**both, "h_b": B},
                 extra=extra + ["--partial", "--glob", "b.h", "--glob", "r.h"]), 0,
           absent=("FAIL ",))
    check("a list written by a run of some headers: its lines",
          read() == "".join(sorted([others[0], gcc, clang] + kept.splitlines(True))), read())
    for name in ("b.h", "q.h", "sub/p.h"):
        os.remove(os.path.join(c.tmp, "inc", name))
    before = read()
    bad = {"h_a": config(A, gcc={"refutes": ["sizeof T"]}), "h_r": rejecting(c, "gcc")["h_r"]}
    expect("a failed run", c.run(bad, extra=extra), 1,
           f"nothing written to {path}: the run failed",
           absent=("not recorded",))
    check("a failed run: the list is as it was", read() == before, read())
    c.header("d.h", "int h_d;\n#fake subc-token x\n")
    expect("a run that failed before the parse", c.run(rejecting(c, "gcc"), extra=extra), 1,
           f"nothing written to {path}: the run failed")
    check("a run that failed before the parse: the list is as it was", read() == before, read())
    os.remove(os.path.join(c.tmp, "inc", "d.h"))
    expect("a promised header is rejected",
           c.run(both, extra=extra + ["--promised", c.file("p", "r.h\n")]), 1,
           f"nothing written to {path}: the run failed")
    check("a promised header is rejected: the list is as it was", read() == before, read())


def case_totals(c: Case) -> None:
    """The recorded totals."""
    def run(text: str, *extra: str, says: Optional[Dict[str, dict]] = None) -> Tuple[int, str]:
        return c.run(says, extra=["--rejected", c.file("r.txt", text)] + list(extra))

    expect("the totals recorded", run(totals_line()), 0, CLEAN, absent=("totals",))
    for what, line, says in (
            ("clean headers", totals_line(clean=3), "clean 1, fewer than the 3 recorded"),
            ("assertions", totals_line(assertions=99),
             f"assertions {A_ASSERTS}, fewer than the 99 recorded"),
            ("bit-fields", totals_line(bit_fields=3), "bit-fields 2, fewer than the 3 recorded")):
        expect(f"fewer {what}", run(line), 1, f"FAIL totals: {says}", CLEAN,
               "SWEEP: FAILED (totals)", absent=("note totals",))
    for what, line, says in (
            ("clean headers", totals_line(clean=0), "clean 1, more than the 0 recorded"),
            ("assertions", totals_line(assertions=9),
             f"assertions {A_ASSERTS}, more than the 9 recorded"),
            ("bit-fields", totals_line(bit_fields=1), "bit-fields 2, more than the 1 recorded"),
            ("disagreements recorded", totals_line(disagreements=1),
             "disagreements 0, fewer than the 1 recorded")):
        expect(f"more {what}", run(line), 0, f"note totals: {says}", absent=("FAIL",))
    expect("nothing recorded", run("# none\n"), 1,
           f"FAIL totals: not recorded for {X86} and gcc 13.3.0 + clang 18.1.3: record them with "
           "--write-rejected FILE", "SWEEP: FAILED (totals)")
    for what, line in (("another target", totals_line(target="aarch64-linux-gnu")),
                       ("another version", totals_line(compilers="gcc 13.3.0 + clang 19.1.0")),
                       ("one compiler", totals_line(compilers="gcc 13.3.0"))):
        st, out = run(line)
        expect(f"recorded for {what}", (st, out), 1, "SWEEP: FAILED (totals)")
        check(f"recorded for {what}: says so", "FAIL totals: not recorded for " in out, out)
    expect("no list", c.run(), 0, "totals: not judged: there is no --rejected FILE")
    # A run of some of the headers.
    for text in ("", totals_line(clean=1180)):
        expect(f"a partial run, recorded {text!r}", run(text, "--partial"), 0,
               "totals: neither judged nor recorded: the run is --partial",
               absent=("FAIL", "note totals"))
    st, out = c.run(parse=False, extra=["--partial"])
    check("--partial without --parse is an error", st == 2 and "--partial" in out, out)
    # Another header fails as well.
    st, out = run(totals_line(), says={"h_a": config(A, gcc={"refutes": ["sizeof T"]})})
    expect("a header fails", (st, out), 1, "FAIL a.h: layout: gcc 13.3.0: assertion failed: "
           "sizeof T")
    c.header("b.h", B_H)
    says = {"h_a": config(A, clang={"refutes": ["sizeof T"]},
                          ast=A["ast"] + [record(None, [field("x"), bits("z", 2)], "h_a")]),
            "h_b": B}
    st, out = run(totals_line(assertions=A_ASSERTS + 2), says=says)
    expect("more disagreements and unnameable members", (st, out), 1,
           "FAIL totals: disagreements 1, more than the 0 recorded",
           "FAIL totals: unnameable 2, more than the 0 recorded", "SWEEP: FAILED (totals)")
    st, out = run(totals_line(clean=2, assertions=A_ASSERTS + 2),
                  says={"h_a": config(A, gcc={"refutes": ["sizeof T"]}), "h_b": B})
    expect("a header and the totals", (st, out), 1,
           "FAIL totals: clean 1, fewer than the 2 recorded", "SWEEP: FAILED (1 headers, totals)")
    # Written: in the place of those of the same target and compilers.
    others = [totals_line(target="aarch64-linux-gnu"), totals_line(compilers="gcc 13.3.0")]
    path = c.file("new.txt", others[0] + totals_line(clean=1180) + others[1])

    def written() -> str:
        with open(path) as f:
            return f.read()

    before = written()
    expect("the totals of a partial run", c.run({**says}, extra=[
        "--partial", "--write-rejected", path]), 0)
    check("the totals of a partial run: not written", sorted(written().splitlines())
          == sorted(before.splitlines()), written())
    new = totals_line(assertions=A_ASSERTS + 2, disagreements=1, unnameable=2)
    expect("the totals written", c.run(says, extra=["--write-rejected", path]), 0,
           "note totals: written though worse than those recorded: "
           + totals_line(clean=1180).split("\t")[3].strip() + " -> " + new.split("\t")[3].strip())
    check("the totals written: the lines", written() == "".join(sorted(others + [new])), written())
    for what, old in (("the same", new), ("fewer", totals_line(
            clean=0, assertions=1, bit_fields=1, disagreements=2, unnameable=3))):
        c.file("new.txt", old)
        expect(f"the totals written in the place of {what}",
               c.run(says, extra=["--write-rejected", path]), 0, absent=("totals",))
    for line in (totals_line().replace("clean=1 ", ""), totals_line().replace("clean=1", "clean=x"),
                 totals_line().replace("clean=1", "cleaner=1"),
                 totals_line().replace("unnameable=0", "unnameable=0 unnameable=0")):
        expect(f"malformed: {line.split(chr(9))[3].strip()}", run(line), 1,
               "SWEEP: FAILED (bad list of rejections)", absent=("Traceback",))
    # With one compiler, whose rejections have the same second field.
    os.remove(os.path.join(c.tmp, "inc", "b.h"))
    apple = {"subc": MACOS, "cc": MACOS + APPLE, "parse_cc": []}
    line = totals_line(target="arm64-apple-macos", compilers="apple-clang 21.0.0")
    path = c.file("mac.txt", "")
    expect("one compiler: written", c.run(extra=["--write-rejected", path], **apple), 0)
    check("one compiler: the line", written() == line, written())
    expect("one compiler: judged", c.run(extra=["--rejected", path], **apple), 0,
           absent=("FAIL", "totals"))


def case_own_assertion(c: Case) -> None:
    """A `_Static_assert` of the header's own that fails is a rejection."""
    c.header("r.h", "int h_r;\n")
    line = f'{X86}\tgcc 13.3.0\tr.h\th.h:3:1: error: static assertion failed: "its own"\n'
    st, out = c.run({"h_a": A, "h_r": {"gcc": {"alone": "assert"}}},
                    extra=["--partial", "--rejected", c.file("r.txt", line)])
    expect("a failed assertion of the header", (st, out), 0,
           CLEAN.replace("0 rejected", "1 rejected"))


def case_compilers(c: Case) -> None:
    """The choice of the reference compilers."""
    def stops(what: str, result: Tuple[int, str], reason: str, *texts: str) -> None:
        """Check that the run stopped before the first header."""
        expect(what, result, 1, f"SWEEP: FAILED ({reason})", absent=("same:", "parsed:"))
        for text in texts:
            check(f"{what}: says {text!r}", text in result[1], result[1])
        check(f"{what}: nothing compiled", c.compiled("argv") == "", c.compiled("argv"))

    stops("GCC alone for Linux", c.run(parse_cc=[]), "no reference compiler",
          f"--parse needs GCC and Clang for {X86}: there is no Clang; give its command with "
          "--parse-cc")
    stops("Clang alone for Linux", c.run(cc=LINUX + CLANG, parse_cc=[]), "no reference compiler",
          "there is no GCC")
    stops("GCC for a macOS target", c.run(subc=MACOS, cc=MACOS + GCC, parse_cc=[]),
          "no reference compiler", "--parse needs Clang for arm64-apple-macos")
    stops("a reference for another target", c.run(parse_cc=[ARM_LINUX + CLANG]),
          "wrong reference compiler", f"is for aarch64-linux-gnu, not for subc's target {X86}")
    stops("--cc for another target", c.run(subc=ARM_LINUX, parse_cc=[ARM_LINUX + CLANG]),
          "wrong reference compiler", f"is for {X86}, not for subc's target aarch64-linux-gnu")
    stops("two Clangs", c.run(parse_cc=[LINUX + CLANG, LINUX + CLANG]),
          "too many reference compilers", "is a second clang")
    stops("no compiler", c.run(parse_cc=[LINUX]), "no reference compiler",
          "is no GCC nor Clang for a target of subc")
    stops("subc for no target", c.run(subc="#define __x86_64__ 1\n"), "no target")
    expect("both given with --parse-cc",
           c.run(cc=LINUX + CLANG, parse_cc=[LINUX + CLANG, LINUX + GCC]), 0, CLEAN)


def case_float_keywords(c: Case) -> None:
    """The names that are keywords to GCC."""
    c.header("a.h", "int h_f;\ntypedef float _Float32;\ntypedef _Float32 F;\n"
                    "extern _Float64 g;\nconst char *s = \"_Float32\";\nextern _Float16 h;\n")
    says = {"h_f": {"asserts": size("_Float32") + size("F"), "objects": [],
                    "ast": [typedef("_Float32"), typedef("F")]}}
    expect("_Float32 declared", c.run(says), 0,
           "parsed: 1 clean, 0 rejected, 0 refused, 0 layout, 0 oracle, 0 omitted, "
           "0 disagreements; 4 assertions, 0 bit-fields")
    gcc, clang = (c.compiled(f"{f}-assertions-h_f.i") for f in ("gcc", "clang"))
    for line in ("typedef float subc_renamed_Float32;", "typedef subc_renamed_Float32 F;",
                 "extern _Float64 g;", 'const char *s = "_Float32";', "extern _Float16 h;",
                 '_Static_assert(sizeof(subc_renamed_Float32) == 4, "sizeof _Float32");'):
        check(f"GCC gets `{line}`", line in gcc, gcc)
    check("GCC gets the text alone renamed",
          "typedef float subc_renamed_Float32;" in c.compiled("gcc-alone-h_f.i"))
    check("Clang gets everything unchanged",
          "subc_renamed" not in clang + c.compiled("clang-alone-h_f.i")
          + c.compiled("clang-ast-h_f.i") and "typedef float _Float32;" in clang, clang)
    # Where the text does not declare it, it is GCC's keyword.
    declared = sweep_parse.declared_keywords
    for text, names in (
            ("typedef float _Float32;", {"_Float32"}),
            ("typedef double _Float32x, _Float64;", {"_Float32x", "_Float64"}),
            ("typedef float x, _Float32;", {"_Float32"}),
            ("typedef __float128 _Float128 __attribute__((x));", {"_Float128"}),
            ("typedef float (*_Float32)(int);", {"_Float32"}),
            ("typedef struct { _Float64 a; } _Float64x;", {"_Float64x"}),
            ("typedef float _Float16;", set()),
            ("typedef _Float32 F;", set()), ("typedef const _Float32 *F;", set()),
            ("typedef int F(_Float32);", set()), ("typedef int F(int, _Float64);", set()),
            ("typedef struct { _Float32 a; } S;", set()), ("typedef int I; _Float32 x;", set()),
            ('const char *s = "typedef float _Float32;";', set()),
            ("extern _Float32 f(_Float32);", set())):
        check(f"declared by `{text}`", declared(text) == names, repr(declared(text)))
    check("not renamed inside another name or a literal",
          sweep_parse.rename("a_Float32 _Float32x _Float32 '_Float32' \"\\\"_Float32\"",
                             {"_Float32"})
          == "a_Float32 _Float32x subc_renamed_Float32 '_Float32' \"\\\"_Float32\"")


def case_keep(c: Case) -> None:
    """--keep has the files of a header that fails."""
    kept = os.path.join(c.tmp, "keep")
    c.run({"h_a": config(A, gcc={"refutes": ["sizeof T"]})}, extra=["--keep", kept])
    found = os.path.join(kept, "0-a.h.parse")
    check("--keep: the files of a header that fails", os.path.isdir(found)
          and {"gcc-assertions.i", "gcc-objects.i", "subc.txt"} <= set(os.listdir(found)),
          repr(os.listdir(kept)) if os.path.isdir(kept) else "no directory")


def case_inventory(c: Case) -> None:
    """The inventory of an AST: what reaches the members."""
    text = b"int h_a;\nu1 u2 u3 u4 u5 u6 u7 u8 u9\n"

    def record_at(word: str, members: List[dict], name: Optional[str] = None) -> dict:
        node = record(name, members, word)
        del node["at"]
        return {**node, "loc": {"offset": text.index(word.encode())}}

    def unnamed(word: str) -> str:
        return f"struct (unnamed struct at x(y).h:2:{text.index(word.encode()) - 8})"

    ast = [
        record_at("u1", [field("a1")]), typedef("Arr", array(of("u1"))),
        record_at("u2", [field("a2"), bits("b2", 1)]), typedef("Ptr", {
            "kind": "PointerType", "inner": [of("u2")]}),
        record_at("u3", [
            record_at("u4", [record_at("u5", [field("deep")]), field(None, unnamed("u5")),
                             field("a4")]),
            field(None, unnamed("u4").replace("unnamed", "anonymous")),
            record_at("u6", [field("a6"), bits("b6", 5)]),
            field("p", unnamed("u6")), field("q", unnamed("u6")),
            field("arr", "const Arr[3]"),
            record_at("u7", [field("a7")]), field("ptr", unnamed("u7") + " *"),
            record_at("u8", [field("a8")]), field("grid", "volatile " + unnamed("u8") + "[2][3]"),
            {**field("typeof", "typeof(x)"), "type": {
                "qualType": "typeof(x)", "desugaredQualType": "struct R::(unnamed at t:2:4)"}},
        ], "R"),
        typedef("First", {"kind": "TypedefType", "inner": [of("u9")]}),
    ]
    ast.insert(0, record_at("u9", [field("a9")]))
    inv = sweep_inventory.Inventory(json.dumps({"inner": ast}), text)
    places = {" ".join(p) for p in inv.places.values()}
    wanted = {"struct R deep", "struct R a4", "struct R p", "struct R q", "struct R p.a6",
              "struct R p.b6", "struct R arr", "struct R arr[0][0].a1", "struct R ptr",
              "struct R grid", "struct R grid[0][0].a8", "struct R typeof", "First a9",
              "struct R typeof.a2", "struct R typeof.b2"}
    check("inventory: the members and what names them", places == wanted,
          f"{sorted(places - wanted)}\n{sorted(wanted - places)}")
    check("inventory: those that nothing names", inv.unnameable() == (["a7"], []),
          repr(inv.unnameable()))
    # Any path to the member will do.
    for path, name in (("q.a6", "a6"), ("p.a6", "a6"), ("arr[0][0].a1", "a1")):
        found = [f.name for f in inv.find("struct R", path)]
        check(f"inventory: {path} is {name}", found == [name], repr(found))
    # Two structures with one tag, one of them of a prototype: a member of either is known.
    two = [record("P", [field("x")]), {**record("P", [field("y")]), "id": "other"}]
    inv = sweep_inventory.Inventory(json.dumps({"inner": two}), text)
    missing, wrong, unknown = inv.compare(["sizeof struct P", "_Alignof struct P",
                                           "offsetof struct P x"], [])
    check("inventory: two definitions of a tag",
          [m.text for m in missing] == ["no assertion offsetof struct P y"]
          and not wrong and not unknown, repr([m.text for m in missing]))
    for what, nodes in (("no width", [record("S", [{**bits("b", 1), "inner": []}])]),
                        ("no record at a place", [record("S", [field("m", unnamed("u1"))])]),
                        ("no type of an anonymous member", [record("S", [field(None, "?")])])):
        try:
            sweep_inventory.Inventory(json.dumps({"inner": nodes}), text)
            check(f"inventory: {what} is an error", False)
        except sweep_inventory.InventoryError:
            check(f"inventory: {what} is an error", True)
    # The lines of a text get numbers of their own, and keep being a system header's.
    text = sweep_inventory.renumbered('# 1 "/a \\"b.h" 1 3 4\nint x;\n# 7 "c.h" 2\ny\n# 9\nz')
    check("inventory: the text renumbered",
          text == '# 2 "text" 3\nint x;\n# 4 "text"\ny\n\nz', text)


CASES = [
    ("clean", case_clean),
    ("apple", case_apple),
    ("no_parse", case_no_parse),
    ("only_same", case_only_same),
    ("layout", case_layout),
    ("bits", case_bits),
    ("oracle", case_oracle),
    ("hang", case_hang),
    ("refused", case_refused),
    ("omitted", case_omitted),
    ("excused", case_excused),
    ("unnameable", case_unnameable),
    ("nothing", case_nothing),
    ("rejected", case_rejected),
    ("write_rejected", case_write_rejected),
    ("totals", case_totals),
    ("own_assertion", case_own_assertion),
    ("compilers", case_compilers),
    ("float_keywords", case_float_keywords),
    ("keep", case_keep),
    ("inventory", case_inventory),
]


def main(argv: List[str]) -> int:
    """Run the cases whose names contain the pattern given, or all of them."""
    pattern = argv[0] if argv else ""

    def run_case(fn) -> None:
        """Run a case in a directory of its own."""
        with tempfile.TemporaryDirectory(prefix="sweep-parse-test-") as tmp:
            fn(Case(tmp))

    # They mostly wait for the script.
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 1) as pool:
        list(pool.map(run_case, [fn for name, fn in CASES if pattern in name]))
    if FAILED:
        print(f"{len(FAILED)} checks failed")
        return 1
    print("all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
