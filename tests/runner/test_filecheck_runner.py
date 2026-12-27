#!/usr/bin/env python3
"""
test_filecheck_runner.py - tests of utils/run-filecheck-tests.py: what happens to the processes
of a test that is stopped, and to a test whose subc ends as it never should.

Each case runs the runner on tests of its own, in a temporary directory. The RUN lines start
processes that would sleep for minutes and write their process ids to files, or a fake subc, a
shell script that ends as its first argument says.

Usage: test_filecheck_runner.py [PATTERN]   (runs the cases whose names contain PATTERN)
"""

import os
import signal
import subprocess
import sys
import tempfile
import time

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(os.path.dirname(os.path.dirname(HERE)), "utils", "run-filecheck-tests.py")

# Seconds that something which takes a moment may take on a loaded machine.
PATIENCE = 60

# A RUN line whose shell waits for a pipeline of a shell and its child. The names of the files
# with the process ids start with {name}.
SLEEP = ("// RUN: sh -c 'echo $$ > %S/{name}.1.tmp; mv %S/{name}.1.tmp %S/{name}.1.pid; "
         "sleep 300; true' | sh -c 'echo $$ > %S/{name}.2.tmp; mv %S/{name}.2.tmp "
         "%S/{name}.2.pid; exec sleep 300'\n")

# A RUN line whose shell ends at once, and leaves a child that has its output open.
LEFT = ("// RUN: echo $$ > %S/{name}.1.tmp; mv %S/{name}.1.tmp %S/{name}.1.pid; "
        "sh -c 'echo $$ > %S/{name}.2.tmp; mv %S/{name}.2.tmp %S/{name}.2.pid; "
        "exec sleep 300' & echo hi\n")

# The fake subc: it writes an error that the tests expect and ends as its first argument says. As
# a sanitizer does, it takes a status from the options in the environment, the last one given.
FAKE_SUBC = """#!/bin/sh
ulimit -c 0
echo "in.c:1:1: error: expected"
cat
case $1 in
--segv) kill -SEGV $$ ;;
--abort) kill -ABRT $$ ;;
--pipe) kill -PIPE $$ ;;
--asan) o=${ASAN_OPTIONS##*exitcode=}; echo "ERROR: AddressSanitizer" >&2; exit "${o%%:*}" ;;
--ubsan) o=${UBSAN_OPTIONS##*exitcode=}; echo "runtime error" >&2; exit "${o%%:*}" ;;
--status) exit "$2" ;;
esac
"""
# RUN lines that hide the status of subc: {args} are its arguments.
HIDDEN = {
    "block": "// RUN: {{ %subc {args} 2>&1; echo END; }} | grep END\n",
    "negated": "// RUN: {{ ! %subc {args} 2>&1; }} | grep expected\n",
    "chain": "// RUN: {{ ! %subc {args} 2>&1 && echo END; }} | grep -E '^END|error: ' | grep END\n",
    "status": "// RUN: s=$(%subc {args} 2>&1); test -n \"$s\"\n",
    "function": "// RUN: c() {{ %subc \"$@\" 2>&1 | grep expected; }}; c {args}; true\n",
    "path": "// RUN: PATH=\"$(dirname %subc):$PATH\" subc {args} | grep expected || true\n",
    "xargs": "// RUN: echo {args} | xargs %subc | grep expected || true\n",
    "second": "// RUN: true\n// RUN: %subc {args} || true\n// RUN: true\n",
}

# A program that runs the runner (the arguments after the first two), and as soon as the runner has
# started a process and a file named *.2.pid is in a directory (the first argument), before the
# runner is told of the process, sends it a signal (the second one).
SIGNAL_IN_POPEN = """
import glob, os, runpy, subprocess, sys, time
tmp, sig = sys.argv[1], int(sys.argv[2])
sys.argv = sys.argv[3:]
start = subprocess.Popen.__init__

def start_and_signal(self, *args, **kwargs):
    start(self, *args, **kwargs)
    while not glob.glob(os.path.join(tmp, "*.2.pid")):
        time.sleep(0.01)
    os.kill(os.getpid(), sig)
    time.sleep(0.1)

subprocess.Popen.__init__ = start_and_signal
runpy.run_path(sys.argv[0], run_name="__main__")
"""

FAILED = []


def check(cond, what):
    """Record a failed check."""
    if not cond:
        FAILED.append(what)
        print(f"  FAILED: {what}")


def write_test(tmp, name, text):
    """Write the test {name}.check.c."""
    with open(os.path.join(tmp, name + ".check.c"), "w", encoding="utf-8") as f:
        f.write(text)


def command(tmp, *args):
    """The command that runs the runner on the tests in tmp."""
    return [sys.executable, "-B", SCRIPT, "--no-progress", "--source-dir", tmp, *args, tmp]


def pids(tmp):
    """The process ids that the tests have written."""
    res = []
    for name in sorted(os.listdir(tmp)):
        if name.endswith(".pid"):
            with open(os.path.join(tmp, name), encoding="utf-8") as f:
                res.append(int(f.read()))
    return res


def is_running(pid):
    """Whether there is a process pid that has not ended (one that nobody has waited for has)."""
    p = subprocess.run(["ps", "-o", "stat=", "-p", str(pid)], stdout=subprocess.PIPE,
                       encoding="utf-8", check=False)
    return p.stdout.strip() != "" and not p.stdout.strip().startswith("Z")


def wait_until(cond):
    """Wait until cond() holds; return whether it does within PATIENCE."""
    end = time.monotonic() + PATIENCE
    while not cond():
        if time.monotonic() > end:
            return False
        time.sleep(0.05)
    return True


def check_all_gone(tmp, count):
    """Check that the tests started count processes, and that all of them end; stop those that
    do not."""
    found = pids(tmp)
    check(len(found) == count, f"{count} processes started, not {len(found)}")
    end = time.monotonic() + 5
    left = [p for p in found if is_running(p)]
    while left and time.monotonic() < end:
        time.sleep(0.05)
        left = [p for p in left if is_running(p)]
    check(not left, f"no process is left, not {len(left)}")
    for pid in left:
        os.kill(pid, signal.SIGKILL)


def case_timeout_stops_all_processes():
    """A test out of time fails, and the processes its shell started end with it."""
    for jobs in ("1", "4"):
        with tempfile.TemporaryDirectory() as tmp:
            write_test(tmp, "slow", SLEEP.format(name="slow"))
            write_test(tmp, "good", "// RUN: true\n")
            p = subprocess.run(command(tmp, "--timeout", "2", "-j", jobs),
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                               encoding="utf-8", timeout=PATIENCE, check=False)
            check(p.returncode == 1, f"-j {jobs}: status 1, not {p.returncode}")
            check("Test timed out after 2 seconds" in p.stdout, f"-j {jobs}: the reason is given")
            check("Passed:              1" in p.stdout, f"-j {jobs}: the other test passes")
            check_all_gone(tmp, 2)


def interrupt(sig, jobs, line=SLEEP, shells_end=False):
    """Interrupt the runner with a signal while tests of the RUN line `line` run, and their shells
    too unless shells_end: they end, those that wait never start, and nothing is reported as a
    result."""
    with tempfile.TemporaryDirectory() as tmp:
        for i in range(5):
            write_test(tmp, f"slow{i}", line.format(name=f"slow{i}"))
        started = 2 * jobs
        # A session of its own, as the processes of the runner must end though the signal
        # reaches the runner alone.
        with subprocess.Popen(command(tmp, "-j", str(jobs)), stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, encoding="utf-8",
                              start_new_session=True) as p:
            check(wait_until(lambda: len(pids(tmp)) == started), "the tests start")
            if shells_end:
                check(wait_until(lambda: sum(map(is_running, pids(tmp))) == jobs),
                      "the shells end")
            p.send_signal(sig)
            try:
                out, _ = p.communicate(timeout=20)
                check(p.returncode == 128 + sig, f"status {128 + sig}, not {p.returncode}")
                check("Traceback" not in out, "no traceback")
                check("Results" not in out, "no results")
            except subprocess.TimeoutExpired:
                check(False, "the runner ends")
                p.kill()
        check_all_gone(tmp, started)


def case_ctrl_c_one_job():
    """Ctrl-C, one test at a time."""
    interrupt(signal.SIGINT, 1)


def case_ctrl_c_parallel():
    """Ctrl-C, several tests at a time."""
    interrupt(signal.SIGINT, 3)


def case_terminated():
    """What stops the runner politely stops the tests too."""
    interrupt(signal.SIGTERM, 3)


def run(tmp, *args, env=None):
    """Run the runner on the tests in tmp; return what it did."""
    return subprocess.run(command(tmp, *args), stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, encoding="utf-8", timeout=PATIENCE,
                          env=dict(os.environ, **(env or {})), check=False)


def case_shell_has_ended():
    """What a shell that has ended left running is stopped, whatever the signal."""
    for sig in (signal.SIGINT, signal.SIGTERM):
        for jobs in (1, 3):
            interrupt(sig, jobs, LEFT, shells_end=True)


def fake_build(tmp):
    """Make a build directory with the fake subc in it; return its path."""
    build = os.path.join(tmp, "a build")
    os.makedirs(os.path.join(build, "src"))
    path = os.path.join(build, "src", "subc")
    with open(path, "w", encoding="utf-8") as f:
        f.write(FAKE_SUBC)
    os.chmod(path, 0o755)
    return build


def case_abnormal_end():
    """A test fails if subc ends by a signal, with a status it does not use or with that of a
    sanitizer, though the RUN line succeeds; the report has the command and how it ended."""
    ends = {"--segv": "SIGSEGV", "--abort": "SIGABRT", "--status 139": "SIGSEGV",
            "--status 2": "status 2", "--pipe": "SIGPIPE",
            "--asan": "sanitizer", "--ubsan": "sanitizer"}
    for jobs in ("1", "4"):
        with tempfile.TemporaryDirectory() as tmp, tempfile.TemporaryDirectory() as other:
            names = {}
            for i, (end, how) in enumerate(ends.items()):
                for form, line in HIDDEN.items():
                    write_test(tmp, f"{form}{i}", line.format(args=end + " 'a b'"))
                    names[f"{form}{i}"] = (end, how)
            # Nobody reads the end of its output, nor what the shell says of the signal.
            write_test(tmp, "unread", "// RUN: sleep 0.5 | %subc --segv 2>&1 | head -n 1 || true\n")
            names["unread"] = ("--segv", "SIGSEGV")
            # The options of the caller stay, but for its status.
            p = run(tmp, "-j", jobs, "--build-dir", fake_build(other), "--output-on-failure",
                    env={"ASAN_OPTIONS": "exitcode=1:x=y", "UBSAN_OPTIONS": "exitcode=0"})
            check(p.returncode == 1, f"-j {jobs}: status 1, not {p.returncode}")
            check("Passed:              0" in p.stdout, f"-j {jobs}: none passes")
            for name, (end, how) in names.items():
                part = p.stdout.partition(f"  {name}.check.c\n")[2].partition(".check.c")[0]
                ended = [x for x in part.splitlines() if "ended abnormally" in x]
                check(len(ended) == 1 and how in ended[0], f"{name}: {how}: {part}")
                check(end in part, f"{name}: the command: {part}")
            check(os.listdir(other) == ["a build"], "nothing is written beside the build")
            check(all(n.endswith(".check.c") for n in os.listdir(tmp)), "nor beside the tests")


def case_ordinary_end():
    """The statuses 0 and 1 are ordinary, and subc has its input, output and status as ever."""
    for jobs in ("1", "4"):
        with tempfile.TemporaryDirectory() as tmp, tempfile.TemporaryDirectory() as other:
            count = 0
            for i, end in enumerate(("--status 0", "--status 1")):
                for form, line in HIDDEN.items():
                    if form in ("negated", "chain") and i == 0:
                        continue
                    write_test(tmp, f"{form}{i}", line.format(args=end))
                    count += 1
            write_test(tmp, "stdin", "// RUN: echo to-subc | %subc --status 0 | grep -q to-subc\n")
            write_test(tmp, "status", "// RUN: %subc --status 1 </dev/null; test $? = 1\n")
            build = fake_build(other)
            write_test(tmp, "dir", f"// RUN: test %bin = '{build}/src'\n")
            p = run(tmp, "-j", jobs, "--build-dir", build, "--output-on-failure")
            check(f"Passed:           {count + 3:4d}" in p.stdout, f"-j {jobs}: {p.stdout}")


def case_abnormal_end_and_xfail():
    """A test expected to fail must not do it by an abnormal end."""
    with tempfile.TemporaryDirectory() as tmp, tempfile.TemporaryDirectory() as other:
        write_test(tmp, "dies", "// XFAIL: *\n// RUN: %subc --segv </dev/null\n")
        write_test(tmp, "fails", "// XFAIL: *\n// RUN: %subc --status 1 </dev/null\n")
        p = run(tmp, "--build-dir", fake_build(other))
        check("Failed:              1" in p.stdout and "Expected Fail:       1" in p.stdout,
              f"one fails, one as expected: {p.stdout}")


def case_signal_while_starting():
    """A signal that comes while the runner starts a process stops that process too."""
    for sig in (signal.SIGINT, signal.SIGTERM):
        for jobs in ("1", "3"):
            with tempfile.TemporaryDirectory() as tmp:
                write_test(tmp, "slow", SLEEP.format(name="slow"))
                p = subprocess.run([sys.executable, "-B", "-c", SIGNAL_IN_POPEN, tmp,
                                    str(int(sig)), *command(tmp, "-j", jobs)[2:]],
                                   stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                                   encoding="utf-8", timeout=PATIENCE, check=False)
                check(p.returncode == 128 + sig, f"status {128 + sig}, not {p.returncode}")
                check_all_gone(tmp, 2)


def case_results_in_order():
    """The results are in the order of the tests, however many run at a time."""
    for jobs in ("1", "4"):
        with tempfile.TemporaryDirectory() as tmp:
            for i in range(8):
                write_test(tmp, f"bad{i}", f"// RUN: sleep 0.{8 - i}; false\n")
            p = subprocess.run(command(tmp, "-j", jobs), stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT, encoding="utf-8", timeout=PATIENCE,
                               check=False)
            names = [w for w in p.stdout.split() if w.endswith(".check.c")]
            check(names == [f"bad{i}.check.c" for i in range(8)], f"-j {jobs}: {names}")


def case_output_and_status():
    """The output of a test that fails is reported, that of its standard error too."""
    with tempfile.TemporaryDirectory() as tmp:
        write_test(tmp, "bad", "// RUN: echo to-stdout; echo to-stderr >&2; false | cat\n")
        p = subprocess.run(command(tmp, "--output-on-failure"), stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, encoding="utf-8", timeout=PATIENCE,
                           check=False)
        check(p.returncode == 1, f"status 1, not {p.returncode}")
        for text in ("failed with exit code 1", "to-stdout", "to-stderr"):
            check(text in p.stdout, f"`{text}` is in the report")


def main(argv):
    """Run the cases."""
    pattern = argv[0] if argv else ""
    for name, func in list(globals().items()):
        if name.startswith("case_") and pattern in name:
            print(name)
            func()
    if FAILED:
        print(f"{len(FAILED)} checks failed")
        return 1
    print("all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
