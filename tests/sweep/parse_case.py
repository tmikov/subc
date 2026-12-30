"""
parse_case.py - what the tests of the --parse mode of utils/sweep-system-headers.py share.

subc and the reference compilers are played by tests/sweep/fake_pp.py, so no compiler is needed.
Each case builds a tree of headers in a temporary directory and says, in the JSON file that the
fakes read, what subc writes for each header, what Clang's AST of it is and what each compiler
does with it; then it runs the script and checks its status and what it printed. Here are the
lines of subc's output and the nodes of the AST that the cases are made of, the headers that they
use, and what runs and checks a case.

Used by test_sweep_parse.py and test_sweep_inventory.py; not a program.
"""

import copy
import json
import os
import shlex
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from typing import Callable, Dict, List, Optional, Tuple

sys.dont_write_bytecode = True
os.environ["PYTHONDONTWRITEBYTECODE"] = "1"

HERE = os.path.dirname(os.path.abspath(__file__))
UTILS = os.path.join(os.path.dirname(os.path.dirname(HERE)), "utils")
SCRIPT = os.path.join(UTILS, "sweep-system-headers.py")
FAKE = os.path.join(HERE, "fake_pp.py")
sys.path.append(UTILS)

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
NO_C23 = "#define FAKE_NO_C23 1\n"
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


def is_type(what: str, ty: str, message: str) -> str:
    """Return the assertion that what, a type in C, is the type ty."""
    return f'_Static_assert(__builtin_types_compatible_p({what}, {ty}), "type {message}");'


def named(name: str, ty: str) -> str:
    """Return the assertion on the type that a typedef name stands for."""
    return is_type(name, ty, name)


def member(name: str, path: str, ty: str = "int", declared: str = "",
           inner: str = "") -> List[str]:
    """Return the assertions on the offset and the type of a member; if name is not a type, of the
    member inner of the type declared."""
    what, inner = declared or name, inner or path
    return [f'_Static_assert(__builtin_offsetof({what}, {inner}) == 0, "offsetof {name} {path}");',
            is_type(f"__typeof__((({what} *)0)->{inner})", ty, f"{name} {path}")]


def again(name: str, ty: str) -> str:
    """Return the declaration of an object or a function once more."""
    return f"extern __typeof__({ty}) {name}; /* type {name} */"


def whole(line: str, ty: str) -> str:
    """Return an assertion on a declared type with the whole type, ty, in the comment."""
    return line.replace(" */", f": {ty} */") if line.endswith(" */") else f"{line} /* {ty} */"


def there(name: str, ty: str) -> str:
    """Return the assertion on a typedef name whose type ty cannot be written."""
    return (f'_Static_assert(__builtin_types_compatible_p({name}, {name}), "name {name}"); '
            f"/* {ty} */")


def there_again(name: str, ty: str) -> str:
    """Return the declaration once more of an object or a function whose type ty cannot be
    written."""
    return f"extern __typeof__({name}) {name}; /* name {name}: {ty} */"


def signed(name: str, mark: str = "") -> str:
    """Return the assertion on the signedness of an enumeration."""
    return f'_Static_assert((({name})-1 < 0) == 0, "{mark}signedness {name}");'


def value(name: str, mark: str = "") -> str:
    """Return the assertion on the value of an enumeration constant."""
    return (f'_Static_assert((unsigned long long)({name}) == 0x1ULL && (({name}) <= 0) == 0, '
            f'"{mark}value {name}");')


def typed(name: str, mark: str = "") -> str:
    """Return an assertion on the type of an enumeration constant."""
    return f'_Static_assert(_Generic({name}, int: 1, default: 0), "{mark}type {name}");'


def group(n: int, ty: str, path: str, at: int, width: int, declared: str = "",
          designator: str = "", of: str = ": int") -> List[str]:
    """Return the objects of a bit-field, of the type declared if that is not ty; of is the type of
    the bit-field in the comment."""
    start, end = f"const {declared or ty} subc_", f" = {{.{designator or path} = "
    return ([f"{start}ones_{n}{end}-1}}; /* {at} {width} {ty} {path}{of} */"]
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


def declared(kind: str, name: str, ty: str, *attributes: str, **more) -> dict:
    """Return the node of an object (kind Var) or a function (Function) with the attributes."""
    return {"kind": f"{kind}Decl", "name": name, "type": {"qualType": ty},
            "inner": [{"kind": f"{a}Attr"} for a in attributes], **more}


def typedef(name: str, ty: Optional[dict] = None, text: str = "int") -> dict:
    """Return the node of a typedef name of the type with the node ty, spelled as text."""
    return {"kind": "TypedefDecl", "name": name, "type": {"qualType": text},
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
    "asserts": size("struct S") + member("struct S", "a") + [offset("struct S", "m")]
    + member("struct S", "m[0].c") + size("T") + [there("T", "struct (unnamed)")] + member("T", "e")
    + size("enum E") + [signed("enum E"), value("C1"), typed("C1")]
    + [value("W1"), typed("W1", "c23: "), value("W2", "clang: "), typed("W2", "clang: ")],
    "objects": group(0, "struct S", "b", 32, 3)
    + group(1, "struct S", "m[0].d", 34, 4, "__typeof__(((struct S *)0)->m[0])", "d"),
    "ast": [
        {"kind": "TypedefDecl", "isImplicit": True, "name": "__int128_t"},
        record("S", [field("a"), bits("b", 3),
                     record(None, [field("c"), bits(None, 2), bits("d", 4)], "u1"),
                     field("m", "struct (unnamed struct at @u1@)[2]")]),
        record(None, [field("e")], "u2"), typedef("T", of("u2"), "struct T"),
        enum("E", ["C1"]), enum(None, ["W1", "W2"]),
        {"kind": "FunctionDecl", "name": "f", "isImplicit": True,
         "inner": [record("Local", [field("l")])]}],
}
A_ASSERTS = len(A["asserts"])
CLEAN = ("parsed: 1 clean, 0 rejected, 0 refused, 0 layout, 0 oracle, 0 omitted, "
         f"0 disagreements; {A_ASSERTS} assertions, 2 bit-fields")
# A header with one constant, clean everywhere, and what the fakes say of it.
B_H = "int h_b;\nenum { K };\n"
B = {"asserts": [value("K"), typed("K")], "objects": [], "ast": [enum(None, ["K"])]}
# A header with declared types and with structures that only `__typeof__` names, and what the
# fakes say of it.
D_H = """int h_d;
typedef long L;
typedef struct /*u1*/ { unsigned b : 3; L k; } Arr[2];
typedef struct /*u2*/ { int p; } *Ptr;
static const struct /*u3*/ { int id; } table[1];
extern _Thread_local L object;
int function(L, va_list);
void over(int) __attribute__((overloadable));
int hidden(struct /*u4*/ *);
struct R { L *n; };
"""
ELEMENT = "__typeof__((*(Arr *)0)[0])"
VA_LIST = "__typeof__((*(__builtin_va_list *)0)[0]) *"
D = {
    "asserts": size("L") + [named("L", "long")]
    + size("Arr") + [there("Arr", "struct (unnamed)[2]")]
    + size("Ptr") + [there("Ptr", "struct (unnamed) *"),
                     there_again("table", "const struct (unnamed)[1]"),
                     "extern _Thread_local __typeof__(L) object; /* type object */",
                     again("function", f"int (L, {VA_LIST})"),
                     there_again("hidden", "int (struct (unnamed) *)")]
    + size("struct R") + member("struct R", "n", "L *")
    + member("Arr", "[0].k", "L", ELEMENT, "k") + member("Ptr", "*.p", "int", "__typeof__(*(Ptr)0)",
                                                       "p")
    + member("table", "[0].id", "int", "__typeof__(table[0])", "id"),
    "objects": group(0, "Arr", "[0].b", 0, 3, ELEMENT, "b", ": unsigned int"),
    "ast": [
        typedef("L", text="long"),
        record(None, [{**bits("b", 3), "type": {"qualType": "unsigned int"}}, field("k", "L")],
               "u1"),
        typedef("Arr", array(of("u1")), "struct (unnamed struct at @u1@)[2]"),
        record(None, [field("p")], "u2"),
        typedef("Ptr", {"kind": "PointerType", "inner": [of("u2")]},
                "struct (unnamed struct at @u2@) *"),
        record(None, [field("id")], "u3"),
        declared("Var", "table", "const struct (unnamed struct at @u3@)[1]"),
        declared("Var", "object", "L", tls="static"),
        declared("Function", "function", "int (L, struct __va_list_tag *)"),
        declared("Function", "over", "void (int)", "Overloadable"),
        declared("Function", "hidden", "int (struct (unnamed struct at @u4@) *)"),
        record("R", [field("n", "L *")])],
}
D_ASSERTS = len(D["asserts"])
D_CLEAN = ("parsed: 1 clean, 0 rejected, 0 refused, 0 layout, 0 oracle, 0 omitted, "
           f"0 disagreements; {D_ASSERTS} assertions, 1 bit-fields")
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
        self.default_dir = ""  # of the fakes, if not empty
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
        default = [f"--fake-default-dir={self.default_dir}"] if self.default_dir else []
        return shlex.join([sys.executable, "-B", FAKE, f"--fake-mode={mode}", *default,
                           "--fake-std=" + self.file(f"{name}.std", STD),
                           "--fake-target=" + self.file(f"{name}.target", macros)])

    def subc(self, macros: str) -> str:
        """Write the program that plays subc and return its path."""
        path = self.file("subc", f"#!/bin/sh\nexec {self.fake('subc', 'subc', macros)} \"$@\"\n")
        os.chmod(path, 0o755)
        return path

    def run(self, headers: Optional[Dict[str, dict]] = None, extra: Optional[List[str]] = None,
            subc: str = LINUX, cc: str = LINUX + GCC,
            parse_cc: Optional[List[str]] = None, parse: bool = True,
            native: bool = False) -> Tuple[int, str]:
        """Run the script; headers says what the fakes do with each. With native, it runs subc
        with --native: the directory of the headers is then a default one of the fakes. Return its
        status and its output."""
        ccs = [LINUX + CLANG] if parse_cc is None else parse_cc
        inc = os.path.join(self.tmp, "inc")
        self.default_dir = inc if native else ""
        args = ["--subc", self.subc(subc), "--cc", self.fake("cc", "ref", cc), "--jobs", "2"]
        args += ["--native"] if native else ["--predef-from-subc", "--dir", inc]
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


def run_cases(cases: List[Tuple[str, Callable[[Case], None]]], argv: List[str]) -> int:
    """Run the cases, pairs of a name and a function, whose names contain the pattern in argv, or
    all of them. Return the exit status of the test."""
    pattern = argv[0] if argv else ""

    def run_case(fn) -> None:
        """Run a case in a directory of its own."""
        with tempfile.TemporaryDirectory(prefix="sweep-parse-test-") as tmp:
            fn(Case(tmp))

    # They mostly wait for the script.
    with ThreadPoolExecutor(max_workers=os.cpu_count() or 1) as pool:
        list(pool.map(run_case, [fn for name, fn in cases if pattern in name]))
    if FAILED:
        print(f"{len(FAILED)} checks failed")
        return 1
    print("all checks passed")
    return 0
