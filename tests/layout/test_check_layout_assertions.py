#!/usr/bin/env python3
"""
test_check_layout_assertions.py - tests of tests/layout/check_layout_assertions.py.

subc and the compilers are played by tests/layout/fake_layout_tools.py, installed under their
names in a temporary directory that is the whole PATH of the script, so neither is needed. Each
case runs the script on a small expectation file (and, for some, a C file of --inputs) and checks
its status, what it printed and which compilers compiled for which target.

Usage: test_check_layout_assertions.py [PATTERN]   (runs the cases whose names contain PATTERN)
"""

import os
import shlex
import subprocess
import sys
import tempfile
from typing import Dict, List, Optional

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, "check_layout_assertions.py")
FAKE = os.path.join(HERE, "fake_layout_tools.py")
ALL = "x86_64-linux-gnu,aarch64-linux-gnu,arm64-apple-macos,x86_64-apple-macos"
COMPILERS = ["gcc", "cc", "aarch64-linux-gnu-gcc", "x86_64-linux-gnu-gcc", "clang"]

# A fixture fake subc writes the right assertions for, on which Clang differs from GCC on
# x86-64 Linux; and one that is an error.
EXPECTED = f"""fixture good
struct S
  int a
end
expect {ALL} struct:S size=4 align=4 a=0
# x86_64-linux-gnu: GCC and Clang disagree; Clang gives struct:S size=8 align=4 a=0

fixture bad
struct B
  int a
end
expect {ALL} error
"""

FAILED: List[str] = []


def check(cond: bool, what: str, detail: str = "") -> None:
    if not cond:
        FAILED.append(what)
        print(f"FAIL: {what}" + (f"\n{detail}" if detail else ""))


class Case:
    """A temporary directory with the expectation file and the fake tools."""

    def __init__(self, tmp: str):
        self.tmp = tmp
        self.bin = os.path.join(tmp, "bin")
        os.mkdir(self.bin)
        self.subc = self.install("subc")
        for name in COMPILERS:
            self.install(name)
        self.expected = os.path.join(tmp, "expected.txt")
        with open(self.expected, "w") as f:
            f.write(EXPECTED)
        self.log = os.path.join(tmp, "log.txt")

    def install(self, name: str) -> str:
        path = os.path.join(self.bin, name)
        with open(path, "w") as f:
            f.write(f"#!/bin/sh\nexec {shlex.quote(sys.executable)} -B "
                    f"{shlex.quote(FAKE)} --fake-name={name} \"$@\"\n")
        os.chmod(path, 0o755)
        return path

    def remove(self, *names: str) -> None:
        for name in names:
            os.remove(os.path.join(self.bin, name))

    def write_input(self, text: str) -> str:
        path = os.path.join(self.tmp, "input.check.c")
        with open(path, "w") as f:
            f.write(text)
        return path

    def run(self, env: Optional[Dict[str, str]] = None, inputs: Optional[List[str]] = None,
            host: str = "linux", extra: Optional[List[str]] = None):
        e = {k: v for k, v in os.environ.items() if not k.startswith("FAKE_")}
        e["PATH"] = self.bin
        e["FAKE_LOG"] = self.log
        e.update(env or {})
        cmd = [sys.executable, "-B", SCRIPT, "--subc", self.subc, "--expected", self.expected,
               "--host-os", host, "--inputs"] + (inputs or []) + (extra or [])
        return subprocess.run(cmd, capture_output=True, text=True, env=e)

    def compiled(self) -> List[str]:
        """The compilations logged: `NAME TARGET FAMILY`, sorted, each once."""
        if not os.path.exists(self.log):
            return []
        with open(self.log) as f:
            return sorted(set(f.read().splitlines()))


def detail(p) -> str:
    return f"status {p.returncode}\nstdout:\n{p.stdout}\nstderr:\n{p.stderr}"


def expect_ok(c: Case, what: str, p, *lines: str) -> None:
    check(p.returncode == 0, f"{what}: status 0", detail(p))
    check(p.stdout.rstrip().endswith(": OK"), f"{what}: says OK", detail(p))
    for line in lines:
        check(line in p.stdout, f"{what}: prints {line!r}", detail(p))


def expect_failed(c: Case, what: str, p, *lines: str) -> None:
    check(p.returncode == 1, f"{what}: status 1", detail(p))
    for line in lines:
        check(line in p.stdout, f"{what}: prints {line!r}", detail(p))


def case_good(c: Case) -> None:
    p = c.run()
    expect_ok(c, "good", p,
              "x86_64-linux-gnu: gcc, clang --target=x86_64-linux-gnu\n",
              "aarch64-linux-gnu: aarch64-linux-gnu-gcc, clang --target=aarch64-linux-gnu\n",
              "arm64-apple-macos: clang --target=arm64-apple-macos\n",
              "8 inputs (4 expected errors), 16 assertions, 0 recorded disagreements: OK")
    # The `clang: ` line goes to Clang only (fake GCC fails it); the negative fixture is not
    # compiled.
    check(c.compiled() == sorted([
        "gcc x86_64-linux-gnu gcc", "clang x86_64-linux-gnu clang",
        "aarch64-linux-gnu-gcc aarch64-linux-gnu gcc", "clang aarch64-linux-gnu clang",
        "clang arm64-apple-macos clang", "clang x86_64-apple-macos clang"]),
        "good: each target by its compilers", "\n".join(c.compiled()))


def case_recorded_disagreement(c: Case) -> None:
    p = c.run({"FAKE_FAIL": "clang@x86_64-linux-gnu=sizeof struct S"})
    expect_ok(c, "recorded disagreement", p,
              "DISAGREE (recorded) fixture good --target=x86_64-linux-gnu, clang "
              "--target=x86_64-linux-gnu: sizeof struct S\n",
              "1 recorded disagreements: OK")


def case_unrecorded_failure(c: Case) -> None:
    p = c.run({"FAKE_FAIL": "clang@x86_64-linux-gnu=_Alignof struct S"})
    expect_failed(c, "unrecorded failure", p,
                  "FAIL fixture good --target=x86_64-linux-gnu, clang --target=x86_64-linux-gnu: "
                  "assertion failed: _Alignof struct S\n")


def case_disagreement_on_another_target(c: Case) -> None:
    p = c.run({"FAKE_FAIL": "clang@aarch64-linux-gnu=sizeof struct S"})
    expect_failed(c, "a disagreement recorded for another target", p,
                  "FAIL fixture good --target=aarch64-linux-gnu, clang "
                  "--target=aarch64-linux-gnu: assertion failed: sizeof struct S\n")


def case_reference_fails(c: Case) -> None:
    p = c.run({"FAKE_FAIL": "gcc@x86_64-linux-gnu=sizeof struct S"})
    expect_failed(c, "the reference fails a recorded disagreement", p,
                  "FAIL fixture good --target=x86_64-linux-gnu, gcc: assertion failed: "
                  "sizeof struct S\n")


def case_error_before(c: Case) -> None:
    p = c.run({"FAKE_MODE": "error-before"})
    expect_failed(c, "an error before the assertions", p,
                  "an error outside the assertions: ", "unknown type name 'oops'")


def case_fail_quiet(c: Case) -> None:
    p = c.run({"FAKE_MODE": "fail-quiet"})
    expect_failed(c, "a compiler fails without an error", p, "status 1 without an error")


def case_crash(c: Case) -> None:
    p = c.run({"FAKE_MODE": "crash"})
    expect_failed(c, "a compiler killed", p, "was killed by signal 9")


def case_hang(c: Case) -> None:
    p = c.run({"FAKE_MODE": "hang"}, extra=["--timeout", "2"])
    expect_failed(c, "a compiler out of time", p, "ran out of time (2.0 s)")


def case_malformed(c: Case) -> None:
    p = c.run({"FAKE_MODE": "subc-malformed"})
    expect_failed(c, "a line that is no assertion", p,
                  "a line of subc's output is no assertion: 'int not_an_assertion;'")


def case_missing_assertion(c: Case) -> None:
    asserts = '_Static_assert(sizeof(struct S) == 4, "sizeof struct S");'
    p = c.run({"FAKE_ASSERTS": asserts})
    expect_failed(c, "a type without all its assertions", p,
                  "FAIL fixture good --target=x86_64-linux-gnu: no assertion '_Alignof struct S'",
                  "no assertion 'offsetof struct S a'")


def case_negative_accepted(c: Case) -> None:
    p = c.run({"FAKE_MODE": "subc-no-error"})
    expect_failed(c, "an error fixture accepted", p,
                  "FAIL fixture bad --target=x86_64-linux-gnu: subc reports no error where one "
                  "is expected")


def case_negative_with_assertions(c: Case) -> None:
    p = c.run({"FAKE_MODE": "subc-asserts-after-error"})
    expect_failed(c, "assertions after an error", p,
                  "FAIL fixture bad --target=arm64-apple-macos: subc writes assertions after an "
                  "error")


def case_no_cross_gcc(c: Case) -> None:
    c.remove("aarch64-linux-gnu-gcc")
    p = c.run()
    expect_ok(c, "no GCC for AArch64", p,
              "aarch64-linux-gnu: clang --target=aarch64-linux-gnu (no GCC, the reference: "
              "checked by Clang alone)\n")


def case_no_reference_on_host(c: Case) -> None:
    c.remove("gcc", "cc", "aarch64-linux-gnu-gcc", "x86_64-linux-gnu-gcc")
    p = c.run()
    expect_failed(c, "no reference for any target of the host", p,
                  "FAIL: no target of the host (x86_64-linux-gnu, aarch64-linux-gnu) has its "
                  "reference compiler")
    check(c.compiled() == [], "no reference: nothing compiled", "\n".join(c.compiled()))


def case_by_capability(c: Case) -> None:
    # `gcc` is a GCC for AArch64: it serves that target; x86-64 gets the next GCC, `cc`.
    p = c.run({"FAKE_IDENTITY_gcc": "aarch64-linux-gcc"})
    expect_ok(c, "compilers by what they are", p,
              "x86_64-linux-gnu: cc, clang --target=x86_64-linux-gnu\n",
              "aarch64-linux-gnu: gcc, clang --target=aarch64-linux-gnu\n")


def case_mac(c: Case) -> None:
    # On a Mac `gcc` and `cc` are Apple's Clang for the host; `cc -arch` serves the other macOS
    # target; Clang for the Linux targets checks them alone; no GCC is the reference of a host
    # target.
    c.remove("aarch64-linux-gnu-gcc", "x86_64-linux-gnu-gcc")
    env = {"FAKE_IDENTITY_gcc": "aarch64-apple-clang", "FAKE_IDENTITY_cc": "aarch64-apple-clang"}
    p = c.run(env, host="darwin")
    expect_ok(c, "a Mac", p,
              "x86_64-linux-gnu: clang --target=x86_64-linux-gnu (no GCC, the reference: checked "
              "by Clang alone)\n",
              "arm64-apple-macos: gcc\n",
              "x86_64-apple-macos: cc -arch x86_64\n")
    check("cc x86_64-apple-macos clang" in c.compiled(),
          "a Mac: x86-64 by cc -arch x86_64", "\n".join(c.compiled()))


def case_mac_without_reference(c: Case) -> None:
    # No Clang for macOS on a Mac: a failure, although Linux targets are served.
    env = {"FAKE_IDENTITY_cc": "x86_64-linux-gcc", "FAKE_IDENTITY_clang": "x86_64-linux-clang"}
    p = c.run(env, host="darwin")
    expect_failed(c, "a Mac without Clang for macOS", p,
                  "FAIL: no target of the host (arm64-apple-macos, x86_64-apple-macos) has its "
                  "reference compiler")


def case_input_file(c: Case) -> None:
    path = c.write_input(
        "// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-layout-asserts %s\n"
        "// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof struct S\n"
        "struct S { int a; };\n")
    p = c.run({"FAKE_FAIL": "clang@x86_64-linux-gnu=sizeof struct S"}, inputs=[path])
    expect_ok(c, "an input file with a recorded difference", p,
              f"DISAGREE (recorded) {path} --target=x86_64-linux-gnu, clang "
              "--target=x86_64-linux-gnu: sizeof struct S\n",
              "9 inputs (4 expected errors), 20 assertions, 2 recorded disagreements: OK")
    p = c.run({"FAKE_FAIL": "clang@x86_64-linux-gnu=_Alignof struct S"}, inputs=[path])
    expect_failed(c, "an input file with another failure", p,
                  f"FAIL {path} --target=x86_64-linux-gnu, clang --target=x86_64-linux-gnu: "
                  "assertion failed: _Alignof struct S\n")


def case_input_file_negative(c: Case) -> None:
    path = c.write_input(
        "// RUN: { ! %subc --target=aarch64-linux-gnu -fsyntax-only %s 2>&1; } | %filecheck %s\n"
        "/* fixture bad */\n")
    p = c.run(inputs=[path])
    expect_ok(c, "a negative input file", p, "9 inputs (5 expected errors)")
    check(not any("aarch64" in l and "x86" in l for l in c.compiled()), "negative: not compiled")


def case_input_file_without_target(c: Case) -> None:
    path = c.write_input("// RUN: %subc -fsyntax-only %s\n")
    p = c.run(inputs=[path])
    expect_failed(c, "an input without a target", p, "no --target= on its RUN: lines")


def case_address_limit(c: Case) -> None:
    if not sys.platform.startswith("linux"):
        print("address_limit: skipped, the limit applies on Linux only")
        return
    p = c.run({"FAKE_MODE": "require-limit"})
    expect_ok(c, "subc and the compilers with a limited address space", p)


def case_sanitized_subc(c: Case) -> None:
    if not sys.platform.startswith("linux"):
        print("sanitized_subc: skipped, the limit applies on Linux only")
        return
    p = c.run({"FAKE_MODE": "subc-sanitized"})
    expect_ok(c, "a subc built with a sanitizer", p,
              "subc is built with a sanitizer: it runs without the address space limit\n")


CASES = [
    ("good", case_good),
    ("recorded_disagreement", case_recorded_disagreement),
    ("unrecorded_failure", case_unrecorded_failure),
    ("disagreement_on_another_target", case_disagreement_on_another_target),
    ("reference_fails", case_reference_fails),
    ("error_before", case_error_before),
    ("fail_quiet", case_fail_quiet),
    ("crash", case_crash),
    ("hang", case_hang),
    ("malformed", case_malformed),
    ("missing_assertion", case_missing_assertion),
    ("negative_accepted", case_negative_accepted),
    ("negative_with_assertions", case_negative_with_assertions),
    ("no_cross_gcc", case_no_cross_gcc),
    ("no_reference_on_host", case_no_reference_on_host),
    ("by_capability", case_by_capability),
    ("mac", case_mac),
    ("mac_without_reference", case_mac_without_reference),
    ("input_file", case_input_file),
    ("input_file_negative", case_input_file_negative),
    ("input_file_without_target", case_input_file_without_target),
    ("address_limit", case_address_limit),
    ("sanitized_subc", case_sanitized_subc),
]


def main(argv: List[str]) -> int:
    """Run the cases whose names contain the pattern given, or all of them."""
    pattern = argv[0] if argv else ""
    for name, fn in CASES:
        if pattern not in name:
            continue
        with tempfile.TemporaryDirectory(prefix="layout-asserts-test-") as tmp:
            fn(Case(tmp))
    if FAILED:
        print(f"{len(FAILED)} checks failed")
        return 1
    print("all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
