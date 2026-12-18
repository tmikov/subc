#!/usr/bin/env python3
"""
fake_pp.py - a small preprocessor that stands in for the reference compiler and for subc in
the tests of utils/sweep-system-headers.py, so that they need no compiler.

Usage:
  fake_pp.py --fake-mode=ref|subc [--fake-std=FILE] [--fake-target=FILE] [--fake-log=FILE]
             [--fake-preinclude=FILE] [--fake-default-dir=DIR] [--fake-quote-dir=DIR]
             [--fake-clang] [--fake-no-search-list] <compiler options> <source>

Its own options:
  --fake-mode    which side it plays; only subc obeys the `#fake` directives;
  --fake-std     #define lines of the macros it always defines, also under -undef;
  --fake-target  #define lines of the macros it defines unless -undef is given;
  --fake-log     a file to which it appends its command line and each #define it processes;
  --fake-preinclude  #define lines of the macros it defines unless -nostdinc is given, as GCC
                 includes glibc's stdc-predef.h;
  --fake-default-dir  a directory it searches after the -isystem ones unless -nostdinc is
                 given, as a compiler searches its default directories;
  --fake-quote-dir  a directory that -v lists for `#include "..."` and that it searches, after
                 the directory of the including file, for `#include "..."` only;
  --fake-clang   report a missing header the way Clang does (the default is GCC's way);
  --fake-no-search-list  leave the search list out of what -v prints.

It understands -E, -dM, -undef, -nostdinc, -isystem DIR, -iquote DIR, -x LANG, -v and the
source file, and ignores the other options. -iquote adds a directory that is listed and searched
as the --fake-quote-dir ones are, before them. -v prints to stderr a line about the program and,
as GCC and Clang do, the -iquote and --fake-quote-dir directories after
`#include "..." search starts here:` and the directories searched for `#include <...>` between
`#include <...> search starts here:` and `End of search list.` It handles #include, #define
and #undef of object-like macros, #ifdef, #ifndef, #if, #else, #endif, #error and #pragma, and
replaces each identifier that names a macro by the macro's replacement, once. The operand of #if
is a number or a macro that expands to one, or a feature test with one operand (FEATURE_TESTS):
one that is defined as a function-like macro gives its replacement, one that is not is
built in and answers 1 for the reference and 0 for subc, which answers "no". A missing header
and #error end the run with status 1.

`#fake subc-error` makes subc fail with an error, `#fake subc-signal` makes subc kill itself
with a signal, and `#fake subc-token TEXT` makes subc print TEXT. The reference ignores them.
With -dM it prints the macros defined at the end of the input instead of the text.
"""

import os
import re
import shlex
import signal
import sys
from typing import Dict, List, Optional

IDENT_RE = re.compile(r"[A-Za-z_][0-9A-Za-z_]*")
DIRECTIVE_RE = re.compile(r"\s*#\s*([a-z_]+)\s*(.*)")
DEFINE_RE = re.compile(r"([A-Za-z_][0-9A-Za-z_]*)\s*(.*)")
# A feature test asked in #if, and the parameters that start the replacement of a function-like
# macro.
FEATURE_RE = re.compile(r"([A-Za-z_][0-9A-Za-z_]*)\s*\(\s*[A-Za-z_][0-9A-Za-z_]*\s*\)")
PARAMS_RE = re.compile(r"\([^)]*\)")

# The feature tests the fake has built in.
FEATURE_TESTS = ("__has_feature", "__has_extension", "__has_builtin", "__has_attribute",
                 "__has_cpp_attribute", "__has_c_attribute")


class Fail(Exception):
    """A preprocessing error: the message is printed and the run exits with status 1."""


class FakePP:
    """The state of one run: the options, the macros and the output."""

    def __init__(self, mode: str, quote_dirs: List[str], dirs: List[str], clang: bool,
                 log: Optional[str]):
        self.mode = mode
        self.quote_dirs = quote_dirs
        self.dirs = dirs
        self.clang = clang
        self.log_path = log
        self.macros: Dict[str, str] = {}
        self.out: List[str] = []

    def log(self, text: str) -> None:
        """Append one line to the log, if there is one."""
        if self.log_path:
            with open(self.log_path, "a") as f:
                f.write(f"{self.mode} {text}\n")

    def define_lines(self, path: str) -> None:
        """Define the macros of a file of #define lines, without logging them."""
        with open(path) as f:
            for line in f:
                m = DIRECTIVE_RE.match(line)
                if m and m.group(1) == "define":
                    d = DEFINE_RE.match(m.group(2))
                    self.macros[d.group(1)] = d.group(2).strip()

    def find(self, cur: str, line_no: int, operand: str) -> str:
        """Return the path of the header named by the operand of an #include in cur."""
        quoted = operand.startswith('"')
        name = operand[1:-1]
        candidates = []
        if quoted:
            if os.path.isabs(name):
                candidates.append(name)
            else:
                candidates.append(os.path.join(os.path.dirname(cur), name))
            candidates += [os.path.join(d, name) for d in self.quote_dirs]
        candidates += [os.path.join(d, name) for d in self.dirs]
        for c in candidates:
            if os.path.isfile(c):
                return c
        if self.clang:
            raise Fail(f"{cur}:{line_no}:10: fatal error: '{name}' file not found")
        raise Fail(f"{cur}:{line_no}:10: fatal error: {name}: No such file or directory")

    def expand(self, text: str) -> str:
        """Replace each identifier of text that names a macro by its replacement."""
        return IDENT_RE.sub(lambda m: self.macros.get(m.group(), m.group()), text)

    def evaluate(self, operand: str) -> bool:
        """Return the value of the operand of #if, as the docstring of the module says."""
        m = FEATURE_RE.fullmatch(operand)
        if m and m.group(1) in FEATURE_TESTS:
            if m.group(1) not in self.macros:
                return self.mode == "ref"
            operand = PARAMS_RE.sub("", self.macros[m.group(1)], count=1)
        return int(self.expand(operand).strip()) != 0

    def run_file(self, path: str) -> None:
        """Preprocess the file path, appending its text to the output."""
        self.out.append(f'# 1 "{path}"')
        with open(path) as f:
            lines = f.read().split("\n")
        # Each entry tells whether the enclosing group is being kept.
        conds: List[bool] = []
        for line_no, line in enumerate(lines, 1):
            active = all(conds)
            m = DIRECTIVE_RE.match(line)
            if not m:
                if active:
                    self.out.append(self.expand(line))
                continue
            word, rest = m.group(1), m.group(2).strip()
            if word in ("ifdef", "ifndef"):
                conds.append((rest in self.macros) == (word == "ifdef"))
            elif word == "if":
                conds.append(active and self.evaluate(rest))
            elif word == "else":
                conds[-1] = not conds[-1]
            elif word == "endif":
                conds.pop()
            elif not active:
                continue
            elif word == "include":
                self.run_file(self.find(path, line_no, rest))
                self.out.append(f'# {line_no + 1} "{path}"')
            elif word == "define":
                d = DEFINE_RE.match(rest)
                self.macros[d.group(1)] = d.group(2).strip()
                self.log(f"define: {d.group(1)} {d.group(2).strip()}")
            elif word == "undef":
                self.macros.pop(rest, None)
            elif word == "error":
                raise Fail(f"{path}:{line_no}:2: error: {rest}")
            elif word == "pragma":
                self.out.append(line)
            elif word == "fake" and self.mode == "subc":
                self.fake(path, line_no, rest)

    def fake(self, path: str, line_no: int, rest: str) -> None:
        """Obey a #fake directive."""
        op, _, text = rest.partition(" ")
        if op == "subc-error":
            raise Fail(f"{path}:{line_no}:2: error: a failure of the fake subc")
        if op == "subc-signal":
            sys.stdout.flush()
            os.kill(os.getpid(), signal.SIGTERM)
        if op == "subc-token":
            self.out.append(text)


def main(argv: List[str]) -> int:
    """Run the fake preprocessor and return its exit status."""
    mode = "ref"
    std: List[str] = []
    target: List[str] = []
    preinclude: List[str] = []
    default_dirs: List[str] = []
    quote_dirs: List[str] = []
    log = None
    clang = False
    search_list = True
    verbose = False
    undef = False
    nostdinc = False
    dump = False
    dirs: List[str] = []
    iquote_dirs: List[str] = []
    source = None
    i = 0
    while i < len(argv):
        a = argv[i]
        if a.startswith("--fake-mode="):
            mode = a.split("=", 1)[1]
        elif a.startswith("--fake-std="):
            std.append(a.split("=", 1)[1])
        elif a.startswith("--fake-target="):
            target.append(a.split("=", 1)[1])
        elif a.startswith("--fake-preinclude="):
            preinclude.append(a.split("=", 1)[1])
        elif a.startswith("--fake-default-dir="):
            default_dirs.append(a.split("=", 1)[1])
        elif a.startswith("--fake-quote-dir="):
            quote_dirs.append(a.split("=", 1)[1])
        elif a.startswith("--fake-log="):
            log = a.split("=", 1)[1]
        elif a == "--fake-clang":
            clang = True
        elif a == "--fake-no-search-list":
            search_list = False
        elif a == "-v":
            verbose = True
        elif a == "-undef":
            undef = True
        elif a == "-nostdinc":
            nostdinc = True
        elif a == "-dM":
            dump = True
        elif a in ("-isystem", "-iquote", "-x"):
            i += 1
            if a == "-isystem":
                dirs.append(argv[i])
            elif a == "-iquote":
                iquote_dirs.append(argv[i])
        elif not a.startswith("-"):
            source = a
        i += 1

    quote_dirs = iquote_dirs + quote_dirs
    pp = FakePP(mode, quote_dirs, dirs + ([] if nostdinc else default_dirs), clang, log)
    pp.log("argv: " + shlex.join(a for a in argv if not a.startswith("--fake-")))
    if verbose:
        print("fake_pp version 0", file=sys.stderr)
        if search_list:
            print('#include "..." search starts here:', file=sys.stderr)
            for d in quote_dirs:
                print(" " + d, file=sys.stderr)
            print("#include <...> search starts here:", file=sys.stderr)
            for d in pp.dirs:
                print(" " + d, file=sys.stderr)
            print("End of search list.", file=sys.stderr)
    for path in std + ([] if undef else target) + ([] if nostdinc else preinclude):
        pp.define_lines(path)
    try:
        pp.run_file(source)
    except Fail as e:
        sys.stdout.write("\n".join(pp.out) + "\n")
        print(e, file=sys.stderr)
        return 1
    if dump:
        for name in sorted(pp.macros):
            print(f"#define {name} {pp.macros[name]}".rstrip())
    else:
        sys.stdout.write("\n".join(pp.out) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
