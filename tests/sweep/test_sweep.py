#!/usr/bin/env python3
"""
test_sweep.py - tests of utils/sweep-system-headers.py.

The reference compiler and subc are played by tests/sweep/fake_pp.py, so no compiler is
needed. Each case builds a tree of headers in a temporary directory, runs the script on it and
checks what the script printed and what the fakes were asked to do.

Usage: test_sweep.py [PATTERN]   (runs the cases whose names contain PATTERN)
"""

import importlib.util
import os
import re
import shlex
import stat
import subprocess
import sys
import tempfile
import time
from typing import Dict, List, Optional, Tuple

sys.dont_write_bytecode = True
os.environ["PYTHONDONTWRITEBYTECODE"] = "1"

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(os.path.dirname(os.path.dirname(HERE)), "utils", "sweep-system-headers.py")
FAKE = os.path.join(HERE, "fake_pp.py")

# The macros each side defines by itself, also under -undef. subc has one the reference lacks.
STD_SUBC = """#define __STDC__ 1
#define __STDC_VERSION__ 201112L
#define __STDC_NO_ATOMICS__ 1
"""
STD_REF = """#define __STDC__ 1
#define __STDC_VERSION__ 201112L
"""
# The macros of each side's target, absent under -undef.
TARGET_SUBC = """#define __subc__ 1
#define __x86_64__ 1
#define FROM_TARGET 7
"""
TARGET_REF = """#define __GNUC__ 13
#define __x86_64__ 1
#define FROM_TARGET 7
#define __STDC_IEC_559__ 1
"""

# A header that is the same on both sides only if __STDC_NO_ATOMICS__ reached the reference.
ATOMICS_H = """#ifdef __STDC_NO_ATOMICS__
int no_atomics;
#else
int atomics;
#endif
"""

FAILED: List[str] = []


def check(name: str, cond: bool, context: str = "") -> None:
    """Report one check; remember it if it failed and show the context."""
    print(("PASS " if cond else "FAIL ") + name)
    if not cond:
        FAILED.append(name)
        if context:
            print("  | " + context.rstrip("\n").replace("\n", "\n  | "))


def load_script():
    """Import the script as a module."""
    spec = importlib.util.spec_from_file_location("sweep", SCRIPT)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


class Case:
    """A temporary directory with headers, macro files, the two fakes and their log."""

    def __init__(self, tmp: str):
        self.tmp = tmp
        self.log = os.path.join(tmp, "log")

    def file(self, rel: str, text: str) -> str:
        """Write a file under the case's directory and return its path."""
        path = os.path.join(self.tmp, rel)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w") as f:
            f.write(text)
        return path

    def tree(self, rel: str, files: Dict[str, str]) -> str:
        """Write a directory of headers and return its path."""
        root = os.path.join(self.tmp, rel)
        os.makedirs(root, exist_ok=True)
        for name, text in files.items():
            self.file(os.path.join(rel, name), text)
        return root

    def fake_args(self, mode: str, std: str, target: str, clang: bool,
                  preinclude: str = "") -> List[str]:
        """Return the command line of a fake with the given macros."""
        return ([sys.executable, "-B", FAKE, f"--fake-mode={mode}",
                 "--fake-std=" + self.file(f"{mode}.std", std),
                 "--fake-target=" + self.file(f"{mode}.target", target),
                 "--fake-log=" + self.log] + (["--fake-clang"] if clang else [])
                + ([f"--fake-preinclude={self.file(f'{mode}.pre', preinclude)}"]
                   if preinclude else []))

    def subc(self, std: str = STD_SUBC, target: str = TARGET_SUBC) -> str:
        """Write the program that plays subc and return its path. It reports a missing header
        the way Clang does, as subc does."""
        path = os.path.join(self.tmp, "subc")
        with open(path, "w") as f:
            f.write("#!/bin/sh\nexec " + shlex.join(self.fake_args("subc", std, target, True))
                    + ' "$@"\n')
        os.chmod(path, os.stat(path).st_mode | stat.S_IXUSR)
        return path

    def cc(self, std: str = STD_REF, target: str = TARGET_REF, clang: bool = False,
           preinclude: str = "") -> str:
        """Return the command of the program that plays the reference. A preinclude is a file
        of #define lines that it reads first unless it is given -nostdinc, as GCC does with
        glibc's stdc-predef.h."""
        return shlex.join(self.fake_args("ref", std, target, clang, preinclude))

    def failing_dm(self, name: str, cmd: str, undef: Optional[bool] = None,
                   vanish: bool = False, hang: bool = False) -> str:
        """Write a program that runs the command cmd, except that a run with -dM fails with
        exit status 3 and a message; with undef True or False, only a run with -dM that has
        -undef or lacks it does. With vanish, a run with -dM succeeds instead and deletes the
        program; with hang, a run with -dM sleeps for a minute instead. Return its path."""
        path = os.path.join(self.tmp, name)
        want = {None: "*", True: "1", False: "0"}[undef]
        if vanish:
            on_dm = f'rm -f "$0"; exec {cmd} "$@"'
        elif hang:
            on_dm = "exec sleep 60"
        else:
            on_dm = "echo 'cannot list the macros' >&2; exit 3"
        with open(path, "w") as f:
            f.write("#!/bin/sh\n"
                    "dm=0; undef=0\n"
                    'for a in "$@"; do\n'
                    '  case "$a" in -dM) dm=1;; -undef) undef=1;; esac\n'
                    "done\n"
                    f'if [ $dm = 1 ]; then case $undef in {want}) {on_dm};; esac; fi\n'
                    f'exec {cmd} "$@"\n')
        os.chmod(path, os.stat(path).st_mode | stat.S_IXUSR)
        return path

    def log_lines(self, mode: str, kind: str) -> List[str]:
        """Return what one fake logged of one kind ("argv" or "define")."""
        if not os.path.exists(self.log):
            return []
        prefix = f"{mode} {kind}: "
        with open(self.log) as f:
            return [line[len(prefix):].rstrip("\n") for line in f if line.startswith(prefix)]


def sweep(args: List[str]) -> Tuple[int, str]:
    """Run the script and return its exit status and its output."""
    p = subprocess.run([sys.executable, "-B", SCRIPT] + args, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True)
    return p.returncode, p.stdout


def kinds(out: str) -> Dict[str, str]:
    """Return the result of each header listed by -v."""
    result = {}
    for line in out.splitlines():
        m = re.fullmatch(r"(same|different|skipped|absent|crashed|timeout) +(\S+)", line)
        if m:
            result[m.group(2)] = m.group(1)
    return result


def standard(c: Case, extra: Optional[List[str]] = None, mode: str = "--predef-from-subc",
             cc: Optional[str] = None, subc: Optional[str] = None) -> List[str]:
    """Return the arguments of a run with the fakes, verbose and one job, plus extra."""
    args = ["--subc", subc or c.subc(), "--cc", cc or c.cc(), "-v", "--jobs", "1"]
    if mode == "--predef":
        args += ["--predef", c.file("predef.h", "#define FROM_PREDEF 7\n")]
    else:
        args.append(mode)
    return args + (extra or [])


# --------------------------------------------------------------------------------------------
# The lexer of preprocessed text.

def case_lexer() -> None:
    """The tokens of preprocessed text."""
    L = load_script().lex_preprocessed
    # Characters outside ASCII and universal character names.
    check("lexer: éx is one token", L("int éx;") == ["int", "éx", ";"])
    check("lexer: é x is two tokens", L("int é x;") == ["int", "é", "x", ";"])
    check("lexer: éx differs from é x", L("éx") != L("é x"))
    check("lexer: x\\u00e9y is one token, spelling kept", L("x\\u00e9y") == ["x\\u00e9y"])
    check("lexer: \\U000000e9x is one token", L("\\U000000e9x") == ["\\U000000e9x"])
    check("lexer: é differs from \\u00e9", L("é") != L("\\u00e9"))
    check("lexer: \\ u00e9x is not one token", L("\\ u00e9x") == ["\\", "u00e9x"])
    check("lexer: \\u00e9 differs from \\ u00e9", L("\\u00e9") != L("\\ u00e9"))
    check("lexer: éx differs from \\ u00e9x", L("éx") != L("\\ u00e9x"))
    check("lexer: \\u with three hex digits", L("\\u00e") == ["\\", "u00e"])
    check("lexer: \\U with seven hex digits", L("\\U000000e") == ["\\", "U000000e"])
    check("lexer: a byte that is not UTF-8 in an identifier",
          L("a\udce9b c") == ["a\udce9b", "c"])
    check("lexer: pp-numbers with é and \\u00e9", L("1é 2\\u00e9") == ["1é", "2\\u00e9"])
    check("lexer: a space outside ASCII is not white space", L("a  b") == ["a", " b"])
    # Literals, line markers and punctuators.
    check("lexer: u8 before a character constant", L("u8'a'") == ["u8", "'a'"])
    check("lexer: prefixed literals",
          L('u8"a" u\'b\' U\'c\' L\'d\'') == ['u8"a"', "u'b'", "U'c'", "L'd'"])
    check("lexer: GCC's line markers are dropped",
          L('# 1 "/usr/include/stdc-predef.h" 1 3 4\nint\n# 0 "<command-line>" 2\nx')
          == ["int", "x"])
    check("lexer: bare line markers are dropped", L('# 7\nint\n#line 5\n#line 5 "y.c"\nx')
          == ["int", "x"])
    check("lexer: a marker with an escaped name is dropped", L('# 1 "a\\"b.c" 1\nint')
          == ["int"])
    check("lexer: a marker followed by tokens is kept",
          L('# 1 "x.c" int y') == ["#", "1", '"x.c"', "int", "y"])
    check("lexer: #line followed by a number is kept",
          L('#line 5 "y.c" 2\nz') == ["#", "line", "5", '"y.c"', "2", "z"])
    check("lexer: # number followed by a name is kept", L('# 1 x') == ["#", "1", "x"])
    check("lexer: an indented # number is kept", L(' # 1') == ["#", "1"])
    check("lexer: white space is ignored", L("int*x;") == L("int * x ;"))
    check("lexer: white space inside a string counts", L('"a b"') != L('"a  b"'))
    check("lexer: a+++b is a ++ + b", L("a+++b") == ["a", "++", "+", "b"])
    check("lexer: the end of a #pragma line counts", L("#pragma a\nb") != L("#pragma a b"))
    check("lexer: the tokens of a #pragma line",
          L("#pragma a\nb") == ["#pragma", "a", "\n", "b"])
    check("lexer: line markers among text are dropped",
          L('# 1 "x.c" 2\nint\n#line 5 "y.c"\nx') == ["int", "x"])
    check("lexer: an escaped quote stays in its string", L(r'"a\"b" c') == [r'"a\"b"', "c"])
    check("lexer: a double quote as a character constant", L("'\"' c") == ["'\"'", "c"])
    check("lexer: prefixes and an identifier", L("u8\"x\" L'y' Lx") == ['u8"x"', "L'y'", "Lx"])
    check("lexer: digraphs",
          L("<::><%%>%:%:%:") == ["<:", ":>", "<%", "%>", "%:%:", "%:"])
    check("lexer: pp-numbers", L("1.5e+3f 0x1p-2 .5") == ["1.5e+3f", "0x1p-2", ".5"])
    check("lexer: tokens are lexed across lines", L("a\nb") == L("a b"))


# --------------------------------------------------------------------------------------------
# Which headers are swept.

def case_scan(c: Case) -> None:
    """The headers under the scanned directories, and the promised ones."""
    inc = c.tree("inc", {"good.h": "int good;\nint x = FROM_PREDEF;\n"})
    first = c.tree("first", {"own.h": "int own;\n"})
    empty = c.tree("empty", {})
    prom = c.file("prom", "good.h\n")

    st, out = sweep(standard(c, ["--dir", inc], "--predef"))
    check("scan: one --dir is scanned by default",
          st == 0 and kinds(out) == {"good.h": "same"} and "SWEEP: OK" in out, out)

    st, out = sweep(standard(c, ["--dir", empty], "--predef"))
    check("scan: an empty --dir leaves no header to sweep",
          st == 1 and "SWEEP: FAILED (no headers)" in out, out)

    st, out = sweep(standard(c, ["--dir", inc, "--glob", "*.nomatch"], "--predef"))
    check("scan: no file matching the patterns leaves no header to sweep",
          st == 1 and "SWEEP: FAILED (no headers)" in out, out)

    st, out = sweep(standard(c, ["--dir", first, "--dir", inc], "--predef"))
    check("scan: every --dir is scanned by default",
          st == 0 and kinds(out) == {"good.h": "same", "own.h": "same"}, out)

    st, out = sweep(standard(c, ["--dir", first, "--dir", inc, "--scan", inc], "--predef"))
    check("scan: --scan limits the headers swept",
          st == 0 and kinds(out) == {"good.h": "same"}, out)

    st, out = sweep(standard(c, ["--dir", inc, "--glob", "*.nomatch", "--promised", prom],
                             "--predef"))
    check("scan: a promised header is swept although no file matches",
          st == 0 and kinds(out) == {"good.h": "same"}, out)

    odd = c.tree("odd[x]", {"odd.h": "int odd;\n", "sys/x.h": "int x;\n"})
    st, out = sweep(standard(c, ["--dir", odd], "--predef"))
    check("scan: the name of a scanned directory is not a pattern",
          st == 0 and kinds(out) == {"odd.h": "same", "sys/x.h": "same"}, out)


# --------------------------------------------------------------------------------------------
# The results and how they are judged.

def case_promised_absent(c: Case) -> None:
    """A promised header that does not exist fails the run."""
    inc = c.tree("inc", {"good.h": "int good;\n"})
    prom = c.file("prom", "good.h\nmissing.h\n")
    st, out = sweep(standard(c, ["--dir", inc, "--promised", prom]))
    check("results: a promised header that is absent fails",
          st == 1 and "FAIL missing.h: promised, but absent" in out
          and "SWEEP: FAILED (1 headers)" in out, out)


def case_expected(c: Case) -> None:
    """The list of expected differences."""
    inc = c.tree("inc", {"good.h": "int good;\n",
                         "alter.h": "int alter;\n#fake subc-token changed\n#pragma pack(1)\n",
                         "err.h": "#error needs another header\n"})
    exp = c.file("exp", "alter.h\tfake\nmissing2.h\tnewer libc\n")
    st, out = sweep(standard(c, ["--dir", inc, "--expected", exp]))
    check("results: a listed difference passes, a listed absent header is noted",
          st == 0 and kinds(out) == {"alter.h": "different", "err.h": "skipped",
                                     "good.h": "same", "missing2.h": "absent"}
          and "note missing2.h: listed as an expected difference, but absent" in out
          and "same: 1, different: 1, skipped: 1, absent: 1, crashed: 0, "
              "reference timed out: 0" in out
          and "SWEEP: OK" in out, out)

    exp = c.file("exp2", "good.h\tstale\nerr.h\tstale\n")
    st, out = sweep(standard(c, ["--dir", inc, "--expected", exp]))
    check("results: a listed header that is same or skipped fails",
          st == 1 and "FAIL good.h: listed as an expected difference, but same" in out
          and "FAIL err.h: listed as an expected difference, but skipped: reference: " in out
          and "FAIL alter.h: different: token 3: reference: #pragma pack ( | "
              "subc: changed #pragma pack" in out
          and "SWEEP: FAILED (3 headers)" in out, out)


def case_subc_fails(c: Case) -> None:
    """subc failing where the reference succeeds, and subc killed by a signal."""
    inc = c.tree("inc", {"e.h": "int e;\n#fake subc-error\n",
                         "k.h": "int k;\n#fake subc-signal\n",
                         "kerr.h": "#fake subc-signal\n#error the reference fails too\n"})
    exp = c.file("exp", "k.h\tlisted, but still a crash\n")
    st, out = sweep(standard(c, ["--dir", inc, "--expected", exp]))
    check("results: subc failing alone is different",
          re.search(r"FAIL e\.h: different: subc: \S+/e\.h:2:2: error: a failure of the fake",
                    out) is not None, out)
    check("results: subc killed by a signal is crashed, even if listed or skipped",
          "FAIL k.h: crashed: subc: killed by signal 15" in out
          and "FAIL kerr.h: crashed: subc: killed by signal 15" in out
          and "crashed: 2," in out and st == 1, out)


def case_nested_missing(c: Case) -> None:
    """A header that includes a missing one is skipped, not absent."""
    inc = c.tree("inc", {"outer.h": "#include <gone.h>\n"})
    for mode in ("--predef", "--predef-from-subc"):
        st, out = sweep(standard(c, ["--dir", inc], mode))
        check(f"results: a missing header inside a header is skipped ({mode})",
              st == 0 and kinds(out) == {"outer.h": "skipped"}, out)


def case_absent_both_modes(c: Case) -> None:
    """An absent header is recognized although the two sides include it on different lines."""
    inc = c.tree("inc", {"good.h": "int good;\n"})
    exp = c.file("exp", "missing.h\tnewer libc\n")
    for mode in ("--predef", "--predef-from-cc", "--predef-from-subc"):
        for clang in (False, True):
            st, out = sweep(standard(c, ["--dir", inc, "--expected", exp], mode,
                                     cc=c.cc(clang=clang)))
            ref = "Clang's" if clang else "GCC's"
            check(f"results: an absent header in {ref} words is absent ({mode})",
                  st == 0 and kinds(out).get("missing.h") == "absent", out)


def case_absent_needs_subc(c: Case) -> None:
    """A header that the reference does not find is not absent if subc finds it and fails on an
    error inside it: subc must report the header missing too, at its own #include line."""
    inc = c.tree("inc", {"good.h": "int good;\n"})
    only_subc = c.tree("only-subc", {"x.h": "int x;\n#fake subc-error\n"})
    prom = c.file("prom", "x.h\n")
    for mode in ("--predef", "--predef-from-cc", "--predef-from-subc"):
        st, out = sweep(standard(c, ["--dir", inc, "--promised", prom, "--subc-arg=-isystem",
                                     "--subc-arg=" + only_subc], mode))
        check(f"results: subc failing on another file's error is not absent ({mode})",
              st == 1 and kinds(out).get("x.h") == "skipped"
              and "FAIL x.h: promised, but skipped" in out, out)


def case_keep_and_parallel(c: Case) -> None:
    """Two names that differ only in / against __, swept in parallel, keep their own results
    and their own kept outputs."""
    inc = c.tree("inc", {"sys/a.h": "int a;\n#fake subc-token one\n",
                         "sys__a.h": "int b;\n#fake subc-token two\n",
                         "ok.h": "int ok;\n"})
    keep = os.path.join(c.tmp, "keep")
    args = standard(c, ["--dir", inc, "--keep", keep])
    args[args.index("--jobs") + 1] = "4"
    st, out = sweep(args)
    check("parallel: names that differ only in / against __ keep their own results",
          st == 1 and "FAIL sys/a.h: different: token 3: reference: <end> | subc: one" in out
          and "FAIL sys__a.h: different: token 3: reference: <end> | subc: two" in out, out)

    def kept(name: str) -> str:
        path = os.path.join(keep, name)
        if not os.path.exists(path):
            return ""
        with open(path) as f:
            return f.read()

    names = sorted(os.listdir(keep)) if os.path.isdir(keep) else []
    check("keep: the outputs of each failing header are kept under their own names",
          names == ["1-sys__a.h.ref.err", "1-sys__a.h.ref.i", "1-sys__a.h.subc.err",
                    "1-sys__a.h.subc.i", "2-sys__a.h.ref.err", "2-sys__a.h.ref.i",
                    "2-sys__a.h.subc.err", "2-sys__a.h.subc.i"]
          and "one" in kept("1-sys__a.h.subc.i") and "two" in kept("2-sys__a.h.subc.i")
          and "int a" in kept("1-sys__a.h.ref.i") and "int b" in kept("2-sys__a.h.ref.i"),
          "\n".join(names))


# --------------------------------------------------------------------------------------------
# Where the macros come from.

def case_from_subc(c: Case) -> None:
    """--predef-from-subc: the reference gets the target's macros of subc and the constants
    only subc defines; subc gets neither the file nor -undef."""
    inc = c.tree("inc", {"t.h": "int t = FROM_TARGET + __subc__;\n"})
    st, out = sweep(standard(c, ["--dir", inc]))
    defines = c.log_lines("ref", "define")
    check("from subc: the header is same", st == 0 and kinds(out) == {"t.h": "same"}, out)
    check("from subc: the reference gets exactly the difference and the constants",
          sorted(defines) == ["FROM_TARGET 7", "__STDC_NO_ATOMICS__ 1", "__subc__ 1",
                              "__x86_64__ 1"], "\n".join(defines))
    runs = c.log_lines("subc", "argv")
    header_runs = [r for r in runs if "-dM" not in r.split()]
    check("from subc: subc is asked for its macros with and without -undef",
          sorted("-undef" in r.split() for r in runs if "-dM" in r.split())
          == [False, True, True], "\n".join(runs))
    check("from subc: subc preprocesses the header without the file and without -undef",
          len(header_runs) == 1 and "-undef" not in header_runs[0].split()
          and c.log_lines("subc", "define") == [], "\n".join(runs))


def case_subc_arg(c: Case) -> None:
    """--subc-arg reaches every run of subc."""
    inc = c.tree("inc", {"t.h": "int t;\n", "u.h": "int u;\n"})
    for mode in ("--predef", "--predef-from-cc", "--predef-from-subc"):
        if os.path.exists(c.log):
            os.remove(c.log)
        st, out = sweep(standard(c, ["--dir", inc, "--subc-arg=--target=x-linux-gnu",
                                     "--subc-arg=-DONE"], mode))
        runs = c.log_lines("subc", "argv")
        expected_runs = 5 if mode == "--predef-from-subc" else 3
        check(f"subc-arg: every run of subc gets the arguments ({mode})",
              st == 0 and len(runs) == expected_runs
              and all(r.split()[:2] == ["--target=x-linux-gnu", "-DONE"] for r in runs)
              and not any("x-linux-gnu" in r for r in c.log_lines("ref", "argv")),
              out + "\n".join(runs))


def case_explicit_undef(c: Case) -> None:
    """With macros given to both sides, subc is run with -undef."""
    inc = c.tree("inc", {"t.h": "int t = FROM_TARGET;\n"})
    # The macros of the file given to both sides in each mode.
    both = {"--predef": ["FROM_PREDEF 7"],
            "--predef-from-cc": ["FROM_TARGET 7", "__x86_64__ 1"]}
    for mode in ("--predef", "--predef-from-cc"):
        if os.path.exists(c.log):
            os.remove(c.log)
        st, out = sweep(standard(c, ["--dir", inc], mode))
        runs = c.log_lines("subc", "argv")
        check(f"explicit: subc is run with -undef ({mode})",
              len(runs) == 2 and all("-undef" in r.split() for r in runs), "\n".join(runs))
        defines = c.log_lines("ref", "define")
        check(f"explicit: the file of macros reaches both sides, the constants the reference "
              f"({mode})",
              st == 0 and kinds(out) == {"t.h": "same"}
              and sorted(defines) == sorted(both[mode] + ["__STDC_NO_ATOMICS__ 1"])
              and sorted(c.log_lines("subc", "define")) == both[mode],
              out + "\n".join(defines))


def case_atomics(c: Case) -> None:
    """A header that branches on __STDC_NO_ATOMICS__ is same because the constant reaches the
    reference, in every mode."""
    inc = c.tree("inc", {"atomics.h": ATOMICS_H})
    for mode in ("--predef", "--predef-from-cc", "--predef-from-subc"):
        st, out = sweep(standard(c, ["--dir", inc], mode))
        check(f"constants: a header testing __STDC_NO_ATOMICS__ is same ({mode})",
              st == 0 and kinds(out) == {"atomics.h": "same"}, out)


def case_constant_conflict(c: Case) -> None:
    """A predefined constant with different values on the two sides stops the run."""
    inc = c.tree("inc", {"t.h": "int t;\n"})
    cc = c.cc(std=STD_REF.replace("201112L", "201710L"))
    for mode in ("--predef", "--predef-from-subc"):
        st, out = sweep(standard(c, ["--dir", inc], mode, cc=cc))
        check(f"constants: different values stop the run ({mode})",
              st == 1 and "predefined macro __STDC_VERSION__ differs: subc: 201112L, "
                          "reference: 201710L" in out
              and "SWEEP: FAILED (predefined macros differ)" in out and "t.h" not in out, out)


def case_reference_constants_without_preinclude(c: Case) -> None:
    """The constants of the reference are read with -nostdinc, as the headers are preprocessed:
    a macro that only a pre-included file defines is not one of them, so it is given to the
    reference when subc defines it."""
    inc = c.tree("inc", {"iec.h": "#ifdef __STDC_IEC_559__\nint iec;\n#else\nint no_iec;\n"
                                  "#endif\n"})
    subc = c.subc(std=STD_SUBC + "#define __STDC_IEC_559__ 1\n")
    cc = c.cc(preinclude="#define __STDC_IEC_559__ 1\n")
    for mode in ("--predef", "--predef-from-cc", "--predef-from-subc"):
        st, out = sweep(standard(c, ["--dir", inc], mode, cc=cc, subc=subc))
        check(f"constants: a macro of a pre-included file is not a constant of the reference "
              f"({mode})", st == 0 and kinds(out) == {"iec.h": "same"}, out)


def command_failed(out: str, cmd: str, status: int, stderr: str) -> bool:
    """Tell whether out reports that the command cmd failed with an exit status and error
    output, and the failed run, without a Python traceback."""
    return (f"command failed with exit status {status}: {cmd}" in out and stderr in out
            and out.rstrip("\n").endswith("SWEEP: FAILED (command failed)")
            and "Traceback" not in out)


def case_macro_run_fails(c: Case) -> None:
    """A failing run that lists the macros of either side ends the run with a message."""
    inc = c.tree("inc", {"t.h": "int t;\n"})
    modes = ("--predef", "--predef-from-cc", "--predef-from-subc")
    subc = c.subc()
    for mode in modes:
        bad = c.failing_dm("bad-subc", shlex.quote(subc))
        st, out = sweep(standard(c, ["--dir", inc], mode, subc=bad))
        check(f"failure: subc failing to list its macros ends the run ({mode})",
              st == 1 and command_failed(out, bad, 3, "cannot list the macros"), out)
        bad = c.failing_dm("bad-cc", c.cc())
        st, out = sweep(standard(c, ["--dir", inc], mode, cc=bad))
        check(f"failure: the reference failing to list its macros ends the run ({mode})",
              st == 1 and command_failed(out, bad, 3, "cannot list the macros"), out)

    # The runs without -undef: the predefined macros of each side.
    bad = c.failing_dm("bad-subc", shlex.quote(subc), undef=False)
    st, out = sweep(standard(c, ["--dir", inc], "--predef-from-subc", subc=bad))
    check("failure: subc failing to list its target's macros ends the run",
          st == 1 and command_failed(out, bad, 3, "cannot list the macros"), out)
    bad = c.failing_dm("bad-cc", c.cc(), undef=False)
    st, out = sweep(standard(c, ["--dir", inc], "--predef-from-cc", cc=bad))
    check("failure: the reference failing to list its own macros ends the run",
          st == 1 and command_failed(out, bad, 3, "cannot list the macros"), out)


def case_missing_command(c: Case) -> None:
    """A reference or subc that does not exist ends the run with a message."""
    inc = c.tree("inc", {"t.h": "int t;\n"})
    missing = os.path.join(c.tmp, "no-such-program")
    for mode in ("--predef", "--predef-from-cc", "--predef-from-subc"):
        for side, args in (("subc", {"subc": missing}), ("the reference", {"cc": missing})):
            st, out = sweep(standard(c, ["--dir", inc], mode, **args))
            check(f"failure: {side} that does not exist ends the run ({mode})",
                  st == 1 and re.search(r"cannot run " + re.escape(missing) + " .*: .+", out)
                  is not None and out.rstrip("\n").endswith("SWEEP: FAILED (command failed)")
                  and "Traceback" not in out, out)

    # A reference that vanishes after its macros are listed.
    gone = c.failing_dm("vanishing-cc", c.cc(), vanish=True)
    st, out = sweep(standard(c, ["--dir", inc], cc=gone))
    check("failure: a reference that vanishes before a header ends the run",
          st == 1 and re.search(r"cannot run " + re.escape(gone) + " .*: .+", out) is not None
          and out.rstrip("\n").endswith("SWEEP: FAILED (command failed)")
          and "Traceback" not in out, out)


def case_macro_run_timeout(c: Case) -> None:
    """A run that lists macros and does not end in time ends the run with a message."""
    inc = c.tree("inc", {"t.h": "int t;\n"})
    subc = c.subc()
    for side, args in (("subc", {"subc": c.failing_dm("slow-subc", shlex.quote(subc),
                                                       hang=True)}),
                       ("the reference", {"cc": c.failing_dm("slow-cc", c.cc(), hang=True)})):
        slow = args.get("subc") or args["cc"]
        start = time.monotonic()
        st, out = sweep(standard(c, ["--dir", inc, "--timeout", "1"], **args))
        elapsed = time.monotonic() - start
        check(f"failure: {side} listing its macros too slowly ends the run",
              st == 1 and re.search(r"command timed out after 1 s: " + re.escape(slow) + " ",
                                    out) is not None
              and out.rstrip("\n").endswith("SWEEP: FAILED (command failed)")
              and "Traceback" not in out and elapsed < 30, f"{elapsed:.1f} s\n" + out)


def case_bad_cc(c: Case) -> None:
    """A --cc with unbalanced quotes is an error of the command line."""
    inc = c.tree("inc", {"t.h": "int t;\n"})
    st, out = sweep(standard(c, ["--dir", inc], cc="cc '-O2"))
    check("usage: --cc with unbalanced quotes is an error of the command line",
          st == 2 and re.search(r"error: --cc: .*quotation", out) is not None
          and "Traceback" not in out, out)


def case_bad_expected(c: Case) -> None:
    """A malformed list of expected differences ends the run like the other failures."""
    inc = c.tree("inc", {"t.h": "int t;\n"})
    exp = c.file("exp", "t.h without a reason\n")
    st, out = sweep(standard(c, ["--dir", inc, "--expected", exp]))
    check("failure: a malformed list of expected differences ends the run",
          st == 1 and f"{exp}:1: expected `name<TAB>reason`" in out
          and out.rstrip("\n").endswith("SWEEP: FAILED (bad list of expected differences)")
          and "Traceback" not in out, out)


def case_stop_early(c: Case) -> None:
    """A header run that cannot run its command stops the headers that are not running yet,
    also while the run of an earlier header goes on."""
    count = 100
    inc = c.tree("inc", {f"h{i:02}.h": f"int h{i};\n" for i in range(count)})
    # subc lists its macros once with --predef, then deletes itself.
    gone = c.failing_dm("vanishing-subc", shlex.quote(c.subc()), vanish=True)
    # The reference takes three seconds over the first header.
    slow = os.path.join(c.tmp, "slow-first-cc")
    with open(slow, "w") as f:
        f.write("#!/bin/sh\n"
                'for a in "$@"; do case "$a" in */0-ref.c) sleep 3;; esac; done\n'
                f'exec {c.cc()} "$@"\n')
    os.chmod(slow, os.stat(slow).st_mode | stat.S_IXUSR)
    args = standard(c, ["--dir", inc], "--predef", subc=gone, cc=slow)
    args[args.index("--jobs") + 1] = "2"
    st, out = sweep(args)
    header_runs = [r for r in c.log_lines("ref", "argv") if "-dM" not in r.split()]
    check("failure: a command that cannot be run stops the remaining headers",
          st == 1 and out.rstrip("\n").endswith("SWEEP: FAILED (command failed)")
          and len(header_runs) < 10, f"{len(header_runs)} of {count} headers run\n" + out)


CASES = [
    ("lexer", case_lexer),
    ("scan", case_scan),
    ("promised_absent", case_promised_absent),
    ("expected", case_expected),
    ("subc_fails", case_subc_fails),
    ("nested_missing", case_nested_missing),
    ("absent_both_modes", case_absent_both_modes),
    ("absent_needs_subc", case_absent_needs_subc),
    ("keep_and_parallel", case_keep_and_parallel),
    ("from_subc", case_from_subc),
    ("subc_arg", case_subc_arg),
    ("explicit_undef", case_explicit_undef),
    ("atomics", case_atomics),
    ("constant_conflict", case_constant_conflict),
    ("reference_constants", case_reference_constants_without_preinclude),
    ("macro_run_fails", case_macro_run_fails),
    ("missing_command", case_missing_command),
    ("macro_run_timeout", case_macro_run_timeout),
    ("bad_cc", case_bad_cc),
    ("bad_expected", case_bad_expected),
    ("stop_early", case_stop_early),
]


def main(argv: List[str]) -> int:
    """Run the cases whose names contain the pattern given, or all of them."""
    pattern = argv[0] if argv else ""
    for name, fn in CASES:
        if pattern not in name:
            continue
        if name == "lexer":
            fn()
            continue
        with tempfile.TemporaryDirectory(prefix="sweep-test-") as tmp:
            fn(Case(tmp))
    if FAILED:
        print(f"{len(FAILED)} checks failed")
        return 1
    print("all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
