#!/usr/bin/env python3
"""
sweep-system-headers.py - compare subc's preprocessor with a reference compiler on the
system headers of this machine.

Each header is included alone in a file of its own, which the reference compiler and subc
preprocess with the same macros and the same directories; the two outputs are compared as
lists of preprocessing tokens.

Usage:
  sweep-system-headers.py --subc PATH [--subc-arg ARG ...] --cc COMMAND
      (--native | (--predef FILE | --predef-from-cc | --predef-from-subc) --dir DIR ...)
      [--scan DIR ...] [--glob PATTERN ...] [--exclude PATTERN ...]
      [--promised FILE] [--expected FILE] [--jobs N] [--keep DIR] [-v]
      [--parse [--parse-cc COMMAND ...] [--rejected FILE] [--write-rejected FILE]
               [--refused FILE] [--write-refused FILE] [--differing FILE] [--partial]]

subc run natively:
  --native            subc preprocesses each header with its own macros and its own
                      directories, as `subc <subc args> -E <file>`. The directories are the
                      ones that `subc <subc args> -E -v` lists for an empty file; the reference
                      gets the ones for `#include <...>` as -isystem and the ones for
                      `#include "..."` only as -iquote, each in the same order, and the macros
                      as with --predef-from-subc. --dir, --predef and --predef-from-cc are not
                      allowed.

The macros:
  --predef FILE       the #define lines of FILE are given to both sides, and subc is run with
                      -undef, so that it has none of its target's macros;
  --predef-from-cc    the same with the reference's own predefined macros, less the ones that
                      name the compiler (see EXCLUDED_MACROS);
  --predef-from-subc  the predefined macros of subc's target (what `subc -E -dM` lists and
                      `subc -E -dM -undef` does not) are given to the reference; subc is run
                      as it is, without -undef and without the file.
The reference preprocesses the headers with -undef and -nostdinc, and subc, unless --native is
given, with -nostdinc, so that neither searches its default directories. In every mode the
macros that subc keeps under -undef and the reference does not define under -undef and
-nostdinc (none today) are given to the reference too, in a file it includes before
the predefined macros; a macro that both define there with different values stops the run.
Before both, the reference includes a file that makes it answer 0 where subc answers "no": it
undefines each feature test of FEATURE_TESTS and defines it as a function-like macro that
expands to 0. A file of --predef that defines one of them comes after it and reaches both sides,
which then answer what the file says. Each --subc-arg (`--subc-arg=--target=aarch64-linux-gnu`)
is added to every run of subc.

Each header ends in one result:
  crashed    subc is killed by a signal or times out, or ends with a status that it does not use,
             that of a sanitizer's report too, whatever the reference did;
  timeout    the reference times out;
  same       both sides exit 0 and their tokens are equal;
  different  both exit 0 with different tokens, or the reference exits 0 and subc does not;
  skipped    the reference does not exit 0;
  absent     neither side finds the header.

The headers swept are the files under each --scan directory (by default every --dir, or with
--native every directory subc lists for `#include <...>`) that match a --glob pattern, and the
promised and expected headers. A component of a pattern that is exactly `**` is recursive:
`sys/**/*.h` matches `sys/a.h` and `sys/x/a.h`; inside another component, as in `**.h`, the
stars are ordinary ones. A file that matches an --exclude pattern, in the same syntax and also
relative to the scanned directory, is left out, unless it is promised or expected.
The run fails when there is no header to sweep, on a crashed or timeout header, on a promised
header that is not same, on a different header that is not in the list of expected
differences, and on a listed header that is same or skipped. A command that cannot be run, a
run that lists macros or directories and fails or does not end in time, and a -v output of
subc without the search list stop the run, without running the headers that have not started
yet.

The parser (utils/sweep_parse.py says how a header is checked and what its results are):
  --parse             subc parses each header that is `same`, too, and the reference compilers
                      check the layouts, the bit-fields and the enumeration constants that it
                      gives it, and that nothing is left out;
  --parse-cc COMMAND  a reference compiler of --parse. A Linux target needs GCC and Clang, a macOS
                      one Clang; the one of --cc is used for its family if no --parse-cc is of
                      that family. Each must be for subc's target;
  --rejected FILE     the headers that a reference rejects, one per line:
                      TARGET<TAB>COMPILER<TAB>HEADER<TAB>REASON, COMPILER with its version, as in
                      `gcc 13.3.0`. The lines of other targets and compilers do not count;
                      the headers of those that do are swept, whatever the patterns. The reason
                      is the first error; its line and its column do not count. The line with `*`
                      as the header has the totals of the run that wrote the file, for all the
                      compilers of it, as in `gcc 13.3.0 + clang 18.1.3`. A line of a run without
                      --native lacks the numbers of the reference's own readings; they are not
                      judged then;
  --write-rejected FILE  write the rejections and the totals of this run to FILE, in the place of
                      the lines of its target and compilers, unless anything else failed. The
                      lines of headers that this run did not sweep stay, unless the header is
                      gone;
  --refused FILE      the headers that subc refuses for a form of GNU C that it does not support
                      yet (`'asm' is not supported yet`), one per line:
                      TARGET<TAB>HEADER<TAB>REASON. The headers of subc's target are swept,
                      whatever the patterns. The reason is subc's first error; its line and its
                      column do not count. A header with an error of another kind is never known;
  --write-refused FILE  write the refusals of this run to FILE, as --write-rejected does the
                      rejections. A header that is refused for the first time takes its assertions
                      from the totals: give --write-rejected too then;
  --differing FILE    the assertions of subc that are known to fail after what the reference makes
                      of a header by itself, one per line: TARGET<TAB>ASSERTION<TAB>REASON, the
                      assertion as this script names it (`sizeof struct S`). Only a run with
                      --native has that check; a --subc-arg that changes the C library (--sysroot)
                      needs its like in --cc;
  --partial           the run is of some of the headers by intent (a --glob or a --scan of a few):
                      its totals are neither judged nor written, and a known difference may be
                      missing.
After the summary, one more line has the numbers of headers by result, of assertions and of
bit-fields; assertions that are for none of the compilers are apart. With -v the members that
nothing can name, and so no assertion, are listed. The run fails also on a header that a reference
rejects and that is promised, not recorded or recorded for another reason, on one recorded that is
not rejected, on a header that subc refuses and that is not recorded or recorded for another reason,
on one recorded that is not refused, on an assertion that fails after the reference's own reading
and is not recorded, on one recorded that fails in no header, on every other result but `clean` and
`disagreement`, and if no header is clean or there was no assertion. With --rejected it fails if
there are fewer clean headers, assertions or bit-fields than recorded, or more disagreements or
members that nothing can name, or if no totals are recorded for its target and compilers; with
--native also if fewer assertions were checked after the reference's own readings, or more left out
as what they are about is not there. A difference the other way is a note.

It needs Python 3.8 or later.
"""

import argparse
import glob
import os
import re
import shlex
import subprocess
import sys
import tempfile
import threading
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from typing import Dict, List, Optional, Tuple

sys.dont_write_bytecode = True
# For the tests, which load this file as a module, and for the worker processes of --parse.
sys.path.append(os.path.dirname(os.path.abspath(__file__)))

from subc_status import abnormal_end, set_sanitizer_status

# The headers of the C library and of the kernel: the files at the top of a directory and
# everything under the directories that they install. Other packages' directories are left out.
DEFAULT_GLOBS = ["*.h"] + [f"{d}/**/*.h" for d in ("sys", "bits", "gnu", "net", "netinet", "arpa",
                                                  "linux", "asm", "asm-generic")]

# The feature tests that the reference is told to answer 0 to: the ones that subc answers "no"
# to, and the ones for attributes that the reference has and subc does not.
FEATURE_TESTS = ("__has_feature", "__has_extension", "__has_builtin", "__has_attribute",
                 "__has_cpp_attribute", "__has_c_attribute")

# Macros of the reference compiler that are not given to both sides: the ones that name the
# compiler, the ones each side defines itself, and the 128-bit integer type subc lacks.
EXCLUDED_MACROS = {"__GNUC__", "__GNUC_MINOR__", "__GNUC_PATCHLEVEL__", "__GNUC_STDC_INLINE__",
                   "__VERSION__", "__llvm__", "linux", "unix", "_STDC_PREDEF_H",
                   "__SIZEOF_INT128__"}
EXCLUDED_MACRO_PREFIXES = ("__clang", "__STDC", "__GXX", "__GNUC_")

# The token that ends the tokens of a #pragma line. No other token contains a new-line.
END_OF_PRAGMA = "\n"

# Seconds one side may take to preprocess one header or to list its macros. The hidden option
# --timeout changes it, for the tests.
TIMEOUT = 120

# --------------------------------------------------------------------------------------------
# The lexer of preprocessed text.

PUNCTUATORS = [
    "%:%:", "...", "<<=", ">>=",
    "->", "++", "--", "<<", ">>", "<=", ">=", "==", "!=", "&&", "||", "*=", "/=", "%=", "+=",
    "-=", "&=", "^=", "|=", "##", "<:", ":>", "<%", "%>", "%:",
    "[", "]", "(", ")", "{", "}", ".", "&", "*", "+", "-", "~", "!", "/", "%", "<", ">", "^",
    "|", "?", ":", ";", "=", ",", "#",
]

# A constituent of identifiers and pp-numbers that is not an ASCII letter, digit, `_` or `$`: a
# universal character name, spelled as written, or any character outside ASCII (a byte that is
# not UTF-8 arrives as a surrogate escape, which is outside ASCII too).
_EXTENDED = r"(?:\\u[0-9A-Fa-f]{4}|\\U[0-9A-Fa-f]{8}|[^\x00-\x7f])"

TOKEN_RE = re.compile(
    r"""
      (?P<ws>[ \t\n\v\f\r]+)
    | (?P<lit>(?:u8|u|U|L)?"(?:\\.|[^"\\\n])*"|(?:u|U|L)?'(?:\\.|[^'\\\n])*')
    | (?P<num>\.?[0-9](?:[eEpP][+-]|[0-9A-Za-z_.$]|""" + _EXTENDED + r""")*)
    | (?P<ident>(?:[A-Za-z_$]|""" + _EXTENDED + r""")(?:[0-9A-Za-z_$]|""" + _EXTENDED + r""")*)
    | (?P<punct>""" + "|".join(re.escape(p) for p in PUNCTUATORS) + r""")
    | (?P<other>.)
    """,
    re.VERBOSE | re.DOTALL)

# A whole line that is a line marker: `#` in the first column, a number, an optional file name
# and optional flag numbers, or `#line`, a number and an optional file name.
_MARKER_NAME = r'"(?:\\.|[^"\\])*"'
LINE_MARKER_RE = re.compile(
    r"#[ \t]*(?:[0-9]+(?:[ \t]+" + _MARKER_NAME + r"(?:[ \t]+[0-9]+)*)?"
    r"|line[ \t]+[0-9]+(?:[ \t]+" + _MARKER_NAME + r")?)[ \t]*")
PRAGMA_RE = re.compile(r"#\s*pragma\b")


def lex_text(text: str, tokens: List[str]) -> None:
    """Append the preprocessing tokens of text to tokens, dropping white space."""
    for m in TOKEN_RE.finditer(text):
        if m.lastgroup != "ws":
            tokens.append(m.group())


def lex_preprocessed(text: str) -> List[str]:
    """Return the preprocessing tokens of the output of a preprocessor.

    Line markers are dropped. A #pragma line gives the token "#pragma", the tokens of the rest
    of the line and END_OF_PRAGMA. Everything else is lexed across lines."""
    tokens: List[str] = []
    pending: List[str] = []
    for line in text.split("\n"):
        if LINE_MARKER_RE.fullmatch(line):
            continue
        m = PRAGMA_RE.match(line)
        if m:
            lex_text("\n".join(pending), tokens)
            pending = []
            tokens.append("#pragma")
            lex_text(line[m.end():], tokens)
            tokens.append(END_OF_PRAGMA)
            continue
        pending.append(line)
    lex_text("\n".join(pending), tokens)
    return tokens


def show_tokens(tokens: List[str]) -> str:
    """Return a few tokens as one line of text for a report."""
    if not tokens:
        return "<end>"
    return " ".join("<end-of-pragma>" if t == END_OF_PRAGMA else t for t in tokens)


def first_difference(ref: List[str], subc: List[str]) -> str:
    """Describe the first place where two token lists differ."""
    i = 0
    while i < len(ref) and i < len(subc) and ref[i] == subc[i]:
        i += 1
    return f"token {i}: reference: {show_tokens(ref[i:i + 3])} | subc: {show_tokens(subc[i:i + 3])}"


# --------------------------------------------------------------------------------------------
# The two command lines.

# The options with which subc parses a header for --parse: without warnings, as the references, and
# with all its errors.
PARSE_ACTION = ("-fsyntax-only", "-w", "-ferror-limit=0", "-Xsubc-layout-asserts",
                "-Xsubc-bit-field-objects")


def subc_base(args) -> List[str]:
    """Return subc and the arguments given to every run of it."""
    return [args.subc] + args.subc_arg


def reference_command(args, source: str) -> List[str]:
    """Return the command line with which the reference compiler preprocesses source."""
    cmd = args.cc_cmd + ["-std=gnu11", "-undef", "-nostdinc", "-E"]
    for d in args.quote_dirs:
        cmd += ["-iquote", d]
    for d in args.dir:
        cmd += ["-isystem", d]
    return cmd + [source]


def subc_command(args, source: str, action: Tuple[str, ...] = ("-E",)) -> List[str]:
    """Return the command line with which subc preprocesses source, or does what the options
    action say. Like the reference, it searches only the directories given, not its default
    ones, unless it runs natively."""
    if args.native:
        return subc_base(args) + [*action, source]
    cmd = subc_base(args) + [*action, "-nostdinc"]
    if not args.predef_from_subc:
        cmd.append("-undef")
    for d in args.dir:
        cmd += ["-isystem", d]
    return cmd + [source]


# --------------------------------------------------------------------------------------------
# The inputs.

class SweepError(Exception):
    """A failure that stops the run: the message is printed, then the SWEEP: FAILED line with
    the reason."""

    def __init__(self, message: str, reason: str):
        super().__init__(message)
        self.reason = reason


def run_command(cmd: List[str], **kwargs) -> subprocess.CompletedProcess:
    """Run cmd with subprocess.run, its output captured as text. The run stops if cmd cannot be
    run."""
    try:
        return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
                              **kwargs)
    except OSError as e:
        raise SweepError(f"cannot run {shlex.join(cmd)}: {e.strerror or e}", "command failed")


# A line printed by -dM: the name, the parameters of a function-like macro and the replacement.
DEFINE_RE = re.compile(r"#define\s+([A-Za-z_][0-9A-Za-z_]*)(\([^)]*\))?\s*(.*)")


def run_listing(cmd: List[str], timeout: float) -> subprocess.CompletedProcess:
    """Run a command that lists macros or directories and return what it did. The run stops if
    the command fails or takes longer than timeout seconds."""
    try:
        p = run_command(cmd, timeout=timeout)
    except subprocess.TimeoutExpired:
        raise SweepError(f"command timed out after {timeout:g} s: {shlex.join(cmd)}",
                         "command failed")
    if p.returncode != 0:
        if p.returncode < 0:
            how = f"command killed by signal {-p.returncode}"
        else:
            how = f"command failed with exit status {p.returncode}"
        raise SweepError(f"{how}: {shlex.join(cmd)}" + ("\n" + p.stderr.rstrip("\n")
                                                         if p.stderr.strip() else ""),
                         "command failed")
    return p


def macro_lines(cmd: List[str], timeout: float) -> List[str]:
    """Run a command that lists macros with -dM and return its #define lines. The run stops if
    the command fails or takes longer than timeout seconds."""
    return [line for line in run_listing(cmd, timeout).stdout.splitlines()
            if DEFINE_RE.match(line)]


# The lines of -v after which subc, as GCC and Clang, lists the directories searched for
# `#include "..."` only and those searched for `#include <...>` too, one per line, and the line
# that ends the list. The first block may be missing.
QUOTE_LIST_START = '#include "..." search starts here:'
SEARCH_LIST_START = "#include <...> search starts here:"
SEARCH_LIST_END = "End of search list."


def search_list(args, empty: str) -> Tuple[List[str], List[str]]:
    """Return the directories that subc searches for `#include "..."` only and those that it
    searches for `#include <...>`, each in order, as its -v prints them for the empty file
    empty. The run stops if the output has no search list."""
    cmd = subc_base(args) + ["-E", "-v", empty]
    lines = run_listing(cmd, args.timeout).stderr.splitlines()
    if SEARCH_LIST_START in lines:
        start = lines.index(SEARCH_LIST_START) + 1
        if SEARCH_LIST_END in lines[start:]:
            # Each directory follows one space; the rest of the line is the path, whatever its
            # characters.
            angle = [line[1:] for line in lines[start:lines.index(SEARCH_LIST_END, start)]]
            quote: List[str] = []
            if QUOTE_LIST_START in lines[:start]:
                quote_start = lines.index(QUOTE_LIST_START) + 1
                quote = [line[1:] for line in lines[quote_start:start - 1]]
            return quote, angle
    raise SweepError(f"no search list in the output of {shlex.join(cmd)}", "no search list")


def parse_define(line: str) -> Tuple[str, str]:
    """Return the name of a #define line and its definition: the parameters, if any, and the
    replacement with each run of white space made one space."""
    m = DEFINE_RE.match(line)
    return m.group(1), (m.group(2) or "") + " ".join(m.group(3).split())


def write_lines(path: str, lines: List[str]) -> None:
    """Write lines to the file path."""
    with open(path, "w") as f:
        f.write("".join(line + "\n" for line in lines))


def make_predef_from_cc(args, path: str) -> None:
    """Write to path the predefined macros of the reference compiler, less the excluded ones."""
    lines = []
    for line in macro_lines(args.cc_cmd + ["-dM", "-E", "-x", "c", "/dev/null"], args.timeout):
        name = parse_define(line)[0]
        if name in EXCLUDED_MACROS or name.startswith(EXCLUDED_MACRO_PREFIXES):
            continue
        lines.append(line)
    write_lines(path, lines)


def make_predef_from_subc(args, empty: str, path: str) -> None:
    """Write to path the predefined macros of subc's target: the lines that subc lists for the
    empty file empty without -undef and not with it."""
    bare = set(macro_lines(subc_base(args) + ["-E", "-dM", "-undef", empty], args.timeout))
    write_lines(path, [line for line in macro_lines(subc_base(args) + ["-E", "-dM", empty],
                                                    args.timeout)
                       if line not in bare])


def make_constants(args, empty: str, path: str) -> List[str]:
    """Write to path the macros that subc defines under -undef and the reference does not, as
    both list them for the empty file empty. Return a description of each macro that both
    define with different values."""
    ref = dict(parse_define(line) for line in macro_lines(
        args.cc_cmd + ["-std=gnu11", "-undef", "-nostdinc", "-dM", "-E", empty], args.timeout))
    lines = []
    conflicts = []
    for line in macro_lines(subc_base(args) + ["-E", "-dM", "-undef", empty], args.timeout):
        name, definition = parse_define(line)
        if name not in ref:
            lines.append(line)
        elif ref[name] != definition:
            conflicts.append(f"predefined macro {name} differs: subc: {definition}, "
                             f"reference: {ref[name]}")
    write_lines(path, lines)
    return conflicts


def make_no_features(path: str) -> None:
    """Write to path the lines that make the reference answer 0 to each of FEATURE_TESTS."""
    lines = []
    for name in FEATURE_TESTS:
        lines += [f"#undef {name}", f"#define {name}(x) 0"]
    write_lines(path, lines)


def read_list(path: str) -> List[str]:
    """Return the lines of a list file without comments, blank lines and edge white space."""
    result = []
    with open(path) as f:
        for line in f:
            line = line.split("#", 1)[0].strip()
            if line:
                result.append(line)
    return result


def read_expected(path: str) -> Dict[str, str]:
    """Return the expected differences of a file of `name<TAB>reason` lines. The run stops on a
    line of another form."""
    result = {}
    with open(path) as f:
        for n, line in enumerate(f, 1):
            line = line.rstrip("\n")
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            name, sep, reason = line.partition("\t")
            if not sep or not reason.strip():
                raise SweepError(f"{path}:{n}: expected `name<TAB>reason`",
                                 "bad list of expected differences")
            result[name.strip()] = reason.strip()
    return result


def expand_pattern(d: str, pattern: str) -> List[str]:
    """Return the paths under the directory d that match pattern, as glob.glob() does with
    recursive=True: a component that is exactly ** is recursive, and ** inside another
    component is an ordinary *. Unlike glob, ** does not descend into a directory that is a
    symbolic link: one that points to an ancestor would make the expansion endless. A final **
    matches the files at any depth below as well, and so does glob; hidden files are left out."""
    parts = pattern.split("/")
    if "**" not in parts:
        return glob.glob(os.path.join(glob.escape(d), pattern))
    split = parts.index("**")
    head = "/".join(parts[:split])
    tail = "/".join(parts[split + 1:])
    # A trailing slash, as in `sys/**/`, leaves a final empty component: only directories match.
    final = split == len(parts) - 1
    bases = glob.glob(os.path.join(glob.escape(d), head)) if head else [d]
    paths = []
    for base in bases:
        if not os.path.isdir(base):
            continue
        # ** matches the base itself and every directory under it, as glob's does; os.walk()
        # does not follow symbolic links to directories. Hidden directories are left out, as
        # glob leaves them out.
        for root, subdirs, files in os.walk(base):
            subdirs[:] = [s for s in subdirs if not s.startswith(".")]
            paths.extend(expand_pattern(root, tail) if tail else [root])
            if final:
                # A final ** also matches every file below, but not a hidden one.
                paths.extend(os.path.join(root, f) for f in files if not f.startswith("."))
    return paths


def scanned_names(scan_dirs: List[str], patterns: List[str],
                  excludes: Optional[List[str]] = None) -> List[str]:
    """Return the names, relative to each scanned directory, of the files matching patterns and
    no pattern of excludes."""
    names = []
    for d in scan_dirs:
        prefix = os.path.join(d, "")
        excluded = set()
        for p in excludes or []:
            excluded.update(expand_pattern(d, p))
        for p in patterns:
            for path in expand_pattern(d, p):
                if path.startswith(prefix) and os.path.isfile(path) and path not in excluded:
                    names.append(path[len(prefix):])
    return names


# --------------------------------------------------------------------------------------------
# Running one header.

@dataclass
class Side:
    """What one preprocessor did with one input."""
    status: int
    stdout: str
    stderr: str
    timed_out: bool = False

    def crashed(self) -> bool:
        """Tell whether the preprocessor was killed by a signal or timed out."""
        return self.timed_out or self.status < 0


@dataclass
class Result:
    """The result of one header."""
    name: str
    kind: str = ""
    ref: Optional[Side] = None
    subc: Optional[Side] = None
    detail: str = ""
    failure: str = ""


def run_side(cmd: List[str], timeout: float) -> Side:
    """Run one preprocessor, for at most timeout seconds, and capture what it did."""
    try:
        p = run_command(cmd, errors="surrogateescape", timeout=timeout)
        return Side(p.returncode, p.stdout, p.stderr)
    except subprocess.TimeoutExpired:
        return Side(-1, "", f"timed out after {timeout:g} s\n", timed_out=True)


def describe_failure(side: Side) -> str:
    """Return a description of how a preprocessor that did not exit 0 failed: the first line
    of its error output that reports an error, or how it ended if that says more."""
    if side.timed_out:
        return "timed out"
    if side.status < 0:
        return f"killed by signal {-side.status}"
    lines = side.stderr.splitlines()
    for line in lines:
        if "error" in line:
            return line.strip()
    return lines[0].strip() if lines else f"exit status {side.status}"


@dataclass
class Inputs:
    """The files of macros that each side's generated file includes before the header."""
    ref: List[str]
    subc: List[str]


def write_source(path: str, includes: List[str], name: str) -> int:
    """Write the generated file path, which includes the files includes and then the header
    name. Return the number of the line that includes the header."""
    lines = [f'#include "{f}"' for f in includes] + [f"#include <{name}>"]
    write_lines(path, lines)
    return len(lines)


def is_not_found(source: str, line: int, name: str, stderr: str) -> bool:
    """Tell whether a preprocessor's error output says that the generated file source could
    not find the header name: the error must be reported at the line of source that includes
    the header, line, not at an #include inside a header."""
    prefix = f"{source}:{line}:"
    for text in stderr.splitlines():
        if text.startswith(prefix) and (f"{name}: No such file" in text
                                        or f"'{name}' file not found" in text):
            return True
    return False


def subc_source_path(work: str, index: int) -> str:
    """Return the path of the file with which subc includes the header number index."""
    return os.path.join(work, f"{index}-subc.c")


def sweep_one(args, work: str, inputs: Inputs, index: int, name: str) -> Result:
    """Preprocess the files that include name with both sides, and classify the result. The
    files are named after index, the position of the name in the sorted list, so that no two
    names share a file."""
    ref_source = os.path.join(work, f"{index}-ref.c")
    subc_source = subc_source_path(work, index)
    ref_line = write_source(ref_source, inputs.ref, name)
    subc_line = write_source(subc_source, inputs.subc, name)
    r = Result(name)
    r.ref = run_side(reference_command(args, ref_source), args.timeout)
    r.subc = run_side(subc_command(args, subc_source), args.timeout)
    if r.subc.crashed():
        r.kind = "crashed"
        r.detail = "subc: " + describe_failure(r.subc)
    elif abnormal_end(r.subc.status):
        r.kind = "crashed"
        r.detail = f"subc: {abnormal_end(r.subc.status)}"
    elif r.ref.timed_out:
        r.kind = "timeout"
        r.detail = "reference: timed out"
    elif r.ref.status != 0:
        if (is_not_found(ref_source, ref_line, name, r.ref.stderr)
                and is_not_found(subc_source, subc_line, name, r.subc.stderr)):
            r.kind = "absent"
        else:
            r.kind = "skipped"
        r.detail = "reference: " + describe_failure(r.ref)
    elif r.subc.status != 0:
        r.kind = "different"
        r.detail = "subc: " + describe_failure(r.subc)
    else:
        ref_tokens = lex_preprocessed(r.ref.stdout)
        subc_tokens = lex_preprocessed(r.subc.stdout)
        if ref_tokens == subc_tokens:
            r.kind = "same"
        else:
            r.kind = "different"
            r.detail = first_difference(ref_tokens, subc_tokens)
    return r


def judge(r: Result, promised: set, expected: Dict[str, str]) -> None:
    """Set the reasons, if any, for which the result of a header fails the run."""
    if r.kind in ("crashed", "timeout"):
        r.failure = r.kind
        return
    reasons = []
    if r.name in promised and r.kind != "same":
        reasons.append(f"promised, but {r.kind}")
    if r.name in expected and r.kind in ("same", "skipped"):
        reasons.append(f"listed as an expected difference, but {r.kind}")
    if r.name not in promised and r.name not in expected and r.kind == "different":
        reasons.append("different")
    r.failure = "; ".join(reasons)


def keep_outputs(keep: str, index: int, r: Result) -> None:
    """Write the outputs of both sides for a failing header under the directory keep. The
    file names start with index, so that no two headers share a file."""
    base = os.path.join(keep, f"{index}-{r.name.replace('/', '__')}")
    for suffix, side in (("ref", r.ref), ("subc", r.subc)):
        with open(f"{base}.{suffix}.i", "w", errors="surrogateescape") as f:
            f.write(side.stdout)
        with open(f"{base}.{suffix}.err", "w", errors="surrogateescape") as f:
            f.write(side.stderr)


# --------------------------------------------------------------------------------------------

def parse_args(argv):
    """Parse the command line."""
    ap = argparse.ArgumentParser(
        description="Compare subc's preprocessor with a reference compiler on system headers.")
    ap.add_argument("--subc", required=True, help="the subc binary")
    ap.add_argument("--subc-arg", action="append", default=[], metavar="ARG",
                    help="an argument added to every run of subc; one that starts with - "
                         "is given as --subc-arg=ARG")
    ap.add_argument("--cc", required=True, help="the reference compiler's command")
    ap.add_argument("--native", action="store_true",
                    help="run subc with its own macros and directories, which the reference "
                         "gets too")
    pre = ap.add_mutually_exclusive_group()
    pre.add_argument("--predef", metavar="FILE", help="a file of #define lines for both sides")
    pre.add_argument("--predef-from-cc", action="store_true",
                     help="make the predefined macros of both sides from the reference's own")
    pre.add_argument("--predef-from-subc", action="store_true",
                     help="give the predefined macros of subc's target to the reference")
    ap.add_argument("--dir", action="append", metavar="DIR",
                    help="a directory searched, in order, given to both sides as -isystem")
    ap.add_argument("--scan", action="append", metavar="DIR",
                    help="a directory whose headers are swept (default: every directory "
                         "searched)")
    ap.add_argument("--glob", action="append", metavar="PATTERN",
                    help="a pattern of names relative to a scanned directory (default: "
                         + " ".join(DEFAULT_GLOBS) + ")")
    ap.add_argument("--exclude", action="append", default=[], metavar="PATTERN",
                    help="a pattern, as for --glob, of headers that are not swept unless they "
                         "are promised or expected")
    ap.add_argument("--promised", metavar="FILE", help="the headers that must be same")
    ap.add_argument("--expected", metavar="FILE",
                    help="the headers that must be different, as name<TAB>reason lines")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 1, metavar="N",
                    help="parallel processes (default: the number of CPUs)")
    ap.add_argument("--keep", metavar="DIR", help="keep the outputs of failing headers in DIR")
    ap.add_argument("--parse", action="store_true",
                    help="check what subc's parser gives each header that is same with GCC and "
                         "Clang")
    ap.add_argument("--parse-cc", action="append", default=[], metavar="COMMAND",
                    help="a reference compiler of --parse (default: the one of --cc)")
    ap.add_argument("--rejected", metavar="FILE",
                    help="the headers that the references of --parse reject, as "
                         "target<TAB>compiler<TAB>header<TAB>reason lines")
    ap.add_argument("--write-rejected", metavar="FILE",
                    help="record the rejections and the totals of this run in FILE")
    ap.add_argument("--refused", metavar="FILE",
                    help="the headers that subc refuses for a form of GNU C not supported yet, as "
                         "target<TAB>header<TAB>reason lines")
    ap.add_argument("--write-refused", metavar="FILE",
                    help="record the refusals of this run in FILE")
    ap.add_argument("--differing", metavar="FILE",
                    help="the assertions that fail after what the reference makes of a header by "
                         "itself, as target<TAB>assertion<TAB>reason lines")
    ap.add_argument("--partial", action="store_true",
                    help="the run is of some of the headers: neither judge nor record its totals")
    ap.add_argument("-v", "--verbose", action="store_true", help="list every header")
    ap.add_argument("--timeout", type=float, default=TIMEOUT, help=argparse.SUPPRESS)
    args = ap.parse_args(argv)
    if args.native:
        for name, given in (("--dir", args.dir), ("--predef", args.predef),
                            ("--predef-from-cc", args.predef_from_cc)):
            if given:
                ap.error(f"{name} is not allowed with --native")
        args.predef_from_subc = True
    else:
        if not args.dir:
            ap.error("--dir or --native is required")
        if not (args.predef or args.predef_from_cc or args.predef_from_subc):
            ap.error("one of --predef, --predef-from-cc, --predef-from-subc or --native is "
                     "required")
    if not args.parse:
        for name, given in (("--parse-cc", args.parse_cc), ("--rejected", args.rejected),
                            ("--write-rejected", args.write_rejected),
                            ("--refused", args.refused), ("--write-refused", args.write_refused),
                            ("--differing", args.differing), ("--partial", args.partial)):
            if given:
                ap.error(f"{name} is allowed with --parse only")
    if args.differing and not args.native:
        ap.error("--differing is allowed with --native only")
    try:
        args.cc_cmd = shlex.split(args.cc)
    except ValueError as e:
        ap.error(f"--cc: {e}")
    try:
        args.parse_cc_cmds = [shlex.split(c) for c in args.parse_cc]
    except ValueError as e:
        ap.error(f"--parse-cc: {e}")
    return args


def main(argv) -> int:
    """Run the sweep and return the exit status."""
    args = parse_args(argv)
    set_sanitizer_status(os.environ)
    parser_mode = None
    stops: Tuple[type, ...] = (SweepError,)
    if args.parse:
        # Only here: it loads utils/measure-layout.py too, and nothing else needs them.
        import sweep_parse as parser_mode
        stops += (parser_mode.SetupError,)
    try:
        return sweep(args, parser_mode)
    except stops as e:
        print(e)
        print(f"SWEEP: FAILED ({e.reason})")
        return 1


def sweep(args, parser_mode) -> int:
    """Run the sweep with the parsed command line args and return the exit status. parser_mode
    is the module sweep_parse, or None without --parse."""
    patterns = args.glob if args.glob is not None else DEFAULT_GLOBS
    promised = set(read_list(args.promised)) if args.promised else set()
    expected = read_expected(args.expected) if args.expected else {}

    with tempfile.TemporaryDirectory(prefix="sweep-") as work:
        empty = os.path.join(work, "empty.c")
        write_lines(empty, [])
        quote_dirs, dirs = search_list(args, empty) if args.native else ([], args.dir)
        args.quote_dirs = [os.path.abspath(d) for d in quote_dirs]
        args.dir = [os.path.abspath(d) for d in dirs]
        parse = parser_mode.ParseSweep(args, subc_base(args), empty, work) if parser_mode else None
        scan = args.scan if args.scan is not None else args.dir
        names = sorted(set(scanned_names(scan, patterns, args.exclude)) | promised
                       | set(expected) | (parse.recorded_headers() if parse else set()))
        if not names:
            print("no header to sweep: no file under the scanned directories matches the "
                  "patterns, and no promised or expected header is listed")
            print("SWEEP: FAILED (no headers)")
            return 1
        if args.keep:
            os.makedirs(args.keep, exist_ok=True)
        constants = os.path.join(work, "constants.h")
        conflicts = make_constants(args, empty, constants)
        if conflicts:
            for c in conflicts:
                print(c)
            print("SWEEP: FAILED (predefined macros differ)")
            return 1
        no_features = os.path.join(work, "no-features.h")
        make_no_features(no_features)
        predef = os.path.join(work, "predef.h")
        if args.predef_from_subc:
            make_predef_from_subc(args, empty, predef)
            inputs = Inputs([no_features, constants, predef], [])
        else:
            if args.predef_from_cc:
                make_predef_from_cc(args, predef)
            else:
                predef = os.path.abspath(args.predef)
            inputs = Inputs([no_features, constants, predef], [predef])
        # Set when a header stops the run: the headers that have not started are not run.
        stop = threading.Event()

        def run_one(index: int, name: str) -> Optional[Result]:
            """Sweep one header, unless the run has been stopped."""
            if stop.is_set():
                return None
            try:
                return sweep_one(args, work, inputs, index, name)
            except SweepError:
                stop.set()
                raise

        with ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
            results = list(pool.map(run_one, range(len(names)), names))
        verdicts = parse.run(
            [(r.name, r.ref.stdout, subc_command(args, subc_source_path(work, i), PARSE_ACTION))
             for i, r in enumerate(results) if r.kind == "same"]) if parse else []

    if parse:
        print(parse.describe())
    counts = {"same": 0, "different": 0, "skipped": 0, "absent": 0, "crashed": 0, "timeout": 0}
    failed = set()
    for index, r in enumerate(results):
        counts[r.kind] += 1
        judge(r, promised, expected)
        if args.verbose:
            print(f"{r.kind:9} {r.name}")
        if r.failure:
            failed.add(r.name)
            print(f"FAIL {r.name}: {r.failure}" + (f": {r.detail}" if r.detail else ""))
            if args.keep:
                keep_outputs(args.keep, index, r)
        elif r.kind == "absent" and r.name in expected:
            print(f"note {r.name}: listed as an expected difference, but absent")

    if parse:
        outcome = parse.judge(verdicts, promised, failed, names)
        failed |= outcome.failed
        for line in outcome.lines:
            print(line)
    print(f"same: {counts['same']}, different: {counts['different']}, "
          f"skipped: {counts['skipped']}, absent: {counts['absent']}, "
          f"crashed: {counts['crashed']}, reference timed out: {counts['timeout']}")
    if parse:
        print(outcome.summary)
        if outcome.empty:
            print(outcome.empty)
    reasons = [f"{len(failed)} headers"] if failed else []
    if parse and outcome.totals_failed:
        reasons.append("totals")
    if parse and outcome.differences_failed:
        reasons.append("differences")
    if reasons:
        print(f"SWEEP: FAILED ({', '.join(reasons)})")
        return 1
    if parse and outcome.empty:
        print(f"SWEEP: FAILED ({outcome.empty})")
        return 1
    print("SWEEP: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
