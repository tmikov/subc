#!/usr/bin/env python3
"""
compare-trees.py - compares the typed trees subc makes of C files with Clang's, node by node:
every declaration of the file scope, and the body of every function.

    compare-trees.py --subc SUBC --cc CLANG [--cc CLANG]... [--every-cc] [--target NAME]...
                     [-I DIR]... [-j N] [--any-version]
                     [--list FILE [--expected FILE | --write-expected FILE]] [-v] [--keep DIR]
                     [--own DIR [--floor FILE | --write-expected FILE]] [--exclude PATTERN]...
                     [FILE...]

Each file is preprocessed by `subc -E`; `subc -Xsubc-dump-trees` (its format is in src/TreeDump.h)
and `clang -ast-dump=json` get the same text, for each target, that of CLANG if none is named. Of
several --cc the first one whose differences from subc are known is CLANG; with --every-cc each of
those is, one of each version.
What is compared of each node is in the tables of utils/tree_clang.py; a difference that is meant is
a rule of utils/tree_rules.py. Whatever else differs is reported, a line for the first of each
declaration, with -v for all of them:

    FILE: DECLARATION: PATH: WHAT: Clang's | subc's

PATH has the kinds of the nodes from the declaration down. Then come, for each target, how much was
compared, how often each rule was used, and how much of what is not in the output of one of the two
was met. The last line is `TREES: OK` or `TREES: FAILED`. An input of which no declaration was
compared fails, and so does a target for which nothing was.

With --own only the declarations in files under DIR are judged, the inputs or what they include. A
declaration is in the file that the line markers of the preprocessed text name: after a `#line` with
another name it is one of that file.
What is found in those of other files, such as the headers of the machine, is printed apart, `in
other files`, each difference once for all inputs, and fails nothing; but what could not be compared
does, wherever it is: a function without its body on one side, a node or a field that no table has,
also in what is passed over because of a difference, and a node that was left out.

A FILE may be a pattern with `*`, `?` and `**`, and --exclude leaves out the files of one, of which
at least one must be an input. A file of --list has an input per line, the path (or
a pattern) relative to that file, and after it, where they are not the usual ones:

    targets=NAME,...  the only targets it is for
    clang=N,...       the only versions of Clang it is for, `apple-21` for Apple's
    refuses=subc:"TEXT"   subc must refuse the preprocessed file, or `clang:` Clang; a word for
                      each of the two if both must. Its first error must have TEXT in its message
                      and be at a place of the input; then nothing is compared

The words are quoted as in a shell, and `#` starts a comment. --expected has what a run over the
list compares, exactly, and what it did not compare as only one of the two outputs has it, TEXT
being what the report says:

    TARGET COMPILER inputs=N functions=N declarations=N nodes=N
    TARGET COMPILER rule NAME N
    TARGET COMPILER not-in-clang N TEXT
    TARGET COMPILER not-in-subc N TEXT

COMPILER is `clang-18`, or `apple-clang-21` for Apple's. --floor has how many of the inputs
(`files`), of the functions and of the nodes compared are in files under --own DIR; no number may
fall by more than 5 percent. Of the rules used there, and of what was not compared, it has the
kinds, and another one fails:

    TARGET COMPILER files=N functions=N nodes=N
    TARGET COMPILER rule NAME
    TARGET COMPILER not-in-clang TEXT
    TARGET COMPILER not-in-subc TEXT

A line with `#` first is a comment. A target and compiler that ran and has no line fails, and a line
that records nothing (`nodes=0`) is an error. --write-expected writes the lines of those that ran,
those of --floor with --own, and leaves the others as they are; if anything else failed it writes
nothing.

Exit status: 0 if all is equal, 1 for a difference or a file that could not be compared, 2 for a
setup that cannot work, such as nothing to compare, and 77 if each CLANG is not there, is no Clang
or is one whose differences from subc are not known (with --any-version the first Clang will do, by
the rules of the nearest one of LLVM's, or of Apple's, that is). It needs Python 3.8 or later.
"""

import argparse
import glob
import os
import re
import shlex
import shutil
import sys
import tempfile
import urllib.parse
from collections import Counter, namedtuple

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

# pylint: disable=wrong-import-position
from reference_compilers import (REFERENCE_OPTIONS, TARGETS, Runner, StreamError, StreamLimits,
                                 probe, run_tasks, sanitized)
from subc_status import abnormal_end, set_sanitizer_status, split_diagnostics
from tree_clang import KNOWN_CLANGS, Converter, DeclarationReader, TreeError, TreeLimits
from tree_compare import Comparison, Result, has_body
from tree_subc import SubcDump, identity

SKIPPED = 77
# How much of a number of --floor may be missing, in percent.
FLOOR_PERCENT = 5
COUNTS = ("inputs", "functions", "declarations", "nodes")
FLOORS = ("files", "functions", "nodes")
# What was not compared: the word of its lines in a file of --expected or --floor, the counter of a
# Result, and what the report calls it.
NOT_COMPARED = (("not-in-clang", "not_in_clang", "not in Clang's output:"),
                ("not-in-subc", "not_in_subc", "not in subc's dump:"))
COUNTED = (("rule", "rules", "rule"), *NOT_COMPARED)
# The first line of an error, of subc or of Clang, and one at a place of a file: the file and the
# message.
ERROR_RE = re.compile(r"(?:\S.*?: )?(?:fatal )?error: ")
PLACED_RE = re.compile(r"(.+?):\d+:\d+: (?:fatal )?error: (.*)")
# What Clang writes when it crashes, whatever its status.
CRASH_RE = re.compile(r"PLEASE submit a bug report|Stack dump:|LLVM ERROR|frontend command failed")
MARKER_RE = re.compile(rb'# \d+ "((?:[^"\\]|\\.)*)"')
LIMITS = {"output": "bytes of an output", "raw": "bytes of a declaration in Clang's",
          "kept": "bytes of what is kept of one", "levels": "nodes in each other"}


class SetupError(Exception):
    """Why nothing can be compared."""


# A file to compare: its path, the name in the report, and what its line in the list says:
# targets and versions (None: all), and {`subc` or `clang`, if it must refuse it: a part of the
# message}.
Input = namedtuple("Input", "path name targets versions refuses")
# What is the same for all files of a target.
Setup = namedtuple("Setup", "subc clang target version label includes own runner limits limited "
                            "verbose keep")
# What came of a file: the Result of what is judged and that of what is not, empty if it was refused
# as it should be; the failures that are no difference; whether it was refused.
Outcome = namedtuple("Outcome", "result others failures refused")


# ---------------------------------------------------------------------------------------------
# One file


class Refused(Exception):
    """A compiler, `subc` or `clang`, refused the text: it ended with status 1 and an error at a
    place of the input."""

    def __init__(self, who, line, message):
        super().__init__(f"{who} refuses it: {line}")
        self.who = who
        self.message = message  # of the first error, whose first line is line


def under(path, directory):
    """Whether a file is in a directory or in one below it."""
    return path is not None and directory is not None and \
        os.path.abspath(path).startswith(os.path.join(os.path.abspath(directory), ""))


def names_in(text):
    """The names of files that the line markers of a preprocessed text have."""
    names = set()
    with open(text, "rb") as f:
        for line in f:
            m = MARKER_RE.match(line)
            if m:
                names.add(re.sub(rb"\\(.)", rb"\1", m.group(1)).decode(errors="replace"))
    return names


def refusal(who, status, line, text):
    """The Refused of a compiler that ended with a status that is not 0, by the first line of its
    first error, or None. Raises a TreeError if the end is not that of a compiler that found an
    error in the text."""
    name = "Clang" if who == "clang" else who
    if status != 1 or line is None:
        raise TreeError(f"{name} ended with status {status}: {(line or 'no error')[:500]}")
    m = PLACED_RE.match(line)
    if m is None or m.group(1) not in names_in(text):
        raise TreeError(f"{name}'s first error is not at a place of the input: {line[:500]}")
    return Refused(who, line, m.group(2))


def write_subc_output(setup, options, path, text):
    """Run subc with the options and write its stdout to path. Raises Refused if it finds an error
    in the text, or a TreeError if it ends in a way of its own or writes anything to stderr, which
    with -w only an error does."""
    def consume(lines):
        with open(path, "wb") as f:
            for line in lines:
                f.write(line + b"\n")

    cmd = [setup.subc, f"--target={setup.target}", "-w"] + options
    limits = StreamLimits(output=setup.limits.output)
    status, _, err = setup.runner.stream(cmd, consume, limits, setup.limited, subc=True)
    if status is None:
        raise TreeError(f"subc failed: {err}")
    end = abnormal_end(status)
    if end:
        raise TreeError(f"subc ended with {end}\n{err.strip()}"[:2000])
    diagnostics = split_diagnostics(err)
    strange = [lines for head, lines in diagnostics if head is None]
    if strange or status == 0 and err:
        raise TreeError("subc wrote to stderr what is no error: "
                        f"{(strange or [err.splitlines()])[0][0][:500]}")
    if status:
        raise refusal("subc", status, diagnostics[0][0] if diagnostics else None, text)


def clang_refusal(status, err, text):
    """refusal() for Clang, by its status and its stderr."""
    if CRASH_RE.search(err):
        raise TreeError(f"Clang crashed, status {status}: {err.strip()[:500]}")
    return refusal("clang", status, next((l for l in err.splitlines() if ERROR_RE.match(l)), None),
                   text)


def clang_declarations(reader, lines):
    """What the DeclarationReader reader makes of the lines, its errors as those of Clang."""
    try:
        yield from reader.declarations(lines)
    except TreeError as e:
        raise TreeError(f"Clang's output: {e}") from None


def compare_with_clang(setup, text, dump, result, others):
    """Run Clang on the preprocessed text and compare its output, as it comes, with the SubcDump
    dump; result gets what is judged, others the rest. Raises Refused or a TreeError."""
    comparison = Comparison(setup.version, result, setup.verbose, others)
    reader = DeclarationReader(text, setup.limits)

    def consume(lines):
        try:
            compare_declarations(setup, comparison, clang_declarations(reader, lines), dump)
            return None
        except TreeError as e:
            # Clang may tell why: let it come to its end.
            try:
                for _ in lines:
                    pass
            except StreamError:
                raise e from None
            return e

    cmd = setup.clang + REFERENCE_OPTIONS + ["-fsyntax-only", "-Xclang", "-ast-dump=json", text]
    status, error, err = setup.runner.stream(cmd, consume, setup.limits)
    if status is None:
        raise TreeError(f"Clang failed: {err}")
    if status:
        raise clang_refusal(status, err, text)
    if error:
        raise error


def compare_declarations(setup, comparison, declarations, dump):
    """Compare the declarations of the file scope, an iterator of (file, JSON), with those of the
    SubcDump dump."""
    def is_judged(node_file):
        return setup.own is None or under(node_file, setup.own)

    def missing_in_clang():
        node = dump.next()
        comparison.missing(node, "subc", is_judged(node.keys.get("file")))
        missing.append(has_body(node))

    converter = Converter(setup.target, setup.version, comparison.rule, comparison.hidden)
    missing = []  # whether it has a body, for each declaration reported as not in Clang's output
    places = {}
    for i, key in enumerate(dump.names):
        places.setdefault(key, []).append(i)
    for file, j in declarations:
        if j.get("isImplicit"):
            comparison.add_implicit(int(j["id"], 16), int(j.get("previousDecl", "0"), 16) or None)
            continue
        comparison.choose(is_judged(file))
        comparison.declaration = j.get("name") or f"unnamed {j.get('tagUsed', j.get('kind'))}"
        for node, made in converter.convert(j):
            node.keys["file"] = file
            # Where subc has the next declaration of this kind and name, what is before it is not in
            # Clang's output.
            later = places.get(identity(node), [])
            while later and later[0] < dump.position:
                later.pop(0)
            if not later:
                comparison.missing(node, "clang", is_judged(file))
                continue
            while dump.position < later[0]:
                missing_in_clang()
            try:
                comparison.compare(node, dump.next(), dump.size, made, is_judged(file))
            except (AttributeError, IndexError, KeyError, TypeError) as e:
                # A node without what all of its kind have.
                raise TreeError(f"the declaration {comparison.declaration} has an unknown form "
                                f"({type(e).__name__}: {e})") from e
    while dump.position < len(dump.names):
        missing_in_clang()
    comparison.finish()
    results = [r for r in (comparison.judged, comparison.others) if r is not None]
    functions, declarations = (sum(getattr(r, n) for r in results)
                               for n in ("functions", "declarations"))
    functions += sum(missing)
    declarations += len(missing)
    if (functions, declarations) != (dump.functions, len(dump.names)):
        raise TreeError(f"{functions} functions of {dump.functions} and {declarations} "
                        f"declarations of {len(dump.names)} were compared or reported")


def compare_input(task):
    """The Outcome of (a Setup, an Input)."""
    setup, item = task
    result, others, failures, refused = Result(), Result(), [], []
    with tempfile.TemporaryDirectory(prefix="compare-trees-") as work:
        # Clang names it for what is before the first line marker, so it is like no other name.
        text = os.path.join(work, "preprocessed-text.i")
        trees = os.path.join(work, "trees.txt")
        try:
            try:
                write_subc_output(setup, ["-E"] + [f"-I{d}" for d in setup.includes] + [item.path],
                                  text, text)
            except Refused as e:
                # A text that is not whole: what the parsers make of it tells nothing.
                raise TreeError(f"the preprocessor of {e}") from None
            compiled = False
            try:
                # Without the predefined macros: the text may use their names for something else.
                write_subc_output(setup, ["-undef", "-fsyntax-only", "-Xsubc-dump-trees", text],
                                  trees, text)
                compiled = True
            except Refused as e:
                refused.append(e)
            if compiled and "clang" not in item.refuses:
                with SubcDump(trees) as dump:
                    compare_with_clang(setup, text, dump, result, others)
            elif item.refuses:
                check_clang(setup, text)
        except Refused as e:
            refused.append(e)
        except TreeError as e:
            failures.append(str(e))
        if not failures:
            for e in refused:
                if e.who not in item.refuses:
                    failures.append(str(e))
                elif item.refuses[e.who] not in e.message:
                    failures.append(f"{e}, without the {item.refuses[e.who]!r} of its line")
            for name in item.refuses:
                if name not in [e.who for e in refused]:
                    failures.append(f"{name} does not refuse it, as its line says")
        differs = result.differences or others.differences
        if not failures and not item.refuses and not differs and \
                not result.declarations + others.declarations:
            failures.append("no declaration of it was compared")
        if setup.keep and (failures or differs):
            keep(setup, item, text, trees)
    if failures or item.refuses:
        result, others = Result(), Result()
    else:
        result.files = int(under(item.path, setup.own))
    return Outcome(result, others, failures, bool(item.refuses))


def check_clang(setup, text):
    """Have Clang check the text, without its trees. Raises Refused or a TreeError."""
    status, _, err = setup.runner.run(setup.clang + REFERENCE_OPTIONS + ["-fsyntax-only", text])
    if status is None:
        raise TreeError(f"Clang failed: {err}")
    if status:
        raise clang_refusal(status, err, text)


def keep(setup, item, text, trees):
    """Copy what was compiled, and subc's trees, to the directory of --keep."""
    base = urllib.parse.quote(item.name, safe="")
    for path, end in ((text, "i"), (trees, "trees")):
        if os.path.exists(path):
            shutil.copyfile(path, os.path.join(setup.keep, f"{base}.{setup.target}.{end}"))


# ---------------------------------------------------------------------------------------------
# The inputs


def expand(pattern):
    """The files a path or a pattern names, sorted. Raises SetupError if there is none."""
    if os.path.isfile(pattern):
        return [pattern]
    found = sorted(f for f in glob.glob(pattern, recursive=True) if os.path.isfile(f))
    if not found:
        raise SetupError(f"no file {pattern}")
    return found


def read_lines(path):
    """[(where it is, for a message, the line)] of the lines of a file that are not empty or a
    comment."""
    try:
        with open(path, encoding="utf-8") as f:
            lines = f.read().splitlines()
    except (OSError, UnicodeDecodeError) as e:
        raise SetupError(f"cannot read {path}: {e}") from None
    return [(f"{path}:{i}", line) for i, line in enumerate(lines, 1) if not is_comment(line)]


def is_comment(line):
    """Whether a line of a list or of a recorded file says nothing."""
    return line.strip()[:1] in ("", "#")


def read_refusal(value):
    """[a compiler, the text] of a `refuses=` with the value, or None if it is not understood."""
    who, _, text = value.partition(":")
    return [who, text] if who in ("subc", "clang") and text.strip() else None


def read_list(path):
    """The Inputs of the file of --list."""
    known = {"targets": TARGETS, "clang": [str(v) for v in KNOWN_CLANGS]}
    inputs = []
    for where, line in read_lines(path):
        try:
            words = shlex.split(line, comments=True)
        except ValueError as e:
            raise SetupError(f"{where}: {e}") from None
        said, refuses = {}, {}
        for word in words[1:]:
            key, _, value = word.partition("=")
            values = value.split(",")
            refused = read_refusal(value) if key == "refuses" else None
            if refused and refused[0] not in refuses:
                refuses[refused[0]] = refused[1]
            elif key in known and key not in said and set(values) <= set(known[key]):
                said[key] = values
            else:
                raise SetupError(f"{where}: {word!r} is not understood")
        base = os.path.dirname(path)
        versions = said.get("clang")
        for f in expand(os.path.join(base, words[0])):
            inputs.append(Input(f, os.path.relpath(f, base or "."), said.get("targets"),
                                versions and [v for v in KNOWN_CLANGS if str(v) in versions],
                                refuses))
    return inputs


def read_inputs(args):
    """All Inputs of the command line."""
    inputs = read_list(args.list) if args.list else []
    inputs += [Input(f, f, None, None, {}) for pattern in args.files for f in expand(pattern)]
    if not inputs:
        raise SetupError("nothing to compare: no file is named")
    for pattern in args.exclude:
        out = set(map(os.path.realpath, glob.glob(pattern, recursive=True)))
        left = [i for i in inputs if os.path.realpath(i.path) not in out]
        if len(left) == len(inputs):
            raise SetupError(f"--exclude leaves out nothing: {pattern}")
        inputs = left
    if not inputs:
        raise SetupError("nothing to compare: every file is left out")
    twice = [name for name, n in Counter(os.path.realpath(i.path) for i in inputs).items() if n > 1]
    if twice:
        raise SetupError(f"{twice[0]} is named twice")
    return inputs


# ---------------------------------------------------------------------------------------------
# The recorded numbers


def numbers_of(outcomes, own):
    """What a run compared, and what it did not: a dict of {`inputs` or another name, or (`rule`,
    name), or (a word of NOT_COMPARED, text): number}; with own, the number of a rule and of what
    was not compared is None."""
    results = [o.result for o in outcomes]
    numbers = {} if own else {"inputs": len(outcomes)}
    numbers.update({name: sum(getattr(r, name) for r in results)
                    for name in (FLOORS if own else COUNTS[1:])})
    for word, field, _ in COUNTED:
        total = sum((getattr(r, field) for r in results), Counter())
        numbers.update({(word, what): None if own else total[what] for what in sorted(total)})
    return numbers


def lines_of(key, numbers):
    """The lines that record the numbers of key, (target, compiler)."""
    start = " ".join(key)
    lines = [f"{start} " + " ".join(f"{k}={n}" for k, n in numbers.items() if isinstance(k, str))]
    for k, n in numbers.items():
        if not isinstance(k, str):
            word, what = k
            lines.append(f"{start} {word} {what}" if n is None else
                         f"{start} {word} {what} {n}" if word == "rule" else
                         f"{start} {word} {n} {what}")
    return lines


def read_recorded(path, names):
    """{(target, compiler): numbers} of a file of --expected or --floor; names are those of its
    first line of each."""
    recorded = {}
    counts = re.compile(" ".join(rf"{n}=(\d+)" for n in names))
    words = "|".join(word for word, _, _ in NOT_COMPARED)
    other = re.compile(rf"(?P<word>rule) (?P<what>\S+) (?P<n>\d+)|(?P<word2>{words}) "
                       r"(?P<n2>\d+) (?P<what2>.+)" if names is COUNTS else
                       rf"(?P<word>rule) (?P<what>\S+)|(?P<word2>{words}) (?P<what2>\D.*)")
    for where, line in read_lines(path):
        target, compiler, rest = (line.split(" ", 2) + ["", ""])[:3]
        numbers = recorded.setdefault((target, compiler), {})
        m, o = counts.fullmatch(rest), other.fullmatch(rest)
        if m and target in TARGETS:
            new = dict(zip(names, map(int, m.groups())))
            nothing = not all(new[n] for n in names if n not in ("files", "functions"))
        elif o and target in TARGETS:
            said = o.groupdict()
            number = said.get("n") or said.get("n2")
            new = {(said["word"] or said["word2"], said["what"] or said["what2"]):
                   number and int(number)}
            nothing = number is not None and int(number) == 0
        else:
            raise SetupError(f"{where}: the line is not understood")
        if nothing:
            raise SetupError(f"{where}: the line records nothing")
        if numbers.keys() & new.keys():
            raise SetupError(f"{where}: recorded twice")
        numbers.update(new)
    return recorded


def judge(recorded, numbers, floor):
    """What is wrong with the numbers of a run, by the recorded ones."""
    if not recorded:
        return ["nothing is recorded for it: a run with --write-expected adds its lines"]
    wrong = []
    for name in {**recorded, **numbers}:
        shown = name if isinstance(name, str) else " ".join(name)
        if floor and not isinstance(name, str):
            if name not in recorded:
                wrong.append(f"{shown}: such a thing is not recorded")
            continue
        was, now = recorded.get(name, 0), numbers.get(name, 0)
        if floor and now * 100 < was * (100 - FLOOR_PERCENT):
            wrong.append(f"{shown}: {now}, more than {FLOOR_PERCENT} percent less than the "
                         f"recorded {was}")
        elif not floor and now != was:
            wrong.append(f"{shown}: {now}, not the recorded {was}")
    return wrong


def write_recorded(path, numbers, names):
    """Write the lines of the numbers, {(target, compiler): numbers}, in the place of those that the
    file has for the same ones, or at its end."""
    lines = []
    if os.path.exists(path):
        read_recorded(path, names)  # it is such a file
        with open(path, encoding="utf-8") as f:
            lines = f.read().splitlines()
    rest = dict(numbers)
    out = []
    for line in lines:
        key = None if is_comment(line) else tuple(line.split(" ", 2)[:2])
        if key in rest:
            out += lines_of(key, rest.pop(key))
        elif key not in numbers:
            out.append(line)
    for key, value in rest.items():
        out += lines_of(key, value)
    with open(path + ".new", "w", encoding="utf-8") as f:
        f.write("".join(line + "\n" for line in out))
    os.replace(path + ".new", path)


# ---------------------------------------------------------------------------------------------
# The program


def parse_arguments(argv):
    """The command line."""
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--subc", required=True, help="the subc to check")
    parser.add_argument("--cc", required=True, action="append", metavar="CLANG",
                        help="the command of a Clang (repeated: the first that is known runs)")
    parser.add_argument("--every-cc", action="store_true",
                        help="run each --cc that is known, one of each version")
    parser.add_argument("--target", action="append", choices=TARGETS, help="a target (repeated)")
    parser.add_argument("-I", dest="includes", action="append", default=[], metavar="DIR",
                        help="a directory of headers, for the preprocessor (repeated)")
    parser.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 1, metavar="N",
                        help="files compared at once")
    parser.add_argument("--any-version", action="store_true",
                        help="use the rules of the nearest known version for another Clang")
    parser.add_argument("--list", metavar="FILE", help="the inputs")
    parser.add_argument("--exclude", action="append", default=[], metavar="PATTERN",
                        help="leave out the inputs it matches (repeated)")
    recorded = parser.add_mutually_exclusive_group()
    recorded.add_argument("--expected", metavar="FILE", help="what is compared, exactly")
    recorded.add_argument("--floor", metavar="FILE", help="what is compared at least under --own")
    recorded.add_argument("--write-expected", metavar="FILE", help="write it")
    parser.add_argument("--own", metavar="DIR",
                        help="judge only what is in files in it, by the names in the line markers "
                        "(after a #line with another name, in that file)")
    parser.add_argument("-v", "--verbose", action="store_true", help="report every difference")
    parser.add_argument("--keep", metavar="DIR",
                        help="keep the preprocessed text and subc's trees of a file that differs")
    parser.add_argument("--timeout", type=float, default=300, metavar="SECONDS",
                        help="the time for each run of a compiler")
    parser.add_argument("--limit", action="append", default=[], metavar="NAME=N",
                        help="another limit of the reader: " +
                        ", ".join(f"{k} ({v})" for k, v in LIMITS.items()))
    parser.add_argument("files", nargs="*", metavar="FILE")
    args = parser.parse_args(argv)
    if len(set(args.target or [])) != len(args.target or []):
        parser.error("a --target is named twice")
    if args.expected and (not args.list or args.files):
        parser.error("--expected is for the files of --list alone")
    if args.expected and args.own:
        parser.error("--own is for --floor")
    if args.floor and not args.own:
        parser.error("--floor needs --own")
    if args.write_expected and not args.own and (not args.list or args.files):
        parser.error("--write-expected is for the files of --list alone, or needs --own")
    limits = {}
    for text in args.limit:
        name, _, number = text.partition("=")
        if name not in LIMITS or not number.isdigit():
            parser.error(f"--limit {text!r} is not understood")
        limits[name] = int(number)
    args.limits = TreeLimits(**limits)
    return args


def find_clangs(args, runner, empty):
    """[(the command, the Compiler, the one of KNOWN_CLANGS whose rules it gets)], for each target,
    of the first --cc that will do, or with --every-cc of each, but one of each version; and the
    reasons why others do not run. Raises SetupError if a Clang is there but does not work."""
    found, reasons = [], []
    for cc in args.cc:
        chosen, reason = check_command(args, cc, runner, empty)
        if chosen and label_of(chosen[0][1]) in [label_of(c) for _, c, _ in found]:
            continue
        found += chosen
        if reason:
            reasons.append(reason)
        if found and not args.every_cc:
            break
    return found, reasons


def label_of(compiler):
    """What a file of --expected calls a Compiler."""
    return compiler.version.split(".")[0].replace(" ", "-")


def check_command(args, cc, runner, empty):
    """What find_clangs() returns, for one command."""
    cmd = shlex.split(cc)
    if not cmd or shutil.which(cmd[0]) is None:
        return [], f"there is no {cc!r}"
    commands = [cmd + [f"--target={t}"] for t in args.target or []] or [cmd]
    # A GCC does not know `--target`.
    compiler = probe(runner, cmd, empty)
    if compiler is not None and compiler.clang_version() is None:
        return [], f"`{cc}` is no Clang but {compiler.version}"
    chosen = []
    for i, command in enumerate(commands):
        compiler = probe(runner, command, empty)
        if compiler is None or args.target and compiler.target != args.target[i]:
            raise SetupError(f"`{' '.join(command)}` does not work, or is for no target of subc")
        chosen.append((command, compiler))
    version, is_known = known_version(compiler)
    if not is_known and not args.any_version:
        return [], f"the differences from {compiler.version} are not known, only those from " \
            f"{', '.join(map(name_of, KNOWN_CLANGS))}"
    return [(command, compiler, version) for command, compiler in chosen], None


def name_of(version):
    """What a file of --expected calls the compilers of a version of KNOWN_CLANGS."""
    return f"clang-{version}" if isinstance(version, int) else version.replace("-", "-clang-")


def known_version(compiler):
    """(the one of KNOWN_CLANGS that is nearest to a Compiler, a Clang, among those of its maker;
    whether it is that one)."""
    major, is_apple = compiler.clang_version()
    numbers = {int(str(v).rpartition("-")[2]): v for v in KNOWN_CLANGS
               if isinstance(v, str) == is_apple}
    return numbers[min(numbers, key=lambda n: abs(n - major))], major in numbers


def report_differences(outcomes, items):
    """Print what is wrong with each of the files of a target, and once each difference in a
    declaration that is not judged."""
    seen = set()
    for item, outcome in zip(items, outcomes):
        for failure in outcome.failures:
            print(f"{item.name}: {failure}")
        for result, where in ((outcome.result, ""), (outcome.others, "in other files: ")):
            for d in result.differences:
                if not where or d not in seen:
                    print(f"{item.name}: {where}{d.declaration}: {d.path}: {d.what}: {d.clang} | "
                          f"{d.subc}")
                if where:
                    seen.add(d)


def report(name, outcomes, items, own):
    """Print what came of the files of a target; return whether all is equal, and something was
    compared; with own, whether that is so in the directory of --own."""
    report_differences(outcomes, items)
    judged, others = [o.result for o in outcomes], [o.others for o in outcomes]
    counts = {**{"inputs": len(items)},
              **{n: sum(getattr(r, n) for r in judged + others) for n in COUNTS[1:]}}
    print(f"{name}: compared " + ", ".join(f"{n} {k}" for k, n in counts.items()))
    refused = sum(o.refused for o in outcomes)
    if refused:
        print(f"  {refused} of the inputs refused, as the list says")
    if own:
        print("  of them in the project " +
              ", ".join(f"{sum(getattr(r, n) for r in judged)} {n}" for n in FLOORS))
    for results, where in ((judged, ""), (others, "in other files: ")):
        for _, field, title in COUNTED + ((None, "kinds", "DIFFERENT:"),):
            total = sum((getattr(r, field) for r in results), Counter())
            for what, n in sorted(total.items()):
                print(f"  {where}{title} {what} {n}")
    if not any(r.nodes for r in judged):
        print(f"{name}: nothing " + ("in the project " if counts["nodes"] else "") +
              "was compared")
        return False
    return not any(o.failures or o.result.kinds for o in outcomes)


def run(args, work):
    """Compare everything; return the exit status. Raises SetupError."""
    empty = os.path.join(work, "empty.c")
    with open(empty, "w", encoding="utf-8"):
        pass
    env = dict(os.environ)
    set_sanitizer_status(env)
    runner = Runner(args.timeout, subc_env=env)
    inputs = read_inputs(args)
    names = FLOORS if args.own else COUNTS
    path = args.expected or args.floor
    recorded = read_recorded(path, names) if path else None
    if args.write_expected and os.path.exists(args.write_expected):
        read_recorded(args.write_expected, names)
    if args.own and not os.path.isdir(args.own):
        raise SetupError(f"no directory {args.own}")
    chosen, reasons = find_clangs(args, runner, empty)
    if not chosen:
        print(f"skipped: {'; '.join(reasons)}")
        return SKIPPED
    if args.every_cc:
        for reason in reasons:
            print(f"not run: {reason}")
    if shutil.which(args.subc) is None:
        raise SetupError(f"cannot run {args.subc!r}")
    limited = not sanitized(runner, args.subc, empty)
    if args.keep:
        os.makedirs(args.keep, exist_ok=True)

    tasks = []
    for command, compiler, version in chosen:
        label = label_of(compiler)
        setup = Setup(args.subc, command, compiler.target, version, label, args.includes, args.own,
                      runner, args.limits, limited, args.verbose, args.keep)
        items = [i for i in inputs if compiler.target in (i.targets or [compiler.target])
                 and version in (i.versions or [version])]
        if not items:
            raise SetupError(f"nothing to compare: no input is for {compiler.target} and {label}")
        tasks += [(setup, item) for item in items]
    outcomes = run_tasks(compare_input, tasks, args.jobs)

    ok, numbers, mine = True, {}, {}
    for (setup, item), outcome in zip(tasks, outcomes):
        mine.setdefault((setup.target, setup.label), []).append((item, outcome))
    for key, pairs in mine.items():
        items, results = zip(*pairs)
        ok = report(" ".join(key), results, items, args.own) and ok
        numbers[key] = numbers_of(results, args.own)
        if path:
            for wrong in judge(recorded.get(key), numbers[key], bool(args.floor)):
                print(f"{path}: {' '.join(key)}: {wrong}")
                ok = False
    if args.write_expected:
        if ok:
            write_recorded(args.write_expected, numbers, names)
        else:
            print(f"{args.write_expected} is not written")
    print("TREES: OK" if ok else "TREES: FAILED")
    return 0 if ok else 1


def main(argv):
    """The program; return the exit status."""
    args = parse_arguments(argv)
    try:
        with tempfile.TemporaryDirectory(prefix="compare-trees-") as work:
            return run(args, work)
    except SetupError as e:
        print(f"compare-trees.py: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
