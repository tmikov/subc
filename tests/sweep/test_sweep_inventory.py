#!/usr/bin/env python3
"""
test_sweep_inventory.py - tests of what the --parse mode of utils/sweep-system-headers.py wants
from subc's output: utils/sweep_inventory.py. parse_case.py says how a case works.

Usage: test_sweep_inventory.py [PATTERN]   (runs the cases whose names contain PATTERN)
"""

import json
import sys
from typing import List, Optional

import parse_case
from parse_case import (A, A_H, B, B_H, CLEAN, Case, array, bits, check, config, dropped, enum,
                        expect, expect_kind, field, group, of, offset, record, size, typedef)

import sweep_inventory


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
    ("omitted", case_omitted),
    ("excused", case_excused),
    ("unnameable", case_unnameable),
    ("inventory", case_inventory),
]


if __name__ == "__main__":
    sys.exit(parse_case.run_cases(CASES, sys.argv[1:]))
