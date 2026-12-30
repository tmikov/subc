#!/usr/bin/env python3
"""
compare-trees.py - compares the typed trees subc makes of C files with Clang's, node by node:
every declaration of the file scope, and the body of every function.

    compare-trees.py --subc SUBC --cc CLANG [--target NAME]... [-I DIR]... [-j N] [--any-version]
                     [--list FILE [--expected FILE | --write-expected FILE]] [-v] [--keep DIR]
                     [--own DIR [--floor FILE | --write-expected FILE]] [FILE...]

Each file is preprocessed by `subc -E`; `subc -Xsubc-dump-trees` (its format is in src/TreeDump.h)
and `clang -ast-dump=json` get the same text, for each target, that of CLANG if none is named.
What is compared of each node is in the tables of utils/tree_clang.py; a difference that is meant is
a rule of utils/tree_compare.py. Whatever else differs is reported, a line for the first of each
declaration, with -v for all of them:

    FILE: DECLARATION: PATH: WHAT: Clang's | subc's

PATH has the kinds of the nodes from the declaration down. Then come, for each target, how much was
compared, how often each rule was used, and how much of what is not in the output of one of the two
was met. The last line is `TREES: OK` or `TREES: FAILED`.

A FILE may be a pattern with `*`, `?` and `**`. A file of --list has an input per line, the path (or
a pattern) relative to that file, and after it, where they are not the usual ones:

    targets=NAME,...  the only targets it is for
    clang=N,...       the only versions of Clang it is for
    refuses=subc      or `clang`, or `subc,clang`: which must end with an error on it; then
                      nothing is compared

`#` starts a comment. --expected has what a run over the list compares, exactly:

    TARGET COMPILER inputs=N functions=N declarations=N nodes=N
    TARGET COMPILER rule NAME N

COMPILER is `clang-18`. --floor has what a run compares of the functions, and of all the nodes, that
are in files under --own DIR, the inputs themselves (`files`) and what they include:

    TARGET COMPILER files=N functions=N nodes=N

no number may fall by more than 5 percent. A target and compiler that ran and has no line fails.
--write-expected writes the lines of those that ran, those of --floor with --own, and leaves the
others as they are; if anything else failed it writes nothing.

Exit status: 0 if all is equal, 1 for a difference or a file that could not be compared, 2 for a
setup that cannot work, such as nothing to compare, and 77 if CLANG is not there, is no Clang or
is one whose differences from subc are not known (--any-version takes the rules of the nearest one
that is). It needs Python 3.8 or later.
"""

import argparse
import glob
import os
import re
import shlex
import shutil
import sys
import tempfile
from collections import Counter, namedtuple

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

# pylint: disable=wrong-import-position
from reference_compilers import (REFERENCE_OPTIONS, TARGETS, Runner, StreamError, StreamLimits,
                                 probe, run_tasks, sanitized)
from subc_status import abnormal_end, set_sanitizer_status, split_diagnostics
from tree_clang import Converter, DeclarationReader, TreeError, TreeLimits
from tree_compare import Comparison, Result
from tree_subc import SubcDump, identity

# The major versions of LLVM's Clang whose differences from subc are measured.
KNOWN_CLANGS = (18, 23)
SKIPPED = 77
# How much of a number of --floor may be missing, in percent.
FLOOR_PERCENT = 5
COUNTS = ("inputs", "functions", "declarations", "nodes")
FLOORS = ("files", "functions", "nodes")
LIMITS = {"output": "bytes of an output", "raw": "bytes of a declaration in Clang's",
          "kept": "bytes of what is kept of one", "levels": "nodes in each other"}


class SetupError(Exception):
    """Why nothing can be compared."""


# A file to compare: its path, the name in the report, and what its line in the list says:
# targets and versions (None: all), and those of `subc` and `clang` that must refuse it.
Input = namedtuple("Input", "path name targets versions refuses")
# What is the same for all files of a target.
Setup = namedtuple("Setup", "subc clang target major label includes own runner limits limited "
                            "verbose keep")
# What came of a file: a Result, or None if it was refused as it should be; the failures that are
# no difference.
Outcome = namedtuple("Outcome", "result failures refused")


# ---------------------------------------------------------------------------------------------
# One file


class Refused(Exception):
    """A compiler ended with an error; the message is its first one."""


def under(path, directory):
    """Whether a file is in a directory or in one below it."""
    return path is not None and directory is not None and \
        os.path.abspath(path).startswith(os.path.join(os.path.abspath(directory), ""))


def write_subc_output(setup, options, path):
    """Run subc with the options and write its stdout to path. Raises Refused, or a TreeError if it
    ends in a way of its own or writes anything to stderr, which with -w only an error does."""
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
        raise Refused(diagnostics[0][0] if diagnostics else f"status {status}, without an error")


def compare_with_clang(setup, text, dump, result):
    """Run Clang on the preprocessed text and compare its output, as it comes, with the SubcDump
    dump. Raises Refused or a TreeError."""
    comparison = Comparison(setup.major, result, setup.verbose)
    reader = DeclarationReader(text, setup.limits)

    def consume(lines):
        try:
            compare_declarations(setup, comparison, reader.declarations(lines), dump)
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
        first = next((l for l in err.splitlines() if "error: " in l), None)
        raise Refused(first or f"status {status}: {err.strip()[:500]}")
    if error:
        raise TreeError(f"Clang's output: {error}")


def compare_declarations(setup, comparison, declarations, dump):
    """Compare the declarations of the file scope, an iterator of (file, JSON), with those of the
    SubcDump dump."""
    result = comparison.result
    converter = Converter(setup.target, setup.major, comparison.rule, comparison.hidden)
    places = {}
    for i, key in enumerate(dump.names):
        places.setdefault(key, []).append(i)
    for file, j in declarations:
        if j.get("isImplicit"):
            comparison.add_implicit(int(j["id"], 16), int(j.get("previousDecl", "0"), 16) or None)
            continue
        for node, made in converter.convert(j):
            node.keys["file"] = file
            # Where subc has the next declaration of this kind and name, what is before it is not in
            # Clang's output.
            later = places.get(identity(node), [])
            while later and later[0] < dump.position:
                later.pop(0)
            if not later:
                comparison.missing(node, "clang")
                continue
            while dump.position < later[0]:
                comparison.missing(dump.next(), "subc")
            try:
                comparison.compare(node, dump.next(), dump.size, made, under(file, setup.own))
            except (AttributeError, IndexError, KeyError, TypeError) as e:
                # A node without what all of its kind have.
                raise TreeError(f"the declaration {comparison.declaration} has an unknown form "
                                f"({type(e).__name__}: {e})") from e
    while dump.position < len(dump.names):
        comparison.missing(dump.next(), "subc")
    comparison.finish()
    if not result.differences and (result.functions != dump.functions
                                   or result.declarations != len(dump.names)):
        raise TreeError(f"{result.functions} functions of {dump.functions} and "
                        f"{result.declarations} declarations of {len(dump.names)} were compared")


def compare_input(task):
    """The Outcome of (a Setup, an Input)."""
    setup, item = task
    result, failures, refused = Result(), [], []
    with tempfile.TemporaryDirectory(prefix="compare-trees-") as work:
        # Clang names it for what is before the first line marker, so it is like no other name.
        text = os.path.join(work, "preprocessed-text.i")
        trees = os.path.join(work, "trees.txt")
        try:
            write_subc_output(setup, ["-E"] + [f"-I{d}" for d in setup.includes] + [item.path],
                              text)
            compiled = False
            try:
                # Without the predefined macros: the text may use their names for something else.
                write_subc_output(setup, ["-undef", "-fsyntax-only", "-Xsubc-dump-trees", text],
                                  trees)
                compiled = True
            except Refused as e:
                refused.append(("subc", str(e)))
            if compiled and "clang" not in item.refuses:
                with SubcDump(trees) as dump:
                    compare_with_clang(setup, text, dump, result)
            elif item.refuses:
                check_clang(setup, text)
        except Refused as e:
            refused.append(("clang" if os.path.exists(trees) else "subc", str(e)))
        except TreeError as e:
            failures.append(str(e))
        if not failures:
            for name, reason in refused:
                if name not in item.refuses:
                    failures.append(f"{name} refuses it: {reason}")
            for name in item.refuses:
                if name not in dict(refused):
                    failures.append(f"{name} does not refuse it, as its line says")
        if setup.keep and (failures or result.differences):
            keep(setup, item, text, trees)
    if failures or item.refuses:
        result = Result()
    return Outcome(result, failures, bool(item.refuses))


def check_clang(setup, text):
    """Have Clang check the text, without its trees. Raises Refused or a TreeError."""
    status, _, err = setup.runner.run(setup.clang + REFERENCE_OPTIONS + ["-fsyntax-only", text])
    if status is None:
        raise TreeError(f"Clang failed: {err}")
    if status:
        raise Refused(next((l for l in err.splitlines() if "error: " in l), f"status {status}"))


def keep(setup, item, text, trees):
    """Copy what was compiled, and subc's trees, to the directory of --keep."""
    base = re.sub(r"[^\w.-]+", "_", item.name)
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
    """[(where it is, for a message, its words)] of the lines of a file that have any."""
    try:
        with open(path, encoding="utf-8") as f:
            lines = f.read().splitlines()
    except (OSError, UnicodeDecodeError) as e:
        raise SetupError(f"cannot read {path}: {e}") from None
    split = ((f"{path}:{i}", line.partition("#")[0].split()) for i, line in enumerate(lines, 1))
    return [(where, words) for where, words in split if words]


def read_list(path):
    """The Inputs of the file of --list."""
    known = {"targets": TARGETS, "clang": [str(v) for v in KNOWN_CLANGS],
             "refuses": ["subc", "clang"]}
    inputs = []
    for where, words in read_lines(path):
        said = {}
        for word in words[1:]:
            key, _, value = word.partition("=")
            values = value.split(",")
            if key not in known or key in said or not set(values) <= set(known[key]):
                raise SetupError(f"{where}: {word!r} is not understood")
            said[key] = values
        base = os.path.dirname(path)
        versions = said.get("clang")
        for f in expand(os.path.join(base, words[0])):
            inputs.append(Input(f, os.path.relpath(f, base or "."), said.get("targets"),
                                versions and [int(v) for v in versions],
                                tuple(said.get("refuses", ()))))
    return inputs


def read_inputs(args):
    """All Inputs of the command line."""
    inputs = read_list(args.list) if args.list else []
    inputs += [Input(f, f, None, None, ()) for pattern in args.files for f in expand(pattern)]
    if not inputs:
        raise SetupError("nothing to compare: no file is named")
    twice = [name for name, n in Counter(os.path.realpath(i.path) for i in inputs).items() if n > 1]
    if twice:
        raise SetupError(f"{twice[0]} is named twice")
    return inputs


# ---------------------------------------------------------------------------------------------
# The recorded numbers


def numbers_of(outcomes, own):
    """The lines, after the target and the compiler, that record what was compared: a dict of
    {`inputs` or another name, or (`rule`, name): number}."""
    results = [o.result for o in outcomes]
    if own:
        return {name: sum(r.own[name] for r in results) for name in FLOORS}
    numbers = {"inputs": len(outcomes), **{name: sum(getattr(r, name) for r in results)
                                           for name in COUNTS[1:]}}
    rules = sum((r.rules for r in results), Counter())
    numbers.update({("rule", name): rules[name] for name in sorted(rules)})
    return numbers


def lines_of(key, numbers):
    """The lines that record the numbers of key, (target, compiler)."""
    start = " ".join(key)
    counts = " ".join(f"{k}={n}" for k, n in numbers.items() if isinstance(k, str))
    return [f"{start} {counts}"] + [f"{start} rule {k[1]} {n}" for k, n in numbers.items()
                                    if not isinstance(k, str)]


def read_recorded(path, names):
    """{(target, compiler): numbers} of a file of --expected or --floor; names are those of its
    first line of each."""
    recorded = {}
    for where, words in read_lines(path):
        numbers = recorded.setdefault(tuple(words[:2]), {})
        m = re.fullmatch(" ".join(rf"{n}=(\d+)" for n in names), " ".join(words[2:]))
        if m and words[0] in TARGETS:
            new = dict(zip(names, map(int, m.groups())))
        elif names is COUNTS and len(words) == 5 and words[2] == "rule" and words[4].isdigit():
            new = {("rule", words[3]): int(words[4])}
        else:
            raise SetupError(f"{where}: the line is not understood")
        if numbers.keys() & new.keys():
            raise SetupError(f"{where}: recorded twice")
        numbers.update(new)
    return recorded


def judge(recorded, numbers, floor):
    """What is wrong with the numbers of a run, by the recorded ones."""
    if not recorded:
        return ["nothing is recorded for it"]
    wrong = []
    for name in {**recorded, **numbers}:
        was, now = recorded.get(name, 0), numbers.get(name, 0)
        shown = name if isinstance(name, str) else " ".join(name)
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
        key = tuple(line.partition("#")[0].split()[:2])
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
    parser.add_argument("--cc", required=True, metavar="CLANG", help="the command of a Clang")
    parser.add_argument("--target", action="append", choices=TARGETS, help="a target (repeated)")
    parser.add_argument("-I", dest="includes", action="append", default=[], metavar="DIR",
                        help="a directory of headers, for the preprocessor (repeated)")
    parser.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 1, metavar="N",
                        help="files compared at once")
    parser.add_argument("--any-version", action="store_true",
                        help="use the rules of the nearest known version for another Clang")
    parser.add_argument("--list", metavar="FILE", help="the inputs")
    recorded = parser.add_mutually_exclusive_group()
    recorded.add_argument("--expected", metavar="FILE", help="what is compared, exactly")
    recorded.add_argument("--floor", metavar="FILE", help="what is compared at least under --own")
    recorded.add_argument("--write-expected", metavar="FILE", help="write it")
    parser.add_argument("--own", metavar="DIR", help="count what is in files in it apart")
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


def find_clang(args, runner, empty):
    """(the command, the Compiler) for each target, the major version whose rules it gets, and a
    reason to skip instead. Raises SetupError if a Clang is there but does not work."""
    cmd = shlex.split(args.cc)
    if not cmd or shutil.which(cmd[0]) is None:
        return [], None, f"there is no {args.cc!r}"
    commands = [cmd + [f"--target={t}"] for t in args.target or []] or [cmd]
    # A GCC does not know `--target`.
    compiler = probe(runner, cmd, empty)
    if compiler is not None and compiler.clang_version() is None:
        return [], None, f"`{args.cc}` is no Clang but {compiler.version}"
    chosen = []
    for i, command in enumerate(commands):
        compiler = probe(runner, command, empty)
        if compiler is None or args.target and compiler.target != args.target[i]:
            raise SetupError(f"`{' '.join(command)}` does not work, or is for no target of subc")
        chosen.append((command, compiler))
    major, is_apple = compiler.clang_version()
    if (is_apple or major not in KNOWN_CLANGS) and not args.any_version:
        return [], None, f"the differences from {compiler.version} are not known, only those " \
            f"from Clang {' and '.join(map(str, KNOWN_CLANGS))}"
    return chosen, min(KNOWN_CLANGS, key=lambda v: abs(v - major)), None


def report(name, outcomes, items):
    """Print what came of the files of a target; return whether all is equal."""
    for item, outcome in zip(items, outcomes):
        for failure in outcome.failures:
            print(f"{item.name}: {failure}")
        for d in outcome.result.differences:
            print(f"{item.name}: {d.declaration}: {d.path}: {d.what}: {d.clang} | {d.subc}")
    results = [o.result for o in outcomes]
    counts = {**{"inputs": len(items)},
              **{n: sum(getattr(r, n) for r in results) for n in COUNTS[1:]}}
    print(f"{name}: compared " + ", ".join(f"{n} {k}" for k, n in counts.items()))
    refused = sum(o.refused for o in outcomes)
    if refused:
        print(f"  {refused} of the inputs refused, as the list says")
    own = sum((r.own for r in results), Counter())
    if own:
        print("  of them in the project " + ", ".join(f"{own[n]} {n}" for n in FLOORS))
    for title, field in (("rule", "rules"), ("not in Clang's output:", "not_in_clang"),
                         ("not in subc's dump:", "not_in_subc"), ("DIFFERENT:", "kinds")):
        total = sum((getattr(r, field) for r in results), Counter())
        for what, n in sorted(total.items()):
            print(f"  {title} {what} {n}")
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
    chosen, major, reason = find_clang(args, runner, empty)
    if reason:
        print(f"skipped: {reason}")
        return SKIPPED
    if shutil.which(args.subc) is None:
        raise SetupError(f"cannot run {args.subc!r}")
    limited = not sanitized(runner, args.subc, empty)
    if args.keep:
        os.makedirs(args.keep, exist_ok=True)

    tasks = []
    for command, compiler in chosen:
        label = compiler.version.split(".")[0].replace(" ", "-")
        setup = Setup(args.subc, command, compiler.target, major, label, args.includes, args.own,
                      runner, args.limits, limited, args.verbose, args.keep)
        items = [i for i in inputs if compiler.target in (i.targets or [compiler.target])
                 and major in (i.versions or [major])]
        if not items:
            raise SetupError(f"nothing to compare: no input is for {compiler.target} and {label}")
        tasks += [(setup, item) for item in items]
    outcomes = run_tasks(compare_input, tasks, args.jobs)

    ok, numbers = True, {}
    for command, compiler in chosen:
        mine = [(t, o) for t, o in zip(tasks, outcomes) if t[0].target == compiler.target]
        key = (compiler.target, mine[0][0][0].label)
        items, results = [t[1] for t, _ in mine], [o for _, o in mine]
        for item, outcome in mine:
            if not outcome.failures and under(item[1].path, args.own):
                outcome.result.own["files"] += 1
        ok = report(" ".join(key), results, items) and ok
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
