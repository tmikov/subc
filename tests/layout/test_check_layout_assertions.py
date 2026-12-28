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
import time
from concurrent.futures import ThreadPoolExecutor
from typing import Dict, List, Optional

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, "check_layout_assertions.py")
PARSER_SCRIPT = os.path.join(HERE, "check_parser_layouts.py")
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


def write_tools(tools: str) -> None:
    """Write the fake tools, a program each, in the directory tools."""
    for name in ["subc"] + COMPILERS:
        path = os.path.join(tools, name)
        with open(path, "w") as f:
            f.write(f"#!/bin/sh\nexec {shlex.quote(sys.executable)} -B "
                    f"{shlex.quote(FAKE)} --fake-name={name} \"$@\"\n")
        os.chmod(path, 0o755)


class Case:
    """A temporary directory with the expectation file and the fake tools, which are links to those
    in the directory tools: a program just written could not run while a process that another case
    starts still has it open."""

    def __init__(self, tmp: str, tools: str):
        self.tmp = tmp
        self.bin = os.path.join(tmp, "bin")
        os.mkdir(self.bin)
        for name in os.listdir(tools):
            os.symlink(os.path.join(tools, name), os.path.join(self.bin, name))
        self.subc = os.path.join(self.bin, "subc")
        self.expected = os.path.join(tmp, "expected.txt")
        with open(self.expected, "w") as f:
            f.write(EXPECTED)
        self.log = os.path.join(tmp, "log.txt")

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
        """Run the script; the result has its pid as `pid`."""
        e = {k: v for k, v in os.environ.items() if not k.startswith("FAKE_")}
        e["PATH"] = self.bin
        e["FAKE_LOG"] = self.log
        e.update(env or {})
        cmd = [sys.executable, "-B", SCRIPT, "--subc", self.subc, "--expected", self.expected,
               "--host-os", host, "--jobs", "2", "--inputs"] + (inputs or []) + (extra or [])
        with subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                              env=e) as proc:
            out, err = proc.communicate()
        p = subprocess.CompletedProcess(cmd, proc.returncode, out, err)
        p.pid = proc.pid
        return p

    def run_parser_check(self, env: Dict[str, str]):
        """Run check_parser_layouts.py on the same fixtures."""
        cmd = [sys.executable, "-B", PARSER_SCRIPT, "--subc", self.subc, "--expected",
               self.expected]
        return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                              env={**os.environ, **env}, check=False)

    def compiled(self) -> List[str]:
        """The compilations logged: `NAME TARGET FAMILY`, sorted, each once."""
        if not os.path.exists(self.log):
            return []
        with open(self.log) as f:
            return sorted(set(f.read().splitlines()))

    def compilations(self) -> int:
        """The number of compilations logged by the runs so far."""
        if not os.path.exists(self.log):
            return 0
        with open(self.log) as f:
            return len(f.read().splitlines())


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
              "8 inputs (4 expected errors), 16 assertions, 0 bit-fields, 0 "
              "recorded disagreements: OK")
    # The `clang: ` line goes to Clang only (fake GCC fails it); the negative fixture is not
    # compiled.
    check(c.compiled() == sorted([
        "gcc x86_64-linux-gnu gcc", "clang x86_64-linux-gnu clang",
        "aarch64-linux-gnu-gcc aarch64-linux-gnu gcc", "clang aarch64-linux-gnu clang",
        "clang arm64-apple-macos clang", "clang x86_64-apple-macos clang"]),
        "good: each target by its compilers", "\n".join(c.compiled()))


def case_type_lines(c: Case) -> None:
    # Every compiler gets the type lines without a mark, however it types the constants.
    for who, compiler in (("gcc", "gcc"), ("clang", "clang --target=x86_64-linux-gnu")):
        p = c.run({"FAKE_FAIL": f"{who}@x86_64-linux-gnu=type X"})
        expect_failed(c, f"the type lines reach {who}", p,
                      f"FAIL fixture good --target=x86_64-linux-gnu, {compiler}: assertion failed: "
                      "type X\n")
    check("gcc types enumeration constants" not in p.stdout and
          "x86_64-linux-gnu: clang --target=x86_64-linux-gnu types enumeration constants as "
          "Clang 18: not given 0 assertions of C23's typing\n" in p.stdout,
          "the type lines: Clang 18's typing reported", detail(p))


def assertion(message: str) -> str:
    """The assertion of subc with a message."""
    mark, _, what = message.rpartition(": ")
    kind, name = what.split(" ", 1)
    if kind == "offsetof":
        ty, path = name.rsplit(" ", 1)
        asserted = f"__builtin_offsetof({ty}, {path}) == 0"
    elif kind == "value":
        asserted = f"(unsigned long long)({name}) == 0x1ULL && (({name}) <= 0) == 0"
    elif kind == "type":
        asserted = f"_Generic({name}, unsigned int: 1, default: 0)"
    else:
        asserted = f"{kind}({name}) == 4"
    return f'_Static_assert({asserted}, "{message}");'


# The assertions of fixture `good` with those of constants that only some compilers type so.
PAIR_ASSERTS = "\n".join(map(assertion, (
    "sizeof struct S", "_Alignof struct S", "offsetof struct S a", "clang: value X",
    "clang: type X", "c23: type Y", "clang23: type Z")))


def case_type_lines_by_rule(c: Case) -> None:
    # The compilers with C23's typing get its lines, GCC none of Clang's (the fake compilers fail
    # those that are not for them).
    env = {"FAKE_ASSERTS": PAIR_ASSERTS}
    p = c.run(env)
    expect_ok(c, "the lines of C23's typing, no Clang with it", p,
              "8 inputs (4 expected errors), 28 assertions, 0 bit-fields, 0 "
              "recorded disagreements: OK")
    p = c.run({**env, "FAKE_C23_ENUMS": "arm64-apple-macos"})
    expect_ok(c, "the lines of C23's typing, one Clang with it", p,
              "x86_64-apple-macos: clang --target=x86_64-apple-macos types enumeration constants "
              "as Clang 18: not given 2 assertions of C23's typing\n")
    check("arm64-apple-macos types" not in p.stdout,
          "the lines of C23's typing, one Clang with it: it is not reported", detail(p))
    p = c.run({**env, "FAKE_NO_C23_ENUMS": "x86_64-linux-gnu"})
    expect_ok(c, "the lines of C23's typing, a GCC without it", p,
              "x86_64-linux-gnu: gcc types enumeration constants as Clang 18: not given 2 "
              "assertions of C23's typing\n")
    p = c.run({**env, "FAKE_FAIL": "gcc@x86_64-linux-gnu=c23: type Y"})
    expect_failed(c, "the lines of C23's typing reach GCC", p,
                  "FAIL fixture good --target=x86_64-linux-gnu, gcc: assertion failed: "
                  "c23: type Y\n")
    p = c.run({**env, "FAKE_C23_ENUMS": "*",
               "FAKE_FAIL": "clang@x86_64-linux-gnu=clang23: type Z"})
    expect_failed(c, "the lines of C23's typing reach a Clang with it", p,
                  "FAIL fixture good --target=x86_64-linux-gnu, clang --target=x86_64-linux-gnu: "
                  "assertion failed: clang23: type Z\n")


def case_declared_types(c: Case) -> None:
    # The lines on declared types, an object's among them, are checked by every compiler.
    asserts = "\n".join([
        PAIR_ASSERTS, "_Static_assert(__builtin_types_compatible_p("
        '__typeof__(((struct S *)0)->a), int), "type struct S a");',
        "extern __typeof__(int) x; /* type x */"])
    p = c.run({"FAKE_ASSERTS": asserts})
    expect_ok(c, "declared types", p, "8 inputs (4 expected errors), 36 assertions, 0 bit-fields, ")
    for message in ("type struct S a", "type x"):
        for who, compiler in (("gcc", "gcc"), ("clang", "clang --target=x86_64-linux-gnu")):
            p = c.run({"FAKE_ASSERTS": asserts, "FAKE_FAIL": f"{who}@x86_64-linux-gnu={message}"})
            expect_failed(c, f"{who} refutes `{message}`", p,
                          f"FAIL fixture good --target=x86_64-linux-gnu, {compiler}: assertion "
                          f"failed: {message}\n")
            check("outside the assertions" not in p.stdout,
                  f"{who} refutes `{message}`: no other error", detail(p))


def case_clang_only_not_excused(c: Case) -> None:
    # A line that only Clang checks has no reference to excuse its failure, recorded or not.
    for msg, c23 in (("clang: value X", ""), ("clang: type X", ""), ("clang23: type Z", "*")):
        path = c.write_input(
            "// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-layout-asserts %s\n"
            f"// LAYOUT-DIFFERS: x86_64-linux-gnu {msg}\n"
            "struct S { int a; };\n")
        p = c.run({"FAKE_ASSERTS": PAIR_ASSERTS, "FAKE_C23_ENUMS": c23,
                   "FAKE_FAIL": f"clang@x86_64-linux-gnu={msg}"}, inputs=[path])
        expect_failed(c, f"a recorded difference on `{msg}`", p,
                      f"FAIL {path} --target=x86_64-linux-gnu, clang --target=x86_64-linux-gnu: "
                      f"assertion failed: {msg}\n")
        check("DISAGREE" not in p.stdout, f"a recorded difference on `{msg}`: not excused",
              detail(p))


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


def case_reference_may_differ(c: Case) -> None:
    # What a fixture records as GCC's own difference excuses GCC, on that, on its target; Clang
    # is excused nothing there.
    with open(c.expected, "w") as f:
        f.write(EXPECTED.replace("Clang gives struct:S size=8", "GCC gives struct:S size=8"))
    x86, arm = "x86_64-linux-gnu", "aarch64-linux-gnu"
    p = c.run({"FAKE_FAIL": f"gcc@{x86}=sizeof struct S"})
    expect_ok(c, "a recorded difference of GCC", p,
              f"DISAGREE (recorded) fixture good --target={x86}, gcc: sizeof struct S\n",
              "1 recorded disagreements: OK")
    for who, compiler, message in (
            (f"gcc@{x86}", "gcc", "_Alignof struct S"),
            (f"clang@{x86}", f"clang --target={x86}", "sizeof struct S"),
            (f"gcc@{arm}", "aarch64-linux-gnu-gcc", "sizeof struct S")):
        p = c.run({"FAKE_FAIL": f"{who}={message}"})
        expect_failed(c, f"a recorded difference of GCC: {who} fails `{message}`", p,
                      f"FAIL fixture good --target={who.split('@')[1]}, {compiler}: assertion "
                      f"failed: {message}\n")


def case_atomic_members(c: Case) -> None:
    # The members of an atomic structure: `@` in the message, the value of it in the type.
    s, sizeof = "((struct S *)0)", '_Static_assert(sizeof(struct S) == 4, "sizeof struct S");'
    good = [
        ("struct S m@.a", f"__typeof__((0, {s}->m))", "a"),
        ("struct S m[0]@.a", f"__typeof__((0, {s}->m[0]))", "a"),
        ("struct S m@.n[0].a", f"__typeof__((0, {s}->m))", "n[0].a"),
        ("struct S m@.n@.a", f"__typeof__((0, ((__typeof__((0, {s}->m)) *)0)->n))", "a"),
        ("A @.a", "__typeof__((0, *(A *)0))", "a"),
        ("v @.a", "__typeof__((0, v))", "a"),
        ("v [0]*@.n@.a", "__typeof__((0, ((__typeof__((0, *v[0])) *)0)->n))", "a"),
        ("P *@.a", "__typeof__((0, *(P)0))", "a"),
        ("R @*.a", "__typeof__(*(0, *(R *)0))", "a"),
        ("T [0]@.a", "__typeof__((0, (*(T *)0)[0]))", "a"),
    ]
    lines = PAIR_ASSERTS.splitlines()
    for name, ty, path in good:
        lines += [f'_Static_assert(__builtin_offsetof({ty}, {path}) == 0, "offsetof {name}");',
                  f"_Static_assert(__builtin_types_compatible_p(__typeof__((({ty} *)0)->{path}), "
                  f'int), "type {name}");']
    ty = f"__typeof__((0, {s}->m))"
    objects = f"""const {ty} subc_ones_0 = {{.b = -1}}; /* 0 1 struct S m@.b: int */
const {ty} subc_bit_0_0 = {{.b = (unsigned __int128)1 << 0}};
const __typeof__((({ty} *)0)->n[0]) subc_ones_1 = {{.b = -1}}; /* 0 1 struct S m@.n[0].b: int */
const __typeof__((({ty} *)0)->n[0]) subc_bit_1_0 = {{.b = (unsigned __int128)1 << 0}};"""
    p = c.run({"FAKE_ASSERTS": "\n".join(lines), "FAKE_OBJECTS": objects})
    expect_ok(c, "the members of an atomic structure", p,
              f"8 inputs (4 expected errors), {4 * len(lines)} assertions, 8 bit-fields, ")
    # The type or the path is not what the message says.
    wrong = [f'_Static_assert(__builtin_offsetof({ty}, {path}) == 0, "offsetof {name}");'
             for name, ty, path in (
                 ("struct S m@.a", "struct S", "m.a"),
                 ("struct S m.a", f"__typeof__((0, {s}->m))", "a"),
                 ("struct S m@.a", f"__typeof__({s}->m)", "a"),
                 ("struct S m@.a", f"__typeof__((0, {s}->n))", "a"),
                 ("A @.a", "__typeof__(*(A *)0)", "a"),
                 ("struct S m@.n@.a", f"__typeof__((0, {s}->m))", "n.a"))]
    p = c.run({"FAKE_ASSERTS": "\n".join([sizeof] + wrong)})
    expect_failed(c, "wrong members of an atomic structure", p, *(
        f"FAIL fixture good --target=x86_64-linux-gnu: a line of subc's output is no assertion: "
        f"{line!r}\n" for line in wrong))


def case_error_before(c: Case) -> None:
    p = c.run({"FAKE_MODE": "error-before"})
    expect_failed(c, "an error before the assertions", p,
                  "an error outside the assertions: ", "unknown type name 'oops'")


def case_fail_quiet(c: Case) -> None:
    p = c.run({"FAKE_MODE": "fail-quiet"})
    expect_failed(c, "a compiler fails without an error", p, "status 1 without an error")


def case_early(c: Case) -> None:
    # A compiler that does not get to the end of the assertions has not checked them.
    p = c.run({"FAKE_MODE": "early"})
    expect_failed(c, "a compiler that stops early", p,
                  "FAIL fixture good --target=x86_64-linux-gnu, gcc: it did not get to the end "
                  "of the assertions\n")


def case_crash(c: Case) -> None:
    p = c.run({"FAKE_MODE": "crash"})
    expect_failed(c, "a compiler killed", p, "was killed by signal 9")


def case_hang(c: Case) -> None:
    p = c.run({"FAKE_MODE": "hang"}, extra=["--timeout", "6"])
    expect_failed(c, "a compiler out of time", p, "ran out of time (6.0 s)")


def case_malformed(c: Case) -> None:
    p = c.run({"FAKE_MODE": "subc-malformed"})
    expect_failed(c, "a line that is no assertion", p,
                  "a line of subc's output is no assertion: 'int not_an_assertion;'")
    # The message must say what is asserted.
    for line in ('_Static_assert(1, "sizeof struct S");',
                 '_Static_assert(sizeof(struct S) == 4, "sizeof struct R");'):
        p = c.run({"FAKE_ASSERTS": PAIR_ASSERTS + "\n" + line})
        expect_failed(c, f"the assertion {line}", p,
                      f"FAIL fixture good --target=x86_64-linux-gnu: a line of subc's output is "
                      f"no assertion: {line!r}\n")
    p = c.run({"FAKE_MODE": "subc-no-marker"})
    expect_failed(c, "no marker of the assertions", p,
                  "FAIL fixture good --target=x86_64-linux-gnu: subc's output does not start "
                  "with '# 1 \"subc-assertions\"': its first line is "
                  "'_Static_assert(sizeof(struct S) == 4, \"sizeof struct S\");'\n")


# The assertions and the objects of a structure with a bit-field, and the bits of these objects one
# bit further.
BIT_ASSERTS = "\n".join(map(assertion, (
    "sizeof struct F", "_Alignof struct F", "offsetof struct F a")))
BIT_OBJECTS = """const struct F subc_ones_0 = {.b = -1}; /* 8 2 struct F b: int */
const struct F subc_bit_0_0 = {.b = (unsigned __int128)1 << 0};
const struct F subc_bit_0_1 = {.b = (unsigned __int128)1 << 1};"""
MOVED = ("{0}=subc_ones_0:9 10|{0}=subc_bit_0_0:9|{0}=subc_bit_0_1:10").format
BIT_EXPECTED = f"""fixture bits
struct F
  char a
  int b :2
end
expect {ALL} struct:F size=4 align=4 a=0 b=b8:2
# x86_64-linux-gnu: GCC and Clang disagree; Clang gives struct:F size=4 align=4 a=0 b=b9:2
"""


def case_bit_fields(c: Case) -> None:
    # The objects of a fixture's bit-fields are compiled by every compiler of each target.
    with open(c.expected, "w") as f:
        f.write(BIT_EXPECTED)
    env = {"FAKE_ASSERTS": BIT_ASSERTS, "FAKE_OBJECTS": BIT_OBJECTS}
    x86, arm, mac = "x86_64-linux-gnu", "aarch64-linux-gnu", "arm64-apple-macos"
    name = "FAIL fixture bits --target="

    def run(**more: str):
        return c.run({**env, **more})

    expect_ok(c, "bit-fields", run(),
              "4 inputs (0 expected errors), 12 assertions, 4 bit-fields, 0 recorded "
              "disagreements: OK")
    expect_ok(c, "a recorded difference on a bit-field", run(FAKE_BITS=MOVED(f"clang@{x86}")),
              f"DISAGREE (recorded) fixture bits --target={x86}, clang --target={x86}: "
              "bit-field struct F b\n", "1 recorded disagreements: OK")
    where = "bit-field struct F b: 2 bits at bit 8, but all ones sets bits 9 10\n"
    for who, compiler in ((f"gcc@{x86}", "gcc"), (f"clang@{arm}", f"clang --target={arm}"),
                          (f"clang@{mac}", f"clang --target={mac}")):
        target = who.split("@")[1]
        expect_failed(c, f"a bit-field elsewhere to {who}", run(FAKE_BITS=MOVED(who)),
                      f"{name}{target}, {compiler}: {where}")
    expect_failed(c, "a value of a bit-field reversed",
                  run(FAKE_BITS=f"gcc@{x86}=subc_bit_0_1:8"),
                  f"{name}{x86}, gcc: bit-field struct F b: 2 bits at bit 8, but 1 << 1 sets "
                  "bits 8\n")
    expect_failed(c, "no objects of a bit-field", run(FAKE_OBJECTS=""),
                  f"{name}{x86}: no objects: 'bit-field struct F b'\n")
    expect_failed(c, "no object of a value",
                  run(FAKE_OBJECTS=BIT_OBJECTS.rsplit("\n", 1)[0]),
                  f"{name}{x86}: no object of the value 1 << 1 of the bit-field struct F b\n")
    expect_failed(c, "a line that is no object", run(FAKE_OBJECTS=BIT_OBJECTS + "\nint x;"),
                  f"{name}{x86}: a line of subc's output is no object of a bit-field: 'int x;'\n")
    expect_failed(c, "no marker of the objects", run(FAKE_MODE="subc-no-objects"),
                  f"{name}{x86}: subc's output has no line '# 1 \"subc-bit-fields\"'\n")
    # A difference recorded in a file of --inputs excuses one compiler and must excuse something.
    path = c.write_input(
        f"// RUN: %subc --target={arm} -fsyntax-only -Xsubc-bit-field-objects %s\n"
        f"// LAYOUT-DIFFERS: {arm} bit-field struct F b\n"
        "struct F { char a; int b : 2; };\n")
    with open(c.expected, "w") as f:
        f.write(EXPECTED.replace("struct S", "struct F").replace("struct:S", "struct:F"))
    p = c.run({**env, "FAKE_BITS": MOVED(f"clang@{arm}")}, inputs=[path])
    check(f"DISAGREE (recorded) {path} --target={arm}, clang --target={arm}: bit-field struct F b"
          in p.stdout, "a recorded difference of a file on a bit-field", detail(p))
    p = c.run(env, inputs=[path])
    expect_failed(c, "a recorded difference on a bit-field that excuses nothing", p,
                  f"LAYOUT-DIFFERS: {arm} bit-field struct F b: excused no failure\n")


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


def case_negative_abnormal(c: Case) -> None:
    # An error is expected, and is there, but subc does not end as after an error. The same of
    # check_parser_layouts.py, which has the same fixtures.
    for mode, how in (("subc-dies", "signal 11"),
                      ("subc-reports", "status 86, that of a sanitizer's report")):
        p = c.run({"FAKE_MODE": mode})
        expect_failed(c, f"an error fixture, {mode}", p,
                      "FAIL fixture bad --target=x86_64-linux-gnu: subc: ", how)
        p = c.run_parser_check({"FAKE_MODE": mode})
        expect_failed(c, f"an error fixture parsed, {mode}", p,
                      "FAIL bad --target=x86_64-linux-gnu: ", how)
    p = c.run_parser_check({})
    expect_ok(c, "the fixtures parsed", p, "8 files (2 fixtures)")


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
    # On a Mac `gcc` and `cc` are Apple's Clang for the host; `cc -arch`, the platform compiler,
    # is preferred for both macOS targets; Clang for the Linux targets checks them alone; no GCC
    # is the reference of a host target.
    c.remove("aarch64-linux-gnu-gcc", "x86_64-linux-gnu-gcc")
    env = {"FAKE_IDENTITY_gcc": "aarch64-apple-clang", "FAKE_IDENTITY_cc": "aarch64-apple-clang"}
    p = c.run(env, host="darwin")
    expect_ok(c, "a Mac", p,
              "x86_64-linux-gnu: clang --target=x86_64-linux-gnu (no GCC, the reference: checked "
              "by Clang alone)\n",
              "arm64-apple-macos: cc -arch arm64\n",
              "x86_64-apple-macos: cc -arch x86_64\n")
    check("cc x86_64-apple-macos clang" in c.compiled(),
          "a Mac: x86-64 by cc -arch x86_64", "\n".join(c.compiled()))


def case_c23_enum_typing(c: Case) -> None:
    # A Clang that gives every constant the enumeration's type when a value does not fit in
    # `int` (C23's typing, Apple clang 21's also under -std=c11) gets the `clang: type` lines and
    # the `clang: value` lines as any other, and only the others are reported.
    env = {"FAKE_C23_ENUMS": "x86_64-linux-gnu"}
    p = c.run(env)
    expect_ok(c, "a Clang with C23's typing of enumeration constants", p,
              "8 inputs (4 expected errors), 16 assertions")
    check(p.stdout.count("types enumeration constants as Clang 18") == 3 and
          "x86_64-linux-gnu types" not in p.stdout,
          "a Clang with C23's typing: only the others are reported", detail(p))
    env["FAKE_ASSERTS"] = PAIR_ASSERTS
    for msg in ("clang: value X", "clang: type X"):
        env["FAKE_FAIL"] = f"clang@x86_64-linux-gnu={msg}"
        p = c.run(env)
        expect_failed(c, f"a Clang with C23's typing gets `{msg}`", p,
                      "FAIL fixture good --target=x86_64-linux-gnu, clang "
                      f"--target=x86_64-linux-gnu: assertion failed: {msg}\n")
    # A Clang that cannot answer fails the check.
    p = c.run({"FAKE_MODE": "hang-probe"}, extra=["--timeout", "6"])
    expect_failed(c, "a Clang out of time on the question", p,
                  "FAIL clang --target=x86_64-linux-gnu: asked how it types enumeration "
                  "constants: `clang --target=x86_64-linux-gnu -x c -std=c11 -fsyntax-only -w ")
    check("ran out of time (6.0 s)" in p.stdout and "inputs (" not in p.stdout and
          "types enumeration constants as" not in p.stdout,
          "a Clang out of time on the question: nothing checked, no answer reported", detail(p))
    # A Clang whose probes both fail for another reason has not answered: a failure, with what
    # it printed.
    p = c.run({"FAKE_MODE": "probe-broken"})
    expect_failed(c, "a Clang that fails both probes", p,
                  "FAIL clang --target=x86_64-linux-gnu: asked how it types enumeration "
                  "constants: no answer", "bad.h:1:27: error: expected expression")
    check("inputs (" not in p.stdout and "types enumeration constants as" not in p.stdout,
          "a Clang that fails both probes: nothing checked, no answer reported", detail(p))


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
              "9 inputs (4 expected errors), 20 assertions, 0 bit-fields, 2 "
              "recorded disagreements: OK")
    p = c.run({"FAKE_FAIL": "clang@x86_64-linux-gnu=_Alignof struct S"}, inputs=[path])
    expect_failed(c, "an input file with another failure", p,
                  f"FAIL {path} --target=x86_64-linux-gnu, clang --target=x86_64-linux-gnu: "
                  "assertion failed: _Alignof struct S\n")


def case_input_file_negative(c: Case) -> None:
    path = c.write_input(
        "// RUN: { ! %subc --target=aarch64-linux-gnu -fsyntax-only %s 2>&1; } | %filecheck %s\n"
        "/* fixture bad */\n")
    c.run()
    without = c.compilations()
    p = c.run(inputs=[path])
    expect_ok(c, "a negative input file", p, "9 inputs (5 expected errors)")
    check(0 < without and c.compilations() == 2 * without, "negative: not compiled",
          f"{without} compilations without the file, then {c.compilations() - without} with it")


def case_input_file_mixed(c: Case) -> None:
    # A positive and a negative run of one file: each is checked as it is (the fake subc fails
    # on -DFAIL), the positive one's assertions compiled.
    runs = ("// RUN: %subc --target=x86_64-linux-gnu -Xsubc-layout-asserts %s\n"
            "// RUN: ! %subc --target=x86_64-linux-gnu -DFAIL -Xsubc-layout-asserts %s\n")
    path = c.write_input(runs + "struct S { int x; };\n")
    p = c.run(inputs=[path])
    expect_ok(c, "a positive and a negative run of one file", p,
              "10 inputs (5 expected errors), 20 assertions")
    # The same options in a positive and a negative run are two runs.
    path = c.write_input(
        runs + "// RUN: ! %subc --target=x86_64-linux-gnu -Xsubc-layout-asserts %s\n"
        "struct S { int x; };\n")
    p = c.run(inputs=[path])
    expect_failed(c, "the same run positive and negative", p,
                  f"FAIL {path} --target=x86_64-linux-gnu: subc reports no error where one is "
                  "expected\n",
                  "11 inputs (6 expected errors), 20 assertions")


def case_input_file_without_target(c: Case) -> None:
    path = c.write_input("// RUN: %subc -fsyntax-only %s\n")
    p = c.run(inputs=[path])
    expect_failed(c, "an input without a target", p, "no --target= on its RUN: lines")


def case_input_options(c: Case) -> None:
    # The options of the RUN: line that can change a layout reach both runs of subc, `%S` the
    # file's directory; those that change nothing the check sees are left out.
    path = c.write_input(
        "// RUN: %subc --target=x86_64-linux-gnu -DX=1 -I %S/inc -isystem %S/sys -nostdinc "
        "-fsyntax-only -w -ferror-limit=0 -Xsubc-layout-asserts %s 2>&1 | %filecheck %s\n"
        "struct S { int a; };\n")
    log = os.path.join(c.tmp, "subc.txt")
    p = c.run({"FAKE_SUBC_LOG": log}, inputs=[path])
    expect_ok(c, "the options of the RUN: line", p)
    with open(log) as f:
        runs = [l.split()[1:] for l in f.read().splitlines() if l.split()[-1] == path]
    options = ["-DX=1", "-I", f"{c.tmp}/inc", "-isystem", f"{c.tmp}/sys", "-nostdinc"]
    for what in ("-E", "-Xsubc-layout-asserts"):
        run = next((r for r in runs if what in r), None)
        check(run is not None and run[-1 - len(options):-1] == options and "-w" not in run and
              not any(a.startswith("-ferror-limit") for a in run),
              f"the options of the RUN: line: subc {what} gets them", repr(runs))


def case_input_unsupported_option(c: Case) -> None:
    path = c.write_input(
        "// RUN: %subc --target=x86_64-linux-gnu -pedantic-errors -fsyntax-only "
        "-Xsubc-layout-asserts %s | %filecheck %s\n"
        "struct S { int a; };\n")
    p = c.run(inputs=[path])
    expect_failed(c, "an option the check does not pass on", p,
                  f"FAIL {path}: the RUN: option '-pedantic-errors' is not one the check passes "
                  "on or leaves out\n")


def case_stale_layout_differs(c: Case) -> None:
    path = c.write_input(
        "// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-layout-asserts %s\n"
        "// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof struct S\n"
        "struct S { int a; };\n")
    p = c.run(inputs=[path])
    expect_failed(c, "a recorded difference that excuses nothing", p,
                  f"FAIL {path} --target=x86_64-linux-gnu, clang --target=x86_64-linux-gnu: "
                  "LAYOUT-DIFFERS: x86_64-linux-gnu sizeof struct S: excused no failure\n")
    # Without the other compiler it cannot be told.
    c.remove("clang")
    p = c.run(inputs=[path])
    expect_ok(c, "a recorded difference without the other compiler", p)


def case_layout_follows_clang(c: Case) -> None:
    # Where an input says that subc follows Clang, GCC, and only it, may fail that assertion alone.
    x86 = "x86_64-linux-gnu"
    text = (f"// RUN: %subc --target={x86} -fsyntax-only -Xsubc-layout-asserts %s\n"
            "// LAYOUT-FOLLOWS-CLANG: {0} sizeof struct S\n"
            "struct S {{ int a; }};\n")
    path = c.write_input(text.format(x86))
    with open(c.expected, "w") as f:
        f.write(EXPECTED.replace("fixture good\nstruct S", "fixture good\nstruct R")
                .replace("struct:S", "struct:R"))
    asserts = "\n".join(map(assertion, ("sizeof struct S", "_Alignof struct S",
                                        "sizeof struct R", "_Alignof struct R",
                                        "offsetof struct R a")))

    def run(fail: str):
        return c.run({"FAKE_ASSERTS": asserts, "FAKE_FAIL": fail,
                      "FAKE_FAIL_IF": "LAYOUT-FOLLOWS-CLANG"}, inputs=[path])

    expect_ok(c, "an input that follows Clang", run(f"gcc@{x86}=sizeof struct S"),
              f"DISAGREE (recorded) {path} --target={x86}, gcc: sizeof struct S\n",
              "1 recorded disagreements: OK")
    expect_failed(c, "an input that follows Clang: another assertion",
                  run(f"gcc@{x86}=sizeof struct S|gcc@{x86}=_Alignof struct S"),
                  f"FAIL {path} --target={x86}, gcc: assertion failed: _Alignof struct S\n")
    expect_failed(c, "an input that follows Clang: Clang fails it",
                  run(f"clang@{x86}=sizeof struct S"),
                  f"FAIL {path} --target={x86}, clang --target={x86}: assertion failed: sizeof "
                  "struct S\n",
                  f"FAIL {path} --target={x86}, gcc: LAYOUT-FOLLOWS-CLANG: {x86} sizeof struct S: "
                  "excused no failure\n")
    expect_failed(c, "an input that follows Clang where GCC agrees", run(""),
                  f"FAIL {path} --target={x86}, gcc: LAYOUT-FOLLOWS-CLANG: {x86} sizeof struct S: "
                  "excused no failure\n")
    # An assertion that both compilers may fail would check nothing. The same message may be a
    # difference of Clang on one target and of GCC on another.
    both = text.format(x86) + f"// LAYOUT-DIFFERS: {x86} sizeof struct S\n"
    path = c.write_input(both)
    fails = f"gcc@{x86}=sizeof struct S|clang@{x86}=sizeof struct S"
    expect_failed(c, "an assertion that both compilers may fail", run(fails),
                  f"FAIL {path}: {x86} sizeof struct S: in a LAYOUT-DIFFERS: line and in a "
                  "LAYOUT-FOLLOWS-CLANG: line\n", "0 recorded disagreements: FAILED")
    arm = "aarch64-linux-gnu"
    path = c.write_input(f"// RUN: %subc --target={arm} -fsyntax-only -Xsubc-layout-asserts %s\n"
                         + both.replace(f"DIFFERS: {x86}", f"DIFFERS: {arm}"))
    expect_ok(c, "a message in both lines for two targets",
              run(f"gcc@{x86}=sizeof struct S|clang@{arm}=sizeof struct S"),
              "2 recorded disagreements: OK")
    # On macOS every layout follows Clang.
    mac = "arm64-apple-macos"
    path = c.write_input(text.replace(x86, mac).format(mac))
    expect_failed(c, "an input that follows Clang on macOS", run(""),
                  f"FAIL {path}: LAYOUT-FOLLOWS-CLANG: {mac}: Clang is the reference of the "
                  "target\n")


def case_stale_over_runs(c: Case) -> None:
    # Two runs on one target with their own options: an entry excused by one of them only is
    # not stale; one excused by neither is.
    path = c.write_input(
        "// RUN: %subc --target=x86_64-linux-gnu -DONE -fsyntax-only -Xsubc-layout-asserts %s\n"
        "// RUN: %subc --target=x86_64-linux-gnu -DTWO -fsyntax-only -Xsubc-layout-asserts %s\n"
        "// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof struct S\n"
        "struct S { int a; };\n")
    env = {"FAKE_FAIL": "clang@x86_64-linux-gnu=sizeof struct S", "FAKE_FAIL_IF": "// -DONE"}
    p = c.run(env, inputs=[path])
    expect_ok(c, "an entry excused by one run of two", p,
              "10 inputs (4 expected errors)", "1 recorded disagreements: OK")
    p = c.run({"FAKE_FAIL_IF": "// -DONE"}, inputs=[path])
    expect_failed(c, "an entry excused by neither run", p,
                  f"FAIL {path} --target=x86_64-linux-gnu, clang --target=x86_64-linux-gnu: "
                  "LAYOUT-DIFFERS: x86_64-linux-gnu sizeof struct S: excused no failure\n")
    check(p.stdout.count("excused no failure") == 1, "an entry excused by neither run: once",
          detail(p))


def case_joined_options(c: Case) -> None:
    # The joined forms of the options with a directory are passed on too.
    path = c.write_input(
        "// RUN: %subc --target=x86_64-linux-gnu -isystem%S/s -iquote%S/q -idirafter%S/a "
        "-isysroot%S/r --sysroot %S/t -fsyntax-only -Xsubc-layout-asserts %s\n"
        "struct S { int a; };\n")
    log = os.path.join(c.tmp, "subc.txt")
    p = c.run({"FAKE_SUBC_LOG": log}, inputs=[path])
    expect_ok(c, "joined options", p)
    with open(log) as f:
        runs = [l.split()[1:] for l in f.read().splitlines() if l.split()[-1] == path]
    options = [f"-isystem{c.tmp}/s", f"-iquote{c.tmp}/q", f"-idirafter{c.tmp}/a",
               f"-isysroot{c.tmp}/r", "--sysroot", f"{c.tmp}/t"]
    check(len(runs) == 2 and all(r[-1 - len(options):-1] == options for r in runs),
          "joined options: both runs of subc get them", repr(runs))


def case_environments(c: Case) -> None:
    # subc gets the environment of the FileCheck tests, the compilers the caller's.
    p = c.run({"FAKE_MODE": "check-env", "SDKROOT": "caller-sdk",
               "MACOSX_DEPLOYMENT_TARGET": "10.9"})
    expect_ok(c, "the environments of subc and of the compilers", p,
              "x86_64-linux-gnu: gcc, clang --target=x86_64-linux-gnu\n")
    check(p.stdout.count(" types enumeration constants as Clang 18") == 4,
          "the environments: the probes answer as Clang 18", detail(p))


def gone(pid: int) -> bool:
    """Whether the process pid is gone within 5 seconds; kill it if not."""
    for _ in range(50):
        try:
            os.kill(pid, 0)
        except ProcessLookupError:
            return True
        time.sleep(0.1)
    os.kill(pid, 9)
    return False


def case_session_reaped(c: Case) -> None:
    # A compiler that exits leaves nothing it started behind.
    pid_file = os.path.join(c.tmp, "child.pid")
    p = c.run({"FAKE_MODE": "orphan-child", "FAKE_CHILD_PID": pid_file})
    expect_ok(c, "a compiler that leaves a child", p)
    with open(pid_file) as f:
        pid = int(f.read())
    check(gone(pid), "the child of a compiler that exited is killed")


def case_session_killed(c: Case) -> None:
    # A compiler out of time is killed with the processes it started.
    pid_file = os.path.join(c.tmp, "child.pid")
    p = c.run({"FAKE_MODE": "hang-child", "FAKE_CHILD_PID": pid_file},
              extra=["--timeout", "6"])
    expect_failed(c, "a compiler out of time, with a child", p, "ran out of time (6.0 s)")
    with open(pid_file) as f:
        pid = int(f.read())
    alive = True
    for _ in range(50):
        try:
            os.kill(pid, 0)
        except ProcessLookupError:
            alive = False
            break
        time.sleep(0.1)
    if alive:
        os.kill(pid, 9)
    check(not alive, "the child of a compiler out of time is killed")


def case_worker_processes(c: Case) -> None:
    # The inputs are checked by worker processes, not by the script's own process.
    log = os.path.join(c.tmp, "subc.txt")
    p = c.run({"FAKE_SUBC_LOG": log})
    expect_ok(c, "worker processes", p)
    with open(log) as f:
        parents = {l.split()[0] for l in f.read().splitlines() if "-Xsubc-layout-asserts" in l}
    check(bool(parents) and str(p.pid) not in parents,
          "worker processes: subc is started by a worker", f"{p.pid} {parents}")


def case_address_limit(c: Case) -> None:
    if not sys.platform.startswith("linux"):
        print("address_limit: skipped, the limit applies on Linux only")
        return
    p = c.run({"FAKE_MODE": "require-limit"})
    expect_ok(c, "subc and the compilers with a limited address space", p)
    check(p.stdout.count(" types enumeration constants as Clang 18") == 4,
          "a limited address space: the probes answer as Clang 18", detail(p))


def case_sanitized_subc(c: Case) -> None:
    if not sys.platform.startswith("linux"):
        print("sanitized_subc: skipped, the limit applies on Linux only")
        return
    p = c.run({"FAKE_MODE": "subc-sanitized"})
    expect_ok(c, "a subc built with a sanitizer", p,
              "subc is built with a sanitizer: it runs without the address space limit\n")


CASES = [
    ("good", case_good),
    ("type_lines", case_type_lines),
    ("type_lines_by_rule", case_type_lines_by_rule),
    ("declared_types", case_declared_types),
    ("clang_only_not_excused", case_clang_only_not_excused),
    ("recorded_disagreement", case_recorded_disagreement),
    ("unrecorded_failure", case_unrecorded_failure),
    ("disagreement_on_another_target", case_disagreement_on_another_target),
    ("reference_fails", case_reference_fails),
    ("reference_may_differ", case_reference_may_differ),
    ("atomic_members", case_atomic_members),
    ("error_before", case_error_before),
    ("fail_quiet", case_fail_quiet),
    ("early", case_early),
    ("crash", case_crash),
    ("hang", case_hang),
    ("malformed", case_malformed),
    ("bit_fields", case_bit_fields),
    ("missing_assertion", case_missing_assertion),
    ("negative_accepted", case_negative_accepted),
    ("negative_abnormal", case_negative_abnormal),
    ("negative_with_assertions", case_negative_with_assertions),
    ("no_cross_gcc", case_no_cross_gcc),
    ("no_reference_on_host", case_no_reference_on_host),
    ("by_capability", case_by_capability),
    ("mac", case_mac),
    ("c23_enum_typing", case_c23_enum_typing),
    ("mac_without_reference", case_mac_without_reference),
    ("input_file", case_input_file),
    ("input_file_negative", case_input_file_negative),
    ("input_file_mixed", case_input_file_mixed),
    ("input_file_without_target", case_input_file_without_target),
    ("input_options", case_input_options),
    ("input_unsupported_option", case_input_unsupported_option),
    ("stale_layout_differs", case_stale_layout_differs),
    ("layout_follows_clang", case_layout_follows_clang),
    ("stale_over_runs", case_stale_over_runs),
    ("joined_options", case_joined_options),
    ("environments", case_environments),
    ("session_killed", case_session_killed),
    ("session_reaped", case_session_reaped),
    ("worker_processes", case_worker_processes),
    ("address_limit", case_address_limit),
    ("sanitized_subc", case_sanitized_subc),
]


def main(argv: List[str]) -> int:
    """Run the cases whose names contain the pattern given, or all of them."""
    pattern = argv[0] if argv else ""

    cases = [fn for name, fn in CASES if pattern in name]
    with tempfile.TemporaryDirectory(prefix="layout-asserts-test-") as top:
        tools = os.path.join(top, "tools")
        os.mkdir(tools)
        write_tools(tools)

        def run_case(k: int) -> None:
            """Run a case in a directory of its own."""
            tmp = os.path.join(top, f"case-{k}")
            os.mkdir(tmp)
            cases[k](Case(tmp, tools))

        # Side by side: they mostly wait for the script and its processes.
        with ThreadPoolExecutor(max_workers=os.cpu_count() or 1) as pool:
            list(pool.map(run_case, range(len(cases))))
    if FAILED:
        print(f"{len(FAILED)} checks failed")
        return 1
    print("all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
