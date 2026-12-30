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
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor
from typing import Dict, List, Optional

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

# pylint: disable=wrong-import-position
import tree_mutations as mutations
from tree_mutations import CAPTURED, SCRIPT, compare, compare_trees, read_captured, to_lines

FAKE = os.path.join(HERE, "fake_tree_tools.py")
CAPTURES = ("everything", "rules", "bounds", "builtins", "files", "names")
# The differences there are in a capture, but for the places: those that no rule explains.
CALLEE = "type: <builtin fn type> | "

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

    def run(self, *args: str, env: Optional[Dict[str, str]] = None, cc: str = "clang"):
        """Run the script; an argument that names a capture stands for its C file."""
        e = {k: v for k, v in os.environ.items() if not k.startswith("FAKE_")}
        e.update({"PATH": self.bin, "FAKE_LOG": self.log, "FAKE_DIR": self.captured})
        e.update(env or {})
        files = [os.path.join(self.captured, f"{a}.c") if a in CAPTURES else a for a in args]
        cmd = [sys.executable, "-B", SCRIPT, "--subc", os.path.join(self.bin, "subc"),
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
    p = c.run("everything")
    expect("equal", p, 0, "x86_64-linux-gnu clang-18: compared 1 inputs, 1 functions, "
           "14 declarations, 274 nodes", "  rule constant-expr 3\n",
           "  not in Clang's output: the value of a `case` 2\n",
           "  not in subc's dump: the message of a _Static_assert 1\n")
    runs = c.runs()
    check(len(runs) == 3, "one run of subc -E, one for the trees, one of Clang", "\n".join(runs))
    check("-undef" in runs[1] and "-Xsubc-dump-trees" in runs[1], "how subc is run", runs[1])
    check("-x cpp-output -std=gnu11 -w -fsyntax-only -Xclang -ast-dump=json" in runs[2]
          and "--target" not in runs[2], "how Clang is run", runs[2])
    check(runs[1].split()[-1] == runs[2].split()[-1], "both get the same text", "\n".join(runs))


def test_equal_all(c: Case) -> None:
    for version in ("18", "23"):
        p = c.run("everything", "rules", "bounds", "files", "names",
                  env={"FAKE_VERSION": version})
        expect(f"all captures, {version}", p, 0, f"clang-{version}: compared 5 inputs")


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
    refused = {"FAKE_CLANG": "stderr=x.c:1:1:_error:_no status=1"}
    for what, env, text in (
            ("subc -E fails", {"FAKE_SUBC": "E:stderr=x.c:1:1:_error:_no status=1"},
             "names.c: subc refuses it: x.c:1:1: error: no"),
            ("subc fails", {"FAKE_SUBC": "stderr=x.c:1:1:_error:_no status=1"},
             "names.c: subc refuses it: x.c:1:1: error: no"),
            ("subc fails without a word", {"FAKE_SUBC": "status=1"},
             "names.c: subc refuses it: status 1, without an error"),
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
            ("Clang fails", refused, "names.c: clang refuses it: x.c:1:1: error: no"),
            ("Clang fails after its output",
             {"FAKE_CLANG": "stderr=x.c:1:1:_error:_no status=1 lines=99999"},
             "names.c: clang refuses it: x.c:1:1: error: no"),
            ("Clang fails in its output",
             {"FAKE_CLANG": "stderr=x.c:1:1:_error:_no status=1 lines=200"},
             "names.c: clang refuses it: x.c:1:1: error: no"),
            ("Clang crashes", {"FAKE_CLANG": "signal=SIGABRT"}, "was killed by signal 6"),
            ("Clang is slow", {"FAKE_CLANG": "sleep=30"}, "ran out of time (8.0 s)"),
            ("Clang is cut off", {"FAKE_CLANG": "lines=200"},
             "names.c: Clang's output: the output is cut off in the declaration"),
            ("Clang writes nothing", {"FAKE_CLANG": "lines=0"},
             "names.c: Clang's output: no output")):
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
                          ("apple", "the differences from apple-clang 18.1.0 are not known"),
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
    expect("--any-version, Apple's", c.run("names", "--any-version", env={"FAKE_VERSION": "apple"}),
           0, "apple-clang-18: compared 1 inputs")
    expect("a GCC with --any-version", c.run("names", "--any-version",
                                             env={"FAKE_VERSION": "gcc"}), 77)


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
            ("a word nobody knows", ["--list", c.write("w", "captured/names.c target=x\n")],
             "w:1: 'target=x' is not understood"),
            ("a target nobody knows", ["--list", c.write("t", "captured/names.c targets=x\n")],
             "t:1: 'targets=x' is not understood"),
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
                     "captured/rules.c clang=23\ncaptured/bounds.c targets=arm64-apple-macos\n")
    expect("a list", c.run("--list", listed), 0, "compared 2 inputs")
    expect("a list, another version", c.run("--list", listed, env={"FAKE_VERSION": "23"}), 0,
           "compared 3 inputs")
    expect("a list, another target", c.run("--list", listed, "--target", "arm64-apple-macos"), 0,
           "compared 2 inputs")


def test_refusals(c: Case) -> None:
    both = c.write("both.list", "captured/names.c refuses=subc,clang\n")
    clang = c.write("clang.list", "captured/names.c refuses=clang\n")
    subc = c.write("subc.list", "captured/names.c refuses=subc\n")
    no = "stderr=x.c:1:1:_error:_no status=1"
    for what, listed, env, status, text in (
            ("both refuse", both, {"FAKE_SUBC": no, "FAKE_CLANG": no}, 0, "1 of the inputs refuse"),
            ("only subc refuses", both, {"FAKE_SUBC": no}, 1, "clang does not refuse it"),
            ("only Clang refuses", both, {"FAKE_CLANG": no}, 1, "subc does not refuse it"),
            ("Clang refuses as said", clang, {"FAKE_CLANG": no}, 0, "1 of the inputs refused"),
            ("Clang does not refuse", clang, {}, 1, "clang does not refuse it, as its line says"),
            ("subc refuses as said", subc, {"FAKE_SUBC": no}, 0, "1 of the inputs refused"),
            ("subc does not refuse", subc, {}, 1, "subc does not refuse it, as its line says"),
            ("Clang refuses too", subc, {"FAKE_SUBC": no, "FAKE_CLANG": no}, 1,
             "clang refuses it: x.c:1:1: error: no"),
            ("subc crashes", subc, {"FAKE_SUBC": "signal=SIGSEGV"}, 1, "signal 11")):
        expect(what, c.run("--list", listed, env=env), status, text)


NAMES_LINE = "x86_64-linux-gnu clang-18 inputs=1 functions=1 declarations=4 nodes=26\n"


def test_expected(c: Case) -> None:
    listed = c.write("inputs.list", "captured/rules.c\n")
    expected = c.path("expected.txt")
    others = "# what is compared\naarch64-linux-gnu clang-18 inputs=1 functions=2 " \
        "declarations=3 nodes=4\naarch64-linux-gnu clang-18 rule opaque-value 1\n"
    c.write("expected.txt", others)
    args = ("--list", listed, "--expected", expected)
    expect("nothing recorded", c.run(*args), 1, "nothing is recorded for it")
    expect("written", c.run("--list", listed, "--write-expected", expected), 0)
    text = c.read("expected.txt")
    check(text.startswith(others), "the lines of others stay", text)
    check("x86_64-linux-gnu clang-18 rule wide-enumeration 4\n" in text, "a line for a rule", text)
    expect("as recorded", c.run(*args), 0)
    c.run("--list", listed, "--write-expected", expected)
    check(c.read("expected.txt") == text, "written again", c.read("expected.txt"))
    for name in ("inputs", "functions", "declarations", "nodes"):
        m = re.search(rf"{name}=(\d+)", text[len(others):])
        number = int(m.group(1))
        for other in (number - 1, number + 1):
            c.write("expected.txt", others + text[len(others):].replace(
                f"{name}={number}", f"{name}={other}"))
            expect(f"{name} {other}", c.run(*args), 1,
                   f"{name}: {number}, not the recorded {other}")
    for line, new, message in (
            ("rule wide-enumeration 4", "rule wide-enumeration 3", "4, not the recorded 3"),
            ("rule wide-enumeration 4", "rule wide-enumeration 5", "4, not the recorded 5"),
            ("x86_64-linux-gnu clang-18 rule wide-enumeration 4\n", "", "4, not the recorded 0"),
            ("rule wide-enumeration 4", "rule narrow-enumeration 4", "0, not the recorded 4")):
        c.write("expected.txt", text.replace(line, new))
        expect(f"expected {new!r}", c.run(*args), 1, message)
    for bad in ("x86_64-linux-gnu clang-18 inputs=1\n", "nowhere " + NAMES_LINE.split(" ", 1)[1],
                NAMES_LINE * 2):
        c.write("expected.txt", bad)
        expect(f"a file with {bad!r}", c.run(*args), 2, "expected.txt:")
    # A failure leaves the file as it is.
    c.write("expected.txt", others)
    c.change("rules.trees", "value=2", "value=6")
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
    expect("--own of the inputs", p, 0, "of them in the project 1 files")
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
    c.write("floor.txt", NAMES_LINE)
    expect("a file of another kind", c.run(*args, "--floor", floor), 2, "not understood")


def test_keep(c: Case) -> None:
    c.change("names.trees", "value=1", "value=7")
    kept = c.path("kept")
    expect("--keep", c.run("names", "files", "--keep", kept), 1)
    names = sorted(os.listdir(kept))
    check(len(names) == 2 and names[0].endswith("names.c.x86_64-linux-gnu.i")
          and names[1].endswith("names.c.x86_64-linux-gnu.trees"), "what is kept", str(names))


def test_limits(c: Case) -> None:
    for limit, text in (
            ("output=20000", "has more output than the limit of 20000 bytes"),
            ("raw=20000", "over the limit of the text of a declaration (20000 bytes): "
             "FunctionDecl everything"),
            ("kept=9000", "over the limit of what is kept of a declaration (9000 bytes): "
             "FunctionDecl everything"),
            ("levels=5", "over the limit of the nesting (5 levels): ")):
        expect(f"the limit {limit}", c.run("everything", "--limit", limit), 1, "everything.c: ",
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
    clang, trees = texts("everything")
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
        "which of the declarations of `T`" in k for k in result.not_in_clang),
          "a name with two declarations under a pointer is counted", str(vars(result)))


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
    clang, trees = texts("everything")
    clang = re.sub(r'"targetLabelDeclId": "0x[0-9a-f]+"', '"targetLabelDeclId": "0xfff"', clang)
    trees = re.sub(r"GotoStmt\tlabel=\d+", "GotoStmt\tlabel=999", trees)
    found = differences(clang.encode().split(b"\n"), trees)
    check(found == ["everything: GotoStmt: label: a label that is not there | 999"],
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


# {rule: [(the capture, Clang's version, the side, the declaration, what is changed in it, into
# what, what is reported)]}: differences that are like the one of the rule, and are none of its.
NEAREST = {
    "noreturn-type": [
        ("rules", 18, "clang", "stop", "void (void) __attribute__((noreturn))",
         "void (int) __attribute__((noreturn))", "stop: FunctionDecl: type"),
        ("rules", 18, "clang", "stop", " __attribute__((noreturn))", "",
         "stop: FunctionDecl: noreturn: - | 1"),
        ("rules", 18, "subc", "stop", "\tnoreturn=1", "", "stop: FunctionDecl: noreturn: 1 | -")],
    "unnamed-tag": [
        ("rules", 18, "subc", "unnamed struct", "rules.c:5:10)", "rules.c:5:11)",
         "FieldDecl: type"),
        ("rules", 18, "subc", "unnamed struct", "type=struct (", "type=union (",
         "FieldDecl: type"),
        ("rules", 18, "clang", "unnamed_tag", "struct (unnamed struct at",
         "struct (unnamed union at", "unnamed_tag: VarDecl: type")],
    "pointer-bracket": [
        ("rules", 18, "clang", "pointer_bracket", "*const[2]", "*const[3]", "VarDecl: type"),
        ("rules", 18, "clang", "pointer_bracket", "*const[2]", "*volatile[2]", "VarDecl: type")],
    "size-names": [
        ("rules", 23, "clang", "size_names", "__size_t", "__ptrdiff_t", "TraitExpr: type"),
        ("rules", 23, "clang", "size_names", '"desugaredQualType": "unsigned long"',
         '"desugaredQualType": "unsigned int"', "TraitExpr: type")],
    "string-initializer": [
        ("rules", 18, "clang", "string_initializer", "char[6]", "char[5]", "type"),
        ("rules", 18, "clang", "string_initializer", '"prvalue"', '"lvalue"', "category"),
        ("rules", 18, "subc", "string_initializer", "init=char[6]", "init=char[5]", "type"),
        ("rules", 18, "subc", "string_initializer", "units=61 62 63", "units=61 62 64",
         "StringLiteral: units: 61 62 63 | 61 62 64"),
        ("rules", 18, "subc", "string_initializer", "\tinit=char[6]", "", "ParenExpr: type")],
    "builtin-declaration": [
        ("rules", 18, "clang", "builtin_declaration", "void *(void *, const void *, unsigned long)",
         "void *(void *, const void *, unsigned int)", "DeclRefExpr: type"),
        ("rules", 18, "clang", "builtin_declaration", '"castKind": "BitCast"', '"castKind": "NoOp"',
         "ImplicitCastExpr: cast"),
        ("rules", 18, "subc", "builtin_declaration", "desugared=unsigned long",
         "desugared=unsigned int", "ImplicitCastExpr: type"),
        ("rules", 18, "subc", "memcpy", "size_t", "Callback", "memcpy: FunctionDecl: type"),
        ("rules", 18, "subc", "builtin_result", "compute=size_t", "compute=int",
         "CompoundAssignOperator: compute: unsigned long | int"),
        ("rules", 18, "clang", "strlen", '"previousDecl"', '"mangledName"',
         "builtin_result: CompoundStmt/CompoundAssignOperator: compute: unsigned long | size_t")],
    "wide-enumeration": [
        ("rules", 18, "clang", "Wide", '"int"', '"long"', "EnumConstantDecl: type: long | uns"),
        ("rules", 18, "clang", "Wide", '"unsigned int"', '"int"', "EnumConstantDecl: type: int |"),
        ("rules", 18, "subc", "Enumerator_tag", "name=NEXT\ttype=int",
         "name=NEXT\ttype=unsigned int", "EnumConstantDecl: type: int | unsigned int"),
        ("rules", 18, "clang", "wide_enumeration", '"castKind": "IntegralCast"',
         '"castKind": "NoOp"', "wide_enumeration: ")],
    "atomic-cast": [
        ("rules", 18, "clang", "atomic_cast", "_Atomic(int)", "_Atomic(long)", "CastExpr: type"),
        ("rules", 18, "clang", "atomic_cast", "_Atomic(int)", "const int", "CastExpr: type"),
        ("rules", 18, "clang", "atomic_cast", '"qualType": "_Atomic(int)"',
         '"desugaredQualType": "_Atomic(int)", "qualType": "_Atomic(long)"', "CastExpr: type")],
    "knr-typedef": [
        ("rules", 18, "clang", "knr_typedef", "Callback *(int)", "Tagged *(int)", "type"),
        ("rules", 18, "subc", "knr_typedef", "type=Callback *()", "type=Callback *(long)",
         "DeclRefExpr: type"),
        ("rules", 18, "both", "knr_typedef", "Callback", "Tagged", "DeclRefExpr: type")],
    "typedef-tag": [
        ("rules", 23, "clang", "typedef_tag", "struct Tagged", "struct Other", "ParmVarDecl: type"),
        ("rules", 23, "subc", "typedef_tag", "\ttype=Tagged", "\ttype=Tagged\tdesugared=int",
         "ParmVarDecl: type")],
    "constant-expr": [
        ("rules", 18, "clang", "constant_expr", '"kind": "ConstantExpr",',
         '"kind": "ConstantExpr", "value": "4",', "CaseStmt: constant: 4 | 3"),
        ("rules", 18, "clang", "constant_expr", '"value": "2"', '"value": "3"',
         "CaseStmt/BinaryOperator/IntegerLiteral: value: 3 | 2")],
    "opaque-value": [
        ("rules", 18, "clang", "opaque_value", '"kind": "OpaqueValueExpr"', '"kind": "ParenExpr"',
         "ParenExpr where the value of the first operand is")],
    "atomic-call": [
        ("rules", 18, "clang", "atomic_call", "exchange_weak", "exchange_strong",
         "kind: AtomicExpr | CallExpr"),
        ("rules", 18, "clang", "atomic_call", '"value": "2"', '"value": "3"',
         "CallExpr/IntegerLiteral: value: 3 | 2"),
        ("rules", 18, "subc", "atomic_call", "cast=BuiltinFnToFnPtr", "cast=NoOp",
         "kind: AtomicExpr | CallExpr")],
    "atomic-flag": [
        ("builtins", 23, "clang", "atomic_flag", '"castKind": "BitCast"',
         '"castKind": "IntegralToPointer"', "ImplicitCastExpr"),
        ("builtins", 23, "clang", "atomic_flag", '"qualType": "char *"', '"qualType": "int *"',
         "type")],
    "atomic-float-argument": [
        ("rules", 18, "subc", "atomic_float_argument", "type=double\tcategory=prvalue\tcast",
         "type=long double\tcategory=prvalue\tcast", "cast: AtomicToNonAtomic | FloatingCast"),
        ("rules", 18, "clang", "atomic_float_argument", '"castKind": "FloatingCast"',
         '"castKind": "NoOp"', "cast: NoOp | FloatingCast"),
        ("rules", 18, "both", "atomic_float_argument", "float", "_Float16",
         "cast: AtomicToNonAtomic | FloatingCast")],
    "elided-update": [
        ("rules", 18, "subc", "elided_update", "\telided=1", "",
         "kind: InitListExpr | DesignatedInitUpdateExpr"),
        ("rules", 18, "subc", "elided_update", "value=1", "value=5", "value: 1 | 5"),
        ("rules", 18, "subc", "elided_update", "\tNoInitExpr", "\tNullStmt",
         "kind: ImplicitValueInitExpr | NullStmt")],
    "enumerator-tag": [
        ("rules", 18, "clang", "Enumerator_tag", '"name": "Hidden",', '"name": "Shown",',
         "Shown: RecordDecl: declaration: there | -"),
        ("rules", 18, "clang", "Enumerator_tag", '"kind": "RecordDecl"', '"kind": "VarDecl"',
         "VarDecl in it")],
    "struct-value-member": [
        ("rules", 23, "clang", "struct_value_member", '"name": "z"', '"name": "a"',
         "MemberExpr: "),
        ("rules", 23, "clang", "struct_value_member", '"valueCategory": "xvalue",\n',
         '"valueCategory": "lvalue",\n', "MemberExpr"),
        ("rules", 23, "clang", "opaque_value", '"kind": "BinaryConditionalOperator"',
         '"kind": "ExprWithCleanups"', "unknown")],
    "complex-operand": [
        ("rules", 23, "subc", "complex_operand", "cast=FloatingRealToComplex",
         "cast=IntegralRealToComplex", "ImplicitCastExpr: "),
        ("rules", 23, "both", "complex_operand", "*", ",", "ImplicitCastExpr: ")],
    "type-trait-types": [
        ("rules", 23, "clang", "type_trait_types", '"kind": "BuiltinType"',
         '"kind": "IntegerLiteral"', "unknown form (ValueError: children)")],
    "label-attribute": [
        ("rules", 23, "clang", "label_attribute", '"kind": "UnusedAttr"', '"kind": "NullStmt"',
         "LabelStmt: children")],
    "classify-type": [
        ("builtins", 23, "both", "classify_type", "__builtin_classify_type", "__builtin_other",
         "CallExpr/DeclRefExpr: kind: ImplicitCastExpr | DeclRefExpr")],
}


def change_in(text: str, side: str, name: str, old: str, new: str) -> str:
    """Change a text in the declaration name of the file scope, everywhere in it."""
    if side == "clang":
        start = r"(?m)^    \{\n(?:(?!^    \}).*\n)*?^      \"name\": \"" + name + r'",\n' \
            r"(?:(?!^    \}).*\n)*^    \}"
        found = [m for m in re.finditer(start, text) if '"isImplicit": true' not in m.group(0)]
    else:
        what = f"name={name}" if not name.startswith("unnamed") else "file=rules.c"
        found = list(re.finditer(rf"(?m)^0\t\w+\t{what}\t.*\n(?:[1-9].*\n)*", text))
    m = found[0]
    if old not in m.group(0):
        return text
    if side == "clang" and old == "*":
        return text[:m.start()] + m.group(0).replace('"*"', f'"{new}"') + text[m.end():]
    if side == "subc" and old == "*":
        old, new = "op=*", f"op={new}"
    return text[:m.start()] + m.group(0).replace(old, new) + text[m.end():]


def test_rules(_: Case) -> None:
    """Each rule explains the difference it is for, which would be one without it, and not the
    nearest ones."""
    module = sys.modules["tree_compare"]
    everything = list(module.RULES)
    used = {}
    for name in CAPTURES:
        for major in (18, 23):
            clang, trees = texts(name, major)
            lines = clang.encode().split(b"\n")
            result = compare(lines, trees, major)
            left = [d for d in differences(lines, trees, major)
                    if name != "builtins" or CALLEE not in d]
            check(not left, f"{name}, Clang {major}: equal by the rules", "\n".join(left[:9]))
            for rule in result.rules:
                used.setdefault(rule, []).append((name, major, len(result.differences)))
    for rule in everything:
        check(rule.name in used, f"{rule.name}: the captures have its difference")
        check(len(NEAREST.get(rule.name, [])) > 0, f"{rule.name}: has what is nearest to it")
        for name, major, known in used.get(rule.name, []):
            check(rule.versions is None or major in rule.versions,
                  f"{rule.name}: only for its versions of Clang")
            # The other version does not have it. (The rules that Converter uses are not in the
            # comparison: they hold for a kind of node.)
            if rule.versions is not None:
                clang, trees = texts(name, major)
                found = differences(clang.encode().split(b"\n"), trees, 41 - major)
                check(len(found) > known, f"{rule.name}: not for Clang {41 - major}")
            if rule.name in ("constant-expr", "opaque-value", "enumerator-tag", "type-trait-types",
                             "label-attribute"):
                continue
            module.RULES[:] = [r for r in everything if r is not rule]
            clang, trees = texts(name, major)
            try:
                found = differences(clang.encode().split(b"\n"), trees, major)
            except AssertionError:  # it was to be used
                found = [""] * (known + 1)
            finally:
                module.RULES[:] = everything
            check(len(found) > known, f"{rule.name}: without it there is a difference")
    for rule, nearest in NEAREST.items():
        for name, major, side, declaration, old, new, wanted in nearest:
            clang, trees = texts(name, major)
            what = f"{rule}: nearest, {side} {declaration} {old!r} -> {new!r}"
            changed = clang if side == "subc" else change_in(clang, "clang", declaration, old, new)
            trees_changed = trees if side == "clang" else change_in(trees, "subc", declaration, old,
                                                                    new)
            check(side == "subc" or changed != clang, f"{what}: changes Clang's")
            check(side == "clang" or trees_changed != trees, f"{what}: changes subc's")
            found = [d for d in differences(changed.encode().split(b"\n"), trees_changed, major)
                     if CALLEE not in d]
            expect_found(what, found, wanted)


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
    clang, trees = texts("rules")
    lines = clang.encode().split(b"\n")
    result = compare(lines, trees, 18)
    copies = result.not_in_subc["the list of another element of a GNU range"]
    check(copies == 1, "a copy is counted", str(copies))
    at = clang.index('"name": "ranges"')
    first = clang.index('"value": "1"', at)
    second = clang.index('"value": "1"', first + 1)
    changed = clang[:second] + '"value": "9"' + clang[second + 12:]
    expect_found("the second element", differences(changed.encode().split(b"\n"), trees),
                 "InitListExpr: children: ")


def test_choice(_: Case) -> None:
    clang, trees = texts("everything")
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
    tasks, parts = [], 8
    for name, majors in (("everything", (18, 23)), ("rules", (18, 23)), ("bounds", (18,)),
                         ("builtins", (23,)), ("files", (18,)), ("names", (18,))):
        for major in majors:
            clang, trees = texts(name, major)
            known = {tuple(d) for d in compare(clang.encode().split(b"\n"), trees,
                                               major).differences}
            tasks += [(name, major, side, what, part, parts, known)
                      for side in ("clang", "subc") for what in ("fields", "moves")
                      if (name, major, side) != ("everything", 23, "subc")
                      for part in range(parts)]
    counts: Dict[str, int] = {}
    with ProcessPoolExecutor(max_workers=os.cpu_count()) as pool:
        for task, (count, survivors) in zip(tasks, pool.map(mutations.run_changes, tasks)):
            counts[task[0]] = counts.get(task[0], 0) + count
            for s in survivors:
                check(False, f"{task[0]}, Clang {task[1]}, {s.where}: {s.what[:300]}: is found")
    check(counts["everything"] > 8000 and counts["rules"] > 8000, "the changes are made",
          str(counts))
    print(f"changes: {sum(counts.values())}")
    kinds = {p[0] for _, _, p, _, _ in mutations.subc_nodes(read_captured("everything", 18)[1])}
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
        with ThreadPoolExecutor(max_workers=os.cpu_count()) as pool:
            list(pool.map(run, [i for i in cases.items() if i not in single]))
    print(f"{len(FAILED)} checks failed" if FAILED else "all checks passed")
    return 1 if FAILED else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
