#!/usr/bin/env python3
"""
test_compare_trees.py - tests of utils/compare-trees.py.

subc and Clang are played by tests/trees/fake_tree_tools.py, installed under their names in a
temporary directory that is the whole PATH of the script: they write what the real ones wrote for
the C files of tests/trees/captured, or a changed copy of it. The changes of one field, one key or
one node at a time (tests/trees/tree_mutations.py) are compared without a process for each.

Usage: test_compare_trees.py [PATTERN]   (runs the cases whose names contain PATTERN)
"""

import json
import os
import py_compile
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from typing import Dict, List, Optional

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

# pylint: disable=wrong-import-position
import tree_mutations as mutations
from tree_nearest import NEAREST, change_in, lifted
from tree_mutations import (CAPTURED, SCRIPT, compare, compare_trees, read_captured, to_lines,
                            versions_of)

FAKE = os.path.join(HERE, "fake_tree_tools.py")
UTILS = os.path.dirname(SCRIPT)
CAPTURES = ("declarations", "initializers", "statements", "expressions", "members", "bounds",
            "files", "names", "types", "strings", "builtins", "atomics", "operands", "lists",
            "attributes", "tags", "va_list", "apple", "vla_folded", "bound_values", "project",
            "project_new")
APPLE = "apple-21"
ERROR = "stderr=names.c:1:1:_error:_no status=1"

# Two on a core would only take more time of the processor.
WORKERS = max(1, (os.cpu_count() or 1) // 2)

FAILED: List[str] = []


def check(cond: bool, what: str, detail: str = "") -> None:
    if not cond:
        FAILED.append(what)
        print(f"FAIL: {what}" + (f"\n{detail}" if detail else ""))


# ---------------------------------------------------------------------------------------------
# Whole runs of the script


class Case:
    """A temporary directory with the fake tools and a copy of the captures."""

    def __init__(self, tmp: str, tools: str):
        self.tmp = tmp
        self.bin = os.path.join(tmp, "bin")
        os.mkdir(self.bin)
        # Links: a program just written could not run while a process that another case starts still
        # has it open.
        for name in os.listdir(tools):
            os.symlink(os.path.join(tools, name), os.path.join(self.bin, name))
        self.captured = os.path.join(tmp, "captured")
        shutil.copytree(CAPTURED, self.captured)
        self.log = os.path.join(tmp, "log.txt")
        self.script = os.path.join(os.path.dirname(tools), "utils", os.path.basename(SCRIPT))

    def path(self, name: str) -> str:
        return os.path.join(self.tmp, name)

    def write(self, name: str, text: str) -> str:
        path = self.path(name)
        with open(path, "w", encoding="utf-8") as f:
            f.write(text)
        return path

    def read(self, name: str) -> str:
        with open(self.path(name), encoding="utf-8") as f:
            return f.read()

    def change(self, name: str, old: str, new: str, count: int = 1) -> None:
        """Change a text in a file of the captures, the first count times that it is there."""
        text = self.read(f"captured/{name}")
        check(old in text, f"{name} has {old!r}")
        self.write(f"captured/{name}", text.replace(old, new, count))

    def compiler(self, name: str, version: str) -> None:
        """Install a fake compiler with that name, of a version as in FAKE_VERSION."""
        path = os.path.join(self.bin, name)
        with open(path, "w", encoding="utf-8") as f:
            f.write(f"#!/bin/sh\nFAKE_VERSION={version} exec clang \"$@\"\n")
        os.chmod(path, 0o755)

    def run(self, *args: str, env: Optional[Dict[str, str]] = None, cc: str = "clang"):
        """Run the script; an argument that names a capture stands for its C file."""
        e = {k: v for k, v in os.environ.items() if not k.startswith("FAKE_")}
        e.update({"PATH": self.bin, "FAKE_LOG": self.log, "FAKE_DIR": self.captured})
        e.update(env or {})
        files = [os.path.join(self.captured, f"{a}.c") if a in CAPTURES else a for a in args]
        cmd = [sys.executable, "-B", self.script, "--subc", os.path.join(self.bin, "subc"),
               "--cc", cc, "-j", "2"] + files
        return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                              env=e, check=False)

    def runs(self) -> List[str]:
        """The runs of the tools so far."""
        return self.read("log.txt").splitlines() if os.path.exists(self.log) else []


def shown(p) -> str:
    return f"status {p.returncode}\nstdout:\n{p.stdout[:3000]}\nstderr:\n{p.stderr[:3000]}"


def expect(what: str, p, status: int, *texts: str) -> None:
    """Check the status, the last line and that the texts were printed."""
    check(p.returncode == status, f"{what}: status {status}", shown(p))
    last = p.stdout.rstrip().rpartition("\n")[2]
    if status in (0, 1):
        check(last == ("TREES: OK" if status == 0 else "TREES: FAILED"), f"{what}: last line",
              shown(p))
    else:
        check("TREES:" not in p.stdout, f"{what}: neither OK nor FAILED", shown(p))
    for text in texts:
        check(text in p.stdout + p.stderr, f"{what}: prints {text!r}", shown(p))


def test_equal(c: Case) -> None:
    p = c.run("statements")
    expect("equal", p, 0, "x86_64-linux-gnu clang-18: compared 1 inputs, 1 functions, "
           "2 declarations, 89 nodes", "  rule constant-expr 2\n",
           "  not in Clang's output: the value of a `case` 2\n")
    expect("equal, declarations", c.run("declarations"), 0,
           "  not in subc's dump: the message of a _Static_assert 1\n")
    os.remove(c.log)
    c.run("statements")
    runs = c.runs()
    check(len(runs) == 3, "one run of subc -E, one for the trees, one of Clang", "\n".join(runs))
    check("-undef" in runs[1] and "-Xsubc-dump-trees" in runs[1], "how subc is run", runs[1])
    check("-x cpp-output -std=gnu11 -w -fsyntax-only -Xclang -ast-dump=json" in runs[2]
          and "--target" not in runs[2], "how Clang is run", runs[2])
    check(runs[1].split()[-1] == runs[2].split()[-1], "both get the same text", "\n".join(runs))


def test_equal_all(c: Case) -> None:
    for version in ("18", "23"):
        p = c.run(*CAPTURES[:-1], env={"FAKE_VERSION": version})
        expect(f"all captures, {version}", p, 0, f"clang-{version}: compared 21 inputs")
        p = c.run("va_list", "--target", "aarch64-linux-gnu", env={"FAKE_VERSION": version})
        expect(f"the capture for another target, {version}", p, 0, "rule va-list-reference 23\n")
    p = c.run("apple", "vla_folded", *MACOS, env={"FAKE_VERSION": APPLE})
    expect("those of Apple's", p, 0, "arm64-apple-macos apple-clang-21: compared 2 inputs",
           "x86_64-apple-macos apple-clang-21: compared 2 inputs", "  rule folded-bound ")


def test_targets(c: Case) -> None:
    p = c.run("names", "--target", "aarch64-linux-gnu", "--target", "arm64-apple-macos")
    expect("two targets", p, 0, "aarch64-linux-gnu clang-18: compared 1 inputs",
           "arm64-apple-macos clang-18: compared 1 inputs")
    for target in ("aarch64-linux-gnu", "arm64-apple-macos"):
        check(sum(f"--target={target}" in r for r in c.runs()) == 3, f"{target}: each run has it",
              "\n".join(c.runs()))


def test_includes(c: Case) -> None:
    c.run("names", "-I", "here", "-I", "there")
    check("-Ihere -Ithere" in c.runs()[0] and "-Ihere" not in "".join(c.runs()[1:]),
          "the preprocessor alone gets -I", "\n".join(c.runs()))


def test_report(c: Case) -> None:
    c.change("names.trees", "value=1", "value=7")
    c.change("names.trees", "value=2", "value=8")
    path = "names.c: shadows: CompoundStmt/BinaryOperator/IntegerLiteral: value: 1 | 7\n"
    second = "shadows: CompoundStmt/CompoundStmt/BinaryOperator/IntegerLiteral: value: 2 | 8\n"
    p = c.run("names")
    expect("a difference", p, 1, path, "  DIFFERENT: value of IntegerLiteral 2\n")
    check(second not in p.stdout, "only the first of a function", shown(p))
    expect("all differences", c.run("names", "-v"), 1, path, second)


def test_missing_functions(c: Case) -> None:
    tree, lines = read_captured("names", 18)
    function = lines.index(next(l for l in lines if "name=shadows" in l))
    body = lines[function:-1]
    text = "\n".join(lines) + "\n"

    def trees(changed, functions, roots):
        end = f"end\tfunctions={functions}\tdeclarations={roots}\tnodes={len(changed) - 1}"
        c.write("captured/names.trees", "\n".join(changed + [end]) + "\n")

    trees(lines[:function], 0, 3)
    expect("subc has no function", c.run("names"), 1,
           "names.c: shadows: FunctionDecl: declaration: there | -")
    trees(lines[:-1] + body, 2, 5)
    expect("subc has it twice", c.run("names"), 1,
           "names.c: shadows: FunctionDecl: declaration: - | there")
    c.write("captured/names.trees", text)
    without = {**tree, "inner": tree["inner"][:-1]}
    c.write("captured/names.clang-18.json", json.dumps(without, indent=2) + "\n")
    expect("Clang has no function", c.run("names"), 1,
           "names.c: shadows: FunctionDecl: declaration: - | there")
    twice = {**tree, "inner": tree["inner"] + tree["inner"][-1:]}
    c.write("captured/names.clang-18.json", json.dumps(twice, indent=2) + "\n")
    expect("Clang has it twice", c.run("names"), 1,
           "names.c: shadows: FunctionDecl: declaration: there | -")


def test_ends_of_the_tools(c: Case) -> None:
    """How each of the tools may end, and what they may write besides."""
    for what, env, text in (
            ("subc -E fails", {"FAKE_SUBC": f"E:lines=1 {ERROR}"},
             "names.c: the preprocessor of subc refuses it: names.c:1:1: error: no"),
            ("subc fails", {"FAKE_SUBC": ERROR},
             "names.c: subc refuses it: names.c:1:1: error: no"),
            ("subc fails without a word", {"FAKE_SUBC": "status=1"},
             "names.c: subc ended with status 1: no error"),
            ("subc writes to stderr", {"FAKE_SUBC": "stderr=oops"},
             "names.c: subc wrote to stderr what is no error: oops"),
            ("a sanitizer's report", {"FAKE_SUBC": "stderr=ERROR:_AddressSanitizer status=86"},
             "names.c: subc ended with status 86, that of a sanitizer's report"),
            ("a report without a status", {"FAKE_SUBC": "stderr=t.c:1:1:_runtime_error:_shift"},
             "names.c: subc wrote to stderr"),
            ("subc crashes", {"FAKE_SUBC": "signal=SIGSEGV"}, "was killed by signal 11"),
            ("subc is slow", {"FAKE_SUBC": "sleep=30"}, "names.c: subc failed: `"),
            ("subc is cut off", {"FAKE_SUBC": "lines=9"},
             "names.c: subc's dump is cut off: no line `end`"),
            ("subc writes nothing", {"FAKE_SUBC": "lines=0"}, "names.c: subc wrote no trees"),
            ("Clang fails", {"FAKE_CLANG": ERROR},
             "names.c: clang refuses it: names.c:1:1: error: no"),
            ("Clang fails after its output", {"FAKE_CLANG": f"{ERROR} lines=99999"},
             "names.c: clang refuses it: names.c:1:1: error: no"),
            ("Clang fails in its output", {"FAKE_CLANG": f"{ERROR} lines=200"},
             "names.c: clang refuses it: names.c:1:1: error: no"),
            ("Clang fails without a word", {"FAKE_CLANG": "status=1"},
             "names.c: Clang ended with status 1: no error"),
            ("Clang crashes", {"FAKE_CLANG": "signal=SIGABRT"}, "was killed by signal 6"),
            ("Clang is slow", {"FAKE_CLANG": "sleep=30"}, "ran out of time (8.0 s)"),
            ("Clang is cut off", {"FAKE_CLANG": "lines=200"},
             "names.c: Clang's output: the output is cut off in the declaration"),
            ("Clang writes nothing", {"FAKE_CLANG": "lines=0"},
             "names.c: Clang's output: no output"),
            ("subc is slow, Clang too", {"FAKE_CLANG": "sleep=30 lines=200"},
             "ran out of time (8.0 s)")):
        # A busy machine may need seconds for a run that has nothing to wait for.
        limit = ("--timeout", "8") if "sleep=" in str(env) else ()
        expect(what, c.run("names", *limit, env=env), 1, text)
    # Another file is compared all the same.
    c.change("names.trees", "end\t", "end\tx")
    expect("one of two", c.run("names", "files"), 1, "compared 2 inputs, 2 functions, 6 decl")


def test_sanitizer_build(c: Case) -> None:
    """A subc that does not start under the limit of the address space gets none."""
    expect("built with a sanitizer", c.run("names", env={"FAKE_SANITIZER": "1"}), 0)


def test_versions(c: Case) -> None:
    for version, text in (("17", "the differences from clang 17.1.0 are not known"),
                          ("21", "the differences from clang 21.1.0 are not known, only those from "
                           "clang-18, clang-23, apple-clang-21\n"),
                          ("apple-18", "the differences from apple-clang 18.1.0 are not known"),
                          ("apple-23", "the differences from apple-clang 23.1.0 are not known"),
                          ("gcc", "`clang` is no Clang but gcc 4.0.0")):
        p = c.run("names", env={"FAKE_VERSION": version})
        expect(f"version {version}", p, 77)
        check(text in p.stdout, f"version {version}: the reason on stdout", shown(p))
    p = c.run("names", cc="no-such-clang")
    expect("no Clang", p, 77)
    check("there is no 'no-such-clang'" in p.stdout, "no Clang: the reason on stdout", shown(p))
    expect("a Clang that does not work", c.run("names", env={"FAKE_VERSION": "none"}), 2,
           "`clang` does not work")
    expect("--any-version", c.run("names", "--any-version", env={"FAKE_VERSION": "17"}), 0,
           "clang-17: compared 1 inputs")
    # Another one of Apple's gets the rules of Apple's, though LLVM's have its number.
    shutil.copyfile(c.path("captured/vla_folded.clang-apple-21.json"),
                    c.path("captured/vla_folded.clang-apple-18.json"))
    expect("--any-version, Apple's", c.run("vla_folded", "--any-version",
                                           env={"FAKE_VERSION": "apple-18"}),
           0, "apple-clang-18: compared 1 inputs", "rule folded-bound")
    expect("Apple's that is known", c.run("vla_folded", env={"FAKE_VERSION": APPLE}), 0,
           "x86_64-linux-gnu apple-clang-21: compared 1 inputs")
    expect("a GCC with --any-version", c.run("names", "--any-version",
                                             env={"FAKE_VERSION": "gcc"}), 77)


def test_several_compilers(c: Case) -> None:
    """Of several --cc the first Clang whose version is known runs, no other."""
    for name, version in (("clang-17", "17"), ("clang-23", "23"), ("gcc", "gcc"),
                          ("broken", "none")):
        c.compiler(name, version)
    p = c.run("names", "--cc", "gcc", "--cc", "clang-17", "--cc", "clang-23", "--cc", "clang",
              cc="no-such-clang")
    expect("the first that is known", p, 0, "x86_64-linux-gnu clang-23: compared 1 inputs")
    check("clang-18" not in p.stdout and "skipped" not in p.stdout, "no other one", shown(p))
    p = c.run("names", "--cc", "clang-17", "--cc", "gcc", cc="no-such-clang")
    expect("none is known", p, 77, "there is no 'no-such-clang'", "from clang 17.1.0 are not known",
           "`gcc` is no Clang but gcc 4.0.0")
    expect("the first Clang with --any-version", c.run("names", "--any-version", "--cc", "clang-17",
                                                       "--cc", "clang", cc="gcc"),
           0, "clang-17: compared 1 inputs")
    expect("a compiler that does not work before one that is known",
           c.run("names", "--cc", "clang", cc="broken"), 2, "`broken` does not work")


def test_every_compiler(c: Case) -> None:
    """With --every-cc each --cc whose version is known runs, one of each version."""
    for name, version in (("clang-18", "18"), ("clang-23", "23"), ("gcc", "gcc")):
        c.compiler(name, version)
    args = ("names", "--every-cc", "--cc", "clang", "--cc", "gcc", "--cc", "clang-23")
    p = c.run(*args, cc="clang-18")
    expect("each that is known", p, 0, "x86_64-linux-gnu clang-18: compared 1 inputs",
           "x86_64-linux-gnu clang-23: compared 1 inputs", "not run: `gcc` is no Clang")
    check(p.stdout.count("clang-18: compared") == 1, "one of each version", shown(p))
    expect("only one is there", c.run("names", "--every-cc", "--cc", "clang", cc="none"), 0,
           "not run: there is no 'none'", "clang-18: compared 1 inputs")
    expect("none is there", c.run("names", "--every-cc", cc="none"), 77,
           "skipped: there is no 'none'")
    listed, expected = c.write("inputs.list", "captured/names.c\n"), c.path("expected.txt")
    args = ("--list", listed, *args[1:])
    expect("both written", c.run(*args, "--write-expected", expected), 0)
    text = c.read("expected.txt")
    expect("both judged", c.run(*args, "--expected", expected), 0)
    c.write("expected.txt", "".join(l for l in text.splitlines(True) if "clang-23" not in l))
    expect("one without a line", c.run(*args, "--expected", expected), 1,
           "x86_64-linux-gnu clang-23: nothing is recorded for it")
    # A difference with the second one alone.
    c.change("names.clang-23.json", '"value": "1"', '"value": "7"')
    expect("a difference with one of them", c.run(*args), 1, "value: 7 | 1")


MACOS = ("--target", "arm64-apple-macos", "--target", "x86_64-apple-macos")


def test_apple(c: Case) -> None:
    """A run on a Mac, whose compiler is Apple's, for its two targets, and what is recorded there
    and elsewhere."""
    for name, version in (("cc", APPLE), ("clang-23", "23"), ("old", "apple-20")):
        c.compiler(name, version)
    listed = c.write("inputs.list", "captured/vla_folded.c clang=23,apple-21\ncaptured/apple.c "
                     "clang=18,apple-21\ncaptured/names.c clang=18,23\ncaptured/files.c "
                     "targets=x86_64-linux-gnu,aarch64-linux-gnu\n")
    expected = c.path("expected.txt")
    everywhere = ("--target", "x86_64-linux-gnu", "--target", "aarch64-linux-gnu") + MACOS
    here = ("--every-cc", "--cc", "clang-23", "--list", listed) + everywhere
    mac = ("--every-cc", "--list", listed) + MACOS

    def lines(which):
        return [l for l in c.read("expected.txt").splitlines(True) if which(l)]

    def is_apples(line):
        return " apple-clang-21 " in line

    p = c.run("vla_folded", "--every-cc", cc="old")
    expect("another version of Apple's", p, 77, "skipped: the differences from apple-clang 20.1.0")
    c.write("expected.txt", "# what is compared\n")
    expect("written elsewhere", c.run(*here, "--write-expected", expected), 0)
    first = c.read("expected.txt")
    check(not lines(is_apples), "nothing of Apple's yet", first)
    # The two targets that ran have no lines, and nothing is said of the others.
    p = c.run(*mac, "--expected", expected, cc="cc")
    expect("on a Mac without its lines", p, 1, *(
        f"{expected}: {target} apple-clang-21: nothing is recorded for it: a run with "
        "--write-expected adds its lines\n" for target in ("arm64-apple-macos",
                                                           "x86_64-apple-macos")))
    check("linux" not in p.stdout and " clang-" not in p.stdout, "no other one is judged", shown(p))
    expect("written on a Mac", c.run(*mac, "--write-expected", expected, cc="cc"), 0,
           "apple-clang-21: compared 2 inputs")
    both = c.read("expected.txt")
    check("".join(lines(lambda l: not is_apples(l))) == first, "the lines of others stay", both)
    for target in ("arm64-apple-macos", "x86_64-apple-macos"):
        start = f"{target} apple-clang-21"
        check(any(l.startswith(f"{start} inputs=2 ") for l in lines(is_apples))
              and any(l.startswith(f"{start} rule folded-bound ") for l in lines(is_apples)),
              f"the lines for {target}", both)
    expect("on a Mac with its lines", c.run(*mac, "--expected", expected, cc="cc"), 0)
    expect("elsewhere with those", c.run(*here, "--expected", expected), 0)
    expect("written elsewhere again", c.run(*here, "--write-expected", expected), 0)
    check(c.read("expected.txt") == both, "Apple's lines stay", c.read("expected.txt"))
    c.write("expected.txt", both.replace("x86_64-apple-macos apple-clang-21 rule folded-bound ",
                                         "x86_64-apple-macos apple-clang-21 rule folded-bound 1"))
    expect("another number", c.run(*mac, "--expected", expected, cc="cc"), 1,
           "x86_64-apple-macos apple-clang-21: rule folded-bound: ")
    only = c.write("only.list", "captured/names.c clang=18,23\n")
    expect("no input for Apple's", c.run("--list", only, *MACOS, cc="cc"), 2,
           "no input is for arm64-apple-macos and apple-clang-21")


def test_apple_floor(c: Case) -> None:
    """The same of --floor, for the one target of the machine."""
    c.compiler("cc", APPLE)
    own, floor = c.path("own"), c.path("floor.txt")
    os.mkdir(own)
    for end in ("trees", "clang-18.json", "clang-apple-21.json"):
        c.write(f"captured/vla_folded.{end}", c.read(f"captured/vla_folded.{end}").replace(
            "vla_folded.c", f"{own}/vla_folded.c"))
    args = ("vla_folded", "--own", own)
    expect("written elsewhere", c.run(*args, "--write-expected", floor), 0)
    first = c.read("floor.txt")
    mac = args + MACOS[:2]
    expect("on a Mac without its lines", c.run(*mac, "--floor", floor, cc="cc"), 1,
           "floor.txt: arm64-apple-macos apple-clang-21: nothing is recorded for it: a run with "
           "--write-expected adds its lines")
    expect("written on a Mac", c.run(*mac, "--write-expected", floor, cc="cc"), 0)
    both = c.read("floor.txt")
    check(both.startswith(first) and "arm64-apple-macos apple-clang-21 rule folded-bound\n" in both,
          "its lines are added", both)
    expect("on a Mac with its lines", c.run(*mac, "--floor", floor, cc="cc"), 0)
    expect("written elsewhere again", c.run(*args, "--write-expected", floor), 0)
    check(c.read("floor.txt") == both, "Apple's lines stay", c.read("floor.txt"))


def test_setup(c: Case) -> None:
    """A setup that cannot work, and one in which nothing is compared."""
    empty = c.write("empty.list", "# nothing\n\n")
    elsewhere = c.write("elsewhere.list", "captured/names.c targets=arm64-apple-macos\n")
    newer = c.write("newer.list", "captured/names.c clang=23\n")
    names = os.path.join(c.captured, "names.c")
    for what, args, text in (
            ("no file", [], "nothing to compare: no file is named"),
            ("an empty list", ["--list", empty], "nothing to compare: no file is named"),
            ("no input for the target", ["--list", elsewhere],
             "no input is for x86_64-linux-gnu and clang-18"),
            ("no input for the version", ["--list", newer],
             "no input is for x86_64-linux-gnu and clang-18"),
            ("a pattern without files", [c.path("*.nothing")], "no file "),
            ("a file that is not there", [c.path("none.c")], "no file "),
            ("a list that is not there", ["--list", c.path("none")], "cannot read"),
            ("a file twice", [names, c.path("captured/n*.c")], "is named twice"),
            ("--exclude of nothing", [names, "--exclude", c.path("captured/*.x")],
             "--exclude leaves out nothing: "),
            ("--exclude of all", [names, "--exclude", names],
             "nothing to compare: every file is left out"),
            ("a word nobody knows", ["--list", c.write("w", "captured/names.c target=x\n")],
             "w:1: 'target=x' is not understood"),
            ("a target nobody knows", ["--list", c.write("t", "captured/names.c targets=x\n")],
             "t:1: 'targets=x' is not understood"),
            ("a version nobody knows", ["--list", c.write("v", "captured/names.c clang=21\n")],
             "v:1: 'clang=21' is not understood"),
            ("a file of the list that is not there", ["--list", c.write("n", "none.c\n")],
             "no file "),
            ("--expected without a list", ["names", "--expected", "x"], "--expected is for"),
            ("--expected with another file", ["names", "--list", newer, "--expected", "x"],
             "--expected is for"),
            ("--expected with --own", ["--list", newer, "--expected", "x", "--own", c.tmp],
             "--own is for --floor"),
            ("a target twice", ["names", "--target", "aarch64-linux-gnu", "--target",
                                "aarch64-linux-gnu"], "a --target is named twice"),
            ("a target of another", ["names", "--target", "x"], "invalid choice"),
            ("--floor without --own", ["names", "--floor", "x"], "--floor needs --own"),
            ("--write-expected without a list", ["names", "--write-expected", "x"],
             "--write-expected is for"),
            ("no directory --own", ["names", "--own", c.path("none")], "no directory"),
            ("a limit nobody knows", ["names", "--limit", "size=3"], "--limit 'size=3'")):
        expect(what, c.run(*args), 2, text)
    os.remove(os.path.join(c.bin, "subc"))
    expect("no subc", c.run("names"), 2, "cannot run ")


def test_list(c: Case) -> None:
    listed = c.write("inputs.list", "captured/names.c  # a comment\n"
                     "captured/f*.c targets=x86_64-linux-gnu,aarch64-linux-gnu clang=18,23\n"
                     "'captured/types.c' clang=23\ncaptured/bounds.c targets=arm64-apple-macos\n")
    expect("a list", c.run("--list", listed), 0, "compared 2 inputs")
    expect("a list, another version", c.run("--list", listed, env={"FAKE_VERSION": "23"}), 0,
           "compared 3 inputs")
    expect("a list, another target", c.run("--list", listed, "--target", "arm64-apple-macos"), 0,
           "compared 2 inputs")


def test_exclude(c: Case) -> None:
    """--exclude leaves files out by their path, those of a pattern and of a list."""
    files = c.path("captured/[fn]*.c")
    expect("a pattern", c.run(files), 0, "compared 2 inputs")
    expect("without one", c.run(files, "--exclude", c.path("captured/f*.c")), 0,
           "compared 1 inputs")
    listed = c.write("inputs.list", "captured/[fn]*.c\ncaptured/types.c\n")
    expect("of a list", c.run("--list", listed, "--exclude", c.path("captured/n*.c"), "--exclude",
                              c.path("captured/types.c")), 0, "compared 1 inputs")


def test_refusals(c: Case) -> None:
    """What a line of the list says of an input that must be refused."""
    text = 'refuses={}:"an `x` # that"'
    subc, clang = text.format("subc"), text.format("clang")
    said = "names.c:3:1:_error:_there_is_an_`x`_#_that_is_wrong"
    refusal, other = f"stderr={said} status=1", ERROR
    refused = "1 of the inputs refused, as the list says"
    for what, words, env, status, message in (
            ("both refuse", f"{subc} {clang}", {"FAKE_SUBC": refusal, "FAKE_CLANG": refusal}, 0,
             refused),
            ("only subc refuses", f"{subc} {clang}", {"FAKE_SUBC": refusal}, 1,
             "clang does not refuse it, as its line says"),
            ("only Clang refuses", f"{subc} {clang}", {"FAKE_CLANG": refusal}, 1,
             "subc does not refuse it, as its line says"),
            ("Clang refuses as said", clang, {"FAKE_CLANG": refusal}, 0, refused),
            ("a fatal error", clang, {"FAKE_CLANG": refusal.replace("error", "fatal_error")}, 0,
             refused),
            ("Clang does not refuse", clang, {}, 1, "clang does not refuse it, as its line says"),
            ("Clang has another error", clang, {"FAKE_CLANG": other}, 1,
             "clang refuses it: names.c:1:1: error: no, without the 'an `x` # that' of its line"),
            ("Clang has another error first", clang,
             {"FAKE_CLANG": f"stderr=names.c:1:1:_error:_no {refusal}"}, 1,
             "names.c:1:1: error: no, w"),
            ("the text is only in the place", 'refuses=clang:names.c', {"FAKE_CLANG": refusal}, 1,
             "without the 'names.c' of its line"),
            ("Clang ends with another status", clang,
             {"FAKE_CLANG": refusal.replace("status=1", "status=2")}, 1,
             "Clang ended with status 2: names.c:3:1: error: there"),
            ("Clang has an error without a place", clang,
             {"FAKE_CLANG": "stderr=error:_an_`x`_#_that status=1"}, 1,
             "Clang's first error is not at a place of the input: error: an `x`"),
            ("the driver has an error", clang,
             {"FAKE_CLANG": "stderr=clang:_error:_an_`x`_#_that status=1"}, 1,
             "Clang's first error is not at a place of the input: clang: error: an `x`"),
            ("an error in another file", clang,
             {"FAKE_CLANG": refusal.replace("names.c", "other.c")}, 1,
             "Clang's first error is not at a place of the input: other.c:3:1"),
            ("Clang crashes after an error", clang,
             {"FAKE_CLANG": f"{refusal} stderr=PLEASE_submit_a_bug_report"}, 1,
             "Clang crashed, status 1: names.c:3:1"),
            ("Clang is killed", clang, {"FAKE_CLANG": f"stderr={said} signal=SIGABRT"}, 1,
             "signal 6"),
            ("Clang is slow", clang, {"FAKE_CLANG": f"stderr={said} sleep=30"}, 1, "ran out of ti"),
            ("subc refuses as said", subc, {"FAKE_SUBC": refusal}, 0, refused),
            ("subc does not refuse", subc, {}, 1, "subc does not refuse it, as its line says"),
            ("subc has another error", subc, {"FAKE_SUBC": other}, 1,
             "without the 'an `x` # that'"),
            ("subc has an error without a place", subc,
             {"FAKE_SUBC": "stderr=error:_an_`x`_#_that status=1"}, 1,
             "subc's first error is not at a place of the input: error: an `x`"),
            ("Clang refuses too", subc, {"FAKE_SUBC": refusal, "FAKE_CLANG": other}, 1,
             "clang refuses it: names.c:1:1: error: no"),
            ("the preprocessor refuses", subc, {"FAKE_SUBC": f"E:lines=1 {refusal}"}, 1,
             "the preprocessor of subc refuses it"),
            ("subc crashes", subc, {"FAKE_SUBC": f"stderr={said} signal=SIGSEGV"}, 1, "signal 11"),
            ("a sanitizer's report", subc, {"FAKE_SUBC": f"stderr={said} status=86"}, 1,
             "that of a sanitizer's report"),
            ("subc is slow", subc, {"FAKE_SUBC": f"stderr={said} sleep=30"}, 1, "ran out of time")):
        # Another input, so that something is compared.
        listed = c.write("refused.list", f"captured/names.c {words} # a comment\ncaptured/files.c "
                         "targets=x86_64-linux-gnu\n")
        env = {**env, "FAKE_ONLY": "names"}
        limit = ("--timeout", "8") if "sleep=" in str(env) else ()
        expect(what, c.run("--list", listed, *limit, env=env), status, message)
    for words in ("refuses=clang", "refuses=clang:", 'refuses=clang:" "', "refuses=gcc:no",
                  "refuses=clang:one refuses=clang:two", 'refuses=clang:"no'):
        listed = c.write("bad.list", f"captured/names.c {words}\n")
        expect(f"a line with {words}", c.run("--list", listed), 2, "bad.list:1: ")


def test_nothing(c: Case) -> None:
    """A run, or a part of it, that compares nothing."""
    empty = {"id": "0x1", "kind": "TranslationUnitDecl", "inner": [
        {"id": "0x2", "kind": "TypedefDecl", "isImplicit": True, "name": "__int128_t",
         "type": {"qualType": "__int128"}}]}
    c.write("captured/empty.c", "// nothing\n")
    c.write("captured/empty.trees", "trees\nend\tfunctions=0\tdeclarations=0\tnodes=0\n")
    c.write("captured/empty.clang-18.json", json.dumps(empty, indent=2) + "\n")
    file = c.path("captured/empty.c")
    alone, among = "empty.c: no declaration of it was compared", "clang-18: nothing was compared"
    expect("an empty file", c.run(file), 1, alone, among)
    p = c.run(file, "names")
    expect("an empty file among others", p, 1, alone)
    check(among not in p.stdout, "something was compared", shown(p))
    p = c.run(file, "--target", "aarch64-linux-gnu", "--target", "arm64-apple-macos")
    expect("two targets", p, 1, f"aarch64-linux-gnu {among}", f"arm64-apple-macos {among}")
    listed = c.write("refused.list", "captured/names.c refuses=clang:no\n")
    expect("refused inputs only", c.run("--list", listed, env={"FAKE_CLANG": ERROR}), 1,
           "1 of the inputs refused", among)
    # On one of two targets something is compared.
    listed = c.write("two.list", "captured/names.c refuses=clang:no targets=arm64-apple-macos\n"
                     "captured/files.c targets=aarch64-linux-gnu\n")
    p = c.run("--list", listed, "--target", "aarch64-linux-gnu", "--target", "arm64-apple-macos",
              env={"FAKE_CLANG": ERROR, "FAKE_ONLY": "names"})
    expect("refused inputs only, for a target", p, 1, f"arm64-apple-macos {among}")
    check(f"aarch64-linux-gnu {among}" not in p.stdout, "not for the other", shown(p))
    listed = c.write("empty.list", "captured/empty.c\n")
    written = c.path("written.txt")
    expect("written", c.run("--list", listed, "--write-expected", written), 1, "is not written")
    p = c.run("names", "--own", c.bin, "--write-expected", written)
    expect("written, nothing in the project", p, 1, "clang-18: nothing in the project was compared",
           "is not written")
    check(not os.path.exists(written), "no line of zeros is written")


NAMES_LINE = "x86_64-linux-gnu clang-18 inputs=1 functions=1 declarations=4 nodes=26\n"


def test_expected(c: Case) -> None:
    listed = c.write("inputs.list", "captured/operands.c\n")
    expected = c.path("expected.txt")
    others = "# what is compared\naarch64-linux-gnu clang-18 inputs=1 functions=0 " \
        "declarations=3 nodes=4\naarch64-linux-gnu clang-18 rule opaque-value 1\n" \
        "aarch64-linux-gnu clang-18 not-in-clang 2 a `#` and what follows\n"
    c.write("expected.txt", others)
    args = ("--list", listed, "--expected", expected)
    expect("nothing recorded", c.run(*args), 1, "nothing is recorded for it")
    expect("written", c.run("--list", listed, "--write-expected", expected), 0)
    text = c.read("expected.txt")
    check(text.startswith(others), "the lines of others stay", text)
    hidden, unseen = "not-in-subc 5 the expression of an enumerator\n", \
        "not-in-clang 1 the types of `__builtin_types_compatible_p`\n"
    for line in ("rule wide-enumeration 5\n", hidden, unseen):
        check(f"x86_64-linux-gnu clang-18 {line}" in text, f"a line {line!r}", text)
    expect("as recorded", c.run(*args), 0)
    c.run("--list", listed, "--write-expected", expected)
    check(c.read("expected.txt") == text, "written again", c.read("expected.txt"))
    for name in ("inputs", "functions", "declarations", "nodes"):
        m = re.search(rf"{name}=(\d+)", text[len(others):])
        number = int(m.group(1))
        for other in (number + 1, number - 1)[:2 if number > 1 else 1]:
            c.write("expected.txt", others + text[len(others):].replace(
                f"{name}={number}", f"{name}={other}"))
            expect(f"{name} {other}", c.run(*args), 1,
                   f"{name}: {number}, not the recorded {other}")
    for line, new, message in (
            ("rule wide-enumeration 5", "rule wide-enumeration 4", "5, not the recorded 4"),
            ("rule wide-enumeration 5", "rule wide-enumeration 6", "5, not the recorded 6"),
            ("x86_64-linux-gnu clang-18 rule wide-enumeration 5\n", "", "5, not the recorded 0"),
            ("rule wide-enumeration 5", "rule narrow-enumeration 5", "0, not the recorded 5"),
            (hidden, hidden.replace("5", "6"),
             "not-in-subc the expression of an enumerator: 5, not the recorded 6"),
            (hidden, hidden.replace("5", "4"), "5, not the recorded 4"),
            (f"x86_64-linux-gnu clang-18 {hidden}", "", "5, not the recorded 0"),
            (hidden, hidden.replace("not-in-subc", "not-in-clang"), "5, not the recorded 0"),
            (unseen, unseen.replace("1", "2"), "1, not the recorded 2"),
            (f"x86_64-linux-gnu clang-18 {unseen}", "", "1, not the recorded 0")):
        c.write("expected.txt", text.replace(line, new))
        expect(f"expected {new!r}", c.run(*args), 1, message)
    for bad in ("x86_64-linux-gnu clang-18 inputs=1\n", "nowhere " + NAMES_LINE.split(" ", 1)[1],
                NAMES_LINE * 2, NAMES_LINE.replace("nodes=26", "nodes=0"),
                "x86_64-linux-gnu clang-18 inputs=0 functions=0 declarations=0 nodes=0\n",
                NAMES_LINE.replace("declarations=4", "declarations=0"),
                "x86_64-linux-gnu clang-18 rule wide-enumeration 0\n",
                "x86_64-linux-gnu clang-18 not-in-subc 0 the message\n",
                "x86_64-linux-gnu clang-18 not-in-subc the message\n",
                "x86_64-linux-gnu clang-18 not-in-gcc 1 the message\n",
                "x86_64-linux-gnu clang-18\n", hidden):
        c.write("expected.txt", bad)
        expect(f"a file with {bad!r}", c.run(*args), 2, "expected.txt:")
    # A failure leaves the file as it is.
    c.write("expected.txt", others)
    c.change("operands.trees", "value=2", "value=6")
    expect("written after a difference", c.run("--list", listed, "--write-expected", expected), 1,
           "is not written")
    check(c.read("expected.txt") == others, "it is as it was", c.read("expected.txt"))


def test_floor(c: Case) -> None:
    floor, own = c.path("floor.txt"), c.captured
    # The names in the line markers are relative, so the directory is where the script runs.
    directory = c.path("project")
    os.mkdir(directory)
    for name in ("names.trees", "names.clang-18.json"):
        c.write(f"captured/{name}", c.read(f"captured/{name}").replace("names.c",
                                                                      f"{directory}/names.c"))
    args = ("names", "files", "--own", directory)
    p = c.run(*args)
    expect("--own", p, 0, "of them in the project 0 files, 1 functions, 26 nodes")
    p = c.run("names", "--own", own)
    expect("--own of the inputs", p, 1, "of them in the project 1 files, 0 functions, 0 nodes")
    expect("no floor", c.run(*args, "--floor", c.write("floor.txt", "")), 1,
           "nothing is recorded for it")
    expect("a floor written", c.run(*args, "--write-expected", floor), 0)
    line = "x86_64-linux-gnu clang-18 files=0 functions=1 nodes=26\n"
    check(c.read("floor.txt") == line, "the line of the floor", c.read("floor.txt"))
    for nodes, status in ((26, 0), (20, 0), (27, 0), (28, 1)):
        c.write("floor.txt", line.replace("26", str(nodes)))
        expect(f"a floor of {nodes}", c.run(*args, "--floor", floor), status)
    c.write("floor.txt", line.replace("functions=1", "functions=2"))
    expect("a floor of functions", c.run(*args, "--floor", floor), 1,
           "functions: 1, more than 5 percent less than the recorded 2")
    c.write("floor.txt", line.replace("files=0", "files=1"))
    expect("a floor of files", c.run(*args, "--floor", floor), 1, "files: 0, more than")
    for bad, text in ((NAMES_LINE, "not understood"),
                      (line + "x86_64-linux-gnu clang-18 not-in-subc 3 x\n", "not understood"),
                      (line + "x86_64-linux-gnu clang-18 rule unnamed-tag 1\n", "not understood"),
                      ("x86_64-linux-gnu clang-18 files=0 functions=0 nodes=0\n",
                       "records nothing")):
        c.write("floor.txt", bad)
        expect(f"a floor with {bad!r}", c.run(*args, "--floor", floor), 2, "floor.txt:", text)


def test_floor_kinds(c: Case) -> None:
    """What was not compared: a floor has the kinds of it."""
    floor = c.path("floor.txt")
    args = ("declarations", "statements", "--own", c.captured)
    expect("written", c.run(*args, "--write-expected", floor), 1,
           "nothing in the project was compared")
    for name in ("declarations", "statements"):
        for end in ("trees", "clang-18.json"):
            path = f"captured/{name}.{end}"
            c.write(path, c.read(path).replace(f"{name}.c", f"{c.captured}/{name}.c"))
    expect("written", c.run(*args, "--write-expected", floor), 0)
    text = c.read("floor.txt")
    lines = text.splitlines()
    start = "x86_64-linux-gnu clang-18"
    check(lines[0].startswith(f"{start} files=2 functions=2 nodes="), "the numbers", text)
    for kind in ("not-in-clang the value of a `case`", "not-in-subc the message of a "
                 "_Static_assert"):
        check(f"{start} {kind}" in lines, f"the kind {kind!r}, without a number", text)
        c.write("floor.txt", text.replace(f"{start} {kind}\n", ""))
        expect(f"without {kind!r}", c.run(*args, "--floor", floor), 1,
               f"{kind}: such a thing is not recorded")
    c.write("floor.txt", text + f"{start} not-in-subc what was once there\n")
    expect("more than was met", c.run(*args, "--floor", floor), 0)


def test_other_files(c: Case) -> None:
    """With --own only the declarations in the files of that directory are judged."""
    def in_directory(name: str) -> None:
        for end in ("trees", "clang-18.json"):
            path = f"captured/{name}.{end}"
            c.write(path, c.read(path).replace("own/project", f"{c.tmp}/own/project"))

    floor, own = c.path("floor.txt"), c.path("own")
    os.mkdir(own)
    in_directory("project")
    in_directory("project_new")
    start = "x86_64-linux-gnu clang-18"
    kinds = ["not-in-clang the value of a `case`"]
    new = "not-in-subc the operand of a `typeof` in a typedef"
    p = c.run("project", "--own", own, "--write-expected", floor)
    expect("written", p, 0, "2 functions, 3 declarations",
           "of them in the project 0 files, 1 functions, 18 nodes",
           "  not in Clang's output: the value of a `case` 1\n",
           "  in other files: not in Clang's output: the value of a `case` 1\n",
           "  in other files: not in subc's dump: the operand of a `typeof` in a typedef 1\n")
    text = c.read("floor.txt")
    check([line[len(start) + 1:] for line in text.splitlines()[1:]] ==
          ["rule constant-expr"] + kinds, "only what is in the project", text)
    expect("what a header has is not judged", c.run("project", "--own", own, "--floor", floor), 0)
    expect("a kind that is new in the project, and was in a header before",
           c.run("project_new", "--own", own, "--floor", floor), 1,
           f"{start}: {new}: such a thing is not recorded")
    c.write("floor.txt", text.replace(f"{start} rule constant-expr\n", ""))
    expect("a rule that is new in the project", c.run("project", "--own", own, "--floor", floor), 1,
           "rule constant-expr: such a thing is not recorded")
    c.write("floor.txt", text)
    args = ("project", "project_new", "--own", own, "--floor", floor)
    trees, clang = c.read("captured/project.trees"), c.read("captured/project.clang-18.json")

    def project(changed: str, what: str, status: int, *texts: str) -> None:
        c.write("captured/project.trees", changed)
        expect(what, c.run("project", "--own", own, "--floor", floor), status, *texts)

    project(trees.replace("value=2", "value=5"), "a difference in a header", 0,
            "in other files: in_header: CompoundStmt/SwitchStmt/CompoundStmt/CaseStmt/ReturnStmt/"
            "IntegerLiteral: value: 2 | 5",
            "  in other files: DIFFERENT: value of IntegerLiteral 1\n")
    project(trees.replace("value=2", "value=5").replace("functions=2", "functions=3"),
            "a difference in a header, and a function that was not compared", 1,
            "2 functions of 3 and 3 declarations of 3 were compared or reported")
    literal = "IntegerLiteral\ttype=int\tcategory=prvalue\tvalue=2"
    unknown = "project.c: in_header: CompoundStmt/SwitchStmt/CompoundStmt/CaseStmt/ReturnStmt"
    project(trees.replace(literal, literal.replace("Integer", "Unknown")),
            "a node in a header that is not known", 1,
            f"{unknown}/UnknownLiteral: unknown node UnknownLiteral: - | node UnknownLiteral\n",
            "  DIFFERENT: unknown node UnknownLiteral of UnknownLiteral 1\n",
            "in other files: in_header: ")
    project(trees.replace("value=2", "value=2\tsurprise=1"), "a key in a header", 1,
            f"{unknown}/IntegerLiteral: unknown key surprise: - | key surprise\n")
    # After another difference, and in what is not compared because of it.
    project(trees.replace("constant=1", "constant=1\tfirst=7").replace(
        "value=2", "value=2\tsurprise=1"), "a key after a difference in a header", 1,
            f"{unknown}/IntegerLiteral: unknown key surprise: - | key surprise\n")
    switch = trees.replace("2\tSwitchStmt", "2\tWhileStmt", 1)
    project(switch, "another statement in a header", 0,
            "in other files: in_header: CompoundStmt/WhileStmt: kind: SwitchStmt | WhileStmt\n")
    project(switch.replace("value=2", "value=2\tsurprise=1"), "a key in another statement", 1,
            "project.c: in_header: CompoundStmt/WhileStmt: unknown key surprise: ")
    for old, other, text_of_it in (
            ('"IntegerLiteral"', '"UnknownLiteral"', "unknown node UnknownLiteral: "),
            ('"value": "2"', '"surprise": 1, "value": "2"', "unknown field surprise: ")):
        at = clang.rindex(old, 0, clang.index('"value": "2"') + 12)
        c.write("captured/project.clang-18.json", clang[:at] + clang[at:].replace(old, other, 1))
        project(trees, f"{other!r} in a header", 1, f"{unknown}/IntegerLiteral: {text_of_it}")
        project(switch, f"{other!r} in another statement", 1, "in_header: CompoundStmt/WhileStmt: "
                f"{text_of_it}")
    c.write("captured/project.clang-18.json", clang.replace('"TypedefDecl"', '"UnknownDecl"'))
    project(trees, "a declaration in a header that is not known", 1,
            "project.c: unnamed UnknownDecl: UnknownDecl: unknown node UnknownDecl: ")
    c.write("captured/project.clang-18.json", clang)
    project(trees.replace("value=4", "value=5"), "one in the project", 1,
            "project.c: in_project: CompoundStmt/", "  DIFFERENT: value of IntegerLiteral 1\n")
    lines = trees.splitlines(True)
    at = [i for i, line in enumerate(lines) if line.startswith("0\t")] + [len(lines) - 1]
    end = lines[-1]
    without = "".join(lines[:at[1] + 2] + ["1\tnull\n"] + lines[at[2]:-1])
    project(without + end.replace("functions=2", "functions=1").replace(
        "nodes=33", f"nodes={without.count(chr(10)) - 1}"), "a body in a header is missing", 1,
        "project.c: in_header: ", "CompoundStmt | null")
    without = "".join(lines[:at[1]] + lines[at[2]:-1])
    project(without + end.replace("functions=2", "functions=1").replace(
        "declarations=3", "declarations=2").replace(
        "nodes=33", f"nodes={without.count(chr(10)) - 1}"),
        "a function with a body in a header is missing", 1, "in_header: FunctionDecl: declaration")
    without = "".join(lines[:at[0]] + lines[at[1]:-1])
    project(without + end.replace("declarations=3", "declarations=2").replace(
        "nodes=33", "nodes=32"), "another declaration in a header is missing", 0,
            "in other files: other_t: TypedefDecl: declaration")
    project("".join(lines[:-1]), "output that is cut off", 1, "cut off")
    c.write("captured/project.trees", trees)
    cut = clang[:clang.index('"name": "in_header"')]
    c.write("captured/project.clang-18.json", cut)
    expect("Clang's output is cut off", c.run("project", "--own", own, "--floor", floor), 1)
    c.write("captured/project.clang-18.json", clang)
    # A header that all inputs include.
    for name in ("project", "project_new"):
        c.change(f"{name}.trees", "value=2", "value=5")
    c.write("floor.txt", text + f"{start} {new}\n")
    p = c.run(*args)
    expect("a difference in a header of two inputs", p, 0,
           "  in other files: DIFFERENT: value of IntegerLiteral 2\n")
    check(p.stdout.count("in other files: in_header") == 1, "it is printed once", shown(p))
    for name in ("project", "project_new"):
        check("in_header" in c.run(name, "--own", own).stdout, "in each alone", name)


def test_own_refused(c: Case) -> None:
    """A refused input is none of the `files`."""
    listed = c.write("inputs.list", "captured/names.c refuses=clang:no\ncaptured/files.c\n")
    c.write("captured/files.trees", c.read("captured/files.trees").replace("own/files.c",
                                                                           f"{c.tmp}/own.c"))
    path = "captured/files.clang-18.json"
    c.write(path, c.read(path).replace("own/files.c", f"{c.tmp}/own.c"))
    expect("a refused input", c.run("--list", listed, "--own", c.tmp,
                                    env={"FAKE_CLANG": ERROR, "FAKE_ONLY": "names"}), 0,
           "1 of the inputs refused", "of them in the project 1 files, 2 functions")


def test_keep(c: Case) -> None:
    c.change("names.trees", "value=1", "value=7")
    kept = c.path("kept")
    expect("--keep", c.run("names", "files", "--keep", kept), 1)
    names = sorted(os.listdir(kept))
    check(len(names) == 2 and names[0].endswith("names.c.x86_64-linux-gnu.i")
          and names[1].endswith("names.c.x86_64-linux-gnu.trees"), "what is kept", str(names))
    # Names that differ in a character that no name of a file has.
    os.mkdir(c.path("a"))
    for name in ("a_names.c", "a/names.c", "a%2Fnames.c"):
        shutil.copyfile(c.path("captured/names.c"), c.path(name))
    listed = c.write("inputs.list", "a_names.c\na/names.c\na%2Fnames.c\n")
    for name in ("trees", "clang-18.json"):
        for copy in ("a_names", "a%2Fnames"):
            shutil.copyfile(c.path(f"captured/names.{name}"), c.path(f"captured/{copy}.{name}"))
    shutil.rmtree(kept)
    expect("--keep, names alike", c.run("--list", listed, "--keep", kept), 1)
    check(len(os.listdir(kept)) == 6, "each input has its files", str(os.listdir(kept)))


def test_limits(c: Case) -> None:
    for limit, text in (
            ("output=20000", "has more output than the limit of 20000 bytes"),
            ("raw=20000", "over the limit of the text of a declaration (20000 bytes): "
             "FunctionDecl statements"),
            ("kept=9000", "over the limit of what is kept of a declaration (9000 bytes): "
             "FunctionDecl statements"),
            ("levels=5", "over the limit of the nesting (5 levels): ")):
        expect(f"the limit {limit}", c.run("statements", "--limit", limit), 1, "statements.c: ",
               text)


# ---------------------------------------------------------------------------------------------
# Comparisons in this process


def differences(clang_lines, trees: str, major: int = 18) -> List[str]:
    """What is reported, or the error."""
    result = compare(clang_lines, trees, major)
    if not isinstance(result, compare_trees.Result):
        return [f"error: {result}"]
    return [f"{d.declaration}: {d.path}: {d.what}: {d.clang} | {d.subc}"
            for d in result.differences]


def texts(name: str, major: int = 18):
    """The two texts of a capture."""
    tree, lines = read_captured(name, major)
    return b"\n".join(to_lines(tree)).decode(), "\n".join(lines) + "\n"


def expect_found(what: str, found: List[str], *wanted: str) -> None:
    """Check that something was reported that has each of the texts."""
    check(bool(found), f"{what}: is found")
    for text in wanted:
        check(any(text in f for f in found), f"{what}: reports {text!r}", "\n".join(found[:20]))


def test_malformed(_: Case) -> None:
    """Everything that makes Clang's output incomplete."""
    clang, trees = texts("names")
    lines = clang.encode().split(b"\n")
    check(not differences(lines, trees), "the capture itself is equal")
    ends = list(range(0, len(lines) - 1, 7)) + list(range(len(lines) - 12, len(lines)))
    for end in ends:
        check(bool(differences(lines[:end], trees)), f"cut off after {end} lines")
    expect_found("text after it", differences(lines + [b"{}"], trees),
                 "there is text after the translation unit")
    expect_found("another translation unit", differences(lines + lines, trees), "there is text")
    expect_found("another beginning", differences([b"warning"] + lines, trees),
                 "does not begin with a translation unit")
    at = next(i for i, l in enumerate(lines) if b'"name": "shadows"' in l)
    expect_found("a line that is not JSON", differences(lines[:at] + [b"      nothing"]
                                                        + lines[at:], trees), "malformed JSON")
    expect_found("a line of another depth", differences(lines[:at] + [b"  nothing"] + lines[at:],
                                                        trees), "a line that is not in the decl")


def test_malformed_trees(_: Case) -> None:
    """Everything that makes subc's text incomplete or malformed."""
    clang, trees = texts("names")
    json_lines, lines = clang.encode().split(b"\n"), trees.splitlines()
    for end in range(len(lines)):
        check(bool(differences(json_lines, "".join(l + "\n" for l in lines[:end]))),
              f"subc's text cut off after {end} lines")
    for what, old, new, text in (
            ("other declarations", "declarations=4", "declarations=5", "its last line says 5"),
            ("other nodes", "nodes=", "nodes=1", "its last line says"),
            ("other functions", "end\tfunctions=1", "end\tfunctions=2", "1 functions of 2"),
            ("a depth without a parent", "\n1\tCompoundStmt", "\n3\tCompoundStmt",
             "a line without a parent"),
            ("a key twice", "value=1", "value=1\tvalue=1", "a malformed line"),
            ("a part without a value", "value=1", "value", "a malformed line"),
            ("a number that is none", "value=1", "value=one", "a malformed line"),
            ("an unknown kind", "\tCompoundStmt", "\tBlock", "unknown node Block")):
        expect_found(what, differences(json_lines, trees.replace(old, new, 1)), text)


def test_first_operand(_: Case) -> None:
    """Changes inside of the first operand of `a ?: b`, which Clang writes three times."""
    clang, trees = texts("expressions")
    at = trees.index("BinaryConditionalOperator")
    place = "BinaryConditionalOperator/BinaryOperator"
    for old, new, text in (("value=1", "value=2", f"{place}/IntegerLiteral: value: 1 | 2"),
                           ("op=+", "op=-", f"{place}: op: + | -"),
                           ("name=shadowed", "name=cleaned",
                            f"{place}/ImplicitCastExpr/DeclRefExpr: name")):
        changed = trees[:at] + trees[at:].replace(old, new, 1)
        expect_found(f"the first operand, {new}", differences(clang.encode().split(b"\n"),
                                                              changed), text)
    at = clang.index('"kind": "OpaqueValueExpr"')
    changed = clang[:at] + clang[at:].replace('"prvalue"', '"lvalue"', 1)
    expect_found("the value of another operand",
                 differences(changed.encode().split(b"\n"), trees), "the value of another operand")


def test_files(_: Case) -> None:
    clang, trees = texts("files")
    lines = clang.encode().split(b"\n")
    places = [i for i, l in enumerate(lines) if b'"presumedFile"' in l]
    declared = sum(l.startswith("0\t") for l in trees.splitlines())
    check(0 < len(places) and len(re.findall(r'\n      "loc": \{\n[^}]*presumedFile', clang))
          < declared, "Clang leaves out the file of some of the declarations")
    # The file a macro is from, or is used in, is that of a place in a declaration.
    for i in places:
        changed = lines[:i] + [lines[i].replace(b"files", b"other")] + lines[i + 1:]
        found = differences(changed, trees)
        if b"own/files.c" in lines[i] or i == places[0]:
            expect_found(f"another file in line {i}", found, ": file: ")
    i = next(i for i, l in enumerate(lines) if b'"file": "@TEXT@"' in l)
    expect_found("a place in another file", differences(
        lines[:i] + [lines[i].replace(b"@TEXT@", b"x.h")] + lines[i + 1:], trees),
                 "a place in another file")


def test_bounds(_: Case) -> None:
    clang, trees = texts("bounds")
    lines = clang.encode().split(b"\n")
    bounds = [m.start() for m in re.finditer(r"name=[nm]\tdecltype", trees)]
    # A[n][m], P's n, sizeof(int[n][m]), sizeof(typeof(int[n])) has none.
    check(len(bounds) == 5, "the bounds of the capture", str(len(bounds)))
    for at in bounds:
        changed = trees[:at] + trees[at:].replace("name=", "name=x", 1)
        expect_found(f"the bound at {at}", differences(lines, changed), "DeclRefExpr: name: ")
    result = compare(lines, trees, 18)
    check(result.not_in_subc["the operand of a `typeof` in a typedef"] == 1,
          "what `typeof` has is counted", str(result.not_in_subc))
    # What only the texts of the types have: in g() the bounds of `row`, `rows` and `same`, of the
    # cast and of the parameter of `call`, which is in the type of g() too, and the `typeof`s of
    # `same`, `sum` and `sizeof`; in f() the one in its last `sizeof`.
    for what, wanted in (("a bound in the text of a type", 6),
                         ("a `typeof` in the text of a type", 4)):
        check(result.not_in_clang[what] == wanted, f"{what} is counted {wanted} times",
              str(result.not_in_clang))


def test_tag_order(_: Case) -> None:
    """The tags moved out of enumerations come in the order of the source, one in another after
    it."""
    clang, trees = texts("tags")
    converter = sys.modules["tree_clang"].Converter("x86_64-linux-gnu", 18, lambda _: None,
                                                    lambda _: None)
    ordered = next(j for _, j in mutations.declarations_of(clang.encode().split(b"\n"))
                   if j.get("name") == "Ordered")
    names = [node.keys.get("name") for node, _ in converter.convert(ordered)]
    check(names == ["Ordered", "One", "Two", "Three"], "the order of the tags", str(names))
    changed = trees.replace("name=Three", "name=Two")
    expect_found("another tag", differences(clang.encode().split(b"\n"), changed), "Three: ")


def test_identity(_: Case) -> None:
    """References to another declaration of the same name, kind and type, and a type that is another
    one under a pointer only."""
    clang, trees = texts("names")
    lines = clang.encode().split(b"\n")
    numbers = re.findall(r"VarDecl\tname=x\t.*?decl=(\d+)", trees)
    check(len(set(numbers)) == 3, "three declarations of `x`", trees)
    for old in numbers[1:]:
        for new in numbers:
            if new != old:
                changed = trees.replace(f"decl={old}\tdeclkind", f"decl={new}\tdeclkind", 1)
                expect_found(f"x {new} instead of {old}", differences(lines, changed),
                             f"DeclRefExpr: decl: x (decl={old}) | x (decl={new})")
    ids = re.findall(r'"id": "(0x[0-9a-f]+)",\n +"kind": "VarDecl",\n(?: +"loc": \{[^}]*\},\n)?'
                     r'(?: +"is\w+": true,\n)* +"name": "x"', clang)
    check(len(set(ids)) == 3, "three declarations of `x` in Clang's", str(ids))
    for old in ids[1:]:
        for new in ids:
            pattern = re.compile(rf'("referencedDecl": \{{\s+"id": ")({old})"')
            changed = pattern.sub(rf'\g<1>{new}"', clang, 1)
            if new != old:
                check(changed != clang, f"a reference to {old}")
                expect_found(f"Clang's {new} instead of {old}",
                             differences(changed.encode().split(b"\n"), trees), ": decl: x")
    changed = trees.replace("name=T\tfile=names.c\ttype=int", "name=T\tfile=names.c\ttype=long")
    expect_found("another T under a pointer", differences(lines, changed),
                 "T: TypedefDecl: type: int | long")
    result = compare(lines, trees, 18)
    check(not result.not_in_clang, "the type itself tells which T it is", str(result.not_in_clang))
    changed = trees.replace("name=hidden\ttype=T\tdesugared=long", "name=hidden\ttype=T *")
    result = compare(clang.replace('"desugaredQualType": "long",\n', "", 1).replace(
        '"qualType": "T",\n', '"qualType": "T *",\n').encode().split(b"\n"), changed, 18)
    check(isinstance(result, compare_trees.Result) and any(
        k.startswith("which of several declarations with one name") for k in result.not_in_clang),
          "a name with two declarations under a pointer is counted", str(vars(result)))


def test_shadowed_array(_: Case) -> None:
    """A string that initializes an array whose type has a name with another declaration too, or is
    a `typeof`: which type it is subc's dump does not say."""
    clang, trees = texts("strings")
    result = compare(clang.encode().split(b"\n"), trees, 18)
    hidden = result.not_in_subc["the desugared type of an array that a string initializes"]
    check(not result.differences and hidden == 3, "they are counted", str(vars(result)))


def test_members(_: Case) -> None:
    """Which member of which record: two records with one name and the same members, one whose
    declaration Clang's output does not have, and two tags without a name at one place, as those of
    a header that is included twice."""
    clang, trees = texts("members")
    lines = clang.encode().split(b"\n")
    outer = re.search(r"\n1\tFieldDecl\tname=a\ttype=int\tdecl=(\d+)", trees).group(1)
    inner = re.search(r"\n4\tFieldDecl\tname=a\ttype=int\tdecl=(\d+)", trees).group(1)
    at = trees.index("\n4\tMemberExpr")
    changed = trees[:at] + trees[at:].replace(f"decl={inner}\n", f"decl={outer}\n", 1)
    expect_found("the member of the shadowed tag", differences(lines, changed),
                 f"shadowed_tag: CompoundStmt/ReturnStmt/ImplicitCastExpr/MemberExpr: decl: "
                 f"a (decl={inner}) | a (decl={outer})")
    for name in ("parameter_tag", "listed_tag"):
        at = trees.index("name=b\tarrow=1\tindex=1", trees.index(f"\tname={name}\t"))
        changed = trees[:at] + trees[at:].replace("index=1", "index=2", 1)
        expect_found(f"another index in {name}", differences(lines, changed),
                     f"{name}: CompoundStmt/ReturnStmt/", "MemberExpr: index: ")
    result = compare(lines, trees, 18)
    unseen = "the index of a member whose declaration is not there"
    check(result.not_in_clang[unseen] == 1, "a member that is nowhere in Clang's output but named",
          str(result.not_in_clang))
    ambiguous = sum(n for k, n in result.not_in_clang.items() if "without one at one place" in k)
    # Of `y`, its initializer and, twice, the reference to it; of `other`, and twice of the
    # references to `one` and `other`: when `one` was declared there was one such tag.
    check(ambiguous == 9, "types that two tags are spelled as", str(ambiguous))


def test_attribute_table(_: Case) -> None:
    """The attributes that may be missing in subc's dump are those that src/attrs.def drops, and not
    on a function, an object or a statement that keeps them."""
    drops = sys.modules["tree_rules"].drops_attribute
    with open(os.path.join(UTILS, "..", "src", "attrs.def"), encoding="utf-8") as f:
        text = re.sub(r"(?m)^\s*(///?|#).*$", "", f.read())
    entries = [[w.strip() for w in e.split(",")[:4]] for e in text.split("ATTR(")[1:]]
    check(len(entries) > 200, "the table is read", str(len(entries)))
    for name, _, action, flags in entries:
        check(action in ("ACT", "REJECT", "DROP", "IGNORE"), f"the action of {name}", action)
        flags = [w.strip() for w in flags.split("|")]
        check(all(re.fullmatch(r"0|F_[A-Z0-9_]+", w) for w in flags), f"the flags of {name}", flags)
        dropped = action in ("DROP", "IGNORE")
        for kind, kept in (("FunctionDecl", "F_KEPT_FUNCTION" in flags),
                           ("VarDecl", "F_KEPT_OBJECT" in flags), ("AttributedStmt", True),
                           ("ParmVarDecl", False), ("FieldDecl", False), ("TypedefDecl", False),
                           ("RecordDecl", False), ("EnumDecl", False), ("EnumConstantDecl", False),
                           ("LabelStmt", False)):
            check(drops(name.lower().replace("_", ""), kind) == (dropped and not kept),
                  f"{name}, {action}, may be missing at a {kind}")
    for name, kind, expected in (
            ("packed", "FieldDecl", False), ("aligned", "VarDecl", False),
            ("annotate", "FieldDecl", True), ("annotate", "VarDecl", False),
            ("hot", "FunctionDecl", False), ("common", "VarDecl", False),
            ("common", "FunctionDecl", True), ("nosuchname", "FieldDecl", False)):
        check(drops(name, kind) == expected, f"what is known of {name} at a {kind}")
    read, error = sys.modules["tree_rules"].read_attributes, sys.modules["tree_clang"].TreeError
    table = "ATTR(a_b, OTHER, DROP, F_KEPT_FUNCTION | F_KEPT_OBJECT, X, 0, 0, 0)\n" \
        "ATTR(\n    __a,\n    OTHER,\n    IGNORE,\n    0,\n    X, 0, 0, 0)\n"
    check(read(table) == {"ab": {"FunctionDecl", "VarDecl"}, "a": set()}, "a small table")
    check(read(table + "ATTR(a, PURE, ACT, 0, X, 0, 0, 0)\n") ==
          {"ab": {"FunctionDecl", "VarDecl"}}, "a name that is there twice, and not dropped once")
    for old, new in (("F_KEPT_OBJECT", "F_OBJECT"), ("F_KEPT_FUNCTION", "F_FUNCTION"),
                     ("DROP", "LEAVE"), ("    0,", "    0 + 1,")):
        try:
            read(table.replace(old, new))
            check(False, f"a table with {new!r} for {old!r} is an error")
        except error:
            pass


def test_rule_misused(_: Case) -> None:
    """A rule used for a node that it is not for is an error of the script, which ends the
    comparison of the file."""
    module = sys.modules["tree_compare"]
    node = sys.modules["tree_clang"].Node
    for name, kinds, text in (
            ("string-initializer", ("IntegerLiteral", "VarDecl"),
             "string-initializer is not one for a IntegerLiteral in VarDecl"),
            ("builtin-nonnull", ("ParmVarDecl", "FunctionDecl"),
             "builtin-nonnull is not one for a ParmVarDecl in FunctionDecl"),
            ("classify-type", ("ImplicitCastExpr", None), "ImplicitCastExpr in the file"),
            ("size-names", None, "the rule size-names is not one: ")):
        comparison = module.Comparison(18, module.Result())
        comparison.declaration = "here"
        frame = None
        if kinds:
            parent = kinds[1] and module.Frame(node(kinds[1]), node(kinds[1]), None, 0)
            frame = module.Frame(node(kinds[0]), node(kinds[0]), parent, 0)
        try:
            comparison.rule(name, frame)
            check(False, f"{name}: is an error")
        except compare_trees.TreeError as e:
            check(text in str(e) and "in the declaration here" in str(e), f"{name}: the message",
                  str(e))


def test_time_of_reader(_: Case) -> None:
    """The time limit holds for what is done with the output too, once all of it is there."""
    module = sys.modules["reference_compilers"]

    def slow(lines):
        read = list(lines)
        time.sleep(1.5)
        return read

    status, _, err = module.Runner(1).stream(["/bin/echo", "x"], slow, module.StreamLimits())
    check(status is None and "ran out of time (1 s)" in err, "a slow reader", f"{status} {err}")


def test_not_declared(_: Case) -> None:
    """A reference and a `goto` that lead to nothing, alike on the two sides."""
    clang, trees = texts("names")
    number = re.search(r"\tdecl=(\d+)\tdeclkind", trees).group(1)
    j_id = re.search(r'"referencedDecl": \{\s+"id": "(0x[0-9a-f]+)"', clang).group(1)
    clang = re.sub(rf'("referencedDecl": \{{\s+"id": ")({j_id})"', r'\g<1>0xfff"', clang)
    trees = trees.replace(f"decl={number}\tdeclkind", "decl=999\tdeclkind")
    found = differences(clang.encode().split(b"\n"), trees)
    check(found == ["the end of the file: VarDecl: decl: x, whose declaration is not in the dump "
                    "| x"], "a reference to nothing", "\n".join(found))
    clang, trees = texts("statements")
    clang = re.sub(r'"targetLabelDeclId": "0x[0-9a-f]+"', '"targetLabelDeclId": "0xfff"', clang)
    trees = re.sub(r"GotoStmt\tlabel=\d+", "GotoStmt\tlabel=999", trees)
    found = differences(clang.encode().split(b"\n"), trees)
    check(found == ["statements: GotoStmt: label: a label that is not there | 999"],
          "a `goto` to nothing", "\n".join(found))


def test_nesting(_: Case) -> None:
    """Nodes in each other up to the limit and over it."""
    def nested(depth):
        node = {"id": "0x1", "kind": "IntegerLiteral", "type": {"qualType": "int"},
                "valueCategory": "prvalue", "value": "1"}
        trees = [f"{depth + 1}\tIntegerLiteral\ttype=int\tcategory=prvalue\tvalue=1"]
        for i in range(depth, 0, -1):
            node = {"id": "0x1", "kind": "ParenExpr", "type": {"qualType": "int"},
                    "valueCategory": "prvalue", "inner": [node]}
            trees.append(f"{i}\tParenExpr\ttype=int\tcategory=prvalue")
        trees.append("0\tVarDecl\tname=x\tfile=x.c\ttype=int\tdecl=1")
        out = ["{", '  "id": "0x1",', '  "kind": "TranslationUnitDecl",', '  "inner": [', "    {",
               '      "id": "0x2",', '      "kind": "VarDecl",', '      "loc": {',
               '        "offset": 1,', '        "presumedFile": "x.c"', "      },",
               '      "name": "x",', '      "type": {', '        "qualType": "int"', "      },",
               '      "init": "c",', '      "inner": [']
        closing, level, one = [], 2, node
        while one:
            pad = "    " * level
            out += [f"{pad}{{", f'{pad}  "id": "0x1",', f'{pad}  "kind": "{one["kind"]}",',
                    f'{pad}  "type": {{', f'{pad}    "qualType": "int"', f"{pad}  }},"]
            inner = one.get("inner")
            out.append(f'{pad}  "valueCategory": "prvalue",')
            out.append(f'{pad}  "inner": [' if inner else f'{pad}  "value": "1"')
            closing += [f"{pad}}}"] + ([f"{pad}  ]"] if inner else [])
            one, level = inner[0] if inner else None, level + 1
        out += reversed(closing)
        out += ["      ]", "    }", "  ]", "}"]
        text = "\n".join(["trees"] + trees[::-1] + [
            f"end\tfunctions=0\tdeclarations=1\tnodes={len(trees)}"]) + "\n"
        return [l.encode() for l in out], text

    for depth in (3, 4000, 4895):
        found = differences(*nested(depth))
        check(not found, f"{depth} nodes in each other", "\n".join(found)[:500])
    expect_found("too many in each other", differences(*nested(5000)),
                 "over the limit of the nesting (4900 levels): VarDecl x")


def test_rules(_: Case) -> None:
    """Each rule explains the difference it is for, which would be one without it, and not the
    nearest ones."""
    module = sys.modules["tree_compare"]
    everything = list(module.RULES)
    used = {}
    for name in CAPTURES:
        for major in versions_of(name):
            clang, trees = texts(name, major)
            lines = clang.encode().split(b"\n")
            result = compare(lines, trees, major)
            left = differences(lines, trees, major)
            check(not left, f"{name}, Clang {major}: equal by the rules", "\n".join(left[:9]))
            for rule in result.rules:
                used.setdefault(rule, []).append((name, major, len(result.differences)))
    for rule in everything:
        check(rule.name in used, f"{rule.name}: the captures have its difference")
        check(len(NEAREST.get(rule.name, [])) > 0, f"{rule.name}: has what is nearest to it")
        for name, major, known in used.get(rule.name, []):
            check(rule.versions is None or major in rule.versions,
                  f"{rule.name}: only for its versions of Clang")
            # The other versions do not have it.
            for other in compare_trees.KNOWN_CLANGS:
                if rule.versions is not None and other not in rule.versions:
                    clang, trees = texts(name, major)
                    found = differences(clang.encode().split(b"\n"), trees, other)
                    check(len(found) > known, f"{rule.name}: not for Clang {other}")
            module.RULES[:] = [r for r in everything if r is not rule]
            clang, trees = texts(name, major)
            try:
                found = differences(clang.encode().split(b"\n"), trees, major)
            finally:
                module.RULES[:] = everything
            check(len(found) > known, f"{rule.name}: without it there is a difference")
    # What Apple's 21 wrote for tests/trees/inputs on a Mac has nothing of these.
    not_apples = {r.name for r in everything if r.versions == (23,)}
    check(not_apples == {"size-names", "typedef-tag", "builtin-nonnull", "classify-type"},
          "the rules for LLVM's 23 alone", str(not_apples))
    for rule, nearest in NEAREST.items():
        for name, major, side, declaration, old, new, wanted in nearest:
            clang, trees = texts(name, major)
            what = f"{rule}: nearest, {side} {declaration} {old!r} -> {new!r}"
            changed = clang if side == "subc" else change_in(clang, "clang", declaration, old, new)
            trees_changed = trees if side == "clang" else change_in(trees, "subc", declaration, old,
                                                                    new)
            check(side == "subc" or changed != clang, f"{what}: changes Clang's")
            check(side == "clang" or trees_changed != trees, f"{what}: changes subc's")
            found = differences(changed.encode().split(b"\n"), trees_changed, major)
            expect_found(what, found, wanted)


def test_folded_as_measured(_: Case) -> None:
    """What Apple's Clang 21 has with `-std=gnu11` for statics() of tests/trees/inputs/vla.c is in
    no capture, but a run of the script on a Mac reported these three differences, by the rules of
    Clang 23. The capture is what it wrote with `-std=c11`, so they are put into it here."""
    clang, trees = texts("apple", APPLE)
    measured = {"a": ("int[k]", "int[3]"), "d": ("int[k]", "int[3]"),
                "h": ("int[(1 , 2)]", "int[2]")}
    at = clang.index('"name": "statics"')
    folded = clang[at:]
    for name, (bound, number) in measured.items():
        folded, count = re.subn(rf'("name": "{name}",\s+"type": \{{\s+"qualType": ")'
                                rf'{re.escape(bound)}"', rf'\g<1>{number}"', folded)
        check(count == 1, f"the object {name} is there", str(count))
    lines = (clang[:at] + folded).encode().split(b"\n")
    result = compare(lines, trees, APPLE)
    check(not result.differences and result.rules["folded-bound"] == 3 and
          not any("the value of a bound" in what for what in result.not_in_subc),
          "Apple's: by the rule, and the numbers are compared", str(vars(result)))
    place = "statics: CompoundStmt/DeclStmt/VarDecl: type: "
    for major in (18, 23):
        found = [d for d in differences(lines, trees, major) if d.startswith("statics: ")]
        check(found == [f"{place}int[3] | int[k]"] * 2 + [f"{place}int[2] | int[(1 , 2)]"],
              f"Clang {major}: as reported", "\n".join(found))


def test_folded_values(_: Case) -> None:
    """The number of a bound that is folded is the value that subc's dump tells, or is counted."""
    rules = sys.modules["tree_rules"]
    last = (1 << 31) - 1
    values = {"k": 3, "n": rules.NOT_CONSTANT, "last": last, "zero": 0, "less": -2, "\u017f": 7,
              "s": 7, "big": last + 1}
    for text, number, wanted in (
            ("k", 3, True), ("k", 4, False), ("(1 , 2)", 2, True), ("(1 , 2)", 1, False),
            ("k + 2 * k", 9, True), ("(k + 2) * k", 15, True), ("k - 1 - 1", 1, True),
            ("k - 1 - 1", 3, False), ("n", 5, False), ("n + 1", 5, False), ("0x10", 16, True),
            ("other", 5, None), ("k + other", 5, None), ("k / 2", 1, None), ("3U", 3, None),
            ("sizeof(int[k])", 12, None), ("k - 4", 4294967295, None), ("1.5", 1, None),
            ("*p", 3, None), ("k ? 1 : 2", 1, None), ("", 1, None),
            # The ends of the range, for an operand and for what is computed on the way.
            ("last", last, True), ("last", 1, False), ("k - 3", 0, True), ("k - 3", 1, False),
            ("last - 1 + 1", last, True), ("last - 1 + 1", 1, False), ("last + 1", 1 << 31, None),
            ("last + 1 - 1", last, None), ("k - 4 + 5", 4, None), ("last * 2 - last", last, None),
            ("big", last + 1, None), ("big - k", last - 2, None), ("4294967299 - k", 1, None),
            ("less + k", 1, None), ("less * less", 4, None), ("(big , k)", 3, True),
            ("(big , k)", 4, False), ("(k , big)", 3, None), ("(k , n)", 3, False),
            ("(n , k)", 3, True), ("(n , k)", 4, False), ("n + other", 3, None),
            # What is no expression of Python's, or another one there than in C.
            ("(char)300", 44, None), ("(char)300", 300, None), ("(char)300 + k", 47, None),
            ("(char)+300", 300, None), ("(char)(300)", 300, None), ("-7 / k + 4", 2, None),
            ("-7 / k + 4", 1, None), ("7 / zero", 0, None), ("7 % zero", 0, None),
            ("-7 % k + 4", 3, None), ("-7 % k + 4", 6, None), ("7 // k", 2, None),
            ("1 << k", 8, None), ("1 << 40", 1 << 40, None), ("1 << 40", 256, None),
            ("1 << -1", 0, None), ("last >> 33", 0, None), ("-k + 4", 1, None),
            ("~k + 5", 1, None), ("!k + 1", 1, None), ("k < 4", 1, None), ("k == 3 == 1", 1, None),
            ("k && 5", 1, None), ("k & 1", 1, None), ("k ^ 2", 1, None), ("k ** 2", 9, None),
            ("sizeof(int) + k", 7, None), ("sizeof k", 4, None), ("sizeof -k", 4, None),
            ("sizeof (k) - k", 1, None), ("010", 8, None), ("010", 10, None), ("3L", 3, None),
            ("'a'", 97, None), ("3.7", 3, None), ("k + 1.0", 4, None), ("True", 1, None),
            ("\u017f", 7, None), ("s", 7, True), ("s", 8, False)):
        value = rules.value_of_bound(text, values.get)
        check((None if value is None else value == number) is wanted, f"{number} for `{text}`",
              str(value))
    for x, y, wanted in (
            ("int[3]", "int[k]", [("k", 3, True)]), ("int[k]", "int[k]", []), ("int", "int", []),
            ("int[2][3]", "int[2][k]", [("k", 3, True)]),
            ("int[n][3]", "int[n][k]", [("k", 3, True)]),
            ("int[12]", "int[sizeof(int[k])]", [("sizeof(int[k])", 12, True)]),
            ("void (int, int (*)[3])", "void (int, int (*)[k])", [("k", 3, False)]),
            ("void (*)(int (*)[3])", "void (*)(int (*)[k])", [("k", 3, False)]),
            ("int (*(*)(int))[3]", "int (*(*)(int))[k]", [("k", 3, True)]),
            ("int (*(*)(int (*)[4]))[3]", "int (*(*)(int (*)[k]))[k]",
             [("k", 4, False), ("k", 3, True)]),
            ("int[(1 , k)][3]", "int[(1 , k)][k]", [("k", 3, True)]),
            ("int (*(*)[3])[4]", "int (*(*)[k])[4]", [("k", 3, True)]),
            ("void (int (*)[n + ')'], int (*)[3])", "void (int (*)[n + ')'], int (*)[k])",
             [("k", 3, False)]),
            ("int (*)[3]", "int (*)[k]", [("k", 3, True)]), ("int[]", "int[k]", None),
            ("int[3]", "long[k]", None), ("int[3][4]", "int[k]", None), ("int[3]", "int[4]", None),
            ("int[m]", "int[k]", None), ("int[k]", "int[3]", None), ("int *", "int[k]", None)):
        check(rules.folded_bounds(x, y) == wanted, f"{x} for {y}", str(rules.folded_bounds(x, y)))
    # One bound is one number, but for those of the parameters of two functions.
    comparison = compare_trees.Comparison(APPLE, compare_trees.Result())
    for x, y, wanted in (
            ("int[3][3]", "int[other][other]", [False]), ("int[3][4]", "int[other][other]", None),
            ("void (void (int (*)[3]), int (*)[4])", "void (void (int (*)[k]), int (*)[k])",
             [False])):
        got = comparison.folded(*(rules.Type(text, text, None) for text in (x, y)))
        check(got == wanted, f"what confirms {x} for {y}", str(got))
    clang, trees = texts("vla_folded", APPLE)
    lines = clang.encode().split(b"\n")
    what = "the value of a bound that is a number in Clang's"
    result = compare(lines, trees, APPLE)
    check(result.not_in_subc[what] == 3, "a converted value, a name with two declarations, and one "
          "in the parameters of a function", str(result.not_in_subc))
    # Another declaration of the name makes it unclear, in the same function alone.
    for name, more in (("folded_unknown", 0), ("not_folded", 5)):
        changed = change_in(trees, "subc", name, "name=a\t", "name=k\t")
        check(changed != trees, f"another name in {name}")
        result = compare(change_in(clang, "clang", name, '"name": "a"', '"name": "k"')
                         .encode().split(b"\n"), changed, APPLE)
        # In the last one that of `a`, two of the reference to it, of that as a pointer, of `a[1]`.
        check(isinstance(result, compare_trees.Result) and not result.differences and
              result.not_in_subc[what] == 3 + more, f"another `k` in {name}", str(vars(result)))


def test_bound_values(_: Case) -> None:
    """What confirms the number of a bound, for each function of the capture `bound_values`: in the
    text of LLVM's Clang the bound becomes the number it has in C, and another one."""
    what = "the value of a bound that is a number in Clang's"
    yes, unknown, never = "confirmed", "unknown", "never a number"
    rows = (
        ("int_object", 6, 3, yes), ("unsigned_object", 4, 3, yes), ("static_object", 3, 4, yes),
        ("of_the_file", 3, 4, yes), ("enumerator", 7, 3, yes), ("comma", 2, 3, yes),
        ("char_object", 44, 300, unknown), ("unsigned_char_object", 5, 261, unknown),
        ("bool_object", 1, 5, unknown), ("floating_initializer", 3, 4, unknown),
        ("long_object", 3, 4, unknown), ("initializer_in_braces", 44, 300, unknown),
        ("enumeration_object", 6, 5, unknown),
        ("wrapped_sum", 1, 4294967297, unknown), ("wrapped_product", 2, 4294967298, unknown),
        ("wrapped_in_between", 4, 5, unknown), ("wide_enumerator", 2, 4294967298, unknown),
        ("negative_enumerator", 1, 5, unknown),
        ("volatile_object", 3, 4, unknown), ("no_initializer", 8, 3, unknown),
        ("changing_object", 3, 4, never),
        ("inner_block", 5, 3, unknown), ("after_a_block", 3, 5, unknown),
        ("two_blocks", 6, 5, unknown), ("declared_again", 3, 4, unknown),
        ("its_own_name", 3, 4, unknown), ("parameter", 3, 4, unknown),
        ("type_of_parameter", 3, 4, unknown), ("type_of_pointer", 3, 4, unknown),
        ("typedef_name", 5, 14, unknown),
        ("cast", 47, 303, unknown), ("size", 7, 8, unknown), ("choice", 2, 3, unknown),
        ("shift", 8, 3, unknown), ("division", 2, 1, unknown))
    clang, trees = texts("bound_values")
    base = compare(clang.encode().split(b"\n"), trees, APPLE)
    check(not base.differences and not base.not_in_subc[what], "the capture has no number")
    functions = re.findall(r"(?m)^0\tFunctionDecl\tname=(\w+)", trees)
    check(functions == [name for name, *_ in rows], "each function has a row", str(functions))
    # An initializer of another type than the object, though no node converts it.
    char_objects = [change_in(text, side, "int_object", "const int", "const char")
                    for text, side in ((clang, "clang"), (trees, "subc"))]
    result = compare(change_in(char_objects[0], "clang", "int_object", "[k * 2]", "[6]").encode()
                     .split(b"\n"), char_objects[1], APPLE)
    check(char_objects[1] != trees and not result.differences and result.not_in_subc[what] == 1,
          "an initializer that is not converted", str(vars(result)))
    for name, right, wrong, expected in rows:
        bound = re.search(rf"(?ms)^0\tFunctionDecl\tname={name}\t.*?\[([^\]\n]+)\]",
                          trees).group(1)
        for number in (right, wrong):
            changed = change_in(clang, "clang", name, f"[{bound}]", f"[{number}]")
            places = clang.count(f"[{bound}]") - changed.count(f"[{bound}]")
            check(places > 0, f"{name}: the bound {bound} is there")
            result = compare(changed.encode().split(b"\n"), trees, APPLE)
            found = [f"{d.declaration}: {d.what}: {d.clang} | {d.subc}" for d in result.differences]
            is_equal = expected == unknown or expected == yes and number == right
            check(not found if is_equal else [f.split(":")[0] for f in found] == [name],
                  f"{name}: {number} for `{bound}`, {expected}", "\n".join(found))
            check(result.not_in_subc[what] == (places if expected == unknown else 0),
                  f"{name}: {number} for `{bound}`, {expected}: what is counted",
                  f"{result.not_in_subc[what]} of {places}")


def test_nodes_near_rules(_: Case) -> None:
    """Nodes that subc's trees lack where a rule takes off those that only Clang has."""
    for what, capture, name, outer, inner, count, wanted in (
            ("the conversion of an array that is used", "lists", "struct_value_used",
             "cast=ArrayToPointerDecay", "\tMemberExpr\ttype=int[2]", 4,
             "MemberExpr: kind: ImplicitCastExpr | MemberExpr"),
            ("the whole of a structure that is changed", "lists", "struct_update",
             "\tDesignatedInitUpdateExpr\t", "3\tInitListExpr\ttype=struct Inner", 1,
             "kind: DesignatedInitUpdateExpr | InitListExpr"),
            ("the conversion of a builtin function that is chosen", "builtins",
             "builtin_not_chosen", "cast=BuiltinFnToFnPtr", "Expr\ttype=int (int)", 2,
             "Expr: kind: ImplicitCastExpr | ")):
        for major in (18, 23):
            clang, trees = texts(capture, major)
            changed = lifted(trees, name, outer, inner)
            check(len(changed) == count, f"{what}: is there", str(len(changed)))
            for text in changed:
                # As a union has it.
                text = re.sub(r"(?m)^(2\tInitListExpr\ttype=struct Inner\t.*)", r"\1\toverridden=1",
                              text)
                found = differences(clang.encode().split(b"\n"), text, major)
                expect_found(f"{what}, Clang {major}", found, wanted)


def test_nodes_left_out(_: Case) -> None:
    """A walk that does not come to every line of a declaration is reported, though it met no
    difference."""
    class Miscounted(compare_trees.SubcDump):
        """Has a line more in each declaration than it gives nodes."""

        def next(self):
            node = super().next()
            self.size += 1
            return node

    clang, trees = texts("names")
    result = compare(clang.encode().split(b"\n"), trees, 18, Miscounted)
    check(result.kinds == {"nodes left out": 4}, "nodes that were not compared",
          str(result.kinds))


def test_ranges(_: Case) -> None:
    """The lists of the elements of a GNU range: each is compared."""
    clang, trees = texts("lists")
    lines = clang.encode().split(b"\n")
    result = compare(lines, trees, 18)
    copies = result.not_in_subc["the list of another element of a GNU range"]
    check(copies == 8, "the copies are counted", str(copies))
    at = clang.index('"name": "ranges"')
    first = clang.index('"value": "1"', at)
    second = clang.index('"value": "1"', first + 1)
    changed = clang[:second] + '"value": "9"' + clang[second + 12:]
    expect_found("the second element", differences(changed.encode().split(b"\n"), trees),
                 "InitListExpr: children: ")


def split(trees: str, first: int, last: int, at: int) -> List[str]:
    """What becomes of subc's trees if each entry that is a list for the elements first to last in
    turn is two entries, equal ones, the second one from the element at on."""
    lines, res = trees.splitlines(), []
    for i, line in enumerate(lines):
        if "\tInitListExpr\t" not in line or not line.endswith(f"\tfirst={first}\tlast={last}"):
            continue
        depth = int(line.split("\t")[0])
        end = next(e for e in range(i + 1, len(lines))
                   if lines[e].startswith("end") or int(lines[e].split("\t")[0]) <= depth)
        start = line[:line.index("\tfirst=")]
        changed = lines[:i] + [f"{start}\tfirst={first}\tlast={at - 1}"] + lines[i + 1:end] + \
            [f"{start}\tfirst={at}\tlast={last}"] + lines[i + 1:]
        changed[-1] = re.sub(r"nodes=\d+", f"nodes={len(changed) - 2}", changed[-1])
        res.append("\n".join(changed) + "\n")
    return res


def test_range_in_two(_: Case) -> None:
    """Two lists of subc's for the elements of a GNU range: what is in it would be evaluated
    twice. After the first element there may be another list with the same items, which is
    counted."""
    for major in (18, 23):
        clang, trees = texts("lists", major)
        lines = clang.encode().split(b"\n")
        what = "whether the first two lists of a GNU range have the same items"
        known = compare(lines, trees, major).not_in_subc[what]
        for first, last, at, count in ((0, 2, 2, 1), (0, 2, 1, 1), (0, 1, 1, 2)):
            changed = split(trees, first, last, at)
            check(len(changed) == count, f"entries for {first} to {last}", str(len(changed)))
            for text in changed:
                result = compare(lines, text, major)
                shown_as = f"{first} to {last}, another one from {at}, Clang {major}"
                if at > first + 1:
                    check(list(result.kinds) == ["range of InitListExpr"], f"{shown_as}: is found",
                          str(result.kinds))
                else:
                    check(not result.kinds and result.not_in_subc[what] > known,
                          f"{shown_as}: is counted", str(result.kinds))


def test_choice(_: Case) -> None:
    clang, trees = texts("expressions")
    at = clang.index('"kind": "ChooseExpr"')
    changed = clang[:at] + clang[at:].replace('"value": "1"', '"value": "0"', 1)
    expect_found("the other operand is chosen", differences(changed.encode().split(b"\n"), trees),
                 "ChooseExpr: chosen: 2 | 1")


def test_floats(_: Case) -> None:
    """The encodings of the values, at the limits of each format."""
    encode = sys.modules["tree_clang"].encode_float
    module = sys.modules["tree_clang"]
    for text, form, bits in (
            ("1", module.DOUBLE, "3ff0000000000000"), ("0", module.DOUBLE, "0" * 16),
            ("0.10000000000000001", module.DOUBLE, "3fb999999999999a"),
            ("0.100000001", module.SINGLE, "3dcccccd"),
            ("4.9406564584124654E-324", module.DOUBLE, "0000000000000001"),
            ("2.2250738585072014E-308", module.DOUBLE, "0010000000000000"),
            ("1.7976931348623157E+308", module.DOUBLE, "7fefffffffffffff"),
            ("+Inf", module.DOUBLE, "7ff0000000000000"),
            ("+Inf", module.X87, "7fff" + "8" + "0" * 15),
            ("1", module.X87, "3fff8000000000000000"), ("1", module.QUAD, "3fff" + "0" * 28),
            ("65504", module.HALF, "7bff"), ("5.9604645E-8", module.HALF, "0001"),
            ("1.40129846E-45", module.SINGLE, "00000001"),
            ("3.64519953188247460253E-4951", module.X87, "0" * 19 + "1")):
        got = encode(text, form)
        check(got == bits, f"the encoding of {text}", f"{got}, not {bits}")


def test_floats_of_other_hosts(_: Case) -> None:
    """A literal in a format that not every host has: what is counted is the same on a host that
    computes it and on one that does not, and a value that is there is compared."""
    clang, trees = (text.replace("double", "long double") for text in texts("initializers"))
    double = "bits=3ff8000000000000"
    check(double in trees, "the literal is there")
    counts = []
    for bits, wanted in (("3fffc000000000000000", None), ("unknown", None),
                         ("3fffc000000000000001", "bits: 3fffc000000000000000 | 3fffc")):
        result = compare(clang.encode().split(b"\n"), trees.replace(double, f"bits={bits}"), 18)
        found = [f"{d.what}: {d.clang} | {d.subc}" for d in result.differences]
        if wanted is None:
            check(not found, f"the value {bits}", "\n".join(found))
        else:
            expect_found(f"the value {bits}", found, wanted)
        counts.append({k: n for k, n in result.not_in_subc.items() if "floating literal" in k})
    check(counts[0] == counts[1] == counts[2] and list(counts[0].values()) == [1],
          "the counts do not depend on the host", str(counts))
    unchanged = compare(texts("initializers")[0].encode().split(b"\n"), texts("initializers")[1],
                        18)
    check(not any("floating literal" in k for k in unchanged.not_in_subc),
          "a format that every host has is not counted")


def test_unknown_forms(_: Case) -> None:
    """Values and children of forms that the script does not know, and one that subc need not
    know."""
    inside = ', "inner": [{"kind": "NullStmt"}]'
    for name, side, old, new, wanted in (
            ("initializers", "subc", "bits=40200000", "bits=unknown", "bits: 40200000 | unknown"),
            ("initializers", "subc", "bits=3ff8000000000000", "bits=unknown", "bits: 3ff800"),
            ("expressions", "clang", '"isArrow": true', '"isArrow": "no"', "arrow no"),
            ("expressions", "clang", '"value": 4294967295', f'"value": 4294967295{inside}',
             "1 children"),
            ("initializers", "clang", '"value": "2.5"', f'"value": "2.5"{inside}', "1 children"),
            ("strings", "clang", '"value": "\\"abc\\""', f'"value": "\\"abc\\""{inside}',
             "1 children"),
            ("expressions", "clang", '"associationKind": "case"', '"associationKind": "other"',
             "unknown form (ValueError: associationKind other)")):
        clang, trees = texts(name)
        what = f"{name}: {old!r} -> {new!r}"
        text = trees if side == "subc" else clang
        check(old in text, f"{what}: is there")
        text = text.replace(old, new, 1)
        clang, trees = (clang, text) if side == "subc" else (text, trees)
        expect_found(what, differences(clang.encode().split(b"\n"), trees), wanted)


def test_joined_elements(_: Case) -> None:
    """The elements that are not written: they are one entry only as long as they are the same, and
    what is not known in any of them is reported, in a file that is not judged too."""
    category, unknown = '"valueCategory": "', '"surprise": 1, "valueCategory": "'
    kind, other_type = '"kind": "ImplicitValueInitExpr"', '"qualType": "long"'
    unread = "unknown field surprise: "
    entries = "InitListExpr: children: "
    for major in (18, 23):
        clang, trees = texts("lists", major)
        others = compare_trees.Result()
        result = compare(clang.encode().split(b"\n"), trees, major, others=others)
        check(not result.differences and not others.differences, "nothing is changed")
        # Clang writes the filler first: that of two_holes stands for the last elements.
        for name, which, element in (
                ("two_holes", 2, "the second element"), ("two_holes", 0, "the filler"),
                ("no_holes_after", 2, "the second list"),
                ("no_holes_after", 0, "a filler that is not needed")):
            for what, old, new, wanted in (
                    ("the category", category + "prvalue", category + "lvalue", None),
                    ("the type", '"qualType": "', None, None),
                    ("the kind", kind, kind.replace("ImplicitValue", "No"), None),
                    ("a kind that is not known", kind, kind.replace("Value", "X"), None),
                    ("a field", category, unknown, unread),
                    ("a field without a value", category, '"surprise": null, ' + category,
                     unread)):
                at = clang.index(f'"name": "{name}"')
                for _ in range(which + 1):
                    at = clang.index(kind, at) + 1
                at = clang.index(old, at - 1)
                end = clang.index('"', at + len(old)) + 1 if new is None else at + len(old)
                changed = clang[:at] + (new or other_type) + clang[end:]
                lines = changed.encode().split(b"\n")
                shown_as = f"{what} of {element}, Clang {major}"
                if "not needed" in element:
                    wanted = "unknown form (ValueError: a filler that is not one of"
                elif which:
                    wanted = wanted or entries
                expect_found(shown_as, differences(lines, trees, major), wanted or f"{name}: ")
                if "field" in what or "not needed" in element or "not known" in what:
                    others = compare_trees.Result()
                    result = compare(lines, trees, major, others=others)
                    check(any("unknown " in d.what for d in result.differences),
                          f"{shown_as}: in a file that is not judged", str(result.kinds))


def test_time_of_a_long_array(_: Case) -> None:
    """The elements that are not written of a long array are one node, whatever their number."""
    module = sys.modules["tree_clang"]
    hole = {"id": "0x1", "kind": "ImplicitValueInitExpr", "at": 0, "type": {"qualType": "int"},
            "valueCategory": "prvalue"}
    one = {**hole, "id": "0x2", "kind": "IntegerLiteral", "value": "1"}
    for n, items, wanted in ((10 ** 9, [], 2), (10 ** 9, [one], 3), (200001, [hole] * 200000, 2),
                             (200002, [dict(hole) for _ in range(200000)] + [one], 4),
                             (200000, [one] + [dict(hole) for _ in range(199999)], 3)):
        converter = module.Converter("x86_64-linux-gnu", 18, str, str)
        node = converter.tree({"id": "0x3", "kind": "InitListExpr", "valueCategory": "prvalue",
                               "type": {"qualType": f"int[{n}]"}, "array_filler": [hole] + items})
        check((converter.made, len(node.kids), node.unknown) == (wanted, wanted - 1, []),
              f"int[{n}] with {len(items)} elements", f"{converter.made} {node.unknown}")
    # A filler that is not what the elements before it are.
    for field, value in (("valueCategory", "lvalue"), ("type", {"qualType": "long"}),
                         ("kind", "NoInitExpr"), ("surprise", 1)):
        node = module.Converter("x86_64-linux-gnu", 18, str, str).tree({
            "id": "0x3", "kind": "InitListExpr", "valueCategory": "prvalue",
            "type": {"qualType": "int[4]"}, "array_filler": [{**hole, field: value}, hole]})
        check([(k.keys["first"], k.keys["last"]) for k in node.kids] == [(0, 0), (1, 3)] and
              bool(node.kids[1].unknown) == (field == "surprise"), f"another {field} of a filler")


def test_unknown_fields(_: Case) -> None:
    """A field that nobody knows is unknown wherever it is: in each node and each type of the
    captures, also in those that are not compared."""
    module = sys.modules["tree_clang"]

    def is_unknown(converter, declaration):
        todo = [node for node, _ in converter.convert(declaration)]
        while todo:
            node = todo.pop()
            if node.unknown:
                return True
            todo += node.kids + node.attrs
        return False

    count, kinds = 0, set()
    for name in CAPTURES:
        for major in versions_of(name):
            converter = module.Converter("x86_64-linux-gnu", major, str, str)
            for _, declaration in mutations.declarations_of(to_lines(read_captured(name,
                                                                                   major)[0])):
                if declaration.get("isImplicit"):
                    continue
                check(not is_unknown(converter, declaration), f"{name}: nothing is unknown")
                todo = [declaration]
                while todo:
                    j = todo.pop()
                    if isinstance(j, list):
                        todo += j
                    if not isinstance(j, dict) or not j:
                        continue
                    todo += j.values()
                    j["surprise"] = 1
                    check(is_unknown(converter, declaration),
                          f"{name}, Clang {major}, {declaration.get('name')}: a field in {j}")
                    del j["surprise"]
                    count += 1
                    kinds.add(j.get("kind"))
    check(count > 5000 and {"RecordType", "IndirectFieldDecl", "ConstantExpr"} <= kinds,
          "the nodes are there", f"{count} {sorted(map(str, kinds))}")


def test_strings(_: Case) -> None:
    decode = sys.modules["tree_clang"].decode_string
    for text, prefix, units in (
            ('"a\\n\\\\\\""', "", [97, 10, 92, 34]), ('"\\000\\377"', "", [0, 255]),
            ('"a""b"', "", [97, 98]), ('L"\\x1F600"', "L", [0x1f600]), ('u8"\\303\\251"', "u8",
                                                                        [0xc3, 0xa9]),
            ('u"\\U0001F600"', "u", [0xd83d, 0xde00]), ('U"\\u00E9"', "U", [0xe9])):
        got = decode(text)
        check(got == (prefix, units), f"the string {text}", str(got))


def test_changes(_: Case) -> None:
    """Each field, each key and each node of the captures, one at a time."""
    parts = 4
    tasks = [(name, major, side, what, part, parts) for name in CAPTURES
             for major in versions_of(name) for side in ("clang", "subc")
             for what in ("fields", "moves") for part in range(parts)]
    counts: Dict[str, int] = {}
    with ProcessPoolExecutor(max_workers=WORKERS) as pool:
        for task, (count, survivors) in zip(tasks, pool.map(mutations.run_changes, tasks)):
            counts[task[0]] = counts.get(task[0], 0) + count
            for s in survivors:
                check(False, f"{task[0]}, Clang {task[1]}, {s.where}: {s.what[:300]}: is found")
    check(sum(counts.values()) > 21000 and min(counts.values()) > 200, "the changes are made",
          str(counts))
    print(f"changes: {sum(counts.values())}")
    kinds = {p[0] for name in CAPTURES if name not in mutations.RULED
             for _, _, p, _, _ in mutations.subc_nodes(read_captured(name, 18)[1])}
    check(len(kinds) >= 50, "the kinds of nodes", str(sorted(kinds)))


def main(argv: List[str]) -> int:
    pattern = argv[0] if argv else ""
    cases = {k[len("test_"):]: v for k, v in globals().items()
             if k.startswith("test_") and pattern in k}
    # The changes have processes of their own, which are to be forked from one thread.
    alone = cases.pop("changes", None)
    with tempfile.TemporaryDirectory(prefix="compare-trees-test-") as tmp:
        if alone:
            alone(None)
        # The script runs often: its modules are compiled once, beside links to them.
        for name in ("utils", "src"):
            os.mkdir(os.path.join(tmp, name))
        os.symlink(os.path.join(UTILS, "..", "src", "attrs.def"),
                   os.path.join(tmp, "src", "attrs.def"))
        for name in os.listdir(UTILS):
            link = os.path.join(tmp, "utils", name)
            if name.endswith(".py"):
                os.symlink(os.path.join(UTILS, name), link)
            if name.startswith("tree_") or name in ("reference_compilers.py", "subc_status.py",
                                                    "measure-layout.py"):
                py_compile.compile(link, doraise=True)
        tools = os.path.join(tmp, "tools")
        os.mkdir(tools)
        for name in ("subc", "clang"):
            path = os.path.join(tools, name)
            with open(path, "w", encoding="utf-8") as f:
                f.write(f"#!/bin/sh\nexec {shlex.quote(sys.executable)} -B {shlex.quote(FAKE)} "
                        f"--fake-name={name} \"$@\"\n")
            os.chmod(path, 0o755)

        def run(item) -> None:
            name, test = item
            directory = os.path.join(tmp, name)
            os.mkdir(directory)
            try:
                test(Case(directory, tools))
            except Exception as e:  # pylint: disable=broad-except
                check(False, f"{name}: {type(e).__name__}: {e}")
                raise

        # The rules change a table that all comparisons in this process use.
        single = [i for i in cases.items() if i[0] == "rules"]
        for item in single:
            run(item)
        with ThreadPoolExecutor(max_workers=WORKERS) as pool:
            list(pool.map(run, [i for i in cases.items() if i not in single]))
    print(f"{len(FAILED)} checks failed" if FAILED else "all checks passed")
    return 1 if FAILED else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
