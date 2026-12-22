#!/usr/bin/env python3
"""
test_measure_consteval.py - tests of utils/measure-consteval.py.

Clang is played by tests/measure/fake_consteval_cc.py, installed as `clang` in a temporary
directory that is the whole PATH of the script, so no compiler is needed. Each case runs the
script on a small case file and checks its status, what it printed and whether it wrote its
output file; the cases without a compiler check the parser, the generated C, the generator and
that the committed case and expectation files agree with it.

Usage: test_measure_consteval.py [PATTERN]   (runs the cases whose names contain PATTERN)
"""

import os
import shlex
import subprocess
import sys
import tempfile
from typing import List, Optional

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
SCRIPT = os.path.join(ROOT, "utils", "measure-consteval.py")
FAKE = os.path.join(HERE, "fake_consteval_cc.py")
CASES_FILE = os.path.join(ROOT, "tests", "consteval", "cases.txt")
EXPECTED_FILE = os.path.join(ROOT, "tests", "consteval", "expected.txt")
ALL = "x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos"

# The cases that fake_consteval_cc.py answers for, and the expectations they must give.
GOOD_CASES = """# a comment that is kept
case ovf int add 2147483647 1
case d2i double conv:int 0x1.8p+0
case i2d int conv:double 3
case div0 int div 1 0
case ldnan long_double div 0x0p+0 -0x0p+0
case shovf int shl 2 31
case cint _Complex_int mul (1,2) (3,-4)
case mixed _Complex_double add double:0x1p+0 (0x1p+0,-0x0p+0)
case tochar int conv:char 200
case half _Float16 add 0x1.004p+0 0x1p-11
"""

GOOD_EXPECTED = f"""# a comment that is kept
case ovf int add 2147483647 1
expect {ALL} value=-2147483648 problem=overflow ub
case d2i double conv:int 0x1.8p+0
expect {ALL} value=1
case i2d int conv:double 3
expect {ALL} value=f:4008000000000000
case div0 int div 1 0
expect {ALL} novalue problem=div-by-zero
case ldnan long_double div 0x0p+0 -0x0p+0
expect x86_64-linux-gnu,x86_64-apple-macos value=f:7fffc000000000000000 problem=float-div-by-zero ub
expect aarch64-linux-gnu value=f:7fff8000000000000000000000000000 problem=float-div-by-zero ub
expect arm64-apple-macos value=f:7ff8000000000000 problem=float-div-by-zero ub
case shovf int shl 2 31
expect {ALL} value=0 problem=shift-discards-bits
case cint _Complex_int mul (1,2) (3,-4)
expect {ALL} value=(11,2)
case mixed _Complex_double add double:0x1p+0 (0x1p+0,-0x0p+0)
expect {ALL} value=(f:4000000000000000,f:8000000000000000)
case tochar int conv:char 200
expect x86_64-linux-gnu,arm64-apple-macos,x86_64-apple-macos value=-56
expect aarch64-linux-gnu value=200
case half _Float16 add 0x1.004p+0 0x1p-11
expect {ALL} value=f:3c02
"""

FAILED: List[str] = []


def check(cond: bool, what: str, detail: str = "") -> None:
    if not cond:
        FAILED.append(what)
        print(f"FAIL: {what}" + (f"\n{detail}" if detail else ""))


def read(path: str) -> str:
    with open(path) as f:
        return f.read()


class Case:
    """A temporary directory with the case file and the fake compiler."""

    def __init__(self, tmp: str):
        self.tmp = tmp
        self.bin = os.path.join(tmp, "bin")
        os.mkdir(self.bin)
        path = os.path.join(self.bin, "clang")
        with open(path, "w") as f:
            f.write(f"#!/bin/sh\nexec {shlex.quote(sys.executable)} -B "
                    f"{shlex.quote(FAKE)} --fake-name=clang \"$@\"\n")
        os.chmod(path, 0o755)
        self.cases = os.path.join(tmp, "cases.txt")
        self.write_cases(GOOD_CASES)
        self.out = os.path.join(tmp, "expected.txt")

    def write_cases(self, text: str) -> None:
        with open(self.cases, "w") as f:
            f.write(text)

    def run(self, mode: str = "good", path: Optional[str] = None,
            extra: Optional[List[str]] = None, expect: bool = True, cases: Optional[str] = None):
        env = dict(os.environ)
        env["PATH"] = path if path is not None else self.bin
        env["FAKE_CC_MODE"] = mode
        env["PYTHONDONTWRITEBYTECODE"] = "1"
        cmd = [sys.executable, "-B", SCRIPT, cases or self.cases]
        if expect:
            cmd += ["--expect", self.out]
        return subprocess.run(cmd + (extra or []), capture_output=True, text=True, env=env)

    def expect_failure(self, what: str, mode: str, message: str,
                       path: Optional[str] = None) -> None:
        """The run ends with status 1, prints the message and writes no output file."""
        p = self.run(mode, path)
        detail = f"status {p.returncode}\nstderr:\n{p.stderr}"
        check(p.returncode == 1, f"{what}: status 1", detail)
        check(message in p.stderr, f"{what}: the message {message!r}", detail)
        check("no output written" in p.stderr, f"{what}: says that nothing is written", detail)
        check(not os.path.exists(self.out), f"{what}: no expectation file")


def expectations(text: str) -> str:
    """The text without the header the script writes (its lines start with `##`)."""
    return "".join(l + "\n" for l in text.splitlines() if not l.startswith("##"))


def case_round_trip(c: Case) -> None:
    p = c.run()
    check(p.returncode == 0, "round trip: status 0", p.stderr)
    text = read(c.out) if os.path.exists(c.out) else ""
    check(expectations(text) == GOOD_EXPECTED, "round trip: the expectations",
          f"got:\n{text}\nwanted:\n{GOOD_EXPECTED}")
    # The expectation file read back as a case file gives the same expectations.
    again = os.path.join(c.tmp, "again.txt")
    p = c.run(cases=c.out, expect=False, extra=["--expect", again])
    check(p.returncode == 0, "round trip: the expectation file read back: status 0", p.stderr)
    check(os.path.exists(again) and read(again) == text,
          "round trip: the expectation file read back: the same text")


def case_stdout_without_expect(c: Case) -> None:
    p = c.run(expect=False)
    check(p.returncode == 0, "no --expect: status 0", p.stderr)
    check(expectations(p.stdout) == GOOD_EXPECTED, "no --expect: the expectations on stdout",
          p.stdout)


def case_only(c: Case) -> None:
    p = c.run(expect=False, extra=["--only", "i2d", "tochar"])
    check(p.returncode == 0, "--only: status 0", p.stderr)
    want = (f"case i2d int conv:double 3\nexpect {ALL} value=f:4008000000000000\n"
            f"case tochar int conv:char 200\n")
    check(want in p.stdout and "ovf" not in p.stdout, "--only: only those cases", p.stdout)


def case_missing_compiler(c: Case) -> None:
    c.expect_failure("missing compiler", "good", "cannot run 'clang'", path="/nonexistent")


def case_silent(c: Case) -> None:
    c.expect_failure("silent compiler", "silent", "-dumpmachine` failed")


def case_old_version(c: Case) -> None:
    c.expect_failure("another version of Clang", "old-version", "Clang 17.0.6, not Clang 18")


def case_crash_signal(c: Case) -> None:
    c.expect_failure("killed compiler", "crash-signal", "was killed by signal 9")


def case_crash_message(c: Case) -> None:
    c.expect_failure("crashed compiler", "crash-message", "crashed")


def case_unlocated_error(c: Case) -> None:
    c.expect_failure("an error not located in the source", "unlocated",
                     "a diagnostic not located in the generated source: clang: error: unable")


def case_fatal_error(c: Case) -> None:
    c.expect_failure("a fatal error located in the source", "fatal-source",
                     "a fatal error: ")


def case_short_data(c: Case) -> None:
    c.expect_failure("unreadable data", "short-data", "r_ovf has 2 bytes, not 4")


def case_no_data(c: Case) -> None:
    c.expect_failure("missing data", "no-data", "no data for r_ovf")


def case_unknown_note(c: Case) -> None:
    c.expect_failure("an unknown note", "unknown-note",
                     "case ovf: a note the script cannot map: a note nobody has seen")


def case_refused_without_problem(c: Case) -> None:
    c.expect_failure("a value refused without a problem", "no-note",
                     "case div0: refused without a problem")


def case_late_error(c: Case) -> None:
    c.expect_failure("an error after a value probe that succeeds", "late-error",
                     "a diagnostic not located in the generated source: clang: error: injected")


def case_error_status0(c: Case) -> None:
    c.expect_failure("a located error in a value probe that succeeds", "error-status0",
                     "value probe, x86_64-linux-gnu: clang returned 0 with an error")


def case_exit_70(c: Case) -> None:
    c.expect_failure("a value probe that exits with 70", "exit-70",
                     "value probe, x86_64-linux-gnu: clang returned 70, not 0 or 1")


def case_exit_70_problem(c: Case) -> None:
    c.expect_failure("a problem probe that exits with 70", "exit-70-problem",
                     "problem probe, x86_64-linux-gnu: clang returned 70, not 0 or 1")


def case_unexpected_error(c: Case) -> None:
    c.expect_failure("a value refused with an unexpected error", "bad-error",
                     "case div0: an error the script does not expect: fake: an unexpected error")


def case_unknown_warning(c: Case) -> None:
    c.expect_failure("an unknown warning in the problem probe", "unknown-warning",
                     "a diagnostic the script cannot map: warning: a warning nobody has seen")


def case_only_with_expect(c: Case) -> None:
    p = c.run(extra=["--only", "ovf"])
    detail = f"status {p.returncode}\nstderr:\n{p.stderr}"
    check(p.returncode == 2, "--only with --expect: status 2", detail)
    check("cannot go with --only" in p.stderr, "--only with --expect: the message", detail)
    check(not os.path.exists(c.out), "--only with --expect: no expectation file")


def generated_c(c: Case, line: str) -> str:
    c.write_cases(line + "\n")
    name = line.split()[1]
    p = subprocess.run([sys.executable, "-B", SCRIPT, c.cases, "--c", name],
                       capture_output=True, text=True)
    check(p.returncode == 0, f"generated C of {line!r}: status 0", p.stderr)
    return p.stdout


def case_generated_c(c: Case) -> None:
    rows = [
        ("case a double conv:int 0x1.8p+0", "int r_a = ((int)0x1.8p+0);"),
        ("case a int conv:double -3", "double r_a = ((double)((int)-3LL));"),
        ("case a int shl 1 __int128:200",
         "int r_a = (((int)1ULL) << ((__int128)(((unsigned __int128)0ULL << 64) | 200ULL)));"),
        ("case a __int128 div -170141183460469231731687303715884105728 -1",
         "__int128 r_a = (((__int128)(((unsigned __int128)9223372036854775808ULL << 64) | "
         "0ULL)) / ((__int128)(((unsigned __int128)18446744073709551615ULL << 64) | "
         "18446744073709551615ULL)));"),
        ("case a long_long sub -9223372036854775808 1",
         "long long r_a = (((long long)(-9223372036854775807LL - 1)) - ((long long)1ULL));"),
        ("case a float add nan:0x123 -inf",
         "float r_a = (__builtin_nanf(\"0x123\") + (-__builtin_inff()));"),
        ("case a long_double mul max -true_min",
         "long double r_a = (__LDBL_MAX__ * (-__LDBL_DENORM_MIN__));"),
        ("case a _Complex_double div (0x1p+0,-nan) (min,0x0p+0)",
         "_Complex double r_a = (__builtin_complex(0x1p+0, (-__builtin_nan(\"\"))) / "
         "__builtin_complex(__DBL_MIN__, 0x0p+0));"),
        ("case a _Complex_int real (5,-3)",
         "int r_a = (__real__ ((_Complex int)((int)5ULL) + ((int)-3LL) * 1i));"),
        ("case a double lt -0x0p+0 0x1p-1074", "int r_a = ((-0x0p+0) < 0x1p-1074);"),
        ("case a _Complex_float conj (0x1p+0,0x1p+1)",
         "_Complex float r_a = (~__builtin_complex(0x1p+0f, 0x1p+1f));"),
        ("case a _Complex_double mul (0x1p+0,0x1p+1) double:nan:0x2",
         "_Complex double r_a = (__builtin_complex(0x1p+0, 0x1p+1) * __builtin_nan(\"0x2\"));"),
        ("case a _Complex_long_double sub long_double:-0x1p+0 (inf,-0x0p+0)",
         "_Complex long double r_a = ((-0x1p+0L) - __builtin_complex(__builtin_infl(), "
         "(-0x0p+0L)));"),
        ("case a _Complex_float eq float:max (max,0x0p+0)",
         "int r_a = (__FLT_MAX__ == __builtin_complex(__FLT_MAX__, 0x0p+0f));"),
        ("case a _Float16 sub nan:0x1ff -max",
         "_Float16 r_a = (__builtin_nanf16(\"0x1ff\") - (-__FLT16_MAX__));"),
        ("case a _Float16 div 0x1.ffcp+15 true_min",
         "_Float16 r_a = (0x1.ffcp+15f16 / __FLT16_DENORM_MIN__);"),
        ("case a double conv:_Float16 0x1.0020000001p+0",
         "_Float16 r_a = ((_Float16)0x1.0020000001p+0);"),
        ("case a _Complex__Float16 mul (0x1p+0,inf) _Float16:-0x1p-24",
         "_Complex _Float16 r_a = (((_Complex _Float16)__builtin_complex((float)0x1p+0f16, "
         "(float)__builtin_inff16())) * (-0x1p-24f16));"),
        ("case a _Complex_double div (nan:0x1,0x1p+0) (nan:0x2,0x0p+0)",
         "_Complex double r_a = (__builtin_complex(__builtin_nan(\"0x1\"), 0x1p+0) / "
         "__builtin_complex(__builtin_nan(\"0x2\"), 0x0p+0));"),
    ]
    for line, want in rows:
        out = generated_c(c, line)
        check(want in out, f"generated C of {line!r}", out)
    out = generated_c(c, "case a int add 2147483647 1")
    for want in ["const int ci_ = 0;",
                 "enum { e_a = ci_ + (((((int)2147483647ULL) + ((int)1ULL))) != 0) };",
                 "int a_a[(ci_ + (((((int)2147483647ULL) + ((int)1ULL))) != 0)) ? 1 : 2];"]:
        check(want in out, f"generated C of the problem probe: {want!r}", out)


def expect_bad_cases(c: Case, text: str, message: str) -> None:
    c.write_cases(text)
    p = c.run()
    detail = f"status {p.returncode}\nstderr:\n{p.stderr}"
    check(p.returncode == 2, f"bad case {message!r}: status 2", detail)
    check(message in p.stderr, f"bad case: the message {message!r}", detail)
    check(not os.path.exists(c.out), f"bad case {message!r}: no expectation file")


def case_bad_cases(c: Case) -> None:
    rows = [
        ("case a itn add 1 2\n", "line 1: unknown type 'itn'"),
        ("case a int fma 1 2\n", "line 1: unknown operator 'fma'"),
        ("case a int add 1\n", "line 1: add takes 2 operands, not 1"),
        ("case a short add 1 2\n", "line 1: add does not take operands of type short"),
        ("case a double rem 0x1p+0 0x1p+0\n", "line 1: rem does not take operands of type double"),
        ("case a int add 2147483648 1\n", "line 1: 2147483648 is not a value of type int"),
        ("case a unsigned add -1 1\n", "line 1: -1 is not a value of type unsigned"),
        ("case a char conv:int 200\n", "line 1: 200 is not a value of type char"),
        ("case a float add 0x1.000001p+0 0x1p+0\n",
         "line 1: 0x1.000001p+0 is not exact in the format of float"),
        ("case a long_double add 0x1p+1024 0x1p+0\n",
         "line 1: 0x1p+1024 is out of the range of long double on arm64-apple-macos"),
        ("case a long_double add 0x1p-1075 0x1p+0\n",
         "line 1: 0x1p-1075 is out of the range of long double on arm64-apple-macos"),
        ("case a float add nan:0x400000 0x1p+0\n",
         "line 1: nan:0x400000: the payload does not fit float"),
        ("case a _Float16 add 0x1.002p+0 0x1p+0\n",
         "line 1: 0x1.002p+0 is not exact in the format of _Float16"),
        ("case a _Float16 add nan:0x200 0x1p+0\n",
         "line 1: nan:0x200: the payload does not fit _Float16"),
        ("case a _Complex__Float16 add float:0x1p+0 (0x1p+0,0x0p+0)\n",
         "line 1: float:0x1p+0: a real operand of type float, not _Float16"),
        ("case a int shl 1 short:3\n", "line 1: short:3: a shift count of type short"),
        ("case a _Complex_double real 0x1p+0\n", "line 1: (RE,IM) expected, not '0x1p+0'"),
        ("case a int real 1\n", "line 1: real does not take operands of type int"),
        ("case a int conv:itn 1\n", "line 1: unknown type 'itn'"),
        ("case a _Complex_double add float:0x1p+0 (0x1p+0,0x0p+0)\n",
         "line 1: float:0x1p+0: a real operand of type float, not double"),
        ("case a _Complex_double add double:0x1p+0 double:0x1p+0\n",
         "line 1: only one operand may be real"),
        ("case a _Complex_int add int:1 (1,0)\n",
         "line 1: int:1: a real operand of a type that is not complex floating"),
        ("case a double add double:0x1p+0 0x1p+0\n",
         "line 1: double:0x1p+0: a real operand of a type that is not complex floating"),
        ("case a _Complex_double mul double:nan:0x8000000000000 (0x1p+0,0x0p+0)\n",
         "line 1: nan:0x8000000000000: the payload does not fit double"),
        ("case a _Complex_double conj double:0x1p+0\n",
         "line 1: (RE,IM) expected, not 'double:0x1p+0'"),
        ("case a int add 1 2\ncase a int add 1 2\n", "line 2: a second case named 'a'"),
        ("case a-b int add 1 2\n", "line 1: bad case name 'a-b'"),
        ("frob a int add 1 2\n", "line 1: unknown line 'frob'"),
    ]
    for text, message in rows:
        expect_bad_cases(c, text, message)


def generate(seed: int, count: int, option: str = "--generate") -> subprocess.CompletedProcess:
    return subprocess.run([sys.executable, "-B", SCRIPT, option, str(seed), str(count)],
                          capture_output=True, text=True)


def case_generator(c: Case) -> None:
    a = generate(7, 200)
    b = generate(7, 200)
    check(a.returncode == 0, "generator: status 0", a.stderr)
    check(a.stdout == b.stdout, "generator: one seed gives the same cases")
    check(generate(8, 200).stdout != a.stdout, "generator: another seed gives other cases")
    lines = [l for l in a.stdout.splitlines() if l.startswith("case ")]
    check(len(lines) == 200, f"generator: 200 cases, not {len(lines)}")
    if not lines:
        return
    # The generated cases are valid: the script's own parser accepts them.
    c.write_cases(a.stdout)
    p = subprocess.run([sys.executable, "-B", SCRIPT, c.cases, "--c", lines[-1].split()[1]],
                       capture_output=True, text=True)
    check(p.returncode == 0, "generator: the script accepts its cases", p.stderr)


def case_generator_mixed(c: Case) -> None:
    a = generate(7, 100, "--generate-mixed")
    check(a.returncode == 0, "mixed generator: status 0", a.stderr)
    check(a.stdout == generate(7, 100, "--generate-mixed").stdout,
          "mixed generator: one seed gives the same cases")
    check(a.stdout.startswith("# Generated by: measure-consteval.py --generate-mixed 7 100\n"),
          "mixed generator: its first line", a.stdout[:80])
    lines = [l for l in a.stdout.splitlines() if l.startswith("case ")]
    check(len(lines) == 100, f"mixed generator: 100 cases, not {len(lines)}")
    if not lines:
        return
    # Each case has one real operand, written with the element type of a complex floating type.
    bad = []
    for l in lines:
        toks = l.split()
        elem = toks[2][len("_Complex_"):]
        real = [t for t in toks[4:] if t.startswith(elem + ":")]
        if not toks[1].startswith("m") or toks[2] not in (
                "_Complex_float", "_Complex_double", "_Complex_long_double") or len(real) != 1:
            bad.append(l)
    check(not bad, "mixed generator: one real operand of the element type", "\n".join(bad[:5]))
    c.write_cases(a.stdout)
    p = subprocess.run([sys.executable, "-B", SCRIPT, c.cases, "--c", lines[-1].split()[1]],
                       capture_output=True, text=True)
    check(p.returncode == 0, "mixed generator: the script accepts its cases", p.stderr)


def case_committed_files(c: Case) -> None:
    """The generated part of cases.txt is the generator's output, and expected.txt holds the
    cases of cases.txt, in order, each with its expectations."""
    if not os.path.exists(CASES_FILE):
        check(False, f"committed files: {CASES_FILE} exists")
        return
    text = read(CASES_FILE)
    marker = "# Generated by: measure-consteval.py --generate "
    at = text.find(marker)
    check(at >= 0, "committed files: cases.txt has a generated part")
    mixed_marker = "# Generated by: measure-consteval.py --generate-mixed "
    mixed_at = text.find(mixed_marker)
    check(0 <= mixed_at < at, "committed files: cases.txt has a generated mixed part before it")
    if 0 <= mixed_at < at:
        seed, count = text[mixed_at + len(mixed_marker):].split("\n", 1)[0].split()
        g = generate(int(seed), int(count), "--generate-mixed")
        check(text[mixed_at:at] == g.stdout + "\n", "committed files: the generated mixed part "
              f"of cases.txt is what --generate-mixed {seed} {count} prints, and a blank line")
    if at >= 0:
        seed, count = text[at + len(marker):].split("\n", 1)[0].split()
        g = generate(int(seed), int(count))
        check(text[at:] == g.stdout, "committed files: the generated part of cases.txt is "
              f"what --generate {seed} {count} prints")
    case_lines = [l for l in text.splitlines() if l.startswith("case ")]
    expected = read(EXPECTED_FILE) if os.path.exists(EXPECTED_FILE) else ""
    exp_lines = expected.splitlines()
    exp_cases = [l for l in exp_lines if l.startswith("case ")]
    check(exp_cases == case_lines, "committed files: expected.txt has the cases of cases.txt")
    targets = ALL.split(",")
    missing = []
    for i, l in enumerate(exp_lines):
        if not l.startswith("case "):
            continue
        seen = []
        for e in exp_lines[i + 1:]:
            if not e.startswith("expect "):
                break
            seen += e.split()[1].split(",")
        if sorted(seen) != sorted(targets):
            missing.append(l)
    check(not missing, "committed files: every case has each target once",
          "\n".join(missing[:5]))


CASES = [
    ("round_trip", case_round_trip),
    ("stdout_without_expect", case_stdout_without_expect),
    ("only", case_only),
    ("missing_compiler", case_missing_compiler),
    ("silent", case_silent),
    ("old_version", case_old_version),
    ("crash_signal", case_crash_signal),
    ("crash_message", case_crash_message),
    ("unlocated_error", case_unlocated_error),
    ("fatal_error", case_fatal_error),
    ("short_data", case_short_data),
    ("no_data", case_no_data),
    ("unknown_note", case_unknown_note),
    ("refused_without_problem", case_refused_without_problem),
    ("late_error", case_late_error),
    ("error_status0", case_error_status0),
    ("exit_70", case_exit_70),
    ("exit_70_problem", case_exit_70_problem),
    ("unexpected_error", case_unexpected_error),
    ("unknown_warning", case_unknown_warning),
    ("only_with_expect", case_only_with_expect),
    ("generated_c", case_generated_c),
    ("bad_cases", case_bad_cases),
    ("generator", case_generator),
    ("generator_mixed", case_generator_mixed),
    ("committed_files", case_committed_files),
]


def main(argv: List[str]) -> int:
    """Run the cases whose names contain the pattern given, or all of them."""
    pattern = argv[0] if argv else ""
    for name, fn in CASES:
        if pattern not in name:
            continue
        with tempfile.TemporaryDirectory(prefix="measure-consteval-test-") as tmp:
            fn(Case(tmp))
    if FAILED:
        print(f"{len(FAILED)} checks failed")
        return 1
    print("all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
