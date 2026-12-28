#!/usr/bin/env python3
"""
test_filecheck_runner.py - tests of utils/run-filecheck-tests.py: what happens to the processes
of a test that ends or is stopped, and to a test whose subc ends as it never should.

Each case runs the runner on tests of its own, in a temporary directory. The RUN lines start
processes that would sleep for minutes and write their process ids to files, or a fake subc, a
shell script that ends as its first argument says. The cases run side by side. They wait for what is
to happen, not for a time in which it should have: the machine may be loaded.

Usage: test_filecheck_runner.py [PATTERN]   (runs the cases whose names contain PATTERN)
"""

import itertools
import os
import resource
import signal
import subprocess
import sys
import tempfile
import threading
import time
from concurrent.futures import ThreadPoolExecutor

sys.dont_write_bytecode = True

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT = os.path.join(os.path.dirname(os.path.dirname(HERE)), "utils", "run-filecheck-tests.py")

# Seconds that something which takes a moment may take on a loaded machine. Only a case that fails
# waits so long.
PATIENCE = 100
# How many cases run at a time.
WORKERS = 12

# A RUN line whose shell waits for a pipeline of a shell and its child. The names of the files
# with the process ids start with {name}.
SLEEP = ("// RUN: sh -c 'echo $$ > %S/{name}.1.tmp; mv %S/{name}.1.tmp %S/{name}.1.pid; "
         "sleep 300; true' | sh -c 'echo $$ > %S/{name}.2.tmp; mv %S/{name}.2.tmp "
         "%S/{name}.2.pid; exec sleep 300'\n")

# The start of a RUN line that leaves a child running, and waits until it runs: {before} is what the
# child does first, {redirect} what becomes of its output.
CHILD = ("// RUN: sh -c '{before}echo $$ > %S/{name}.1.tmp; mv %S/{name}.1.tmp %S/{name}.1.pid; "
         "while :; do sleep 1; done' {redirect} & "
         "while ! test -e %S/{name}.1.pid; do sleep 0.02; done; ")
NO_OUTPUT = "</dev/null >/dev/null 2>&1"
DEAF = "trap \"\" TERM HUP INT; "
# What a RUN line does to its own shell before its last command: nothing, it makes the shell another
# program, or it takes the trap that a shell has for its end.
SHELL_CHANGES = ("", "exec ", "trap ':' EXIT; ")

# The fake subc: it writes an error that the tests expect and ends as its first argument says. As
# a sanitizer does, it takes a status from the options in the environment, the last one given.
FAKE_SUBC = """#!/bin/sh
echo "in.c:1:1: error: expected"
cat
case $1 in
--segv) kill -SEGV $$ ;;
--abort) kill -ABRT $$ ;;
--pipe) kill -PIPE $$ ;;
--asan) o=${ASAN_OPTIONS##*exitcode=}; echo "ERROR: AddressSanitizer" >&2; exit "${o%%:*}" ;;
--ubsan) o=${UBSAN_OPTIONS##*exitcode=}; echo "runtime error" >&2; exit "${o%%:*}" ;;
--status) exit "$2" ;;
--hang) sleep 300 ;;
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

# A program that runs the runner (the arguments after the first three), and as soon as the runner
# has started a shell and two files with process ids are in a directory (the first argument), before
# the runner is told of the shell, sends it a signal (the second one) and waits until the runner has
# begun to stop its processes, for at most some seconds (the third one).
SIGNAL_IN_POPEN = """
import glob, os, runpy, subprocess, sys, time
tmp, sig = sys.argv[1], int(sys.argv[2])
PATIENCE = float(sys.argv[3])
sys.argv = sys.argv[4:]
start = subprocess.Popen.__init__

def start_and_signal(self, *args, **kwargs):
    start(self, *args, **kwargs)
    while len(glob.glob(os.path.join(tmp, "*.pid"))) < 2:
        time.sleep(0.01)
    os.kill(os.getpid(), sig)
    # The runner stops its processes in another thread; this one is not known to it yet.
    processes = sys._getframe(2).f_locals["self"]
    end = time.monotonic() + PATIENCE
    while not processes.stopped_ and time.monotonic() < end:
        time.sleep(0.01)

subprocess.Popen.__init__ = start_and_signal
runpy.run_path(sys.argv[0], run_name="__main__")
"""

# A program that runs the runner (the arguments after the first two) with another clock: a RUN line
# that sleeps for minutes is out of time as soon as files with a number of process ids (the second
# argument) are in a directory (the first one), and not before, but for the time limit it is given.
TIMEOUT_WHEN_STARTED = """
import glob, os, runpy, subprocess, sys, time
tmp, count = sys.argv[1], int(sys.argv[2])
sys.argv = sys.argv[3:]
communicate = subprocess.Popen.communicate

def communicate_until_started(self, input=None, timeout=None):
    if "sleep 300" in str(self.args):
        end = time.monotonic() + timeout
        while len(glob.glob(os.path.join(tmp, "*.pid"))) < count and time.monotonic() < end:
            time.sleep(0.01)
        timeout = 0.01
    return communicate(self, input, timeout)

subprocess.Popen.communicate = communicate_until_started
runpy.run_path(sys.argv[0], run_name="__main__")
"""

# A program that runs the runner (the arguments after the first one) with a main thread that a
# signal (the first argument) does not wake: a thread that starts a process gets it.
SIGNAL_TO_ANOTHER_THREAD = """
import runpy, signal, subprocess, sys
sig = int(sys.argv[1])
sys.argv = sys.argv[2:]
start = subprocess.Popen.__init__

def unblock_and_start(self, *args, **kwargs):
    signal.pthread_sigmask(signal.SIG_UNBLOCK, [sig])
    start(self, *args, **kwargs)

subprocess.Popen.__init__ = unblock_and_start
signal.pthread_sigmask(signal.SIG_BLOCK, [sig])
runpy.run_path(sys.argv[0], run_name="__main__")
"""

# The start of a program that runs the runner, whose last argument is the directory of the tests:
# killpg() is what it is on macOS, which misses a process that is being forked. The first calls for
# a group miss the processes whose ids are in the files *.1.pid of that directory, as if a process
# forked another one before each; one for a group in which all have ended is "not permitted".
KILLPG_MISSES_ONE = """
import glob, os, runpy, signal, subprocess, sys
sys.platform = "darwin"
calls = {}

def killpg(group, sig):
    spared = set()
    calls[group] = calls.get(group, 0) + 1
    if calls[group] <= 6:
        spared = {int(open(x).read()) for x in glob.glob(os.path.join(sys.argv[-1], "*.1.pid"))}
    out = subprocess.run(["ps", "-A", "-o", "pid=,pgid=,stat="], stdout=subprocess.PIPE,
                         encoding="utf-8", check=True).stdout
    members = [int(x[0]) for x in map(str.split, out.splitlines())
               if int(x[1]) == group and not x[2].startswith("Z")]
    if not members:
        raise PermissionError
    for pid in members:
        if pid not in spared:
            try:
                os.kill(pid, sig)
            except ProcessLookupError:
                pass

os.killpg = killpg
"""
# The start of such a program too: just as the thread that stops the tests is to send the signal,
# the RUN line ends (it waits for the file `go`), and the other thread has a second to wait for the
# leader of its group. If it does, the id of the group may be another's: the file `late` says so.
KILLPG_WHEN_ENDED = """
import os, runpy, subprocess, sys, threading, time
real_killpg = os.killpg

def state(pid):
    return subprocess.run(["ps", "-o", "stat=", "-p", str(pid)], stdout=subprocess.PIPE,
                          encoding="utf-8", check=False).stdout.strip()

def killpg(group, sig):
    if threading.current_thread() is threading.main_thread():
        open(os.path.join(sys.argv[-1], "go"), "w").close()
        while state(group)[:1] not in ("", "Z"):
            time.sleep(0.01)
        end = time.monotonic() + 1
        while state(group) and time.monotonic() < end:
            time.sleep(0.01)
        if not state(group):
            open(os.path.join(sys.argv[-1], "late"), "w").close()
            raise ProcessLookupError
    real_killpg(group, sig)

os.killpg = killpg
"""
# The rest of such a program, if nothing else is to be different.
RUN_RUNNER = """
sys.argv = sys.argv[1:]
runpy.run_path(sys.argv[0], run_name="__main__")
"""

FAILED = []
CURRENT = threading.local()  # name: that of the case that the thread runs
BUILD = ""  # The build directory with the fake subc


def variants(*choices):
    """Run a case once for each combination of the choices, its arguments."""
    def mark(func):
        func.variants = list(itertools.product(*choices))
        return func
    return mark


def check(cond, what):
    """Record a failed check."""
    if not cond:
        FAILED.append(what)
        print(f"  FAILED: {CURRENT.name}: {what}\n", end="", flush=True)


def write_test(tmp, name, text):
    """Write the test {name}.check.c."""
    with open(os.path.join(tmp, name + ".check.c"), "w", encoding="utf-8") as f:
        f.write(text)


def command(tmp, *args):
    """The command that runs the runner on the tests in tmp."""
    return [sys.executable, "-B", SCRIPT, "--no-progress", "--source-dir", tmp,
            "--timeout", str(PATIENCE), *args, tmp]


def pids(tmp):
    """The process ids that the tests have written."""
    res = []
    for name in sorted(os.listdir(tmp)):
        if name.endswith(".pid"):
            with open(os.path.join(tmp, name), encoding="utf-8") as f:
                res.append(int(f.read()))
    return res


def running(found):
    """Those of the processes found that have not ended (one that nobody has waited for has)."""
    if not found:
        return []
    p = subprocess.run(["ps", "-o", "pid=,stat=", "-p", ",".join(map(str, found))],
                       stdout=subprocess.PIPE, encoding="utf-8", check=False)
    return [int(x.split()[0]) for x in p.stdout.splitlines() if not x.split()[1].startswith("Z")]


def wait_until(cond):
    """Wait until cond() holds; return whether it does within PATIENCE."""
    end = time.monotonic() + PATIENCE
    while not cond():
        if time.monotonic() > end:
            return False
        time.sleep(0.02)
    return True


def check_all_gone(tmp, count):
    """Check that the tests started count processes, and that all of them end; stop those that
    do not."""
    found = pids(tmp)
    check(len(found) == count, f"{count} processes started, not {len(found)}")
    wait_until(lambda: not running(found))
    left = running(found)
    check(not left, f"no process is left, not {len(left)}")
    for pid in left:
        os.kill(pid, signal.SIGKILL)


def run(tmp, *args, env=None):
    """Run the runner on the tests in tmp; return what it did."""
    return run_command(command(tmp, *args), env=env)


def run_command(cmd, env=None, stdin=""):
    """Run a command to its end; return what it did."""
    return subprocess.run(cmd, input=stdin, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          encoding="utf-8", timeout=PATIENCE, env=dict(os.environ, **(env or {})),
                          check=False)


def run_until_started(tmp, count, *args, before=""):
    """Run the runner on the tests in tmp, those that sleep out of time once count processes have
    written their ids, after the start of a program, before; return what it did."""
    return run_command([sys.executable, "-B", "-c", before + TIMEOUT_WHEN_STARTED, tmp, str(count),
                        *command(tmp, *args)[2:]])


@variants(("1", "4"))
def case_timeout_stops_all_processes(jobs):
    """A test out of time fails, and the processes its shell started end with it."""
    with tempfile.TemporaryDirectory() as tmp:
        write_test(tmp, "slow", SLEEP.format(name="slow"))
        write_test(tmp, "good", "// RUN: true\n")
        p = run_until_started(tmp, 2, "-j", jobs)
        check(p.returncode == 1, f"status 1, not {p.returncode}")
        check(f"Test timed out after {PATIENCE} seconds" in p.stdout, "the reason is given")
        check("Passed:              1" in p.stdout, "the other test passes")
        check_all_gone(tmp, 2)


@variants(("1", "4"))
def case_timeout(jobs):
    """A test is out of time after the time it is given."""
    with tempfile.TemporaryDirectory() as tmp:
        write_test(tmp, "slow", "// RUN: exec sleep 300\n")
        p = run(tmp, "-j", jobs, "--timeout", "0.2")
        check(p.returncode == 1, f"status 1, not {p.returncode}")
        check("Test timed out after 0.2 seconds" in p.stdout, "the reason is given")


def case_timeout_by_default():
    """The time a test has without the option is far above what one takes on a loaded machine."""
    with tempfile.TemporaryDirectory() as tmp:
        write_test(tmp, "slow", SLEEP.format(name="slow"))
        cmd = command(tmp)
        i = cmd.index("--timeout")
        p = run_command([sys.executable, "-B", "-c", TIMEOUT_WHEN_STARTED, tmp, "2",
                         *cmd[2:i], *cmd[i + 2:]])
        check("Test timed out after 120 seconds" in p.stdout, f"the time: {p.stdout}")


def interrupt(sig, jobs, line=SLEEP, count=2, program=()):
    """Interrupt the runner with a signal while tests of the RUN line `line` run, each of which
    writes count process ids: they end, those that wait never start, and nothing is reported as a
    result. Python runs the runner through program, if any, its options and arguments."""
    with tempfile.TemporaryDirectory() as tmp:
        for i in range(5):
            write_test(tmp, f"slow{i}", line.format(name=f"slow{i}"))
        started = count * jobs
        # No RUN line is out of time before the runner is: it must end for the signal.
        cmd = command(tmp, "-j", str(jobs), "--timeout", str(3 * PATIENCE))
        # A session of its own, as the processes of the runner must end though the signal
        # reaches the runner alone.
        with subprocess.Popen([*cmd[:2], *program, *cmd[2:]], stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, encoding="utf-8",
                              start_new_session=True) as p:
            check(wait_until(lambda: len(pids(tmp)) == started), "the tests start")
            p.send_signal(sig)
            try:
                out, _ = p.communicate(timeout=PATIENCE)
                check(p.returncode == 128 + sig, f"status {128 + sig}, not {p.returncode}")
                check("Traceback" not in out, "no traceback")
                check("Results" not in out, "no results")
            except subprocess.TimeoutExpired:
                check(False, "the runner ends")
                p.kill()
        check_all_gone(tmp, started)


@variants((1, 3), (signal.SIGINT, signal.SIGTERM))
def case_interrupted(jobs, sig):
    """Ctrl-C and what stops the runner politely stop the tests too."""
    interrupt(sig, jobs)


@variants((1, 3), (signal.SIGINT, signal.SIGTERM))
def case_interrupted_while_another_thread_runs(jobs, sig):
    """A signal stops the tests at once, not when the next one ends, also if it does not wake the
    thread that waits for them: it may come just before that thread starts to wait."""
    interrupt(sig, jobs, program=("-c", SIGNAL_TO_ANOTHER_THREAD, str(int(sig))))


@variants(("1", "3"))
def case_child_left_behind(jobs):
    """What a RUN line leaves running when it ends is stopped, whatever it does about its output
    and about signals, and the test passes."""
    with tempfile.TemporaryDirectory() as tmp:
        for name, before, redirect in (("quiet", "", NO_OUTPUT), ("open", "", ""),
                                       ("deaf", DEAF, NO_OUTPUT)):
            write_test(tmp, name,
                       CHILD.format(name=name, before=before, redirect=redirect) + "echo hi\n")
        p = run(tmp, "-j", jobs)
        check("Passed:              3" in p.stdout, f"passed: {p.stdout}")
        check("illed" not in p.stdout and "erminated" not in p.stdout, "nothing is said of it")
        check_all_gone(tmp, 3)


@variants(("1", "3"), SHELL_CHANGES)
def case_child_whatever_the_shell_does(jobs, change):
    """What a RUN line leaves running is stopped too if its shell has become another program or has
    a trap of its own."""
    with tempfile.TemporaryDirectory() as tmp:
        line = CHILD.format(name="child", before="", redirect=NO_OUTPUT) + change
        write_test(tmp, "child", line + "true\n")
        p = run(tmp, "-j", jobs)
        check("Passed:              1" in p.stdout, f"passed: {p.stdout}")
        check_all_gone(tmp, 1)


@variants((1, 3), SHELL_CHANGES, (None, signal.SIGINT, signal.SIGTERM))
def case_child_when_stopped(jobs, change, sig):
    """A child without output, which ignores signals, ends with its test, out of time or
    interrupted."""
    line = CHILD.format(name="{name}", before=DEAF, redirect=NO_OUTPUT) + change + "sleep 300\n"
    if sig:
        interrupt(sig, jobs, line, 1)
        return
    with tempfile.TemporaryDirectory() as tmp:
        write_test(tmp, "slow", line.format(name="slow"))
        p = run_until_started(tmp, 1, "-j", str(jobs))
        check(f"Test timed out after {PATIENCE} seconds" in p.stdout, "out of time")
        check_all_gone(tmp, 1)


@variants((1, 3), ("open", "quiet"), (None, signal.SIGINT, signal.SIGTERM))
def case_killpg_misses_a_process(jobs, output, sig):
    """A process that the signal to the group misses ends too, whether it has the output of the
    RUN line open or not, and the runner does not wait for it."""
    line = CHILD.format(name="{name}", before=DEAF,
                        redirect=NO_OUTPUT if output == "quiet" else "") + "sleep 300\n"
    if sig:
        interrupt(sig, jobs, line, 1, program=("-c", KILLPG_MISSES_ONE + RUN_RUNNER))
        return
    with tempfile.TemporaryDirectory() as tmp:
        write_test(tmp, "slow", line.format(name="slow"))
        p = run_until_started(tmp, 1, "-j", str(jobs), before=KILLPG_MISSES_ONE)
        check(f"Test timed out after {PATIENCE} seconds" in p.stdout, "out of time")
        check_all_gone(tmp, 1)


@variants((signal.SIGINT, signal.SIGTERM))
def case_stopped_as_it_ends(sig):
    """No signal goes to the group of a RUN line whose leader has been waited for."""
    line = ("// RUN: echo $$ >%S/{name}.tmp; mv %S/{name}.tmp %S/{name}.pid; "
            "while ! test -e %S/go; do sleep 0.02; done\n")
    with tempfile.TemporaryDirectory() as tmp:
        write_test(tmp, "ends", line.format(name="ends"))
        cmd = command(tmp, "-j", "1")
        with subprocess.Popen([*cmd[:2], "-c", KILLPG_WHEN_ENDED + RUN_RUNNER, *cmd[2:]],
                              stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT) as p:
            check(wait_until(lambda: pids(tmp)), "the test starts")
            p.send_signal(sig)
            check(p.wait(PATIENCE) == 128 + sig, f"status {128 + sig}, not {p.returncode}")
        check(os.path.exists(os.path.join(tmp, "go")), "the signal is held back")
        check(not os.path.exists(os.path.join(tmp, "late")), "the group is there")


@variants(("1", "4"))
def case_status_of_a_line(jobs):
    """The status of a RUN line is that of its last command or its `exit`, a failure in a pipeline
    counts, and its output is what its commands write."""
    lines = {"exit 0; false": 0, "exit 3; true": 3, "false | true": 1, "true | true": 0,
             "(exit 5)": 5, "kill -9 $$": 137, "kill -9 0": -9, "exec sh -c 'exit 4'": 4, "if": 2,
             "false; true": 0, "sh -c 'kill -9 $$'": 137, "echo a-word; false": 1,
             "x=$(exit 6)": 6, "trap 'exit 7' EXIT; true": 7,
             "exec true": 0, "exec sh -c 'kill -9 $$'": 137, "kill $$": 143, "kill 0": -9,
             "set -e; false; true": 1}
    with tempfile.TemporaryDirectory() as tmp:
        for i, line in enumerate(lines):
            write_test(tmp, f"line{i:02}", f"// RUN: {line}\n")
        p = run(tmp, "-j", jobs, "--output-on-failure")
        for i, (line, status) in enumerate(lines.items()):
            part = p.stdout.partition(f"  line{i:02}.check.c\n")[2].partition("  line")[0]
            if status == 0:
                check(not part, f"`{line}` passes: {part}")
            else:
                check(f"Command failed with exit code {status}\n" in part, f"`{line}`: {part}")
        check("    a-word\n" in p.stdout, "the output is in the report")


def case_input():
    """A RUN line has the input of the runner, and no descriptor but the standard ones."""
    with tempfile.TemporaryDirectory() as tmp:
        write_test(tmp, "input", "// RUN: read x; test \"$x\" = a-word\n")
        p = run_command(command(tmp), stdin="a-word\n")
        check(p.returncode == 0, f"the input: {p.stdout}")
    with tempfile.TemporaryDirectory() as tmp:
        write_test(tmp, "descriptor", "// RUN: ! { true >&3; } 2>/dev/null\n")
        check(run(tmp).returncode == 0, "the descriptor 3 is closed")


@variants(("kill -9 $$", "kill -SEGV $$", "kill $$", "kill -9 0", "false"))
def case_output(end):
    """The output of a RUN line is what its commands write, also if a signal ends its shell."""
    with tempfile.TemporaryDirectory() as tmp:
        write_test(tmp, "killed", f"// RUN: echo out; echo err >&2; {end}\n")
        p = run(tmp, "--output-on-failure")
        lines = [x.strip() for x in p.stdout.partition("Command failed")[2].splitlines()[1:]]
        check([x for x in lines if x] == ["stdout:", "out", "stderr:", "err"], str(lines))


def fake_build(tmp):
    """Make a build directory with the fake subc in it; return its path. Not while another thread
    starts a process, which would have the file open for a moment: it could not be executed."""
    build = os.path.join(tmp, "a build")
    os.makedirs(os.path.join(build, "src"))
    path = os.path.join(build, "src", "subc")
    with open(path, "w", encoding="utf-8") as f:
        f.write(FAKE_SUBC)
    os.chmod(path, 0o755)
    return build


@variants(("1", "4"))
def case_abnormal_end(jobs):
    """A test fails if subc ends by a signal, with a status it does not use or with that of a
    sanitizer, though the RUN line succeeds; the report has the command and how it ended."""
    ends = {"--segv": "SIGSEGV", "--abort": "SIGABRT", "--status 139": "SIGSEGV",
            "--status 2": "status 2", "--pipe": "SIGPIPE",
            "--asan": "sanitizer", "--ubsan": "sanitizer"}
    with tempfile.TemporaryDirectory() as tmp:
        names = {}
        for i, (end, how) in enumerate(ends.items()):
            for form, line in HIDDEN.items():
                write_test(tmp, f"{form}{i}", line.format(args=end + " 'a b'"))
                names[f"{form}{i}"] = (end, how)
        # Nobody reads the end of its output, nor what the shell says of the signal.
        write_test(tmp, "unread",
                   "// RUN: while ! test -e %t.read; do sleep 0.02; done | %subc --segv 2>&1 | "
                   "{ head -n 1; exec <&-; echo >%t.read; }\n")
        names["unread"] = ("--segv", "SIGSEGV")
        # The options of the caller stay, but for its status.
        p = run(tmp, "-j", jobs, "--build-dir", BUILD, "--output-on-failure",
                env={"ASAN_OPTIONS": "exitcode=1:x=y", "UBSAN_OPTIONS": "exitcode=0"})
        check(p.returncode == 1, f"status 1, not {p.returncode}")
        check("Passed:              0" in p.stdout, "none passes")
        for name, (end, how) in names.items():
            part = p.stdout.partition(f"  {name}.check.c\n")[2].partition(".check.c")[0]
            ended = [x for x in part.splitlines() if "ended abnormally" in x]
            check(len(ended) == 1 and how in ended[0], f"{name}: {how}: {part}")
            check(end in part, f"{name}: the command: {part}")
        check(all(n.endswith(".check.c") for n in os.listdir(tmp)), "nor beside the tests")


@variants(("1", "4"))
def case_ordinary_end(jobs):
    """The statuses 0 and 1 are ordinary, and subc has its input, output and status as ever."""
    with tempfile.TemporaryDirectory() as tmp:
        count = 0
        for i, end in enumerate(("--status 0", "--status 1")):
            for form, line in HIDDEN.items():
                if form in ("negated", "chain") and i == 0:
                    continue
                write_test(tmp, f"{form}{i}", line.format(args=end))
                count += 1
        write_test(tmp, "stdin", "// RUN: echo to-subc | %subc --status 0 | grep -q to-subc\n")
        write_test(tmp, "status", "// RUN: %subc --status 1 </dev/null; test $? = 1\n")
        write_test(tmp, "dir", f"// RUN: test %bin = '{BUILD}/src'\n")
        p = run(tmp, "-j", jobs, "--build-dir", BUILD, "--output-on-failure")
        check(f"Passed:           {count + 3:4d}" in p.stdout, f"{p.stdout}")


def case_abnormal_end_and_xfail():
    """A test expected to fail must not do it by an abnormal end."""
    with tempfile.TemporaryDirectory() as tmp:
        write_test(tmp, "dies", "// XFAIL: *\n// RUN: %subc --segv </dev/null\n")
        write_test(tmp, "fails", "// XFAIL: *\n// RUN: %subc --status 1 </dev/null\n")
        p = run(tmp, "--build-dir", BUILD)
        check("Failed:              1" in p.stdout and "Expected Fail:       1" in p.stdout,
              f"one fails, one as expected: {p.stdout}")


@variants(("", "// XFAIL: *\n"),
          (("%subc --hang </dev/null", "Test timed out after 0.2 seconds"),
           ("! %subc --hang </dev/null | grep error", "Test timed out after 0.2 seconds"),
           ("sleep 300", "Test timed out after 0.2 seconds"),
           ("true\n// RUN: sleep 300", "Test timed out after 0.2 seconds"),
           ("true \0", "Failed to execute command"),
           ("no-such-command", "Command failed with exit code 127"),
           ("%S", "Command failed with exit code 126"),
           (None, "No RUN lines found in test file")))
def case_not_run_to_its_end(xfail, line_and_reason):
    """A test fails if a RUN line is out of time or cannot be executed, or if there is none, also
    if it is expected to fail."""
    line, reason = line_and_reason
    with tempfile.TemporaryDirectory() as tmp:
        write_test(tmp, "bad", xfail + (f"// RUN: {line}\n" if line else ""))
        limit = ("--timeout", "0.2") if "timed out" in reason else ()
        p = run(tmp, "--build-dir", BUILD, *limit)
        check(p.returncode == 1, f"status 1, not {p.returncode}")
        check("Failed:              1" in p.stdout and reason in p.stdout, f"it fails: {p.stdout}")


@variants((signal.SIGINT, signal.SIGTERM), ("1", "3"))
def case_signal_while_starting(sig, jobs):
    """A signal that comes while the runner starts a process stops that process too."""
    with tempfile.TemporaryDirectory() as tmp:
        write_test(tmp, "slow", SLEEP.format(name="slow"))
        p = run_command([sys.executable, "-B", "-c", SIGNAL_IN_POPEN, tmp, str(int(sig)),
                         str(PATIENCE // 4), *command(tmp, "-j", jobs)[2:]])
        check(p.returncode == 128 + sig, f"status {128 + sig}, not {p.returncode}")
        check_all_gone(tmp, 2)


@variants((1, 4))
def case_results_in_order(jobs):
    """The results are in the order of the tests, however many run at a time; as many as can end in
    the opposite order."""
    with tempfile.TemporaryDirectory() as tmp:
        for i in range(4):
            wait = f"while ! test -e %S/{i + 1}.end; do sleep 0.02; done; " if i + 1 < jobs else ""
            write_test(tmp, f"bad{i}", f"// RUN: {wait}echo >%S/{i}.end; false\n")
        p = run(tmp, "-j", str(jobs))
        names = [w for w in p.stdout.split() if w.endswith(".check.c")]
        check(names == [f"bad{i}.check.c" for i in range(4)], str(names))


def case_output_and_status():
    """The output of a test that fails is reported, that of its standard error too."""
    with tempfile.TemporaryDirectory() as tmp:
        write_test(tmp, "bad", "// RUN: echo to-stdout; echo to-stderr >&2; false | cat\n")
        p = run(tmp, "--output-on-failure")
        check(p.returncode == 1, f"status 1, not {p.returncode}")
        for text in ("failed with exit code 1", "to-stdout", "to-stderr"):
            check(text in p.stdout, f"`{text}` is in the report")


def limit_core_dumps():
    """Let the processes that crash on purpose leave no core. If a program takes the cores, as on
    many Linux systems, a limit of 0 does not stop it, and it takes a second for each; Linux has the
    limit of 1 byte for that."""
    hard = resource.getrlimit(resource.RLIMIT_CORE)[1]
    limit = 0 if hard == 0 else 1
    resource.setrlimit(resource.RLIMIT_CORE, (limit, limit))


def take_signals():
    """Let the signals of the cases end a process, though this one was started with them ignored (as
    a shell starts what it runs in the background): the runner leaves an ignored signal ignored."""
    signal.signal(signal.SIGINT, signal.default_int_handler)
    signal.signal(signal.SIGTERM, signal.SIG_DFL)


def run_case(name, func, args):
    """Run a case with its arguments."""
    CURRENT.name = " ".join([name, *map(repr, args)])
    print(CURRENT.name + "\n", end="", flush=True)
    try:
        func(*args)
    except Exception as e:  # pylint: disable=broad-except
        check(False, f"{type(e).__name__}: {e}")


def main(argv):
    """Run the cases, several at a time."""
    global BUILD
    limit_core_dumps()
    take_signals()
    pattern = argv[0] if argv else ""
    with tempfile.TemporaryDirectory() as tmp:
        BUILD = fake_build(tmp)
        with ThreadPoolExecutor(max_workers=WORKERS) as executor:
            for name, func in list(globals().items()):
                if name.startswith("case_") and pattern in name:
                    for args in getattr(func, "variants", [()]):
                        executor.submit(run_case, name, func, args)
        CURRENT.name = "all"
        check(os.listdir(tmp) == ["a build"], "nothing is written beside the build")
    if FAILED:
        print(f"{len(FAILED)} checks failed")
        return 1
    print("all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
