#!/usr/bin/env python3
"""
test_sweep_inventory.py - tests of what the --parse mode of utils/sweep-system-headers.py wants
from subc's output: utils/sweep_inventory.py, and the forms of the assertions that
utils/reference_compilers.py knows. parse_case.py says how a case works.

Usage: test_sweep_inventory.py [PATTERN]   (runs the cases whose names contain PATTERN)
"""

import json
import re
import sys
from typing import List, Optional, Tuple

import parse_case
from parse_case import (A, A_ASSERTS, A_H, B, B_H, CLEAN, Case, D, D_CLEAN, D_H, ELEMENT, VA_LIST,
                        again, array, bits, check, config, declared, dropped, enum, expect,
                        expect_kind, field, group, member, named, of, offset, record, signed, size,
                        there, there_again, typed, typedef, value, whole)

import reference_compilers
import sweep_inventory


def case_omitted(c: Case) -> None:
    """What subc's output lacks."""
    def run(asserts: Optional[List[str]] = None, objects: Optional[List[str]] = None):
        return c.run({"h_a": config(A, asserts=A["asserts"] if asserts is None else asserts,
                                    objects=A["objects"] if objects is None else objects)})

    for message in ("sizeof struct S", "_Alignof struct S", "sizeof T", "_Alignof T",
                    "sizeof enum E", "_Alignof enum E", "signedness enum E",
                    "type struct S a", "type struct S m[0].c", "type T e", "offsetof struct S a",
                    "offsetof struct S m", "offsetof struct S m[0].c", "offsetof T e", "value C1",
                    "type C1", "name T"):
        expect_kind(f"no `{message}`", run(dropped(A["asserts"], f'"{message}"')), "omitted",
                    f"FAIL a.h: omitted: no assertion {message}")
    expect_kind("no value for Clang alone", run(dropped(A["asserts"], '"clang: value W2"')),
                "omitted", "FAIL a.h: omitted: no assertion value W2")
    marked = [a.replace('"signedness', '"clang: signedness') for a in A["asserts"]]
    expect("the signedness for Clang alone", run(marked), 0, CLEAN)
    for mark, name in (("c23: ", "W1"), ("clang: ", "W2")):
        expect_kind(f"no type for some compilers alone: {name}",
                    run(dropped(A["asserts"], f'"{mark}type {name}"')),
                    "omitted", f"FAIL a.h: omitted: no assertion type {name}")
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
    ast = A["ast"] + [typedef("Inc", text="struct I"), typedef("Fn"),
                      record("Proto", [field("p"), bits("q", 2)]), enum("Hidden", ["H1"]),
                      declared("Function", "uses", "void (struct Proto *)"),
                      typedef("Fp", text="void (*)(struct Proto *)"),
                      enum("Wrap", ["X1", "X2"])]
    asserts = A["asserts"] + [named("Inc", "struct I"), named("Fn", "int"),
                              there_again("uses", "void (struct Proto *)")] + size("Fp") \
        + [there("Fp", "void (*)(struct Proto *)")] + size("enum Wrap") \
        + [value("X1"), typed("X1"), value("X2"), typed("X2")]
    clean = CLEAN.replace(f"{A_ASSERTS} assertions", f"{A_ASSERTS + 12} assertions")
    unknown = {"sizeof(Inc)": "invalid application of 'sizeof' to an incomplete type 'Inc'",
               "sizeof(Fn)": "invalid application of 'sizeof' to a function type",
               "sizeof(struct Proto)": "invalid application of 'sizeof' to an incomplete type 'x'",
               "offsetof(struct Proto": "offsetof of incomplete type 'struct Proto'",
               "sizeof(enum Hidden)": "invalid application of 'sizeof' to an incomplete type 'x'",
               "(((struct Proto *)0)->p)": "incomplete definition of type 'struct Proto'",
               "(void (struct Proto *)) uses;": "conflicting types for 'uses'",
               "(Fp, void (*)(struct Proto *))": "static assertion failed due to requirement",
               "sizeof(enum Wrap) >= 0 && (X2) > (X1)": "static assertion failed",
               "(H1)": "use of undeclared identifier 'H1'"}

    all_asserts = asserts

    def run(errors: dict, **changes):
        return c.run({"h_a": config(A, asserts=asserts, ast=ast,
                                    clang={"unknown": errors, **changes})})

    expect("incomplete types and names of prototypes", run(unknown), 0, clean)
    argv = [l for l in c.compiled("argv").splitlines() if " questions " in l]
    check("the questions: with -pedantic-errors and without -w",
          len(argv) == 1 and "-pedantic-errors" in argv[0] and " -w " not in argv[0],
          "\n".join(argv))
    for state in ('ignored "-Wpointer-arith"', 'ignored "-Weverything"'):
        c.header("a.h", A_H + f"#pragma clang diagnostic {state}\n")
        expect(f"the header leaves {state}", run(unknown), 0, clean)
    c.header("a.h", A_H)
    lacking = {"sizeof(Inc)": "no assertion sizeof Inc", "sizeof(Fn)": "no assertion _Alignof Fn",
               "sizeof(struct Proto)": "no assertion sizeof struct Proto",
               "offsetof(struct Proto": "no objects of the bit-field struct Proto q",
               "sizeof(enum Hidden)": "no assertion sizeof enum Hidden",
               "(((struct Proto *)0)->p)": "no assertion type struct Proto p",
               "(void (struct Proto *)) uses;": "no assertion type uses",
               "(Fp, void (*)(struct Proto *))": "no assertion type Fp",
               "sizeof(enum Wrap) >= 0 && (X2) > (X1)": "no assertion signedness enum Wrap",
               "(H1)": "no assertion type H1"}
    for word, line in lacking.items():
        some = {k: v for k, v in unknown.items() if k != word}
        expect_kind(f"Clang can name {word}", run(some), "omitted",
                    f"FAIL a.h: omitted: {line}")
        some[word] = "attempt to use a poisoned identifier"
        expect_kind(f"another error for {word}", run(some), "omitted")
    # Nothing excuses a name of file scope that is not there at all.
    for name in ("Fp", "uses"):
        asserts = [l for l in all_asserts if f"name {name}" not in l]
        expect_kind(f"no line for {name}", run(unknown), "omitted",
                    f"FAIL a.h: omitted: no assertion type {name}")
    asserts = all_asserts
    for action in ("kill", "tool", "early", "quiet"):
        expect_kind(f"the questions: {action}", run(unknown, questions=action), "oracle")


def case_types(c: Case) -> None:
    """The declared types, and the structures that only `__typeof__` names."""
    c.header("a.h", D_H)

    def run(**changes) -> Tuple[int, str]:
        return c.run({"h_d": config(D, **changes)})

    expect("declared types", run(), 0, D_CLEAN, absent=("unnameable",))
    for message in ("type L", "type object", "type function", "type struct R n",
                    "offsetof Arr [0].k", "type Arr [0].k", "offsetof Ptr *.p", "type Ptr *.p",
                    "offsetof table [0].id", "type table [0].id", "name Arr", "name table",
                    "name hidden"):
        mark = f"/* {message} */" if message in ("type object", "type function") else \
            f"/* {message}:" if message in ("name table", "name hidden") else f'"{message}"'
        expect_kind(f"no `{message}`", run(asserts=dropped(D["asserts"], mark)), "omitted",
                    f"FAIL a.h: omitted: no assertion {message}")
        expect_kind(f"GCC refutes `{message}`", run(gcc={"refutes": [message]}), "layout",
                    f"FAIL a.h: layout: gcc 13.3.0: assertion failed: {message}")
        expect(f"Clang alone refutes `{message}`", run(clang={"refutes": [message]}), 1,
               f"DISAGREE a.h: clang 18.1.3: assertion failed: {message}", absent=("FAIL a.h",))
    expect_kind("no objects of a bit-field of an array's element", run(objects=[]), "omitted",
                "FAIL a.h: omitted: no objects of the bit-field Arr [0].b")
    # A type that a compiler takes for the declared one, since the two are compatible.
    expect_kind("a bit-field of another type",
                run(objects=group(0, "Arr", "[0].b", 0, 3, ELEMENT, "b", ": int")), "layout",
                "FAIL a.h: layout: bit-field Arr [0].b: int, but Clang's AST has unsigned int")
    for right, wrong, says in (
            (again("function", f"int (L, {VA_LIST})"), again("function", "int ()"),
             f"type function: int (), but Clang's AST has int (L, {VA_LIST})"),
            ("__typeof__(L) object", "__typeof__(long) object",
             "type object: long, but Clang's AST has L"),
            ("(L, long)", "(L, signed)", "type L: signed, but Clang's AST has long"),
            (", L *)", ", L[])", "type struct R n: L[], but Clang's AST has L *"),
            ("->k), L)", "->k), long)", "type Arr [0].k: long, but Clang's AST has L"),
            ("name table: const struct (unnamed)[1]", "name table: struct (unnamed)[1]",
             "name table: struct (unnamed)[1], but Clang's AST has const struct (unnamed)[1]"),
            ("/* struct (unnamed) * */", "/* struct (unnamed) */",
             "name Ptr: struct (unnamed), but Clang's AST has struct (unnamed) *"),
            ("(struct (unnamed) *)", "(union (unnamed) *)", "name hidden: int (union (unnamed) *), "
             "but Clang's AST has int (struct (unnamed) *)")):
        asserts = [l.replace(right, wrong) for l in D["asserts"]]
        expect_kind(f"a compatible type: {says}", run(asserts=asserts), "layout",
                    f"FAIL a.h: layout: {says}")
    # Only a function that Clang knows has a type of its own there.
    line = again("copy", "Size (void *restrict, const void *restrict, Size)")
    own = "unsigned long (void *, const void *, unsigned long)"
    size_type = typedef("Size", text="unsigned long")
    for what, ty, attributes, kind in (("the builtin's type", own, ["Builtin"], ""),
                                       ("another function's", own, [], "layout"),
                                       ("a wrong type", own.replace("const ", ""), ["Builtin"],
                                        "layout")):
        result = run(asserts=D["asserts"] + size("Size") + [named("Size", "unsigned long"), line],
                     ast=D["ast"] + [size_type, declared("Function", "copy", ty, *attributes)])
        if kind:
            expect_kind(what, result, kind)
        else:
            expect(what, result, 0)
    # A type that the AST does not tell is not taken for the one that subc wrote.
    line = again("behind", "int ()")
    expect_kind("a `typeof` inside a type",
                run(asserts=D["asserts"] + [line],
                    ast=D["ast"] + [declared("Function", "behind", "int (typeof (1))")]), "layout",
                "FAIL a.h: layout: type behind: int (), but Clang's AST has int (typeof (1))")
    # What does not return has that in its type: of a function in the comment, of a pointer there
    # alone.
    ends, pointer = ("void (int) __attribute__((noreturn))",
                     "void (*)(int) __attribute__((noreturn))")
    ast = D["ast"] + [declared("Function", "ends", ends), typedef("Ends", text=ends),
                      declared("Var", "handler", pointer), typedef("Handler", text=pointer),
                      record("Has", [field("f", pointer)])]
    sizes = size("Handler") + size("struct Has") + [offset("struct Has", "f")]
    questions = {"sizeof(Ends)": "invalid application of 'sizeof' to a function type"}
    lines = {"ends": whole(again("ends", "void (int)"), ends),
             "Ends": whole(named("Ends", "void (int)"), ends),
             "handler": there_again("handler", pointer), "Handler": there("Handler", pointer)}

    def run_ends(**changes: str) -> Tuple[int, str]:
        return run(asserts=D["asserts"] + sizes + list({**lines, **changes}.values()), ast=ast,
                   clang={"unknown": questions})

    expect("the types of what does not return", run_ends(), 0)
    for name, line, says in (
            ("ends", again("ends", "void (int)"), "type ends: void (int), but Clang's AST has "
             + ends),
            ("Ends", named("Ends", "void (int)"), "type Ends: void (int), but Clang's AST has "
             + ends),
            ("handler", again("handler", "void (*)(int)"), "type handler: void (*)(int), but "
             "Clang's AST has " + pointer),
            ("Handler", there("Handler", "void (*)(int)"), "name Handler: void (*)(int), but "
             "Clang's AST has " + pointer)):
        expect_kind(f"without `noreturn`: {line}", run_ends(**{name: line}), "layout",
                    f"FAIL a.h: layout: {says}")
    for name, line in (("ends", there_again("ends", ends)), ("Ends", there("Ends", ends))):
        expect_kind(f"a type that can be compared: {line}", run_ends(**{name: line}), "omitted",
                    f"FAIL a.h: omitted: no assertion type {name}")
    # An error that is not about the type is no answer.
    for error in ("unknown type name 'L'", "'L' is unavailable"):
        expect_kind(f"a declaration with the error `{error}`",
                    run(clang={"unknown": {" object;": error}}), "oracle")
    for error in ("conflicting type qualifiers for 'object'",
                  "redeclaration of 'object' with a different type: 'int' vs 'L'",
                  "'object' redeclared as different kind of symbol",
                  "redefinition of 'object' as different kind of symbol",
                  "non-thread-local declaration of 'object' follows thread-local declaration"):
        expect_kind(f"a declaration with the error `{error}`",
                    run(gcc={"unknown": {" object;": error}}), "layout",
                    "FAIL a.h: layout: gcc 13.3.0: assertion failed: type object")
    # What the AST does not have.
    for line, says in ((again("nothing", "int"), "type nothing"),
                       (again("over", "void (int)"), "type over"),
                       (named("Other", "int"), "type Other")):
        expect_kind(f"an assertion {says}", run(asserts=D["asserts"] + [line]), "oracle",
                    f"FAIL a.h: oracle: clang 18.1.3: subc names what its AST has not: {says}")


def case_unnameable(c: Case) -> None:
    """The members of records that nothing names are counted."""
    ast = A["ast"] + [record(None, [field("x"), field("y"), bits("z", 2)], "h_a"),
                      declared("Var", "v", "struct (unnamed struct at @h_a@) *(*)(void)")]
    total = "unnameable: 2 members and 1 bit-fields are in records that nothing names"
    says = config(A, ast=ast, asserts=A["asserts"] + [
        there_again("v", "struct (unnamed) *(*)(void)")])
    expect("records nothing names", c.run({"h_a": says}), 0,
           CLEAN.replace(f"{A_ASSERTS} assertions", f"{A_ASSERTS + 1} assertions"), total,
           absent=("unnameable in",))
    c.header("b.h", B_H)
    expect("records nothing names, with -v",
           c.run({"h_a": says, "h_b": B}, extra=["-v"]), 0, total,
           "unnameable in a.h: x, y, z (bit-field)", absent=("unnameable in b.h",))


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
    # What only `__typeof__` names, by a typedef name first, then by an object.
    ast = [record_at("u1", [field("a1")]), typedef("Arr", array(array(of("u1")))),
           typedef("Again", array(of("u1"))),
           record_at("u3", [bits("b3", 1)]),
           record_at("u2", [field("a2"), field("in", unnamed("u3") + "[2]")]),
           declared("Var", "v", unnamed("u2") + " *const (*)[2]"),
           record_at("u4", [field("a4")]), declared("Var", "w", unnamed("u4")),
           declared("Var", "arr", "const Arr *"),
           record_at("u5", [field("a5")]), declared("Var", "f", unnamed("u5") + " (*)(void)")]
    inv = sweep_inventory.Inventory(json.dumps({"inner": ast}), text)
    places = {" ".join(p) for p in inv.places.values()}
    check("inventory: what `__typeof__` names",
          places == {"Arr [0][0].a1", "v *[0]*.a2", "v *[0]*.in", "v *[0]*.in[0].b3", "w a4"},
          repr(sorted(places)))
    for name, path, count in (("Again", "[0].a1", 1), ("arr", "*[0][0].a1", 1), ("w", "a4", 1),
                              ("Arr", "[0].a1", 0), ("Arr", "a1", 0), ("w", "[0].a4", 0)):
        found = inv.find(name, path)
        check(f"inventory: {name} {path} names {count}", len(found) == count, repr(found))
    # An atomic type leads to the value of it, `@`, but a pointer in it is no path of members.
    atomic = {word: f"_Atomic({unnamed(word)})" for word in ("u1", "u3", "u4", "u5", "u8", "u9")}
    ast = [record_at("u1", [field("a1")]),
           typedef("Plain", {"kind": "AtomicType", "inner": [of("u1")]}, atomic["u1"]),
           record_at("u2", [field("a2")]),
           typedef("Ptr", {"kind": "AtomicType", "inner": [{"kind": "PointerType",
                                                            "inner": [array(of("u2"))]}]}),
           record_at("u3", [field("a3"), record_at("u4", [bits("b4", 1)]),
                            field("in", atomic["u4"])]),
           record_at("u5", [field("a5")]),
           record("R", [field("m", atomic["u3"]), field("n", "const " + atomic["u5"] + "[2][3]"),
                        record_at("u6", [field("a6")]), field("p", f"_Atomic({unnamed('u6')} *)"),
                        field("again", "volatile Plain[2]"), field("i", "_Atomic(int)")]),
           record_at("u7", [field("a7")]), typedef("Named", of("u7"), "struct Named"),
           declared("Var", "x", "_Atomic(Named)"),
           record_at("u8", [field("a8")]), declared("Var", "v", atomic["u8"] + " *const (*)[2]"),
           record_at("u9", [field("a9")]), declared("Var", "f", atomic["u9"] + " (*)(void)"),
           declared("Var", "g", "_Atomic(int (*)(Named))")]
    inv = sweep_inventory.Inventory(json.dumps({"inner": ast}), text)
    places = {" ".join(p) for p in inv.places.values()}
    wanted = {"struct R m", "struct R m@.a3", "struct R m@.in", "struct R m@.in@.b4", "struct R n",
              "struct R n[0][0]@.a5", "struct R p", "struct R again", "struct R again[0]@.a1",
              "struct R i", "Named a7", "Ptr @*[0].a2", "v *[0]*@.a8"}
    check("inventory: through atomic types", places == wanted,
          f"{sorted(places - wanted)}\n{sorted(wanted - places)}")
    check("inventory: no member through a function's type", inv.unnameable() == (["a6", "a9"], []),
          repr(inv.unnameable()))
    questions = {m.text: m.question for m in inv.compare({}, [])[0]}
    for what, question in (
            ("assertion offsetof Ptr @*[0].a2",
             "__builtin_offsetof(__typeof__((*(0, *(Ptr *)0))[0]), a2) >= 0"),
            ("assertion type v *[0]*@.a8", "__builtin_types_compatible_p("
             "__typeof__(((__typeof__((0, *(*v)[0])) *)0)->a8), int)"),
            ("objects of the bit-field struct R m@.in@.b4", "__builtin_offsetof(__typeof__((0, "
             "((__typeof__((0, ((struct R *)0)->m)) *)0)->in)), b4) >= 0")):
        found = questions.get(f"no {what}")
        check(f"inventory: the question about the {what}",
              found == f'_Static_assert({question}, "");', repr(found))
    for name, path, count in (("struct R", "m@.in@.b4", 1), ("struct R", "n[0][0]@.a5", 1),
                              ("Plain", "@.a1", 1), ("x", "@.a7", 1), ("Ptr", "@*[0].a2", 1),
                              ("v", "*[0]*@.a8", 1), ("Plain", "a1", 0), ("Ptr", "*[0].a2", 0),
                              ("Ptr", "*@[0].a2", 0), ("struct R", "p.a6", 0)):
        found = inv.find(name, path)
        check(f"inventory: {name} {path} names {count}", len(found) == count, repr(found))
    for declarator, steps in (("", ""), (" *", "*"), ("[2][3]", "[0][0]"), (" *const [2]", "[0]*"),
                              (" (*)[2]", "*[0]"), (" *(*const *)[2]", "**[0]*"), (" **", "**"),
                              (" (*)(int)", None), (" (void)", None), (" (^)(void)", None),
                              (" *(*)(void)", None)):
        found = sweep_inventory.steps_of(declarator)
        check(f"inventory: the steps of `{declarator}`", found == steps, repr(found))
    # The types as subc writes them.
    for spelled, wanted in (
            ("int (int, int (*)[n][3])", "int (int, int (*)[*][3])"),
            ("int (*)[n[0] + 1]", "int (*)[*]"), ("int[*]", "int[*]"), ("char[]", "char[]"),
            ("void (int) __attribute__((noreturn))", "void (int) __attribute__((noreturn))"),
            ("void ((int) __attribute__((noreturn)))", "void (int) __attribute__((noreturn))"),
            ("void (*((int) __attribute__((noreturn))))(void)",
             "void (*(int) __attribute__((noreturn)))(void)"),
            ("void (int, __attribute__((noescape)) void (^)(int))", "void (int, void (^)(int))"),
            ("char (*)", "char *"), ("char (*const)", "char *const"), ("char (*(*))", "char **"),
            ("int (*[3])", "int *[3]"), ("int ([3])", "int [3]"), ("char ((*))[3]", "char (*)[3]"),
            ("int ((*)[2])[3]", "int (*)[2][3]"), ("int ((*[2])(void))", "int (*[2])(void)"),
            ("int ((int))", "int (int)"), ("int (*(*))[2]", "int (**)[2]"),
            ("int (char (*), int (*)(int))", "int (char *, int (*)(int))"),
            ("void (*(*)(int))(int)", "void (*(*)(int))(int)"), ("int ()", "int ()"),
            ("int (^(*))(void)", "int (^*)(void)"), ("void () __attribute__((ms_abi))",
                                                     "void () __attribute__((ms_abi))"),
            ("struct __va_list_tag *", VA_LIST), ("enum R::" + unnamed("u1")[7:], "enum (unnamed)"),
            ("const " + atomic["u1"] + " *(*[n])[2]", "const _Atomic(struct (unnamed)) *(*[*])[2]"),
            ("_Atomic(int (*(*))[2]) (*)", "_Atomic(int (**)[2]) *"),
            ("typeof (x) *", "typeof (x) *"), ("struct typeof_s", "struct typeof_s")):
        found = sweep_inventory.spelling({"qualType": spelled})
        check(f"inventory: the type {spelled}", found == wanted, repr(found))
    # The `noreturn` of a function type itself, `@`, and of others, `%`.
    for spelled in ("void (int)@", "void (void (*)(int)%)@", "void (void (*)(int)%)",
                    "void (*(int)@)(void)", "void (*(int))(void)%", "void (*(int)@)(void)%",
                    "void (*const (*(int)@)[2])(void)%", "_Atomic(int) (int)@", "int",
                    "int *(void)", "void (*)(int)%", "void (*const[2])(int)%",
                    "void (*(*)(int)%)(void)", "void (*(*)(int))(void)%",
                    "const _Atomic(void (*)(int)%) *(int)@", "void (^(int)@)(char)"):
        ty, own = (re.sub("[@%]", lambda m: marks[m.group()], spelled)
                   for marks in ({"@": sweep_inventory.NORETURN, "%": sweep_inventory.NORETURN},
                                 {"@": "", "%": sweep_inventory.NORETURN}))
        found = sweep_inventory.without_own_noreturn(ty)
        check(f"inventory: the type {ty} without its own `noreturn`", found == own, repr(found))
        check(f"inventory: whether {own} is C", sweep_inventory.is_c(own) == ("%" not in spelled))
    found = sweep_inventory.spelling({"qualType": "typeof(x)", "desugaredQualType": "long"})
    check("inventory: the type behind a `typeof`", found == "long", repr(found))
    # A structure without a tag by its first typedef name, but not another of that tag; typedef
    # names looked through for a function that Clang knows.
    ast = [typedef("T", of("u1"), "struct T"), typedef("I", text="int"), typedef("J", text="I"),
           typedef("F", text="struct F"), typedef("P", text="int *")]
    inv = sweep_inventory.Inventory(json.dumps({"inner": ast}), text)
    for found, wanted, is_builtin, same in (
            ("struct (unnamed) *", "struct T *", False, True),
            ("struct (unnamed) *", "struct U *", False, False),
            ("struct (unnamed) *", "union T *", False, False),
            ("struct T *", "struct T *", False, True), ("int", "enum T", False, False),
            ("char *const [2]", "char *const[2]", False, True), ("unsigned int", "unsignedint",
                                                                 False, False),
            ("J (J, F *restrict)", "int (I, struct F *)", True, True),
            ("J (J, F *restrict)", "int (I, struct F *)", False, False),
            ("P", "int *", True, False), ("int (int)", "int (typeof (1))", False, False),
            ("int (int)", "int (typeof (1))", True, False)):
        check(f"inventory: {found} {'is' if same else 'is not'} {wanted}, {is_builtin}",
              inv.same_type(found, wanted, is_builtin) == same)
    # Whether a constant wrapped: those with a value are not compared.
    node = enum("W", ["A", "B", "C", "D"])
    node["inner"][2]["inner"] = [{"kind": "FullComment"}, {"kind": "ConstantExpr", "value": "1"}]
    node["inner"][3]["inner"] = [{"kind": "FullComment"}, {"kind": "DeprecatedAttr"}]
    found = sweep_inventory.Inventory.wrap_question(node)
    check("inventory: the question about a wrapped constant", found ==
          '_Static_assert(sizeof(enum W) >= 0 && (B) > (A) && (D) > (C), "");', found)
    # Two structures with one tag, one of them of a prototype: a member of either is known.
    two = [record("P", [field("x")]), {**record("P", [field("y")]), "id": "other"}]
    inv = sweep_inventory.Inventory(json.dumps({"inner": two}), text)
    missing, wrong, different, unknown = inv.compare(
        {"sizeof struct P": None, "_Alignof struct P": None, "offsetof struct P x": None,
         "type struct P x": "int"}, [])
    check("inventory: two definitions of a tag",
          [m.text for m in missing] == ["no assertion offsetof struct P y",
                                        "no assertion type struct P y"]
          and not wrong and not different and not unknown, repr([m.text for m in missing]))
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


def case_forms(c: Case) -> None:
    """The forms of subc's assertions: the message says what is asserted."""
    del c
    element = "__typeof__((*(A *)0)[0][0])"
    right = [size("struct S")[0], size("T")[1], signed("enum E"), signed("enum E", "clang: "),
             value("C"), value("C", "clang: "),
             typed("C"), typed("C", "c23: "), typed("C", "clang23: "), typed("C", "clang: "),
             offset("struct S", "a[0].b"), named("T", "int"),
             named("F", "int (*(void))(char, ...)"), again("f", "void (int (*)(void))"),
             "extern _Thread_local __typeof__(int) t; /* type t */",
             there("T", "struct (unnamed) *"), there_again("x", "struct (unnamed) (*)(void)"),
             whole(named("F", "int (void)"), "int (void) __attribute__((noreturn))"),
             whole(again("f", "int (void)"), "int (void) __attribute__((noreturn))"),
             "extern _Thread_local __typeof__(x) x; /* name x: enum (unnamed) */"]
    right += member("struct S", "a.b", "int[2]") + member("T", "a", "T *")
    right += member("A", "[0][0].b", "int", element, "b")
    right += member("P", "**.b[0].c", "int", "__typeof__(**(P)0)", "b[0].c")
    right += member("Q", "*[0]*.b", "int", "__typeof__(*(*(Q)0)[0])", "b")
    right += member("v", "b", "int", "__typeof__(v)") + member("w", "[0]*.b", "int",
                                                              "__typeof__(*w[0])", "b")
    right += member("T", "@.b", "int (T, int)", "__typeof__((0, *(T *)0))", "b")
    right += member("struct S", "m@.b", "int", "__typeof__((0, ((struct S *)0)->m))", "b")
    for line in right:
        found = reference_compilers.message_of(line)
        check(f"an assertion: {line}", found is not None and f" {found}" in line.replace('"', " "),
              repr(found))
    ty = named("T", "int")
    inner = member("A", "[0][0].b", "int", element, "b")
    wrong = [ty.replace('type T"', 'type U"'), ty.replace("(T,", "(U,"), ty.replace(", int", ", "),
             ty.replace('"type', '"clang: type'), ty.replace("int)", "int) || 1"),
             inner[0].replace(", b)", ", c)"), inner[1].replace("->b", "->c"),
             inner[0].replace("[0][0])", "[0])"), inner[1].replace("*(A *)0", "*(B *)0"),
             member("struct S", "a", "int", "__typeof__(struct S)")[0],
             signed("enum E").replace("== 0", "== 2"),
             signed("enum E").replace("(enum E)", "(int)"),
             again("f", "int (void)").replace("type f", "type g"),
             again("f", "int (void)").replace(" f;", " f = 0;"),
             again("f", "int").replace("extern", "static"), again("f", "int").split(" /*")[0],
             offset("struct S", "a").replace("== 0", "== 0 || 1"), '_Static_assert(1, "type T");',
             "int x;", "", there("T", "int").replace('"name T', '"name U'),
             there("T", "int").replace("(T, T)", "(T, U)"), there("T", "int").split(" /*")[0],
             there_again("x", "int").replace("(x)", "(y)"), there_again("x", "int")[:-3],
             there_again("x", "int").replace(" x;", " y;")]
    for line in wrong:
        found = reference_compilers.message_of(line)
        check(f"no assertion: {line}", found is None, repr(found))
    for line, ty in ((right[5], None), (named("T", "int (int, long)"), "int (int, long)"),
                     (member("A", "[0][0].b", "int[2]", element, "b")[1], "int[2]"),
                     (member("T", "@.b", "int (T, int)", "__typeof__((0, *(T *)0))", "b")[1],
                      "int (T, int)"),
                     (member("struct S", "m@.b", "int", "__typeof__((0, ((struct S *)0)->m))",
                             "b")[1], "int"),
                     (again("f", "int (*(void))[2]"), "int (*(void))[2]"),
                     (whole(again("f", "int (void)"), "int (void) x"), "int (void) x"),
                     (whole(named("T", "int (void)"), "int (void) x"), "int (void) x"),
                     (there("T", "struct (unnamed) *"), "struct (unnamed) *"),
                     (there_again("x", "struct (unnamed) *"), "struct (unnamed) *")):
        found = reference_compilers.type_of(line)
        check(f"the type in: {line}", found == ty, repr(found))
    # The objects of a bit-field: the path starts at the name declared.
    lines = group(0, "A", "[0][0].b", 3, 2, element, "b", ": unsigned int") \
        + group(1, "v", "in[0].c", 3, 1, "__typeof__(((__typeof__(v) *)0)->in[0])", "c",
                ": enum (unnamed)")
    fields, bad = reference_compilers.parse_bit_fields(lines)
    check("objects: their fields", not bad and [(f.message(), f.type, f.missing_bits())
          for f in fields] == [("bit-field A [0][0].b", "unsigned int", []),
                               ("bit-field v in[0].c", "enum (unnamed)", [])], repr(bad))
    for old, new in ((": unsigned int", ""), ("[0][0].b", "[0].b"),
                     ("(*(A *)0)", "(*(B *)0)"), ("*)0)->in", "*)0)->on")):
        bad = reference_compilers.parse_bit_fields([l.replace(old, new) for l in lines])[1]
        check(f"objects: `{new}` for `{old}`", bad != [])


CASES = [
    ("omitted", case_omitted),
    ("excused", case_excused),
    ("types", case_types),
    ("unnameable", case_unnameable),
    ("inventory", case_inventory),
    ("forms", case_forms),
]


if __name__ == "__main__":
    sys.exit(parse_case.run_cases(CASES, sys.argv[1:]))
