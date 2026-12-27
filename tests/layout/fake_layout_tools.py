#!/usr/bin/env python3
"""
fake_layout_tools.py - subc and the reference compilers, played for the tests of
tests/layout/check_layout_assertions.py, so that they need neither.

Usage: fake_layout_tools.py --fake-name=NAME <options> FILE

NAME `subc`: with -E it prints FILE after a line marker, then a line `// -DNAME` for each -D
option; with -Xsubc-layout-asserts it prints the assertions' marker and the lines of FAKE_ASSERTS
(by default those of DEFAULT_ASSERTS), with -Xsubc-bit-field-objects the objects' marker and the
lines of FAKE_OBJECTS (none by default), status 0; but for a source that holds `fixture bad`, or
with the option -DFAIL, an error and nothing else, status 1.

Any other NAME is a compiler: gcc, cc, aarch64-linux-gnu-gcc, x86_64-linux-gnu-gcc or clang. What
it is, `ARCH-SYSTEM-FAMILY` (`x86_64-linux-gcc`, `aarch64-apple-clang`, ...), comes from the
environment variable FAKE_IDENTITY_<NAME> (`-` in NAME as `_`), else from its name: gcc, cc and
x86_64-linux-gnu-gcc are x86_64-linux-gcc, aarch64-linux-gnu-gcc aarch64-linux-gcc, clang what
its --target= names; `-arch ARCH` makes it an ARCH-apple compiler of its family. With -dM -E it
prints the macros that tell what it is. It rejects a preprocessed text without the options that
the check gives every compilation. With -fsyntax-only it fails each assertion of 0 after the
assertions' marker, each one (or each declaration that is one, by an error about its type) whose
message FAKE_FAIL names for it (`FAMILY@TARGET=MESSAGE|...`, FAMILY `gcc` or `clang`, TARGET a
target name or `*`), as GCC each one whose message starts with `clang: ` or `clang23: `, and
without C23's typing (below) each one whose message starts with `c23: ` or `clang23: `, printing
the error as GCC or Clang does; status 1 if it printed an error. If FAKE_FAIL_IF is set, FAKE_FAIL
applies only to a file that holds its text. A Clang for a target FAKE_C23_ENUMS names (targets
separated by spaces, or `*`), and a GCC for one that FAKE_NO_C23_ENUMS does not, types enumeration
constants as C23 does: of the check script's two probes (sources that hold `enum G { G0 = 0, G1 =
0x80000000 }`), it passes the one that asserts G0 `unsigned int` and fails the one that asserts
`int` (any other compiler the reverse). With -S it writes subc's objects to the -o file, as
tests/sweep/fake_pp.py does, each with the bits that subc says, but for those that FAKE_BITS names
for it (`FAMILY@TARGET=SYMBOL:BIT BIT...|...`), which have the bits given; it fails nothing then.
The modes below but hang-probe and probe-broken leave the probes alone. Each compilation is logged
as `NAME TARGET FAMILY` to the file FAKE_LOG if it is set.

FAKE_MODE changes what the compilers do when they compile (not when they are probed):
  good          as above (the default);
  error-before  an error at line 2 of the file, before the assertions, status 1;
  fail-quiet    status 1 without an error;
  early         status 0, without having read the file;
  crash         kills itself with SIGKILL;
  hang          sleeps 30 seconds;
  hang-child    the first compilation to create the file FAKE_CHILD_PID starts a process that
                sleeps 30 seconds, writes its pid to that file, and sleeps 30 seconds; the
                others are as in good;
  orphan-child  the first compilation to create the file FAKE_CHILD_PID starts a process that
                sleeps 30 seconds, writes its pid to that file, and goes on as in good;
  hang-probe    sleeps 30 seconds on the check script's probes, else as in good;
  probe-broken  fails both probes with an error that is not their assertion's, else as in good.
and what subc does: subc-malformed adds a line that is no assertion; subc-no-marker leaves the
assertions' marker out; subc-no-objects leaves the objects' marker out; subc-no-error accepts a
source that holds `fixture bad`; subc-asserts-after-error prints its assertions after that
error; subc-dies kills itself after that error with SIGSEGV, and subc-reports exits after it with
the status that ASAN_OPTIONS gives, as a sanitizer does; subc-sanitized aborts as a subc built with AddressSanitizer does under a limit of its
address space. In the mode require-limit, subc and the compilers report an error if their
address space is not limited; in the mode check-env, subc reports an error unless SDKROOT names
the constructed SDK of the FileCheck tests and MACOSX_DEPLOYMENT_TARGET is not set, and the
compilers (probed or compiling) fail unless SDKROOT is `caller-sdk`.

subc appends a line `PPID ARGS...` (the pid of its parent and its arguments) to the file
FAKE_SUBC_LOG if it is set.
"""

import os
import resource
import signal
import subprocess
import sys
import time

sys.path.append(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                             "sweep"))

from fake_pp import assembly, failure, message_of

MARKER = '# 1 "subc-assertions"'
OBJECT_MARKER = '# 1 "subc-bit-fields"'
DEFAULT_ASSERTS = [
    '_Static_assert(sizeof(struct S) == 4, "sizeof struct S");',
    '_Static_assert(_Alignof(struct S) == 4, "_Alignof struct S");',
    '_Static_assert(__builtin_offsetof(struct S, a) == 0, "offsetof struct S a");',
    '_Static_assert(_Generic(X, int: 1, default: 0), "type X");',
]
TARGETS = {
    ("x86_64", "linux"): "x86_64-linux-gnu",
    ("aarch64", "linux"): "aarch64-linux-gnu",
    ("aarch64", "apple"): "arm64-apple-macos",
    ("x86_64", "apple"): "x86_64-apple-macos",
}


def limited():
    """Whether the address space of this process is limited."""
    return resource.getrlimit(resource.RLIMIT_AS)[0] != resource.RLIM_INFINITY


def require_limit(path):
    """In the mode require-limit, report an error if the address space is not limited; return
    whether it did."""
    if os.environ.get("FAKE_MODE") == "require-limit" and not limited():
        sys.stderr.write(f"{path}:1:1: error: no limit of the address space\n")
        return True
    return False


def log(text):
    path = os.environ.get("FAKE_LOG")
    if path:
        with open(path, "a") as f:
            f.write(text + "\n")


def subc(args):
    path = args[-1]
    with open(path) as f:
        text = f.read()
    mode = os.environ.get("FAKE_MODE", "good")
    if os.environ.get("FAKE_SUBC_LOG"):
        with open(os.environ["FAKE_SUBC_LOG"], "a") as f:
            f.write(" ".join([str(os.getppid())] + args) + "\n")
    if mode == "check-env" and (
            not os.environ.get("SDKROOT", "").endswith("macos-bare-sdk") or
            "MACOSX_DEPLOYMENT_TARGET" in os.environ):
        sys.stderr.write(f"{path}:1:1: error: not the environment of the FileCheck tests\n")
        return 1
    if mode == "subc-sanitized" and limited():
        sys.stderr.write("==1==ERROR: AddressSanitizer failed to allocate 0xdfff0001000 bytes\n")
        sys.stderr.flush()
        os.abort()
    if require_limit(path):
        return 1
    if "-E" in args:
        defines = "".join(f"// {a}\n" for a in args if a.startswith("-D"))
        sys.stdout.write(f'# 1 "{path}"\n{text}{defines}')
        return 0
    asserts = os.environ.get("FAKE_ASSERTS")
    lines = asserts.split("\n") if asserts is not None else DEFAULT_ASSERTS
    if mode == "subc-malformed":
        lines = lines + ["int not_an_assertion;"]
    status = 0
    if ("fixture bad" in text or "-DFAIL" in args) and mode != "subc-no-error":
        sys.stderr.write(f"{path}:1:1: error: a bad fixture\n")
        sys.stderr.flush()
        if mode == "subc-dies":
            os.kill(os.getpid(), signal.SIGSEGV)
        if mode == "subc-reports":
            return int(os.environ.get("ASAN_OPTIONS", "exitcode=1").split("exitcode=")[-1])
        if mode != "subc-asserts-after-error":
            return 1
        status = 1
    if "-Xsubc-bit-field-objects" in args and mode != "subc-no-objects":
        lines = lines + [OBJECT_MARKER] + os.environ.get("FAKE_OBJECTS", "").split("\n")
    if mode != "subc-no-marker":
        lines = [MARKER] + lines
    sys.stdout.write("".join(l + "\n" for l in lines if l))
    return status


def identity(name, args):
    """(architecture, system, family) of the compiler."""
    ident = os.environ.get("FAKE_IDENTITY_" + name.replace("-", "_"))
    if ident:
        arch, system, family = ident.split("-")
    elif name == "clang":
        target = next(a.split("=", 1)[1] for a in args if a.startswith("--target="))
        arch = "aarch64" if target.startswith(("aarch64", "arm64")) else "x86_64"
        system = "apple" if "apple" in target else "linux"
        family = "clang"
    elif name == "aarch64-linux-gnu-gcc":
        arch, system, family = "aarch64", "linux", "gcc"
    else:
        arch, system, family = "x86_64", "linux", "gcc"
    if "-arch" in args:
        arch = {"arm64": "aarch64"}.get(args[args.index("-arch") + 1],
                                        args[args.index("-arch") + 1])
        system = "apple"
    return arch, system, family


def compiler(name, args):
    arch, system, family = identity(name, args)
    target = TARGETS[(arch, system)]
    if os.environ.get("FAKE_MODE") == "check-env" and os.environ.get("SDKROOT") != "caller-sdk":
        sys.stderr.write("error: not the caller's environment\n")
        return 1
    if "-dM" in args:
        print("#define __GNUC__ 4")
        print(f"#define __{arch}__ 1")
        print("#define __linux__ 1" if system == "linux" else "#define __APPLE__ 1")
        if family == "clang":
            print("#define __clang__ 1")
        return 0
    path = args[-1]
    log(f"{name} {target} {family}")
    if require_limit(path):
        return 1
    mode = os.environ.get("FAKE_MODE", "good")
    with open(path) as f:
        compiled = f.read()
    named = os.environ.get("FAKE_C23_ENUMS" if family == "clang" else "FAKE_NO_C23_ENUMS", "")
    c23 = any(t in ("*", target) for t in named.split()) == (family == "clang")
    if "enum G { G0 = 0, G1 = 0x80000000 }" in compiled:
        if mode == "hang-probe":
            time.sleep(30)
        if mode == "probe-broken":
            sys.stderr.write("bad.h:1:27: error: expected expression\n")
            return 1
        if ("unsigned int: 1" in compiled) != c23:
            sys.stderr.write(f"{path}:2:16: error: static assertion failed\n")
            return 1
        return 0
    if "-x cpp-output -std=gnu11 -w" not in " ".join(args):
        sys.stderr.write(f"{path}:1:1: error: not the options of every compilation\n")
        return 1
    if mode == "early":
        return 0
    if mode == "error-before":
        sys.stderr.write(f"{path}:2:1: error: unknown type name 'oops'\n")
        return 1
    if mode == "fail-quiet":
        return 1
    if mode == "crash":
        os.kill(os.getpid(), signal.SIGKILL)
    if mode == "hang":
        time.sleep(30)
    if mode == "orphan-child":
        try:
            fd = os.open(os.environ["FAKE_CHILD_PID"], os.O_WRONLY | os.O_CREAT | os.O_EXCL)
        except FileExistsError:
            fd = None
        if fd is not None:
            child = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(30)"],
                                     stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            os.write(fd, str(child.pid).encode())
            os.close(fd)
    if mode == "hang-child":
        try:
            fd = os.open(os.environ["FAKE_CHILD_PID"], os.O_WRONLY | os.O_CREAT | os.O_EXCL)
        except FileExistsError:
            fd = None
        if fd is not None:
            child = subprocess.Popen([sys.executable, "-c", "import time; time.sleep(30)"])
            os.write(fd, str(child.pid).encode())
            os.close(fd)
            time.sleep(30)
    if "-S" in args:
        bits = {}
        for item in filter(None, os.environ.get("FAKE_BITS", "").split("|")):
            who, what = item.split("=")
            if who == f"{family}@{target}":
                symbol, found = what.split(":")
                bits[symbol] = [int(b) for b in found.split()]
        with open(args[args.index("-o") + 1], "w") as f:
            f.write(assembly(compiled.split(OBJECT_MARKER)[1], bits, system == "apple"))
        return 0
    fail = set()
    fail_if = os.environ.get("FAKE_FAIL_IF")
    for item in os.environ.get("FAKE_FAIL", "").split("|") if fail_if in (None, "") or \
            fail_if in compiled else []:
        if "=" in item:
            who, msg = item.split("=", 1)
            fam, tgt = who.split("@", 1)
            if fam == family and tgt in ("*", target):
                fail.add(msg)
    with open(path) as f:
        lines = f.read().splitlines()
    status = 0
    if MARKER in lines:
        for n, line in enumerate(lines[lines.index(MARKER) + 1:], 1):
            msg = message_of(line)
            others = (("clang: ", "clang23: ") if family == "gcc" else ()) + \
                (() if c23 else ("c23: ", "clang23: "))
            if msg in fail or msg.startswith(others) or "_Static_assert(0," in line:
                status = 1
                if line.startswith("extern "):
                    sys.stderr.write(f"subc-assertions:{n}:1: error: {failure(line, msg)}\n")
                elif family == "gcc":
                    sys.stderr.write(f'subc-assertions:{n}:1: error: static assertion failed: '
                                     f'"{msg}"\n')
                else:
                    sys.stderr.write(f"subc-assertions:{n}:16: error: static assertion failed due "
                                     f"to requirement '...': {msg}\n")
    return status


def main():
    name = sys.argv[1].split("=", 1)[1]
    args = sys.argv[2:]
    return subc(args) if name == "subc" else compiler(name, args)


if __name__ == "__main__":
    sys.exit(main())
