#!/usr/bin/env python3
"""
sweep-system-headers.py - compare subc's preprocessor with a reference compiler on the
system headers of this machine.

Each header is included alone in a file of its own, which the reference compiler and subc
preprocess with the same macros and the same directories; the two outputs are compared as
lists of preprocessing tokens.

Usage:
  sweep-system-headers.py --subc PATH [--subc-arg ARG ...] --cc COMMAND
      --predef FILE | --predef-from-cc | --predef-from-subc
      --dir DIR [--dir DIR ...]
      [--scan DIR ...] [--glob PATTERN ...]
      [--promised FILE] [--expected FILE] [--jobs N] [--keep DIR] [-v]

The macros:
  --predef FILE       the #define lines of FILE are given to both sides, and subc is run with
                      -undef, so that it has none of its target's macros;
  --predef-from-cc    the same with the reference's own predefined macros, less the ones that
                      name the compiler (see EXCLUDED_MACROS);
  --predef-from-subc  the predefined macros of subc's target (what `subc -E -dM` lists and
                      `subc -E -dM -undef` does not) are given to the reference; subc is run
                      as it is, without -undef and without the file.
The reference preprocesses the headers with -undef and -nostdinc. In every mode the macros
that subc keeps under -undef and the reference does not define under -undef and -nostdinc
(`__STDC_NO_ATOMICS__`) are given to the reference too, in a file it includes first; a macro
that both define there with different values stops the run. Each --subc-arg
(`--subc-arg=--target=aarch64-linux-gnu`) is added to every run of subc.

Each header ends in one result:
  crashed    subc is killed by a signal or times out, whatever the reference did;
  timeout    the reference times out;
  same       both sides exit 0 and their tokens are equal;
  different  both exit 0 with different tokens, or the reference exits 0 and subc does not;
  skipped    the reference does not exit 0;
  absent     neither side finds the header.

The headers swept are the files under each --scan directory (every --dir by default) that
match a --glob pattern, and the promised and expected headers. The run fails when there is no
header to sweep, on a crashed or timeout header, on a promised header that is not same, on a
different header that is not in the list of expected differences, and on a listed header that
is same or skipped. A command that cannot be run, or a run that lists macros and fails or does
not end in time, stops the run, without running the headers that have not started yet.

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

DEFAULT_GLOBS = ["*.h", "sys/*.h", "net/*.h", "netinet/*.h", "arpa/*.h", "linux/*.h",
                 "bits/*.h", "asm/*.h"]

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

def subc_base(args) -> List[str]:
    """Return subc and the arguments given to every run of it."""
    return [args.subc] + args.subc_arg


def reference_command(args, source: str) -> List[str]:
    """Return the command line with which the reference compiler preprocesses source."""
    cmd = args.cc_cmd + ["-std=gnu11", "-undef", "-nostdinc", "-E"]
    for d in args.dir:
        cmd += ["-isystem", d]
    return cmd + [source]


def subc_command(args, source: str) -> List[str]:
    """Return the command line with which subc preprocesses source."""
    cmd = subc_base(args) + ["-E"]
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


def macro_lines(cmd: List[str], timeout: float) -> List[str]:
    """Run a command that lists macros with -dM and return its #define lines. The run stops if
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
    return [line for line in p.stdout.splitlines() if DEFINE_RE.match(line)]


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


def scanned_names(scan_dirs: List[str], patterns: List[str]) -> List[str]:
    """Return the names, relative to each scanned directory, of the files matching patterns."""
    names = []
    for d in scan_dirs:
        prefix = os.path.join(d, "")
        for p in patterns:
            for path in glob.glob(os.path.join(glob.escape(d), p)):
                if path.startswith(prefix) and os.path.isfile(path):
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


def sweep_one(args, work: str, inputs: Inputs, index: int, name: str) -> Result:
    """Preprocess the files that include name with both sides, and classify the result. The
    files are named after index, the position of the name in the sorted list, so that no two
    names share a file."""
    ref_source = os.path.join(work, f"{index}-ref.c")
    subc_source = os.path.join(work, f"{index}-subc.c")
    ref_line = write_source(ref_source, inputs.ref, name)
    subc_line = write_source(subc_source, inputs.subc, name)
    r = Result(name)
    r.ref = run_side(reference_command(args, ref_source), args.timeout)
    r.subc = run_side(subc_command(args, subc_source), args.timeout)
    if r.subc.crashed():
        r.kind = "crashed"
        r.detail = "subc: " + describe_failure(r.subc)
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
    pre = ap.add_mutually_exclusive_group(required=True)
    pre.add_argument("--predef", metavar="FILE", help="a file of #define lines for both sides")
    pre.add_argument("--predef-from-cc", action="store_true",
                     help="make the predefined macros of both sides from the reference's own")
    pre.add_argument("--predef-from-subc", action="store_true",
                     help="give the predefined macros of subc's target to the reference")
    ap.add_argument("--dir", action="append", required=True, metavar="DIR",
                    help="a directory searched, in order, given to both sides as -isystem")
    ap.add_argument("--scan", action="append", metavar="DIR",
                    help="a directory whose headers are swept (default: every --dir)")
    ap.add_argument("--glob", action="append", metavar="PATTERN",
                    help="a pattern of names relative to a scanned directory (default: "
                         + " ".join(DEFAULT_GLOBS) + ")")
    ap.add_argument("--promised", metavar="FILE", help="the headers that must be same")
    ap.add_argument("--expected", metavar="FILE",
                    help="the headers that must be different, as name<TAB>reason lines")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 1, metavar="N",
                    help="parallel processes (default: the number of CPUs)")
    ap.add_argument("--keep", metavar="DIR", help="keep the outputs of failing headers in DIR")
    ap.add_argument("-v", "--verbose", action="store_true", help="list every header")
    ap.add_argument("--timeout", type=float, default=TIMEOUT, help=argparse.SUPPRESS)
    args = ap.parse_args(argv)
    try:
        args.cc_cmd = shlex.split(args.cc)
    except ValueError as e:
        ap.error(f"--cc: {e}")
    return args


def main(argv) -> int:
    """Run the sweep and return the exit status."""
    try:
        return sweep(parse_args(argv))
    except SweepError as e:
        print(e)
        print(f"SWEEP: FAILED ({e.reason})")
        return 1


def sweep(args) -> int:
    """Run the sweep with the parsed command line args and return the exit status."""
    args.dir = [os.path.abspath(d) for d in args.dir]
    scan = args.scan if args.scan is not None else args.dir
    patterns = args.glob if args.glob is not None else DEFAULT_GLOBS
    promised = set(read_list(args.promised)) if args.promised else set()
    expected = read_expected(args.expected) if args.expected else {}
    names = sorted(set(scanned_names(scan, patterns)) | promised | set(expected))
    if not names:
        print("no header to sweep: no file under the scanned directories matches the patterns, "
              "and no promised or expected header is listed")
        print("SWEEP: FAILED (no headers)")
        return 1
    if args.keep:
        os.makedirs(args.keep, exist_ok=True)

    with tempfile.TemporaryDirectory(prefix="sweep-") as work:
        empty = os.path.join(work, "empty.c")
        write_lines(empty, [])
        constants = os.path.join(work, "constants.h")
        conflicts = make_constants(args, empty, constants)
        if conflicts:
            for c in conflicts:
                print(c)
            print("SWEEP: FAILED (predefined macros differ)")
            return 1
        predef = os.path.join(work, "predef.h")
        if args.predef_from_subc:
            make_predef_from_subc(args, empty, predef)
            inputs = Inputs([constants, predef], [])
        else:
            if args.predef_from_cc:
                make_predef_from_cc(args, predef)
            else:
                predef = os.path.abspath(args.predef)
            inputs = Inputs([constants, predef], [predef])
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

    counts = {"same": 0, "different": 0, "skipped": 0, "absent": 0, "crashed": 0, "timeout": 0}
    failed = 0
    for index, r in enumerate(results):
        counts[r.kind] += 1
        judge(r, promised, expected)
        if args.verbose:
            print(f"{r.kind:9} {r.name}")
        if r.failure:
            failed += 1
            print(f"FAIL {r.name}: {r.failure}" + (f": {r.detail}" if r.detail else ""))
            if args.keep:
                keep_outputs(args.keep, index, r)
        elif r.kind == "absent" and r.name in expected:
            print(f"note {r.name}: listed as an expected difference, but absent")

    print(f"same: {counts['same']}, different: {counts['different']}, "
          f"skipped: {counts['skipped']}, absent: {counts['absent']}, "
          f"crashed: {counts['crashed']}, reference timed out: {counts['timeout']}")
    if failed:
        print(f"SWEEP: FAILED ({failed} headers)")
        return 1
    print("SWEEP: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
