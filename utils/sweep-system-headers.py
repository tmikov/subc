#!/usr/bin/env python3
"""
sweep-system-headers.py - compare subc's preprocessor with a reference compiler on the
system headers of this machine.

Each header is included alone, after a file of predefined macros, in a file of its own. The
file is preprocessed by the reference compiler and by subc with the same macros and the same
directories, and the two outputs are compared as lists of preprocessing tokens.

Usage:
  sweep-system-headers.py --subc PATH --cc COMMAND
      --predef FILE | --predef-from-cc
      --dir DIR [--dir DIR ...]
      [--scan DIR ...] [--glob PATTERN ...]
      [--promised FILE] [--expected FILE] [--jobs N] [--keep DIR] [-v]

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
is same or skipped.
"""

import argparse
import glob
import os
import re
import shlex
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from typing import Dict, List, Optional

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

# Seconds one side may take to preprocess one header.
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

def reference_command(args, source: str) -> List[str]:
    """Return the command line with which the reference compiler preprocesses source."""
    cmd = shlex.split(args.cc) + ["-std=gnu11", "-undef", "-nostdinc", "-E"]
    for d in args.dir:
        cmd += ["-isystem", d]
    return cmd + [source]


def subc_command(args, source: str) -> List[str]:
    """Return the command line with which subc preprocesses source."""
    cmd = [args.subc, "-E"]
    for d in args.dir:
        cmd += ["-isystem", d]
    return cmd + [source]


# --------------------------------------------------------------------------------------------
# The inputs.

def make_predef_from_cc(cc: str, path: str) -> None:
    """Write to path the predefined macros of the reference compiler, less the excluded ones."""
    out = subprocess.run(shlex.split(cc) + ["-dM", "-E", "-x", "c", "/dev/null"],
                         stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, check=True)
    lines = []
    for line in out.stdout.splitlines():
        m = re.match(r"#define\s+([A-Za-z_][0-9A-Za-z_]*)", line)
        if not m:
            continue
        name = m.group(1)
        if name in EXCLUDED_MACROS or name.startswith(EXCLUDED_MACRO_PREFIXES):
            continue
        lines.append(line)
    with open(path, "w") as f:
        f.write("\n".join(lines) + "\n")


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
    """Return the expected differences of a file of `name<TAB>reason` lines."""
    result = {}
    with open(path) as f:
        for n, line in enumerate(f, 1):
            line = line.rstrip("\n")
            if not line.strip() or line.lstrip().startswith("#"):
                continue
            name, sep, reason = line.partition("\t")
            if not sep or not reason.strip():
                sys.exit(f"{path}:{n}: expected `name<TAB>reason`")
            result[name.strip()] = reason.strip()
    return result


def scanned_names(scan_dirs: List[str], patterns: List[str]) -> List[str]:
    """Return the names, relative to each scanned directory, of the files matching patterns."""
    names = []
    for d in scan_dirs:
        for p in patterns:
            for name in glob.glob(p, root_dir=d):
                if os.path.isfile(os.path.join(d, name)):
                    names.append(name)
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


def run_side(cmd: List[str]) -> Side:
    """Run one preprocessor and capture what it did."""
    try:
        p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                           errors="surrogateescape", timeout=TIMEOUT)
        return Side(p.returncode, p.stdout, p.stderr)
    except subprocess.TimeoutExpired:
        return Side(-1, "", f"timed out after {TIMEOUT} s\n", timed_out=True)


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


# The line of the generated file that includes the header.
INCLUDE_LINE = 2


def is_not_found(source: str, name: str, stderr: str) -> bool:
    """Tell whether a reference's error output says that the generated file source could not
    find the header name: the error must be reported at the file's own #include line, not at
    an #include inside a header."""
    prefix = f"{source}:{INCLUDE_LINE}:"
    for line in stderr.splitlines():
        if line.startswith(prefix) and (f"{name}: No such file" in line
                                        or f"'{name}' file not found" in line):
            return True
    return False


def sweep_one(args, work: str, predef: str, index: int, name: str) -> Result:
    """Preprocess the file that includes name with both sides, and classify the result. The
    file is named after index, the position of the name in the sorted list, so that no two
    names share a file."""
    source = os.path.join(work, f"{index}.c")
    with open(source, "w") as f:
        f.write(f'#include "{predef}"\n#include <{name}>\n')
    r = Result(name)
    r.ref = run_side(reference_command(args, source))
    r.subc = run_side(subc_command(args, source))
    if r.subc.crashed():
        r.kind = "crashed"
        r.detail = "subc: " + describe_failure(r.subc)
    elif r.ref.timed_out:
        r.kind = "timeout"
        r.detail = "reference: timed out"
    elif r.ref.status != 0:
        if is_not_found(source, name, r.ref.stderr) and r.subc.status != 0:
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
    ap.add_argument("--cc", required=True, help="the reference compiler's command")
    pre = ap.add_mutually_exclusive_group(required=True)
    pre.add_argument("--predef", metavar="FILE", help="a file of #define lines for both sides")
    pre.add_argument("--predef-from-cc", action="store_true",
                     help="make the predefined macros from the reference's own")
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
    return ap.parse_args(argv)


def main(argv) -> int:
    """Run the sweep and return the exit status."""
    args = parse_args(argv)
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
        if args.predef_from_cc:
            predef = os.path.join(work, "predef.h")
            make_predef_from_cc(args.cc, predef)
        else:
            predef = os.path.abspath(args.predef)
        with ThreadPoolExecutor(max_workers=max(1, args.jobs)) as pool:
            results = list(pool.map(lambda e: sweep_one(args, work, predef, e[0], e[1]),
                                    enumerate(names)))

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
