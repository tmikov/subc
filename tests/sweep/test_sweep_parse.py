#!/usr/bin/env python3
"""
test_sweep_parse.py - tests of the --parse mode of utils/sweep-system-headers.py: how it runs subc
and the compilers, what it reports and the lists of rejections and of refusals. The ones of what it
wants from subc's output are in test_sweep_inventory.py; parse_case.py says how a case works.

Usage: test_sweep_parse.py [PATTERN]   (runs the cases whose names contain PATTERN)
"""

import os
import re
import sys
from typing import Dict, List, Optional, Tuple

import parse_case
from parse_case import (A, APPLE, ARM_LINUX, A_ASSERTS, B, B_H, C23, CLANG, CLEAN, Case, GCC, LINUX,
                        MACOS, OOPS, X86, bits, check, config, enum, expect, expect_kind, field,
                        named, record, size, typed, typedef, value)

import sweep_parse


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
    check("clean: GCC gets the lines of C23's typing", "c23: type W1" in gcc, gcc)
    check("clean: Clang 18 does not", "type C1" in clang and "clang: type W2" in clang
          and "c23: " not in clang, clang)
    check("clean: only the compiler without C23's typing is said to be so",
          out.count("which types enumeration constants as Clang 18") == 1
          and "gcc 13.3.0 (`" in out.split(", which types")[0], out)
    argv = c.compiled("argv").splitlines()
    check("clean: subc runs once", sum(l.startswith("subc") for l in argv) == 1, "\n".join(argv))
    check("clean: subc runs without warnings and with all its errors",
          any(l.startswith("subc") and " -w -ferror-limit=0 " in l for l in argv),
          "\n".join(argv))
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
    others = CLEAN.replace(f"{A_ASSERTS} assertions", f"{A_ASSERTS - 1} assertions (1 for other "
                           "compilers)")
    expect("Apple clang", c.run(subc=MACOS, cc=apple, parse_cc=[]), 0, others)
    expect("Apple clang with C23's typing", c.run(subc=MACOS, cc=apple + C23, parse_cc=[]), 0,
           CLEAN)
    clang = c.compiled("clang-assertions-h_a.i")
    check("Apple clang with C23's typing: gets the lines of its rule",
          "c23: type W1" in clang and "clang: type W2" in clang, clang)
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
    for option in (["--rejected", "x"], ["--write-rejected", "x"], ["--parse-cc", "x"],
                   ["--refused", "x"], ["--write-refused", "x"], ["--differing", "x"]):
        st, out = c.run(parse=False, extra=option)
        check(f"without --parse: {option[0]} is an error", st == 2 and "--parse" in out, out)
    st, out = c.run(extra=["--differing", c.file("known", "")])
    check("without --native: --differing is an error",
          st == 2 and "--differing is allowed with --native only" in out, out)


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
    expect_kind("GCC refutes a line of C23's typing", run(gcc={"refutes": ["c23: type W1"]}),
                "layout", "FAIL a.h: layout: gcc 13.3.0: assertion failed: c23: type W1")
    for message in ("clang: type W2", "clang: value W2"):
        expect_kind(f"Clang refutes `{message}`", run(clang={"refutes": [message]}), "layout",
                    f"FAIL a.h: layout: clang 18.1.3: assertion failed: {message}")
    asserts = [a.replace('"clang: type W2', '"clang23: type W2') for a in A["asserts"]]
    expect_kind("a Clang of C23's typing refutes its line",
                c.run({"h_a": config(A, asserts=asserts,
                                     clang={"refutes": ["clang23: type W2"]})},
                      parse_cc=[LINUX + CLANG + C23]), "layout",
                "FAIL a.h: layout: clang 18.1.3: assertion failed: clang23: type W2")
    expect("Clang alone refutes", run(clang={"refutes": ["_Alignof struct S"]}), 1,
           "DISAGREE a.h: clang 18.1.3: assertion failed: _Alignof struct S", "no header is clean",
           "SWEEP: FAILED (no header is clean)",
           absent=("FAIL ",))
    c.header("b.h", B_H)
    expect("a disagreement beside a clean header",
           c.run({"h_a": config(A, clang={"refutes": ["_Alignof struct S"]}), "h_b": B}), 0,
           "DISAGREE a.h: clang 18.1.3: assertion failed: _Alignof struct S",
           "parsed: 1 clean, 0 rejected, 0 refused, 0 layout, 0 oracle, 0 omitted, "
           f"1 disagreements; {A_ASSERTS + 2} assertions, 2 bit-fields")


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


ASM = "a.h:3:2: error: 'asm' is not supported yet"


def refusing(c: Case, *errors: str, **own) -> Dict[str, dict]:
    """Add a header f.h that subc refuses with the errors, or one of `asm`; return what the fakes
    say of a.h and f.h."""
    c.header("f.h", "int h_f;\n")
    stderr = "".join(f"In file included from x.c:1:\n/x/{e}\n  asm;\n  ^\n"
                     for e in errors or (ASM,))
    return {"h_a": A, "h_f": {"subc": {"status": 1, "stderr": stderr, "stdout": "", **own}}}


def saying(says: Dict[str, dict], lines: List[str]) -> Dict[str, dict]:
    """What refusing() returned, with the lines that subc writes about f.h."""
    return {**says, "h_f": {"subc": {**says["h_f"]["subc"],
                                     "stderr": "".join(l + "\n" for l in lines)}}}


def case_refused_forms(c: Case) -> None:
    """The recorded refusals: headers with forms of GNU C that subc does not support yet."""
    both = refusing(c)
    line = f"{X86}\tf.h\t{ASM}\n"
    summary = CLEAN.replace("0 refused", "1 refused")

    def run(says: Dict[str, dict], text: str, *extra: str) -> Tuple[int, str]:
        return c.run(says, extra=["--partial", "--refused", c.file("r.txt", text)] + list(extra))

    expect("refused and recorded", run(both, "# why\n\n" + line), 0, summary, absent=("FAIL ",))
    says = f"FAIL f.h: refused, but not recorded: {ASM}"
    hint = (f"no refusal for {X86} is recorded: record them with --write-refused FILE, and give "
            "FILE with --refused")
    expect("no list", c.run(both), 1, says, hint, summary)
    expect("refused, not in the list", run(both, line.replace("f.h", "a.h", 1)), 1, says,
           f"FAIL a.h: recorded as refused, but not refused: {ASM}", summary,
           absent=("no refusal for",))
    expect("recorded for another target", run(both, line.replace("x86_64", "aarch64")), 1, says,
           hint)
    expect("another target's line is not judged",
           run(both, line + f"aarch64-linux-gnu\ta.h\t{ASM}\n"), 0, summary)
    expect("recorded, but accepted", run({"h_a": A}, f"{X86}\ta.h\t{ASM}\n"), 1,
           f"FAIL a.h: recorded as refused, but not refused: {ASM}",
           CLEAN.replace("1 clean", "2 clean"))
    expect("recorded, but absent", run(both, line + line.replace("f.h", "gone.h")), 1,
           f"FAIL gone.h: recorded as refused, but not refused: {ASM}")
    expect("recorded, but rejected by a reference",
           run({"h_a": A, "h_f": {**both["h_f"], "gcc": {"alone": "reject"}}}, line, "--rejected",
               c.file("j.txt", f"{X86}\tgcc 13.3.0\tf.h\t{OOPS}\n")), 1,
           f"FAIL f.h: recorded as refused, but not refused: {ASM}",
           CLEAN.replace("0 rejected", "1 rejected"))
    for old, new, status in (("a.h:3:2:", "a.h:77:12:", 0), ("a.h:3:2:", "b.h:3:2:", 1),
                             ("'asm' is", "statement expressions are", 1)):
        st, out = run(both, line.replace(old, new))
        expect(f"recorded with `{new}` for `{old}`", (st, out), status, summary)
        check(f"recorded with `{new}` for `{old}`: said to be another reason or not",
              (f"FAIL f.h: refused for another reason than recorded: {ASM}; recorded: "
               + ASM.replace(old, new) in out) == bool(status), out)
    expect("recorded and outside the patterns", run(both, line, "--glob", "a.h"), 0, summary)
    expect("recorded and promised: only the preprocessing is",
           run(both, line, "--promised", c.file("p", "f.h\na.h\n")), 0, summary)
    # The other forms, and what is no such form: that is never known, whatever the list says.
    forms = ("statement expressions are", "ranges of 'case' are", "'naked' attribute is",
             "'goto' to a computed address is", "addresses of labels are", "'__label__' is")
    for form in forms:
        error = ASM.replace("'asm' is", form)
        expect(f"the form `{form}`", run(refusing(c, error), line.replace(ASM, error)), 0, summary)
    expect("two forms, the first recorded",
           run(refusing(c, ASM, ASM.replace("'asm' is", forms[0])), line), 0, summary)
    other = "a.h:9:2: error: expected expression"
    kind = "a.h:9:2: error: expressions of this kind are not supported yet"
    fatal = "a.h:9:2: fatal error: 'asm' is not supported yet"
    for what, errors, own in (
            ("another error after a form", (ASM, other), {}),
            ("another error before a form", (other, ASM), {}),
            ("another error alone", (other,), {}),
            ("the text of Clang about another expression", (kind,), {}),
            ("a fatal error", (ASM, fatal), {}),
            ("a text after that of a form", (ASM + " here",), {}),
            ("a crash after a form", (ASM,), {"do": "kill"}),
            ("another status", (ASM,), {"status": 3}),
            ("no failure", (ASM,), {"status": 0})):
        path = c.file("w.txt", "")
        for option in ("--refused", "--write-refused"):
            st, out = c.run(refusing(c, *errors, **own), extra=[
                "--partial", option, c.file("r.txt", line) if option == "--refused" else path])
            expect(f"{what}, {option}", (st, out), 1, summary)
            check(f"{what}, {option}: a failure", "FAIL f.h: refused: " in out, out)
        check(f"{what}: not recorded", open_text(path) == "", open_text(path))
    # What subc writes with such an error belongs to it; anything else is a failure, and is shown.
    error, source, marker = f"/x/{ASM}", "  asm;", "  ^~~"
    included = "In file included from x.c:1:"
    parts = [included, included, error, source, marker]
    note = ["/x/a.h:2:9: note: expanded from macro 'A'", "#define A asm;", "        ^",
            "note: (skipping 3 expansions in backtrace)"]
    for what, lines in (
            ("notes", parts + note),
            ("a line that is not shown", [included, error, error, source, marker] + note[:1]),
            ("a source line like an error", [error, "// x.c:1:1: error: bad", marker]),
            ("a source line of nothing", [error, "", "^"])):
        expect(f"an error with {what}", run(saying(both, lines), line), 0, summary,
               absent=("FAIL ",))
    ubsan = "/x/Sema.c:12:3: runtime error: signed integer overflow"
    warning = "/x/a.h:5:1: warning: unused"
    for what, lines, shown in (
            ("undefined behaviour after a form", parts + [ubsan], ubsan),
            ("undefined behaviour before a form", [ubsan] + parts, ubsan),
            ("undefined behaviour between an error and its line",
             [error, ubsan, source, marker], ubsan),
            ("undefined behaviour with a line of its own", [error, ubsan, source, marker, error],
             ubsan),
            ("a report of a sanitizer", parts + ["=" * 65, "==9==ERROR: AddressSanitizer: leaks"],
             "=" * 65),
            ("a warning", parts + [warning, source, marker], warning),
            ("no memory", parts + ["subc: error: out of memory"], "subc: error: out of memory"),
            ("an error at no place", parts + ["<unknown>: error: 'asm' is not supported yet"],
             "<unknown>: error: 'asm' is not supported yet"),
            ("a source line without an error", parts + [source, marker], source),
            ("a blank line", parts + [""], ""),
            ("a note without an error", parts + [included] + note, note[0]),
            ("files included for nothing", parts + [included], included)):
        path = c.file("w.txt", "")
        for option in ("--refused", "--write-refused"):
            st, out = c.run(saying(both, lines), extra=[
                "--partial", option, c.file("r.txt", line) if option == "--refused" else path])
            expect(f"{what}, {option}", (st, out), 1, summary, f"FAIL f.h: refused: {shown}")
        check(f"{what}: not recorded", open_text(path) == "", open_text(path))
    st, out = run(both, f"{X86} f.h {ASM}\n")
    expect("a malformed list", (st, out), 1, "SWEEP: FAILED (bad list of refusals)",
           f"{os.path.join(c.tmp, 'r.txt')}:1: expected `TARGET<TAB>HEADER<TAB>REASON`")
    gone = os.path.join(c.tmp, "none.txt")
    expect("no such list", c.run(both, extra=["--refused", gone]), 1,
           "SWEEP: FAILED (no list of refusals)",
           f"--refused: cannot read {gone}: No such file or directory; --write-refused {gone} "
           "records the refusals of a run", absent=("Traceback",))


def case_write_refused(c: Case) -> None:
    """Recording the refusals."""
    both = refusing(c)
    line = f"{X86}\tf.h\t{ASM}\n"
    path = os.path.join(c.tmp, "new.txt")
    extra = ["--write-refused", path]
    expect("a list created", c.run(both, extra=extra), 0, absent=("FAIL ",))
    check("a list created: its lines", open_text(path) == line, open_text(path))
    expect("a list created: the next run", c.run(both, extra=["--refused", path]), 0)
    # The lines of other targets, of headers not swept and the comments stay.
    c.header("q.h", "int h_q;\n")
    arm = line.replace("x86_64", "aarch64")
    kept = line.replace("f.h", "q.h")
    c.file("new.txt", "# why\n" + arm + kept + line.replace("f.h", "gone.h")
           + line.replace("f.h", "a.h", 1))
    expect("a list replaced", c.run(both, extra=extra + ["--partial", "--glob", "a.h", "--glob",
                                                         "f.h"]), 0)
    check("a list replaced: its lines", open_text(path) == "# why\n" + "".join(
        sorted([arm, kept, line])), open_text(path))
    os.remove(os.path.join(c.tmp, "inc", "q.h"))
    before = open_text(path)
    # Nothing is written, to neither list, if the run fails: also if the totals fall short.
    says = {**both, "h_a": config(A, gcc={"refutes": ["sizeof T"]})}
    rejected = c.file("rejected.txt", totals_line(clean=2))
    for what, headers, more in (("a header fails", says, ["--write-rejected", rejected]),
                                ("fewer clean headers", both, ["--rejected", rejected])):
        st, out = c.run(headers, extra=extra + more)
        expect(what, (st, out), 1, f"nothing written to {path}: the run failed")
        check(f"{what}: the lists are as they were", open_text(path) == before
              and open_text(rejected) == totals_line(clean=2), open_text(path))
    expect("both lists written", c.run(both, extra=extra + ["--write-rejected", rejected]), 0,
           "note totals: written though worse than those recorded: "
           + totals_line(clean=2).split("\t")[3].strip() + " -> "
           + totals_line().split("\t")[3].strip())
    check("both lists written: the totals", open_text(rejected) == totals_line(),
          open_text(rejected))
    c.file("new.txt", "x\n")
    expect("a malformed list to replace", c.run(both, extra=extra), 1,
           "SWEEP: FAILED (bad list of refusals)", absent=("same: ",))


def case_nothing(c: Case) -> None:
    """A run that checks nothing fails."""
    c.header("a.h", "int h_e;\n")
    empty = {"asserts": [], "objects": [], "ast": []}
    expect("no assertions at all", c.run({"h_e": empty}), 1, "no assertion was checked",
           "SWEEP: FAILED (no assertion was checked)",
           "parsed: 1 clean, 0 rejected, 0 refused, 0 layout, 0 oracle, 0 omitted, "
           "0 disagreements; 0 assertions, 0 bit-fields")
    expect("assertions for other compilers only",
           c.run({"h_e": {"asserts": [value("K"), typed("K", "clang23: ")],
                          "objects": [], "ast": [enum(None, ["K"])]}}), 0,
           "parsed: 1 clean, 0 rejected, 0 refused, 0 layout, 0 oracle, 0 omitted, "
           "0 disagreements; 1 assertions (1 for other compilers), 0 bit-fields")
    line = f"{X86}\tgcc 13.3.0\ta.h\t{OOPS}\n"
    expect("every header rejected", c.run({"h_e": {**empty, "gcc": {"alone": "reject"}}},
                                          extra=["--rejected", c.file("r.txt", line)]), 1,
           "no header is clean", absent=("FAIL ",))


def open_text(path: str) -> str:
    """Return the text of a file."""
    with open(path) as f:
        return f.read()


def totals_line(clean: int = 1, assertions: int = A_ASSERTS, bit_fields: int = 2,
                disagreements: int = 0, unnameable: int = 0, target: str = X86,
                compilers: str = "gcc 13.3.0 + clang 18.1.3",
                own: Optional[Tuple[int, int]] = None) -> str:
    """Return the line of the totals of a run, by default of one of a.h; own is the two numbers of
    a run with --native."""
    return (f"{target}\t{compilers}\t*\tclean={clean} assertions={assertions} "
            f"bit-fields={bit_fields} disagreements={disagreements} unnameable={unnameable}"
            + (f" own-assertions={own[0]} own-left-out={own[1]}" if own else "") + "\n")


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
                 totals_line().replace("unnameable=0", "unnameable=0 unnameable=0"),
                 totals_line().replace("\n", " own-assertions=1\n"),
                 totals_line().replace("\n", " own-left-out=1\n")):
        expect(f"malformed: {line.split(chr(9))[3].strip()}", run(line), 1,
               "SWEEP: FAILED (bad list of rejections)", absent=("Traceback",))
    # With one compiler, whose rejections have the same second field.
    os.remove(os.path.join(c.tmp, "inc", "b.h"))
    apple = {"subc": MACOS, "cc": MACOS + APPLE, "parse_cc": []}
    line = totals_line(target="arm64-apple-macos", compilers="apple-clang 21.0.0",
                       assertions=A_ASSERTS - 1)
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
    says = {"h_f": {"asserts": size("_Float32") + [named("_Float32", "float")] + size("F")
                    + [named("F", "_Float32")], "objects": [],
                    "ast": [typedef("_Float32", text="float"), typedef("F", text="_Float32")]}}
    expect("_Float32 declared", c.run(says), 0,
           "parsed: 1 clean, 0 rejected, 0 refused, 0 layout, 0 oracle, 0 omitted, "
           "0 disagreements; 6 assertions, 0 bit-fields")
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


# a.h for the macros of subc; a compiler by itself has __GNUC__.
OWN_H = "#ifdef __GNUC__\nint h_own;\n#else\n" + parse_case.A_H + "#endif\n"
# The assertions of a.h that GCC checks after its own reading: all but those of declared types.
OWN_CHECKED = [a for a in A["asserts"] if not re.search('"(clang: |(c23: )?type |name )', a)]
NOT_SO = "FAIL a.h: not so in the reference's own reading: "


def own_line(n: int, left_out: int = 0, known: int = 0) -> str:
    """Return the line that a run prints about the references' own readings."""
    return (f"own reading: {n} assertions, {left_out} left out as what they are about is not "
            f"there; {known} headers with known differences")


def run_own(c: Case, own: dict, *extra: str, **how) -> Tuple[int, str]:
    """Run the script with --native on OWN_H; own is what the fakes do with GCC's own reading."""
    c.header("a.h", OWN_H)
    return c.run({"h_own": own, "h_a": A}, extra=list(extra), **{"native": True, **how})


def case_own_reading(c: Case) -> None:
    """The assertions after what the reference makes of a header with its own macros."""
    expect("own reading", run_own(c, {}), 0, CLEAN, own_line(len(OWN_CHECKED)), absent=("FAIL ",))
    gcc = c.compiled("gcc-assertions-h_own.i")
    check("own reading: sizes, offsets, values, no declared types",
          all(m in gcc for m in ("sizeof struct S", "offsetof T e", "value W1",
                                 "signedness enum E"))
          and "type " not in gcc and "name T" not in gcc and "struct S {" not in gcc, gcc)
    check("own reading: not by Clang on Linux", not c.compiled("clang-assertions-h_own.i"))
    refutes = {"refutes": ["sizeof struct S"]}
    expect("without --native there is none", run_own(c, {"gcc": refutes}, native=False), 0, CLEAN,
           absent=("own reading",))
    expect("Clang's own reading for macOS",
           run_own(c, {"clang": refutes}, subc=MACOS, cc=MACOS + APPLE, parse_cc=[]), 1,
           NOT_SO + "sizeof struct S")
    st, out = run_own(c, {"gcc": {
        "unknown": {"sizeof(T)": "'T' undeclared here (not in a function)",
                    "offsetof(T,": "expected specifier-qualifier-list before 'T'",
                    "struct S, a": "'struct S' has no member named 'a'"},
        "refutes": ["_Alignof T"]}}, "-v")
    expect("something that is not there", (st, out), 0, own_line(len(OWN_CHECKED) - 4, 4),
           "not in the reference's own reading of a.h: _Alignof T, offsetof T e, "
           "offsetof struct S a, sizeof T")
    everything = {"unknown": {"_Static_assert((": "'K' undeclared"}}
    c.header("a.h", "#ifdef __GNUC__\nint h_own;\n#else\n" + B_H + "#endif\n")
    expect("nothing is there", c.run({"h_own": {"gcc": everything}, "h_b": B}, native=True), 1,
           own_line(0, 1), "no assertion was checked after the reference's own reading",
           absent=("FAIL ",))
    expect("an alignment alone is a difference", run_own(c, {"gcc": {"refutes": ["_Alignof T"]}}),
           1, NOT_SO + "_Alignof T")


def case_own_reading_fails(c: Case) -> None:
    """A reading of the reference's own that it cannot check, and headers that it does not read."""
    oracle = "FAIL a.h: oracle: gcc 13.3.0: its own reading: "
    line = next(n for n, a in enumerate(OWN_CHECKED, 1) if "sizeof(T)" in a)
    expect_kind("another error", run_own(c, {"gcc": {"unknown": {"sizeof(T)": "poisoned"}}}),
                "oracle", oracle + f"subc-assertions:{line}:16: error: poisoned")
    expect_kind("an error in the text", run_own(c, {"gcc": {"assertions": "reject"}}), "oracle",
                oracle + OOPS)
    expect_kind("a compiler that is killed", run_own(c, {"gcc": {"assertions": "kill"}}), "oracle")
    expect_kind("a compiler that stops early", run_own(c, {"gcc": {"assertions": "early"}}),
                "oracle", oracle + "it did not get to the end of the assertions")
    c.header("a.h", "#ifdef __GNUC__\n#error not for you\n#endif\n" + parse_case.A_H)
    st, out = c.run(native=True)
    expect_kind("a header that is not for it", (st, out), "oracle")
    check("a header that is not for it: says why", oracle in out and "not for you" in out, out)
    st, out = c.run({"h_a": config(A, gcc={"refutes": ["sizeof T"]})}, native=True)
    expect_kind("one that is not clean is not read again", (st, out), "layout")
    check("one that is not clean: no second reason", own_line(0) in out and oracle not in out, out)


def case_differing(c: Case) -> None:
    """The differences, and the list of the known ones."""
    both = {"gcc": {"refutes": ["sizeof struct S", "offsetof T e"]}}
    fewer = {"gcc": {"refutes": ["sizeof struct S"]}}
    expect("a difference", run_own(c, both), 1, NOT_SO + "sizeof struct S", NOT_SO + "offsetof T e",
           CLEAN, "SWEEP: FAILED (1 headers)")
    size_line = f"{X86}\tsizeof struct S\tan attribute\n"
    offset_line = f"{X86}\toffsetof T e\tanother\n"
    known = c.file("known", "# comment\n" + size_line + offset_line)
    expect("known differences", run_own(c, both, "--differing", known), 0,
           own_line(len(OWN_CHECKED), known=1), absent=("FAIL ",))
    one = c.file("one", size_line + offset_line.replace(X86, "aarch64-linux-gnu"))
    expect("one known difference of two, the other of another target",
           run_own(c, both, "--differing", one), 1, NOT_SO + "offsetof T e",
           absent=(NOT_SO + "sizeof struct S",))
    expect("a known difference that is gone", run_own(c, fewer, "--differing", known), 1,
           "FAIL offsetof T e: recorded as a difference, but there is none: another",
           "SWEEP: FAILED (differences)")
    expect("one that is not met in a run of some headers",
           run_own(c, fewer, "--differing", known, "--partial"), 0, absent=("FAIL ",))
    written = os.path.join(c.tmp, "written")
    expect("nothing is written then",
           run_own(c, fewer, "--differing", known, "--write-rejected", written), 1,
           f"nothing written to {written}: the run failed")
    expect("a list of another form",
           run_own(c, {}, "--differing", c.file("bad", f"{X86}\tsizeof T\n")), 1,
           "SWEEP: FAILED (bad list of differences)")
    expect("no list", run_own(c, {}, "--differing", os.path.join(c.tmp, "none")), 1,
           "SWEEP: FAILED (no list of differences)", absent=("--write-differing",))


def case_own_totals(c: Case) -> None:
    """The recorded totals of the assertions after the reference's own reading."""
    n = len(OWN_CHECKED)
    absent_a = {"gcc": {"unknown": {"struct S, a": "'struct S' has no member named 'a'"}}}

    def run(own: Tuple[int, int], says: dict, **how) -> Tuple[int, str]:
        path = c.file("r.txt", totals_line(own=own))
        return run_own(c, says, "--rejected", path, **how)

    expect("those recorded", run((n, 0), {}), 0, CLEAN, own_line(n), absent=("totals",))
    expect("one is left out", run((n, 0), absent_a), 1, own_line(n - 1, 1),
           f"FAIL totals: own-assertions {n - 1}, fewer than the {n} recorded",
           "FAIL totals: own-left-out 1, more than the 0 recorded", "SWEEP: FAILED (totals)")
    expect("fewer checked alone", run((n + 1, 0), {}), 1,
           f"FAIL totals: own-assertions {n}, fewer than the {n + 1} recorded",
           "SWEEP: FAILED (totals)", absent=("own-left-out",))
    expect("more left out alone", run((n - 1, 0), absent_a), 1,
           "FAIL totals: own-left-out 1, more than the 0 recorded", "SWEEP: FAILED (totals)",
           absent=("own-assertions",))
    expect("more checked, fewer left out", run((n - 1, 1), {}), 0,
           f"note totals: own-assertions {n}, more than the {n - 1} recorded",
           "note totals: own-left-out 0, fewer than the 1 recorded", absent=("FAIL",))
    # A line without them, and a run without them.
    line = c.file("old.txt", totals_line())
    expect("recorded without them", run_own(c, absent_a, "--rejected", line), 0,
           own_line(n - 1, 1), "totals: own-assertions and own-left-out not judged: not recorded "
           f"for {X86} and gcc 13.3.0 + clang 18.1.3: record them with --write-rejected FILE",
           absent=("FAIL",))
    expect("the others are judged then",
           run_own(c, {}, "--rejected", c.file("old3.txt", totals_line(clean=3))), 1,
           "FAIL totals: clean 1, fewer than the 3 recorded")
    expect("without --native", run((n, 0), {}, native=False), 0,
           "totals: own-assertions and own-left-out not judged: the run is without --native",
           absent=("FAIL",))
    # Written.
    expect("written over a line without them", run_own(c, absent_a, "--write-rejected", line), 0,
           absent=("totals",))
    new = totals_line(own=(n - 1, 1))
    check("written over a line without them: the line", open_text(line) == new, open_text(line))
    better = totals_line(own=(n, 0))
    path = c.file("better.txt", better)
    expect("written though worse", run_own(c, absent_a, "--write-rejected", path), 0,
           "note totals: written though worse than those recorded: "
           + better.split("\t")[3].strip() + " -> " + new.split("\t")[3].strip())
    expect("written without --native",
           run_own(c, {}, "--write-rejected", path, native=False), 0,
           "note totals: written though worse than those recorded: "
           + new.split("\t")[3].strip() + " -> " + totals_line().split("\t")[3].strip())
    check("written without --native: the line", open_text(path) == totals_line(), open_text(path))


def case_keep(c: Case) -> None:
    """--keep has the files of a header that fails."""
    kept = os.path.join(c.tmp, "keep")
    c.run({"h_a": config(A, gcc={"refutes": ["sizeof T"]})}, extra=["--keep", kept])
    found = os.path.join(kept, "0-a.h.parse")
    check("--keep: the files of a header that fails", os.path.isdir(found)
          and {"gcc-assertions.i", "gcc-objects.i", "subc.txt"} <= set(os.listdir(found)),
          repr(os.listdir(kept)) if os.path.isdir(kept) else "no directory")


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
    ("refused_forms", case_refused_forms),
    ("write_refused", case_write_refused),
    ("nothing", case_nothing),
    ("rejected", case_rejected),
    ("write_rejected", case_write_rejected),
    ("totals", case_totals),
    ("own_assertion", case_own_assertion),
    ("compilers", case_compilers),
    ("float_keywords", case_float_keywords),
    ("own_reading", case_own_reading),
    ("own_reading_fails", case_own_reading_fails),
    ("differing", case_differing),
    ("own_totals", case_own_totals),
    ("keep", case_keep),
]


if __name__ == "__main__":
    sys.exit(parse_case.run_cases(CASES, sys.argv[1:]))
