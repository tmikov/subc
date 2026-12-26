#!/usr/bin/env python3
"""
test_measure.py - tests of utils/measure-layout.py.

The compilers are played by tests/measure/fake_cc.py, installed as `clang`, `gcc` and
`aarch64-linux-gnu-gcc` in a temporary directory that is the whole PATH of the script, so no
compiler is needed. Each case runs the script on a one-fixture file and checks its status, what
it printed and whether it wrote its output file; the cases without a compiler check the parser
and the generated C.

Usage: test_measure.py [PATTERN]   (runs the cases whose names contain PATTERN)
"""

import os
import shlex
import subprocess
import sys
import tempfile
from typing import List, Optional

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(os.path.dirname(os.path.dirname(HERE)), "utils", "measure-layout.py")
FAKE = os.path.join(HERE, "fake_cc.py")
COMPILERS = ["clang", "gcc", "aarch64-linux-gnu-gcc"]
TARGETS = "x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos"

# The fixture that fake_cc.py answers for.
FIXTURE = """fixture f
struct S
  int a :3
end
"""

# The fixture that fake_cc.py answers for in the mode `nested`: two bit-fields named `x`.
NESTED_FIXTURE = """fixture f
struct S
  struct
    uint x :3
  end a
  struct
    char pad
    uint x :5
  end b
end
"""

# The fixture that fake_cc.py answers for in the mode `trailing`: a nested record packed after
# its closing brace, whose layout Clang's dump gives wrong.
TRAILING_FIXTURE = """fixture f
struct S
  struct
    uint x :3
  end packed n
  uint y :5
end
"""

# The fixture that fake_cc.py answers for in the mode `via-tag`: a record that uses such a
# record by its tag, whose layout Clang's dump also gives wrong.
VIA_TAG_FIXTURE = """fixture f
struct S
  struct
    uint x :3
  end packed n
end
struct T
  struct:S s
  uint y :5
end
"""

FAILED: List[str] = []


def check(cond: bool, what: str, detail: str = "") -> None:
    if not cond:
        FAILED.append(what)
        print(f"FAIL: {what}" + (f"\n{detail}" if detail else ""))


class Case:
    """A temporary directory with the fixture file and the fake compilers."""

    def __init__(self, tmp: str):
        self.tmp = tmp
        self.bin = os.path.join(tmp, "bin")
        os.mkdir(self.bin)
        for name in COMPILERS:
            path = os.path.join(self.bin, name)
            with open(path, "w") as f:
                f.write(f"#!/bin/sh\nexec {shlex.quote(sys.executable)} -B "
                        f"{shlex.quote(FAKE)} --fake-name={name} \"$@\"\n")
            os.chmod(path, 0o755)
        self.fixtures = os.path.join(tmp, "fixtures.txt")
        self.write_fixtures(FIXTURE)
        self.out = os.path.join(tmp, "expected.txt")

    def write_fixtures(self, text: str) -> None:
        with open(self.fixtures, "w") as f:
            f.write(text)

    def run(self, mode: str, path: Optional[str] = None, extra: Optional[List[str]] = None):
        env = dict(os.environ)
        env["PATH"] = path if path is not None else self.bin
        env["FAKE_CC_MODE"] = mode
        env["PYTHONDONTWRITEBYTECODE"] = "1"
        cmd = [sys.executable, "-B", SCRIPT, self.fixtures, "--expect", self.out, "--md",
               os.path.join(self.tmp, "report.md")] + (extra or [])
        return subprocess.run(cmd, capture_output=True, text=True, env=env)

    def expect_success(self, what: str, mode: str, expected: str) -> None:
        """The run ends with status 0 and writes the expectation file, holding expected."""
        p = self.run(mode)
        check(p.returncode == 0, f"{what}: status 0", p.stderr)
        text = ""
        if os.path.exists(self.out):
            with open(self.out) as f:
                text = f.read()
        check(expected in text, f"{what}: the expectations", text)

    def expect_failure(self, what: str, mode: str, message: str,
                       path: Optional[str] = None) -> None:
        """The run ends with status 1, prints the message and writes no output file."""
        p = self.run(mode, path)
        detail = f"status {p.returncode}\nstderr:\n{p.stderr}"
        check(p.returncode == 1, f"{what}: status 1", detail)
        check(message in p.stderr, f"{what}: the message {message!r}", detail)
        check("no output written" in p.stderr, f"{what}: says that nothing is written", detail)
        check(not os.path.exists(self.out), f"{what}: no expectation file")
        check(not os.path.exists(os.path.join(self.tmp, "report.md")), f"{what}: no report")


def case_good(c: Case) -> None:
    p = c.run("good")
    check(p.returncode == 0, "good: status 0", p.stderr)
    with open(c.out) as f:
        text = f.read()
    check(f"expect {TARGETS} struct:S size=4 align=4 a=b0:3\n" in text,
          "good: the expectation of every target", text)


def case_both_reject(c: Case) -> None:
    p = c.run("reject")
    check(p.returncode == 0, "both reject: status 0", p.stderr)
    with open(c.out) as f:
        text = f.read()
    check(f"fixture f\nstruct S\n  int a :3\nend\nexpect {TARGETS} error\n" in text,
          "both reject: an error on every target", text)


def case_missing_compiler(c: Case) -> None:
    c.expect_failure("missing compiler", "good", "cannot run 'clang'", path="/nonexistent")


def case_silent(c: Case) -> None:
    c.expect_failure("silent compiler", "silent", "-dumpmachine` failed")


def case_no_output(c: Case) -> None:
    c.expect_failure("no assembler output", "no-output", "wrote no assembler output")


def case_empty_output(c: Case) -> None:
    c.expect_failure("empty assembler output", "empty-output", "no data for m__")


def case_fail_quiet(c: Case) -> None:
    c.expect_failure("failure without an error", "fail-quiet",
                     "returned 1 without an error for the source")


def case_crash_signal(c: Case) -> None:
    c.expect_failure("killed compiler", "crash-signal", "was killed by signal 9")


def case_crash_message(c: Case) -> None:
    c.expect_failure("crashed compiler", "crash-message", "crashed")


def case_wrong_arch(c: Case) -> None:
    c.expect_failure("compiler for another machine", "wrong-arch",
                     "`gcc` is a compiler for mips-linux-gnu")


def case_partly_rejected(c: Case) -> None:
    c.expect_failure("partly rejected", "reject-gcc", "fixture f: rejected by gcc for")


def case_noncontiguous(c: Case) -> None:
    c.expect_failure("non-contiguous bit-field", "noncontiguous",
                     "the bits of -1 are not contiguous: [0, 2]")


def case_not_lowest(c: Case) -> None:
    c.expect_failure("value 1 not at the lowest bit", "not-lowest",
                     "the value 1 sets bits [1], not bit 0")


def case_short_data(c: Case) -> None:
    c.expect_failure("short data", "short-data", "m__ has 16 bytes, not 24")


def case_no_bitfield_data(c: Case) -> None:
    c.expect_failure("no bit-field data", "no-bitfield", "no data for bfa0__ or bfb0__")


def case_dump_mismatch(c: Case) -> None:
    c.expect_failure("dump mismatch", "dump-mismatch",
                     "Clang's layout dump says bit 1 width 3, the data bit 0 width 3")


def case_dump_missing(c: Case) -> None:
    c.expect_failure("not in the dump", "dump-missing", "not in Clang's layout dump")


def case_rejected_with_follow_up(c: Case) -> None:
    c.expect_success("rejected, an error in the measurements following", "reject-follow",
                     f"expect {TARGETS} error\n")


def case_error_in_measurements_only(c: Case) -> None:
    c.expect_failure("an error in the measurements only", "reject-measure",
                     "an error in the measurements, none in the fixture: initializer element")


def case_driver_error(c: Case) -> None:
    c.expect_failure("an error of the driver", "reject-driver",
                     "an error that is not the fixture's: clang: error: unable to open")


def case_fatal_error_in_source(c: Case) -> None:
    c.expect_failure("a fatal error located in the source", "fatal-source",
                     "an error that is not the fixture's: ")


def case_nested_same_name(c: Case) -> None:
    c.write_fixtures(NESTED_FIXTURE)
    c.expect_success("bit-fields of one name in two nested records", "nested",
                     f"expect {TARGETS} struct:S size=8 align=4 a=0 b=4 b.pad=4 a.x=b0:3 "
                     f"b.x=b40:5\n")


def case_nested_trailing_attrs(c: Case) -> None:
    c.write_fixtures(TRAILING_FIXTURE)
    c.expect_success("a nested record packed after its brace", "trailing",
                     f"expect {TARGETS} struct:S size=4 align=4 n=0 n.x=b0:3 y=b8:5\n")


def case_trailing_attrs_via_tag(c: Case) -> None:
    c.write_fixtures(VIA_TAG_FIXTURE)
    c.expect_success("a record that uses one packed after its brace", "via-tag",
                     f"expect {TARGETS} struct:T size=4 align=4 s=0 y=b8:5\n")


def case_disagreement(c: Case) -> None:
    c.expect_success(
        "GCC and Clang disagree", "gcc-lower",
        "expect x86_64-linux-gnu,aarch64-linux-gnu struct:S size=4 align=1 a=b0:3\n"
        "expect arm64-apple-macos,x86_64-apple-macos struct:S size=4 align=4 a=b0:3\n"
        "# x86_64-linux-gnu: GCC and Clang disagree; Clang gives struct:S size=4 align=4 a=b0:3\n"
        "# aarch64-linux-gnu: GCC and Clang disagree; Clang gives struct:S size=4 align=4 "
        "a=b0:3\n")


def case_arrays_clang(c: Case) -> None:
    c.write_fixtures(FIXTURE + "arrays clang\n")
    c.expect_success(
        "`arrays clang`", "gcc-lower",
        f"end\narrays clang\nexpect {TARGETS} struct:S size=4 align=4 a=b0:3\n"
        "# x86_64-linux-gnu: GCC and Clang disagree; GCC gives struct:S size=4 align=1 a=b0:3\n"
        "# aarch64-linux-gnu: GCC and Clang disagree; GCC gives struct:S size=4 align=1 a=b0:3\n")
    # The expectation file is a fixture file with the same results.
    with open(c.out) as f:
        text = f.read()
    c.write_fixtures(text)
    c.expect_success("`arrays clang` read back", "gcc-lower", text)


def case_arrays_clang_agree(c: Case) -> None:
    c.write_fixtures(FIXTURE + "arrays clang\n")
    c.expect_failure("`arrays clang` where the two agree", "good",
                     "fixture f: `arrays clang`, but GCC and Clang agree for x86_64-linux-gnu")


def case_arrays_clang_agree_once(c: Case) -> None:
    c.write_fixtures(FIXTURE + "arrays clang\n")
    c.expect_failure("`arrays clang` where the two agree for one target", "gcc-lower-arm",
                     "fixture f: `arrays clang`, but GCC and Clang agree for x86_64-linux-gnu")


def case_only_with_expect(c: Case) -> None:
    p = c.run("good", extra=["--only", "f"])
    detail = f"status {p.returncode}\nstderr:\n{p.stderr}"
    check(p.returncode == 2, "--only with --expect: status 2", detail)
    check("cannot go with --only" in p.stderr, "--only with --expect: the message", detail)
    check(not os.path.exists(c.out), "--only with --expect: no expectation file")


def generated_c(c: Case, text: str) -> str:
    c.write_fixtures(text)
    p = subprocess.run([sys.executable, "-B", SCRIPT, c.fixtures, "--c", "f"],
                       capture_output=True, text=True)
    check(p.returncode == 0, "generated C: status 0", p.stderr)
    return p.stdout


def case_attribute_attachment(c: Case) -> None:
    out = generated_c(c, """fixture f
enum E packed aligned(16) 1 0x10
pack 2
struct S
  char a
  struct
    char x
  end packed alignas(8)
  pack push 1
  struct
    int y
  end aligned(4) n aligned(8)
  pack pop
  struct packed
    char z
  end alignas(2) m packed
end
""")
    for line in [
        "enum __attribute__((packed)) E { E_0 = 1, E_1 = 0x10 } __attribute__((aligned(16)));",
        "#pragma pack(2)",
        "  _Alignas(8) struct {\n    char x;\n  } __attribute__((packed));",
        "  #pragma pack(push, 1)",
        "  struct {\n    int y;\n  } __attribute__((aligned(4))) n __attribute__((aligned(8)));",
        "  #pragma pack(pop)",
        "  _Alignas(2) struct __attribute__((packed)) {\n    char z;\n  } m "
        "__attribute__((packed));",
    ]:
        check(line in out, f"generated C: {line!r}", out)


def case_atomic_types(c: Case) -> None:
    out = generated_c(c, """fixture f
arrays clang
typedef T atomic:int aligned(16)
typedef A atomic:T
enum E 0
struct S packed
  atomic:enum:E e
  atomic:T t[2][3] aligned(2)
end
object o atomic:struct:S alignas(32)
object p atomic:ptr
object q[3][2] atomic:int aligned(16)
""")
    for line in [
        "/* fixture f */\ntypedef _Atomic(int) T __attribute__((aligned(16)));\n",
        "typedef _Atomic(T) A;",
        "  _Atomic(enum E) e;",
        "  _Atomic(T) t[2][3] __attribute__((aligned(2)));",
        "_Alignas(32) _Atomic(struct S) o;",
        "_Atomic(void *) p;",
        "_Atomic(int) q[3][2] __attribute__((aligned(16)));",
        "  sizeof(q), /* object q.size */",
    ]:
        check(line in out, f"generated C: {line!r}", out)


def case_qualified_types(c: Case) -> None:
    out = generated_c(c, """fixture f
typedef C const:int aligned(2)
typedef T[2][3] volatile:C aligned(16)
struct S
  const:volatile:ptr p
  T t[2]
  volatile:const:atomic:C a
end
object o[4] const:T
""")
    for line in [
        "/* fixture f */\ntypedef int const C __attribute__((aligned(2)));\n",
        "\ntypedef C volatile T[2][3] __attribute__((aligned(16)));\n",
        "  void * const volatile p;",
        "  T t[2];",
        "  _Atomic(C) volatile const a;",
        "\nT const o[4];",
        "  sizeof(T), /* typedef T.size */",
        "  _Alignof(T), /* typedef T.align */",
    ]:
        check(line in out, f"generated C: {line!r}", out)


def expect_bad_fixture(c: Case, text: str, message: str) -> None:
    c.write_fixtures(text)
    p = c.run("good")
    detail = f"status {p.returncode}\nstderr:\n{p.stderr}"
    check(p.returncode == 2, f"bad fixture {message!r}: status 2", detail)
    check(message in p.stderr, f"bad fixture: the message {message!r}", detail)
    check(not os.path.exists(c.out), f"bad fixture {message!r}: no expectation file")


def case_bad_fixtures(c: Case) -> None:
    expect_bad_fixture(c, "fixture f\nstruct S\n  itn a\nend\n", "line 3: unknown type 'itn'")
    expect_bad_fixture(c, "fixture f\nenum E aligned(4)\n", "line 2: an enumeration needs values")
    expect_bad_fixture(c, "fixture f\npack 2 3\n", "line 2: bad pack '2 3'")
    expect_bad_fixture(c, "fixture f\nstruct S\n  struct\n  end packed n x\nend\n",
                       "line 4: bad attribute 'x'")
    expect_bad_fixture(c, "fixture f\nfixture f\n", "line 2: a fixture needs a name of its own")
    expect_bad_fixture(c, "fixture f\nstruct S\n  char c\n  int size\nend\n",
                       "line 4: a member may not be named 'size'")
    expect_bad_fixture(c, "fixture f\nstruct S\n  struct\n    int x\n  end packed align[2]\nend\n",
                       "line 5: a member may not be named 'align'")
    expect_bad_fixture(c, "fixture f\nobject o atomic:itn\n", "line 2: unknown type 'itn'")
    expect_bad_fixture(c, "fixture f\nobject o[] int\n", "line 2: object NAME[DIM]... TYPE")
    expect_bad_fixture(c, "fixture f\nobject o[2 int\n", "line 2: object NAME[DIM]... TYPE")
    expect_bad_fixture(c, "fixture f\ntypedef T[] int\n", "line 2: typedef NAME[DIM]... TYPE")
    expect_bad_fixture(c, "fixture f\ntypedef T[2] int\nobject o T[2]\n",
                       "line 3: unknown type 'T[2]'")
    expect_bad_fixture(c, "fixture f\nobject o atomic:atomic:int\n",
                       "line 2: unknown type 'atomic:atomic:int'")
    expect_bad_fixture(c, "fixture f\nobject o const:volatile:const:int\n",
                       "line 2: unknown type 'const:volatile:const:int'")
    expect_bad_fixture(c, "fixture f\nobject o atomic:const:int\n",
                       "line 2: unknown type 'atomic:const:int'")
    expect_bad_fixture(c, "fixture f\nobject o const:itn\n", "line 2: unknown type 'itn'")
    expect_bad_fixture(c, "fixture f\narrays gcc\n", "line 2: `arrays clang`, once in a fixture")
    expect_bad_fixture(c, "fixture f\narrays clang\narrays clang\n",
                       "line 3: `arrays clang`, once in a fixture")
    expect_bad_fixture(c, "fixture f\nstruct S\n  arrays clang\nend\n",
                       "line 3: unknown type 'arrays'")


CASES = [
    ("good", case_good),
    ("both_reject", case_both_reject),
    ("missing_compiler", case_missing_compiler),
    ("silent", case_silent),
    ("no_output", case_no_output),
    ("empty_output", case_empty_output),
    ("fail_quiet", case_fail_quiet),
    ("crash_signal", case_crash_signal),
    ("crash_message", case_crash_message),
    ("wrong_arch", case_wrong_arch),
    ("partly_rejected", case_partly_rejected),
    ("noncontiguous", case_noncontiguous),
    ("not_lowest", case_not_lowest),
    ("short_data", case_short_data),
    ("no_bitfield_data", case_no_bitfield_data),
    ("dump_mismatch", case_dump_mismatch),
    ("dump_missing", case_dump_missing),
    ("rejected_with_follow_up", case_rejected_with_follow_up),
    ("error_in_measurements_only", case_error_in_measurements_only),
    ("driver_error", case_driver_error),
    ("fatal_error_in_source", case_fatal_error_in_source),
    ("nested_same_name", case_nested_same_name),
    ("nested_trailing_attrs", case_nested_trailing_attrs),
    ("trailing_attrs_via_tag", case_trailing_attrs_via_tag),
    ("disagreement", case_disagreement),
    ("arrays_clang", case_arrays_clang),
    ("arrays_clang_agree", case_arrays_clang_agree),
    ("arrays_clang_agree_once", case_arrays_clang_agree_once),
    ("only_with_expect", case_only_with_expect),
    ("attribute_attachment", case_attribute_attachment),
    ("atomic_types", case_atomic_types),
    ("qualified_types", case_qualified_types),
    ("bad_fixtures", case_bad_fixtures),
]


def main(argv: List[str]) -> int:
    """Run the cases whose names contain the pattern given, or all of them."""
    pattern = argv[0] if argv else ""
    for name, fn in CASES:
        if pattern not in name:
            continue
        with tempfile.TemporaryDirectory(prefix="measure-test-") as tmp:
            fn(Case(tmp))
    if FAILED:
        print(f"{len(FAILED)} checks failed")
        return 1
    print("all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
