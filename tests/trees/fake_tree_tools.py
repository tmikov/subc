#!/usr/bin/env python3
"""
fake_tree_tools.py - plays subc and Clang for tests/trees/test_compare_trees.py, and captures what
the real ones write.

    fake_tree_tools.py --fake-name=subc|clang ARGUMENT...

subc's -E writes the C file after a line marker with its name alone; for the trees of such a text
subc writes the file NAME.trees and Clang NAME.clang-VERSION.json, both of the directory FAKE_DIR.
VERSION is that of the macros it tells, FAKE_VERSION: `18` (without it) or another number,
`apple-N`, `gcc`, or `none`, which fails; it writes the file of 18 for a version that has none. What
else they do is in FAKE_SUBC and FAKE_CLANG, each with words for the run that writes the trees
(after `E:` for subc's -E): `status=N`, `stderr=TEXT` with `_` for a space, `signal=NAME`,
`sleep=SECONDS`, `lines=N` (no more than the first N lines). With FAKE_SANITIZER subc starts only
without the limit of the address space. FAKE_ONLY is the one input that FAKE_SUBC and FAKE_CLANG are
for, all if it is not there. They log each run of theirs that is no question about themselves in
FAKE_LOG.

    fake_tree_tools.py --capture DIR --subc SUBC --clang CLANG...

writes these files for each C file in DIR, for each CLANG, for x86-64 Linux but for the files that
CAPTURED_FOR names. Of Clang's output only the places that tell the file of a declaration are kept
(all of them for the files of ALL_PLACES), and its ids are numbered.
Of Apple's clang there are two, NAME.clang-apple-21.json. That of apple.c is not written by this: it
is a part of what the real one wrote on a Mac. That of vla_folded.c is written here, and is not
Apple's: it is what the first CLANG makes of the C file with the changes of FOLDED, the numbers for
which Apple's takes the bounds.
"""

import os
import re
import resource
import signal
import sys
import time

sys.dont_write_bytecode = True

# What stands for the name of the file Clang was given.
TEXT_NAME = "@TEXT@"
# The files whose captures keep every place.
ALL_PLACES = ("files", "project", "project_new")
# {capture: its target}, where it is not the usual one.
CAPTURED_FOR = {"va_list": "aarch64-linux-gnu", "apple": "arm64-apple-macos"}
# {capture: [(a bound in the C file, that bound as Apple's clang has it with `-std=gnu11`)]}.
FOLDED = {"vla_folded": [("[k]", "[3]"), ("[k + ONE]", "[4]"), ("[(1, 2)]", "[2]"), ("[u]", "[3]"),
                     ("b[size]", "b[3]"), ("[size]", "[5]")]}


def behave(words):
    """Do what the words of FAKE_SUBC or FAKE_CLANG say; return (status, lines at most or None)."""
    status, lines = 0, None
    for word in words.split():
        key, _, value = word.partition("=")
        if key == "stderr":
            print(value.replace("_", " "), file=sys.stderr)
        elif key == "status":
            status = int(value)
        elif key == "lines":
            lines = int(value)
        elif key == "sleep":
            time.sleep(float(value))
        elif key == "signal":
            os.kill(os.getpid(), getattr(signal, value))
    return status, lines


def name_of(text):
    """The name of the capture that a preprocessed text is of."""
    with open(text, encoding="utf-8") as f:
        return re.match(r'# 1 "([^"]*)\.c"', f.readline()).group(1)


def words_for(variable, name):
    """The words of FAKE_SUBC or FAKE_CLANG for a run on the capture name."""
    return os.environ.get(variable, "") if os.environ.get("FAKE_ONLY", name) == name else ""


def write_captured(end, text, words):
    """Write the captured output for the preprocessed text; return the status."""
    name = name_of(text)
    status, count = behave(words)
    with open(os.path.join(os.environ["FAKE_DIR"], name + end), encoding="utf-8",
              newline="\n") as f:
        out = f.read().replace(TEXT_NAME, text)
    if count is not None:
        out = "".join(out.splitlines(keepends=True)[:count])
    if status == 0 or "lines=" in words:
        sys.stdout.write(out)
    return status


def log(name, args):
    """Log a run."""
    if "FAKE_LOG" in os.environ:
        with open(os.environ["FAKE_LOG"], "a", encoding="utf-8") as f:
            f.write(" ".join([name] + args) + "\n")


def starts():
    """The status of a program that has nothing to do: with FAKE_SANITIZER subc does not start if
    the limit of its address space is the script's."""
    if "FAKE_SANITIZER" in os.environ and \
            resource.getrlimit(resource.RLIMIT_AS)[0] == 4 * 1000 ** 3:
        print("AddressSanitizer failed to allocate", file=sys.stderr)
        return 1
    return 0


def play_subc(args):
    """subc."""
    if os.path.getsize(args[-1]) == 0:  # asked whether it runs at all
        return starts()
    log("subc", args)
    if starts():
        return 1
    if "-E" in args:
        name = os.path.basename(args[-1])
        words = words_for("FAKE_SUBC", name[:-2])
        with open(args[-1], encoding="utf-8") as f:
            text = f.read()
        status, count = behave(words[2:] if words.startswith("E:") else "")
        if status == 0 or count is not None:
            lines = f'# 1 "{name}"\n{text}'.splitlines(keepends=True)
            sys.stdout.write("".join(lines[:count]))
        return status
    words = words_for("FAKE_SUBC", name_of(args[-1]))
    return write_captured(".trees", args[-1], "" if words.startswith("E:") else words)


def play_clang(args):
    """Clang, or the compiler that FAKE_VERSION says."""
    version = os.environ.get("FAKE_VERSION", "18")
    target = next((a[len("--target="):] for a in args if a.startswith("--target=")),
                  "x86_64-linux-gnu")
    if "-dM" in args:
        if version == "none":
            print("a library is missing", file=sys.stderr)
            return 1
        macros = ["__x86_64__ 1" if target.startswith("x86") else "__aarch64__ 1",
                  "__APPLE__ 1" if "apple" in target else "__linux__ 1", "__GNUC__ 4"]
        if version != "gcc":
            number = version.replace("apple-", "")
            macros += ["__clang__ 1", f"__clang_major__ {number}", "__clang_minor__ 1"]
        if version.startswith("apple-"):
            macros.append(f"__apple_build_version__ {number}000099")
        print("".join(f"#define {m}\n" for m in macros), end="")
        return 0
    log("clang", args)
    words = words_for("FAKE_CLANG", name_of(args[-1]))
    if "-ast-dump=json" not in args:
        return behave(words)[0]
    end = f".clang-{version}.json"
    if not os.path.exists(os.path.join(os.environ["FAKE_DIR"], name_of(args[-1]) + end)):
        end = ".clang-18.json"
    return write_captured(end, args[-1], words)


# ---------------------------------------------------------------------------------------------
# Capturing


def without_places(j, depth=0):
    """Take the places off a node of Clang's and all that is in it, but for the names of the files
    of a declaration of the file scope."""
    if isinstance(j, list):
        for x in j:
            without_places(x, depth)
        return
    loc = j.pop("loc", None)
    j.pop("range", None)
    if depth == 1 and loc:
        kept = {"offset": 1}
        if "presumedFile" in loc:
            kept["presumedFile"] = loc["presumedFile"]
        # Where Clang has it.
        rest = {k: j.pop(k) for k in list(j) if k not in ("id", "kind")}
        j.update({"loc": kept, **rest})
    for field in ("inner", "array_filler"):
        without_places(j.get(field, []), depth + 1)


def capture(directory, subc, clangs):
    """Write the outputs of the real programs for the C files of directory."""
    # Not for the programs that are played, which start hundreds of times.
    import functools  # pylint: disable=import-outside-toplevel
    import json  # pylint: disable=import-outside-toplevel
    import subprocess  # pylint: disable=import-outside-toplevel

    def run(cmd):
        return subprocess.run(cmd, stdout=subprocess.PIPE, check=True).stdout.decode()

    for name in sorted(f[:-2] for f in os.listdir(directory) if f.endswith(".c")):
        base = os.path.join(directory, name)
        text = f"{base}.i"
        target = CAPTURED_FOR.get(name, "x86_64-linux-gnu")
        options = [f"--target={target}", "-w", "-fsyntax-only"]
        try:
            preprocessed = run([subc, options[0], "-E", f"{base}.c"]).replace(
                directory.rstrip("/") + "/", "")
            with open(text, "w", encoding="utf-8") as f:
                f.write(preprocessed)
            with open(f"{base}.trees", "w", encoding="utf-8") as f:
                f.write(run([subc] + options + ["-undef", "-Xsubc-dump-trees", text]))
            runs = [(clang, re.search(r"version (\d+)", run([clang, "--version"])).group(1), [])
                    for clang in clangs]
            if name in FOLDED:
                runs.append((clangs[0], "apple-21", FOLDED[name]))
            for clang, version, changes in runs:
                with open(text, "w", encoding="utf-8") as f:
                    f.write(functools.reduce(lambda t, change: t.replace(*change), changes,
                                             preprocessed))
                out = json.loads(run([clang] + options + [
                    "-x", "cpp-output", "-std=gnu11", "-Xclang", "-ast-dump=json", text]))
                if name not in ALL_PLACES:
                    without_places(out)
                numbers = {}
                out = re.sub(r'"0x[0-9a-f]+"',
                             lambda m: f'"{numbers.setdefault(m.group(0), 1 + len(numbers)):#x}"',
                             json.dumps(out, indent=2, ensure_ascii=False))
                with open(f"{base}.clang-{version}.json", "w", encoding="utf-8") as f:
                    f.write(out.replace(json.dumps(text), f'"{TEXT_NAME}"') + "\n")
        finally:
            if os.path.exists(text):
                os.remove(text)


def main(argv):
    """The program."""
    if argv[0] == "--capture":
        capture(argv[1], argv[3], argv[5:])
        return 0
    name = argv[0].partition("=")[2]
    return play_subc(argv[1:]) if name == "subc" else play_clang(argv[1:])


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
