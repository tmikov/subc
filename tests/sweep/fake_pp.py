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
with a signal, `#fake subc-sanitizer` makes subc report an error and exit with the status that
ASAN_OPTIONS gives, as a sanitizer does, and `#fake subc-token TEXT` makes subc print TEXT. The reference ignores them.
With -dM it prints the macros defined at the end of the input instead of the text.

Compiling, for the --parse mode of the script: with -fsyntax-only or -S it plays subc or a
reference compiler as the JSON file that the environment variable FAKE_PARSE names says. The
file has an object for each header, under an identifier that the header's text contains:
  asserts    the lines of subc's assertions, after their marker;
  objects    the lines of its bit-field objects;
  subc       {"stdout": TEXT, "stderr": TEXT, "status": N, "do": ACTION}, each optional: what it
             writes instead, its exit status, and what it does after stderr;
  ast        the declarations of Clang's AST. The place of a node with "at": WORD is that of WORD
             in the text, and `@WORD@` in a type is replaced by its FILE:LINE:COL;
  gcc, clang {STEP: ACTION, "refutes": [MESSAGE], "unknown": {WORD: ERROR}, "bits": {SYMBOL:
             [BIT] or null}}, each optional: what the compiler does at a step, the assertions it
             fails, the questions it answers with an error (those that contain WORD), and the
             bits that it sets in an object instead of the right ones (null: no such object).
The steps are `alone`, `assertions`, `objects`, `ast` and `questions`. An action is `reject` (an
error in the text, status 1), `assert` (the same, a failed assertion of the text's own), `fatal`
(a fatal error), `tool` (an error of no line of the text),
`late` (an error and then a failure of the compiler), `quiet` (status 1), `kill`, `hang`, `stray`
(an error in what is appended that is no failed assertion), `early` (status 0, without having
read the text) and `garbage` (status 0, and an output that is not what it should be).
A compiler is a Clang if its macros have __clang__, and is for macOS if they have __APPLE__. It
fails each assertion of 0 and those that are not for it: a GCC those with a mark of Clang, and one
that does not type enumeration constants as C23 those of that typing: a Clang does if its macros
have FAKE_C23, a GCC if they do not have FAKE_NO_C23. A Clang does not report the size of a
function type or of `void` if the last pragma on -Wpointer-arith or -Weverything ignores it. A GCC
rejects a typedef that declares _Float32 or _Float128. The environment variable FAKE_KEEP names a
directory for a copy of what is compiled, `FAMILY-STEP-IDENTIFIER.i`, and of the arguments of each
compilation, in the file `argv`.
"""

import json
import os
import re
import shlex
import signal
import sys
import time
from typing import Dict, List, Optional, Tuple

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
        if op == "subc-sanitizer":
            print(f"{path}:{line_no}:2: error: before the report", file=sys.stderr, flush=True)
            os._exit(int(os.environ.get("ASAN_OPTIONS", "exitcode=1").split("exitcode=")[-1]))
        if op == "subc-token":
            self.out.append(text)


# The two probes of how a Clang types enumeration constants.
ENUM_PROBE = "enum G { G0 = 0, G1 = 0x80000000 }"


def parse_config(text: str) -> Tuple[str, dict]:
    """Return the identifier and the object of FAKE_PARSE for the header in text."""
    with open(os.environ["FAKE_PARSE"]) as f:
        config = json.load(f)
    words = set(IDENT_RE.findall(text))
    return next(((k, v) for k, v in config.items() if k in words), ("", {}))


def keep(family: str, step: str, ident: str, text: str, argv: List[str]) -> None:
    """Keep a copy of what is compiled for a header and the arguments, if FAKE_KEEP says
    where."""
    directory = os.environ.get("FAKE_KEEP")
    if directory and ident:
        with open(os.path.join(directory, f"{family}-{step}-{ident}.i"), "w") as f:
            f.write(text)
        with open(os.path.join(directory, "argv"), "a") as f:
            f.write(f"{family} {step} {ident}: {shlex.join(argv)}\n")


def die(action: str) -> None:
    """Kill this process or sleep, if the action says so."""
    if action == "kill":
        os.kill(os.getpid(), signal.SIGKILL)
    if action == "hang":
        time.sleep(30)


def subc_parse(pp: "FakePP", argv: List[str]) -> int:
    """Play subc with -fsyntax-only on the preprocessed text of pp."""
    text = "\n".join(pp.out)
    ident, config = parse_config(text)
    keep("subc", "parse", ident, text, argv)
    own = config.get("subc", {})
    sys.stderr.write(own.get("stderr", ""))
    sys.stderr.flush()
    die(own.get("do", ""))
    out = []
    if "-Xsubc-layout-asserts" in argv:
        out += ['# 1 "subc-assertions"'] + config.get("asserts", [])
    if "-Xsubc-bit-field-objects" in argv:
        out += ['# 1 "subc-bit-fields"'] + config.get("objects", [])
    sys.stdout.write(own.get("stdout", "".join(line + "\n" for line in out)))
    return own.get("status", 0)


def place(node, text: str):
    """Return a node of the AST with its places filled in from the text."""
    if isinstance(node, list):
        return [place(n, text) for n in node]
    if isinstance(node, str):
        return re.sub(r"@(\w+)@", lambda m: "text:%d:%d" % line_col(text, m.group(1)), node)
    if not isinstance(node, dict):
        return node
    node = {k: place(v, text) for k, v in node.items()}
    if "at" in node:
        node["loc"] = {"offset": len(text[:text.index(node.pop("at"))].encode())}
    return node


def line_col(text: str, word: str) -> Tuple[int, int]:
    """Return the line and the column of a word of the text, both from 1."""
    before = text[:text.index(word)]
    return before.count("\n") + 1, len(before) - (before.rfind("\n") + 1) + 1


def reference_parse(macros: Dict[str, str], argv: List[str], source: str) -> int:
    """Play a reference compiler with -fsyntax-only or -S on the file source."""
    with open(source) as f:
        text = f.read()
    clang, apple = "__clang__" in macros, "__APPLE__" in macros
    family = "clang" if clang else "gcc"
    c23 = "FAKE_C23" in macros if clang else "FAKE_NO_C23" not in macros
    if ENUM_PROBE in text:
        if ("unsigned int: 1" in text) == c23:
            return 0
        print(f"{source}:2:16: error: static assertion failed", file=sys.stderr)
        return 1
    step = "ast" if "-ast-dump=json" in argv else "objects" if "-S" in argv else \
        "assertions" if '# 1 "subc-assertions"' in text else \
        "questions" if '# 1 "subc-questions"' in text else "alone"
    ident, config = parse_config(text)
    keep(family, step, ident, text, argv)
    own = config.get(family, {})
    action = own.get(step, "")
    die(action)
    errors = {"reject": ["/usr/dir/h.h:3:1: error: unknown type name 'oops'",
                         "/usr/dir/h.h:4:1: error: another"],
              "assert": ['/usr/dir/h.h:3:1: error: static assertion failed: "its own"'],
              "fatal": ["/usr/dir/h.h:3:1: fatal error: cannot go on"],
              "tool": [f"{family}: error: unable to execute command"],
              "late": ["/usr/dir/h.h:3:1: error: unknown type name 'oops'",
                       f"{family}: internal compiler error: Segmentation fault"],
              "stray": ["subc-assertions:1:1: error: attempt to use a poisoned name"]}
    if action in errors or action == "quiet":
        print("\n".join(errors.get(action, [])), file=sys.stderr)
        return 1
    if action == "early":
        return 0
    code = re.sub(r'"[^"]*"', "", text)
    if not clang and re.search(r"\btypedef \w+ (_Float32|_Float128)\b", code):
        print("/usr/dir/h.h:2:1: error: a keyword is redeclared", file=sys.stderr)
        return 1
    if step == "ast":
        nodes = place(config.get("ast", []), text)
        print("{" if action == "garbage" else
              json.dumps({"kind": "TranslationUnitDecl", "inner": nodes}))
    elif step == "objects":
        with open(argv[argv.index("-o") + 1], "w") as f:
            f.write(".long" if action == "garbage" else
                    assembly(text.split('# 1 "subc-bit-fields"')[1], own.get("bits", {}), apple))
    elif step in ("assertions", "questions"):
        file = f"subc-{step}"
        before, lines = text.split(f'# 1 "{file}"\n')
        said = re.findall(r'#pragma clang diagnostic (\w+) "-W(?:pointer-arith|everything)"',
                          before)
        return failed_lines(lines, file, own, clang, c23, said[-1:] == ["ignored"])
    return 0


def message_of(line: str) -> str:
    """Return the message of an assertion, or of a declaration that is one; "" if it has none."""
    m = re.search(r'"(.*)"|/\* (\w+ [^\s:]+)(?:: .*)? \*/', line)
    return (m.group(1) or m.group(2) or "") if m else ""


def failure(line: str, message: str) -> str:
    """Return what a compiler says of an assertion that fails, or of a declaration whose type
    conflicts with the one before it."""
    return f"conflicting types for '{message.split()[-1]}'" if line.startswith("extern ") else \
        f"static assertion failed: {message}"


def failed_lines(lines: str, file: str, own: dict, clang: bool, c23: bool, quiet: bool) -> int:
    """Report the assertions of lines, the end of the text, that the compiler fails; if quiet,
    without the errors that are warnings of -Wpointer-arith. Return its exit status."""
    status = 0
    others = (() if clang else ("clang: ", "clang23: ")) + (() if c23 else ("c23: ", "clang23: "))
    for n, line in enumerate(lines.splitlines(), 1):
        message = message_of(line)
        errors = [e for word, e in own.get("unknown", {}).items() if word in line
                  and not (quiet and re.search("a (function|void) type", e))]
        if "_Static_assert(0," in line or message in own.get("refutes", []) or \
                message.startswith(others):
            errors.append(failure(line, message))
        for e in errors:
            print(f"{file}:{n}:16: error: {e}", file=sys.stderr)
            status = 1
    return status


def assembly(lines: str, bits: Dict[str, Optional[List[int]]], apple: bool) -> str:
    """Return the assembler output of subc's objects: each has 16 bytes, with the bits set that
    the comment of its group says, or those of bits."""
    out = ["\t.data"]
    for line in lines.strip().splitlines():
        symbol = re.search(r"subc_(?:ones|bit)_\w+", line).group()
        m = re.search(r"/\* (\d+) (\d+) ", line)
        if m:
            offset, width = int(m.group(1)), int(m.group(2))
            right = list(range(offset, offset + width))
        else:
            right = [offset + int(symbol.rsplit("_", 1)[1])]
        found = bits.get(symbol, right)
        if found is None:
            continue
        value = sum(1 << b for b in found).to_bytes(16, "little")
        out += [("_" if apple else "") + symbol + ":"] + [f"\t.byte\t{b}" for b in value]
    return "\n".join(out) + "\n"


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
        elif a in ("-isystem", "-iquote", "-x", "-o", "-Xclang"):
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
    compiling = "-fsyntax-only" in argv or "-S" in argv
    if compiling and mode == "ref":
        return reference_parse(pp.macros, argv, source)
    try:
        pp.run_file(source)
    except Fail as e:
        sys.stdout.write("\n".join(pp.out) + "\n")
        print(e, file=sys.stderr)
        return 1
    if compiling:
        return subc_parse(pp, argv)
    if dump:
        for name in sorted(pp.macros):
            print(f"#define {name} {pp.macros[name]}".rstrip())
    else:
        sys.stdout.write("\n".join(pp.out) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
