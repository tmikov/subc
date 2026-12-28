#!/usr/bin/env python3
"""The tests of the copies of subc's own headers: those that cmake/SyncFiles.cmake makes in the
directory of the build, on trees of their own, and those of an installation.

Usage: test_header_copies.py --cmake CMAKE --source DIR --build DIR [--config CONFIG]

  --cmake CMAKE    the cmake executable
  --source DIR     the root of the sources
  --build DIR      the directory of the build, which is up to date
  --config CONFIG  its configuration
"""

import argparse
import os
import subprocess
import sys
import tempfile

TIMEOUT = 120  # seconds, for one command

failures = 0


def check(what, ok, detail=""):
    """Count and print a failure."""
    global failures
    if not ok:
        failures += 1
        print(f"FAIL {what}" + (f": {detail}" if detail != "" else ""))


def run(cmd, cwd=None):
    """Run cmd in the directory cwd; return (status, what it wrote)."""
    p = subprocess.run(cmd, cwd=cwd, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, encoding="utf-8", errors="replace",
                       timeout=TIMEOUT)
    return p.returncode, p.stdout


def write_tree(root, files):
    """Write files, {the path from root: the text}."""
    for name, text in files.items():
        path = os.path.join(root, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as f:
            f.write(text)


def read_tree(root):
    """{the path from root: the text, or None for a directory} of all that is under root."""
    tree = {}
    for d, dirs, files in os.walk(root):
        for name in dirs:
            tree[os.path.relpath(os.path.join(d, name), root)] = None
        for name in files:
            path = os.path.join(d, name)
            with open(path, encoding="utf-8") as f:
                tree[os.path.relpath(path, root)] = f.read()
    return tree


def test_sync(cmake, script, tmp):
    """Copy a list of files over what a directory may hold already."""
    source, dest = os.path.join(tmp, "source"), os.path.join(tmp, "dest")
    listed = os.path.join(tmp, "list")
    write_tree(source, {"a.h": "a", "b.h": "b", "sys/c.h": "c", "sys/deep/d.h": "d",
                        "sys/other.h": "o"})

    def sync(names):
        """Make dest hold the files names; return what it holds then."""
        with open(listed, "w", encoding="utf-8") as f:
            f.write("".join(n + "\n" for n in names))
        status, out = run([cmake, f"-DSOURCE_DIR={source}", f"-DDEST_DIR={dest}",
                           f"-DLIST_FILE={listed}", "-P", script])
        check(f"sync of {names}", status == 0, out)
        return read_tree(dest)

    every = {"a.h": "a", "b.h": "b", "sys": None, "sys/c.h": "c", "sys/deep": None,
             "sys/deep/d.h": "d"}
    names = ["a.h", "b.h", "sys/c.h", "sys/deep/d.h"]
    found = sync(["a.h", "b.h"])
    check("files at the top", found == {"a.h": "a", "b.h": "b"}, found)
    found = sync(names)
    check("files in directories, added", found == every, found)
    if found != every:
        return

    times = {n: os.stat(os.path.join(dest, n)).st_mtime_ns for n in every}
    sync(names)
    for n, t in times.items():
        check(f"{n} is not written again", os.stat(os.path.join(dest, n)).st_mtime_ns == t)

    write_tree(dest, {"a.h": "changed", "sys/c.h": "changed", "old.h": "", ".hidden": "",
                      "sys/old.h": "", "sys/.hidden": "", "sys/none/x.h": "", "none/x.h": ""})
    os.remove(os.path.join(dest, "sys/deep/d.h"))
    found = sync(names)
    check("changed and missing files come back, others go", found == every, found)

    found = sync(["a.h", "sys/c.h"])
    check("files taken off the list go", found == {"a.h": "a", "sys": None, "sys/c.h": "c"}, found)
    found = sync(["a.h"])
    check("so does an empty directory", found == {"a.h": "a"}, found)

    write_tree(dest, {"sys": "a file", "b.h/x": "in a directory"})
    found = sync(names)
    check("a file in the place of a directory, and the reverse", found == every, found)

    outside = os.path.join(tmp, "outside")
    write_tree(outside, {"keep.h": "k"})
    sync(["a.h"])
    os.symlink(outside, os.path.join(dest, "sys"))
    found = sync(names)
    check("a link in the place of a directory", found == every, found)
    check("what a link leads to is not touched", read_tree(outside) == {"keep.h": "k"})


def test_sync_refused(cmake, script, tmp):
    """What the script does not take: it stops before it removes anything."""
    source, dest = os.path.join(tmp, "source"), os.path.join(tmp, "dest")
    listed = os.path.join(tmp, "list")
    write_tree(source, {"a.h": "a", "sys/c.h": "c"})
    there = {"a.h": "old", "keep.h": "k", "dir": None, "dir/keep.h": "k"}
    write_tree(dest, {n: text for n, text in there.items() if text is not None})

    def refused(what, dest_arg, names, message):
        """Give the script dest_arg, which is dest or leads there from tmp, and the list names."""
        with open(listed, "w", encoding="utf-8") as f:
            f.write("".join(n + "\n" for n in names))
        status, out = run([cmake, f"-DSOURCE_DIR={source}", f"-DDEST_DIR={dest_arg}",
                           f"-DLIST_FILE={listed}", "-P", script], cwd=tmp)
        # CMake breaks the lines of a message.
        check(f"{what} is an error", status != 0 and message in " ".join(out.split()), out)
        found = read_tree(dest)
        check(f"{what}: nothing is touched", found == there, found)

    # An empty name of the directory is refused for the same reason. Never try that one: if it were
    # not refused, the script would empty the root of the file system.
    refused("a relative directory", "dest", ["a.h"], "DEST_DIR is not an absolute path")
    refused("a listed file that is not there", dest, ["a.h", "sys/none.h"],
            "sys/none.h is not a file")
    refused("a listed directory", dest, ["a.h", "sys"], "sys is not a file")


def read_bytes(path):
    """The contents of the file path, or None if there is none."""
    try:
        with open(path, "rb") as f:
            return f.read()
    except FileNotFoundError:
        return None


def install(cmake, build, config, prefix):
    """Install build under prefix; return (status, what it wrote). The list of installed files that
    CMake leaves in build is the one that was there before."""
    manifest = os.path.join(build, "install_manifest.txt")
    before = read_bytes(manifest)
    try:
        return run([cmake, "--install", build, "--prefix", prefix]
                   + (["--config", config] if config else []))
    finally:
        if before is not None:
            with open(manifest, "wb") as f:
                f.write(before)
        elif os.path.exists(manifest):
            os.remove(manifest)


def test_install(cmake, build, config, headers, tmp):
    """Install subc: its headers are those of the sources, and it finds them."""
    prefix = os.path.join(tmp, "prefix")
    before = read_bytes(os.path.join(build, "install_manifest.txt"))
    status, out = install(cmake, build, config, prefix)
    check("installation", status == 0, out)
    check("the build's list of installed files is the same",
          read_bytes(os.path.join(build, "install_manifest.txt")) == before)
    if status != 0:
        return
    include = os.path.join(prefix, "lib", "subc", "include")
    want = read_tree(headers)
    check("lib/include is in the build", read_tree(os.path.join(build, "lib/subc/include")) == want)
    check("lib/include is installed", read_tree(include) == want)
    write_tree(tmp, {"main.c": "#if !__has_include(<sys/cdefs.h>)\n#error\n#endif\n"
                               "#include <stddef.h>\n"})
    status, out = run([os.path.join(prefix, "bin", "subc"), "-E", "-nostdlibinc",
                       os.path.join(tmp, "main.c")])
    marker = f'# 1 "{os.path.realpath(include)}/stddef.h" 1 3'
    check("the installed subc finds them", status == 0 and marker in out.splitlines(), out)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--cmake", required=True, help="the cmake executable")
    ap.add_argument("--source", required=True, help="the root of the sources")
    ap.add_argument("--build", required=True, help="the directory of the build")
    ap.add_argument("--config", help="its configuration")
    args = ap.parse_args()
    with tempfile.TemporaryDirectory(prefix="subc-headers-") as tmp:
        test_sync(args.cmake, os.path.join(args.source, "cmake", "SyncFiles.cmake"), tmp)
    with tempfile.TemporaryDirectory(prefix="subc-headers-") as tmp:
        test_sync_refused(args.cmake, os.path.join(args.source, "cmake", "SyncFiles.cmake"), tmp)
    with tempfile.TemporaryDirectory(prefix="subc-headers-") as tmp:
        test_install(args.cmake, args.build, args.config,
                     os.path.join(args.source, "lib", "include"), tmp)
    print("FAILED" if failures else "OK")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
