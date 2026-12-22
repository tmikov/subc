"""
reference_compilers.py - running subc and the reference compilers, GCC and Clang, and telling
what a compiler is by its predefined macros.

Shared by tests/layout/check_layout_assertions.py and the --parse mode of
utils/sweep-system-headers.py; not a program. It needs Python 3.8 or later.
"""

import os
import signal
import subprocess
import sys
import tempfile
import time

try:
    import resource
except ImportError:  # not a POSIX system
    resource = None

# The targets of subc, by the names it has for them.
TARGETS = ["x86_64-linux-gnu", "aarch64-linux-gnu", "arm64-apple-macos", "x86_64-apple-macos"]
# The target of each (architecture, system) a compiler's macros tell.
TARGET_OF = {
    ("x86_64", "linux"): "x86_64-linux-gnu",
    ("aarch64", "linux"): "aarch64-linux-gnu",
    ("aarch64", "apple"): "arm64-apple-macos",
    ("x86_64", "apple"): "x86_64-apple-macos",
}
# The address space of a process, in bytes, on Linux.
ADDRESS_SPACE_LIMIT = 4 * 1000 * 1000 * 1000


def reference_family(target):
    """The family of the reference compiler of a target."""
    return "clang" if "apple" in target else "gcc"


# ---------------------------------------------------------------------------------------------
# Processes


def limit_child():
    """Run in the child before it executes the command: limit its address space."""
    resource.setrlimit(resource.RLIMIT_AS, (ADDRESS_SPACE_LIMIT, ADDRESS_SPACE_LIMIT))


class Runner:
    """Runs processes with the time limit and, on Linux, the address space limit; subc and the
    compilers each with an environment of its own. The limit is set between fork and exec, so
    only a process with one thread may run anything with it."""

    def __init__(self, timeout, subc_env=None, compiler_env=None):
        """timeout is in seconds; an environment that is None is the caller's."""
        self.timeout = timeout
        self.limit = limit_child if resource is not None and sys.platform.startswith("linux") \
            else None
        self.subc_env = subc_env
        self.compiler_env = compiler_env

    def run(self, cmd, limit_memory=True, subc=False):
        """Run cmd; return (status, stdout, stderr), status None if it could not run or ran out
        of time, with the reason in stderr. Without limit_memory, its address space is not
        limited; with subc, it gets subc's environment. On a timeout its whole session is
        killed."""
        return self.run_all([cmd], limit_memory, subc)[0]

    def run_all(self, cmds, limit_memory=True, subc=False):
        """Run the commands at once, each as run() does, within one time limit; return their
        results in order. Their output goes to files, so that none waits for its pipe to be
        read. Once a command has exited, its session is killed, so that nothing it started
        outlives it."""
        started = []
        for cmd in cmds:
            out, err = tempfile.TemporaryFile(), tempfile.TemporaryFile()
            try:
                p = subprocess.Popen(cmd, stdin=subprocess.DEVNULL, stdout=out, stderr=err,
                                     env=self.subc_env if subc else self.compiler_env,
                                     start_new_session=True,
                                     preexec_fn=self.limit if limit_memory else None)
            except FileNotFoundError:
                p = f"cannot run {cmd[0]!r}"
            except OSError as e:
                p = f"cannot run {cmd[0]!r}: {e}"
            started.append((cmd, p, out, err))
        deadline = time.monotonic() + self.timeout
        results = []
        for cmd, p, out, err in started:
            with out, err:
                if isinstance(p, str):
                    results.append((None, "", p))
                    continue
                try:
                    p.wait(timeout=max(0.0, deadline - time.monotonic()))
                except subprocess.TimeoutExpired:
                    kill_session(p)
                    p.wait()
                    results.append((None, "", f"`{' '.join(cmd)}` ran out of time "
                                                f"({self.timeout} s)"))
                    continue
                kill_session(p)  # whatever it started and left running
                text = []
                for f in (out, err):
                    f.seek(0)
                    text.append(f.read().decode(errors="replace"))
                o, e = text
                if p.returncode < 0:
                    results.append((None, o, f"`{' '.join(cmd)}` was killed by signal "
                                             f"{-p.returncode}" +
                                    (f"\n{e.strip()}" if e.strip() else "")))
                else:
                    results.append((p.returncode, o, e))
        return results


def kill_session(p):
    """Kill the process p and every process of its session (p leads it)."""
    try:
        os.killpg(p.pid, signal.SIGKILL)
    except (ProcessLookupError, PermissionError, AttributeError):
        p.kill()


def sanitized(runner, subc, workdir):
    """Whether subc is built with a sanitizer, which reserves more address space than the
    limit and so does not start under it."""
    if runner.limit is None:
        return False
    empty = os.path.join(workdir, "empty.c")
    cmd = [subc, "-fsyntax-only", "--target=x86_64-linux-gnu", empty]
    status, _, err = runner.run(cmd, subc=True)
    return status != 0 and "Sanitizer" in err and runner.run(cmd, False, subc=True)[0] == 0


# ---------------------------------------------------------------------------------------------
# Compilers


class Compiler:
    """A reference compiler: its command, what it is and the target it serves."""

    def __init__(self, cmd, family, target):
        self.cmd = cmd
        self.family = family  # "gcc" or "clang"
        self.target = target
        self.c23_enums = False  # a Clang that types enumeration constants as C23

    def name(self):
        """The command, for the messages."""
        return " ".join(self.cmd)


def probe(runner, cmd, empty):
    """The Compiler cmd is, from its predefined macros, or None if it does not run or serves no
    target."""
    status, out, _ = runner.run(cmd + ["-dM", "-E", "-x", "c", empty])
    if status != 0:
        return None
    macros = {l.split()[1] for l in out.splitlines() if l.startswith("#define ") and
              len(l.split()) >= 2}
    arch = "x86_64" if "__x86_64__" in macros else "aarch64" if "__aarch64__" in macros else None
    system = "linux" if "__linux__" in macros else "apple" if "__APPLE__" in macros else None
    target = TARGET_OF.get((arch, system))
    if target is None or "__GNUC__" not in macros:
        return None
    return Compiler(cmd, "clang" if "__clang__" in macros else "gcc", target)


# Clang 18 gives G0 the type `int`; C23, and a Clang that follows it, the enumeration's,
# `unsigned int`: the probe asks each in turn, and exactly one must hold.
ENUM_TYPING_PROBE = """enum G { G0 = 0, G1 = 0x80000000 };
_Static_assert(_Generic(G0, %s: 1, default: 0), "");
"""


def ask_enum_typing(runner, chosen, workdir):
    """Ask each Clang chosen, all at once, how it types enumeration constants: Clang 18's way
    (the probe for `int` holds) or C23's (the probe for `unsigned int` holds); set its
    c23_enums. Return the failures: a Clang that did not answer (out of time, killed, or not
    exactly one probe holding), with what it printed."""
    probes = []
    for t in ("int", "unsigned int"):
        probes.append(os.path.join(workdir, f"enum-typing-{t.replace(' ', '-')}.c"))
        with open(probes[-1], "w") as f:
            f.write(ENUM_TYPING_PROBE % t)
    clangs = [c for cs in chosen.values() for c in cs if c.family == "clang"]
    results = runner.run_all([c.cmd + ["-x", "c", "-std=c11", "-fsyntax-only", "-w", p]
                              for c in clangs for p in probes])
    failures = []
    for c, (as18, as23) in zip(clangs, zip(results[0::2], results[1::2])):
        what = f"{c.name()}: asked how it types enumeration constants"
        if as18[0] is None or as23[0] is None:
            failures.append(f"{what}: {as18[2] if as18[0] is None else as23[2]}")
        elif (as18[0] == 0) == (as23[0] == 0):
            printed = "\n".join(dict.fromkeys(e.strip() for _, _, e in (as18, as23) if e.strip()))
            failures.append(f"{what}: no answer, the probes for `int` and `unsigned int` both "
                            f"{'hold' if as18[0] == 0 else 'fail'}" +
                            (f"\n{printed}" if printed else ""))
        else:
            c.c23_enums = as23[0] == 0
    return failures
