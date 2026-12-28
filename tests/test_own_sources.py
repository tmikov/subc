#!/usr/bin/env python3
"""
test_own_sources.py - tests of tests/own_sources.py: what it takes for a failure, and which errors
it knows with --unsupported-outside.

Each case runs the script on a directory of source files of its own, most of them empty, with a
fake subc: a shell script that writes what comments of the file say and ends as they say.

Usage: test_own_sources.py [PATTERN]   (runs the cases whose names contain PATTERN)
"""

import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(HERE, "own_sources.py")
TIMEOUT = 100  # seconds, for one run
FILES = 100  # as many as the script wants at least

# The fake subc. Its last argument is the source file, where `// err: TEXT` is a line of its
# diagnostics, `// status: N` its exit status and `// stops` a parser that stops early.
FAKE_SUBC = r"""#!/bin/sh
for file; do :; done
sed -n 's|^// err: ||p' "$file" >&2
grep -q '^// stops' "$file" || echo "var own_sources_end 'int' external 9:9"
exit "$(sed -n 's|^// status: ||p' "$file" | grep . || echo 0)"
"""

FAILED = []
CASE = ""  # the name of the case that runs


def check(cond, what):
    """Record a failed check."""
    if not cond:
        FAILED.append(what)
        print(f"  FAILED: {CASE}: {what}")


def error(path, line, what="'asm' is not supported yet", kind="error", chain=True):
    """The lines of an error in a file, with those that a header has before it, its source line and
    a note."""
    return ([f"In file included from {{own}}/src/a.c:{line}:",
             "In file included from {system}/stdlib.h:7:"] if chain else []) + \
        [f"{path}:{line}:2: {kind}: {what}", "  asm(\"bswap\");", "  ^",
         f"{path}:1:1: note: expanded from macro 'SWAP'", "#define SWAP", "^"]


ASM = "{system}/swap.h"


def source(lines, status=1, stops=False):
    """A source file for which subc writes lines and ends with status."""
    return "".join([*(f"// err: {x}\n" for x in lines), f"// status: {status}\n",
                    "// stops\n" if stops else ""])


def run(sources, known=True, files=FILES):
    """Run the script on sources, {name: text}, and empty files, with --unsupported-outside if
    known; in the texts, {own} is the directory of the project and {system} one outside of it.
    Return (status, output), with those directories as they are in the texts."""
    with tempfile.TemporaryDirectory(prefix="subc-own-sources-test-") as tmp:
        tmp = os.path.realpath(tmp)
        # The name of the one starts with that of the other.
        own, system = os.path.join(tmp, "own"), os.path.join(tmp, "own-not")
        os.makedirs(os.path.join(own, "src"))
        os.symlink("own", os.path.join(tmp, "link"))
        subc = os.path.join(tmp, "subc")
        with open(subc, "w", encoding="utf-8") as f:
            f.write(FAKE_SUBC)
        os.chmod(subc, 0o755)
        texts = {**{f"empty{i:03}.c": "" for i in range(files - len(sources))}, **sources}
        for name, text in texts.items():
            with open(os.path.join(own, "src", name), "w", encoding="utf-8") as f:
                f.write(text.replace("{own}", own).replace("{system}", system))
        p = subprocess.run([sys.executable, "-B", SCRIPT, "--subc", subc,
                            "--dir", os.path.join(own, "src"),
                            *(["--unsupported-outside", os.path.join(tmp, "link")] if known
                              else [])],
                           stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, encoding="utf-8", timeout=TIMEOUT, check=False)
        return p.returncode, p.stdout.replace(system, "{system}").replace(own, "{own}")


def expect_ok(sources, output, **options):
    """Check that the script passes, with the output."""
    status, out = run(sources, **options)
    check(status == 0 and out == output, f"status {status}, output:\n{out}")


def expect_failure(sources, *texts, **options):
    """Check that a.c alone fails, with the texts in the output; return the output."""
    status, out = run(sources, **options)
    check(status == 1 and out.count("FAIL ") == 1 and "FAIL {own}/src/a.c: " in out,
          f"status {status}, output:\n{out}")
    for text in texts:
        check(text in out, f"`{text}` in the output:\n{out}")
    return out


def case_nothing_wrong():
    """No diagnostic, with the option and without."""
    for known in (False, True):
        expect_ok({}, "100 files, 0 known errors: OK\n", known=known)


def case_failures():
    """Any diagnostic, status or early end fails, with the option too."""
    for known in (False, True):
        expect_failure({"a.c": source(["x.c:1:1: warning: w"], status=0)}, "x.c:1:1: warning: w",
                       known=known)
        expect_failure({"a.c": source([], status=1)}, "status 1", known=known)
        expect_failure({"a.c": source([], status=0, stops=True)}, "not parsed to its end",
                       known=known)
    status, out = run({}, files=FILES - 1)
    check(status == 1 and "only 99 files" in out, out)


def case_known():
    """Errors of what is not supported yet in headers of the system are known: each place is named
    once, with the number of files."""
    both = source(error(ASM, 66) + error(ASM, 101, chain=False))
    twice = source(error(ASM, 66) + error(ASM, 66, chain=False))
    expect_ok({"a.c": both, "b.c": both, "c.c": twice},
              "known, in 2 files: {system}/swap.h:101:2: error: 'asm' is not supported yet\n"
              "known, in 3 files: {system}/swap.h:66:2: error: 'asm' is not supported yet\n"
              "100 files, 2 known errors: OK\n")


def case_not_without_the_option():
    """No error is known without the option."""
    out = expect_failure({"a.c": source(error(ASM, 66))}, "swap.h:66:2: error: 'asm'", known=False)
    check("100 files, 0 known errors: FAILED\n" in out, out)


def case_own_files():
    """An error of what is not supported yet in a file of the project is not known, by any path."""
    for path in ("{own}/src/a.c", "{own}/external/x.h", "{system}/../own/x.h",
                 "{system}/../link/x.h"):
        expect_failure({"a.c": source(error(path, 5))}, ":5:2: error: 'asm'")


def case_others_beside_known():
    """Another diagnostic of a file with a known error fails, before it and after it, and is all
    that is shown."""
    others = {
        "an error": error(ASM, 7, "expected expression"),
        "a warning": error(ASM, 7, kind="warning"),
        "a fatal error": error(ASM, 7, kind="fatal error"),
        "an error of our own": error("{own}/src/a.c", 7, chain=False),
        "an error of no place": ["fatal error: too many errors emitted, stopping now"],
        "an error about it": error(ASM, 7, "'asm' is not supported yet here"),
    }
    for what, other in others.items():
        for lines in (error(ASM, 66) + other, other + error(ASM, 66)):
            out = expect_failure({"a.c": source(lines)}, "known, in 1 files: {system}/swap.h:66:2")
            shown = out.partition("status 1\n")[2]
            check(shown == "\n".join(other)
                  + "\n\n100 files, 1 known errors: FAILED\n", f"{what}: shown:\n{shown}")


def case_status_and_end_with_known():
    """With known errors the status is 1, and the file is parsed to its end."""
    for status in (0, 2, 139):
        expect_failure({"a.c": source(error(ASM, 66), status=status)}, f"status {status}")
    expect_failure({"a.c": source(error(ASM, 66), stops=True)}, "not parsed to its end")


def main(argv):
    """Run the cases."""
    global CASE
    for name, func in list(globals().items()):
        if name.startswith("case_") and (not argv or argv[0] in name):
            CASE = name
            print(name, flush=True)
            func()
    print(f"{len(FAILED)} checks failed" if FAILED else "all checks passed")
    return 1 if FAILED else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
