#!/usr/bin/env python3
"""
test_filecheck_runner.py - tests of utils/run-filecheck-tests.py: what happens to the processes
of a test that is stopped.

Each case runs the runner on tests of its own, in a temporary directory, whose RUN lines start
processes that would sleep for minutes and write their process ids to files.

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


def interrupt(sig, jobs):
    """Interrupt the runner with a signal while tests run: they end, those that wait never start,
    and nothing is reported as a result."""
    with tempfile.TemporaryDirectory() as tmp:
        for i in range(5):
            write_test(tmp, f"slow{i}", SLEEP.format(name=f"slow{i}"))
        started = 2 * jobs
        # A session of its own, as the processes of the runner must end though the signal
        # reaches the runner alone.
        with subprocess.Popen(command(tmp, "-j", str(jobs)), stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, encoding="utf-8",
                              start_new_session=True) as p:
            check(wait_until(lambda: len(pids(tmp)) == started), "the tests start")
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
