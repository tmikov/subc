#!/usr/bin/env python3
"""
run-filecheck-tests.py - Test runner for FileCheck-style compiler tests

This script discovers and runs compiler tests that use file-check.py to verify
compiler output against expected patterns.

A test passes if each of its RUN lines, a bash command, ends with the status 0, and if every subc
that they started by the name %subc ended with a status that subc has. For the latter %subc is a
small script that runs subc and records any other end: most RUN lines hide the status of subc, as
they expect errors. A RUN line must read all that subc writes (`| grep error | sed -n 1p`, not
`| grep -m 1 error`), as SIGPIPE is such an end too. What a RUN line leaves running when its shell
ends is killed, but for what has left its process group (`setsid`, `set -m`).

An XFAIL covers the failure of a RUN line that ran to its end, and nothing else: not such an end of
subc, nor a RUN line that is out of time or that cannot be executed (the statuses 126 and 127 of a
shell are of that kind), nor a test without RUN lines.

In a RUN line %subc is the compiler, %bin the directory of the compiler itself (for a test of how it
is started), %filecheck utils/file-check.py, %s the test file, %S its directory as an absolute
path, and %t a file name in a temporary directory of the test's own.
"""

import os
import sys
import re
import shlex
import shutil
import signal
import subprocess
import tempfile
import threading
import time
import argparse
import platform
from pathlib import Path
from concurrent.futures import FIRST_COMPLETED, Future, ThreadPoolExecutor, wait
from contextlib import contextmanager
from dataclasses import dataclass
from typing import List, Dict, Iterable, Iterator, Optional, Tuple

sys.dont_write_bytecode = True
sys.path.append(os.path.dirname(os.path.abspath(__file__)))

from subc_status import abnormal_end, set_sanitizer_status


# Variables of the environment that would change the result of a test (the deployment target
# of a macOS target). They are removed from the environment of every test; a test that wants one
# sets it in its RUN line.
REMOVED_ENVIRONMENT_VARIABLES = ('MACOSX_DEPLOYMENT_TARGET',)

# The constructed SDK, relative to the source directory, that SDKROOT names for every test: an
# SDK without settings, so that a test of a macOS target that names no SDK gets the same search
# list and deployment target on every host, and a macOS host does not ask xcrun for the
# machine's SDK. A test that wants another value sets the variable in its RUN line.
TEST_SDK = Path('tests') / 'filecheck' / 'Inputs' / 'macos-bare-sdk'

# The time limit of each RUN line in seconds, unless --timeout gives another: enough on a machine
# that runs other builds and tests at once.
DEFAULT_TIMEOUT = 120

# How long the main thread waits for the tests at a time, in seconds. Python handles signals in that
# thread, but one that comes just before it starts to wait does not wake it, nor does one that the
# system gives to another thread.
SIGNAL_DELAY = 0.5

# How long the processes of a group are killed again and again, at most, and the time between two
# signals, in seconds: only where one signal is not enough (see Leader).
KILL_TIME = 10
KILL_DELAY = 0.01

# The shell of the RUN lines: they need its pipefail.
SHELL = '/bin/bash'

# The statuses with which a shell says that it could not execute a command: it is no program, or it
# was not found.
NOT_EXECUTED_STATUSES = (126, 127)

# What the leader of the process group of a RUN line runs, for SHELL; {cmd} is the RUN line and
# {status} the path of a file for its status, both quoted. The RUN line has a shell of its own, so
# that nothing it does to that shell (`exec`, `trap`) stops the leader from killing the group. The
# leader says nothing, not even that a signal ended that shell. That shell is not the last command,
# as SHELL may become the last program it starts.
LEADER = """trap 'kill -KILL 0' EXIT
exec 3>&2 2>/dev/null
{shell} -c {cmd} 2>&3 3>&-
echo $? >{status}
"""

# What %subc runs, for /bin/sh; {subc} is the quoted path of subc. It is started through a symbolic
# link in the directory of the test, where it leaves a file for each abnormal end: the status, the
# number of arguments and the arguments, each followed by a NUL. The shell must not end by SIGPIPE
# before that, when it writes that subc was killed and nobody reads it. If subc does, that is an
# abnormal end too, as a sanitizer's report ends so: a RUN line reads all that subc writes.
SUBC_WRAPPER = r"""#!/bin/sh
trap : PIPE
{subc} "$@"
status=$?
case $status in
0 | 1) ;;
*) printf '%s\0' "$status" "$#" "$@" >>"${{0%/*}}/ended.$$" ;;
esac
exit $status
"""


def test_environment(source_dir: Path) -> Dict[str, str]:
    """The environment of the runner without REMOVED_ENVIRONMENT_VARIABLES, with SDKROOT set to
    the absolute path of TEST_SDK under source_dir, and a status of their own for the
    sanitizers"""
    env = dict(os.environ)
    for name in REMOVED_ENVIRONMENT_VARIABLES:
        env.pop(name, None)
    env['SDKROOT'] = str((source_dir / TEST_SDK).absolute())
    set_sanitizer_status(env)
    return env


@dataclass
class TestResult:
    """Results from a single test execution"""
    test: 'FileCheckTest'
    passed: bool
    output: str
    elapsed_time: float
    # Whether a subc ended abnormally or not all the RUN lines ran to their ends: no XFAIL covers it
    abnormal: bool = False
    was_xfailed: bool = False
    was_skipped: bool = False
    skip_reason: str = ""


class Leader(subprocess.Popen):
    """The leader of the process group of a RUN line, which runs LEADER.

    On macOS a signal to a group misses a process that is being forked. The whole group is killed
    only when a signal to it finds nothing any more. While the leader has not been waited for, the
    id of the group is no other's: a lock keeps one thread from waiting for it while another one
    sends the signal."""

    def __init__(self, cmd: str, env: Dict[str, str], status_path: str):
        self.wait_lock_ = threading.RLock()  # held to signal the group and to wait for the leader
        # A session of its own, which is a group too. Nothing in it can wait for the terminal,
        # nor does Ctrl-C there reach it.
        super().__init__(
            [SHELL, '-c', LEADER.format(shell=SHELL, cmd=shlex.quote(cmd),
                                        status=shlex.quote(status_path))],
            env=env,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            start_new_session=True
        )

    def signal_group(self) -> bool:
        """Kill what is in the group now, unless the leader has been waited for; return whether
        there was anything"""
        with self.wait_lock_:
            if self.returncode is not None:
                return False
            try:
                os.killpg(self.pid, signal.SIGKILL)
                return True
            except (ProcessLookupError, PermissionError):
                # All of it has ended (macOS: "not permitted" for a group of ended processes).
                return False

    def kill_group(self):
        """Kill the whole group"""
        end = time.monotonic() + KILL_TIME
        # Elsewhere one signal gets all, and always finds the leader that has ended.
        while self.signal_group() and sys.platform == 'darwin' and time.monotonic() < end:
            time.sleep(KILL_DELAY)

    def wait(self, timeout: Optional[float] = None) -> int:
        """Wait for the leader, after the whole group is killed. communicate() calls this when
        nobody has the output open any more: the leader, which has it to its end, is gone."""
        with self.wait_lock_:
            self.kill_group()
            return super().wait(timeout)


class RunningProcesses:
    """The processes of the RUN lines that run now, so that all of them can be stopped.

    Each RUN line has a process group of its own: a shell that runs LEADER, the shell of the line,
    and what that one starts. To kill a shell alone would leave a compiler that does not end
    running for ever.
    """

    def __init__(self):
        self.lock_ = threading.Lock()  # guards the fields below
        self.running_ = set()  # the leaders of the groups
        self.stopped_ = False  # whether nothing may be started any more

    def run(self, cmd: str, env: Dict[str, str], timeout: float,
            status_path: str) -> subprocess.CompletedProcess:
        """Run cmd in a shell in the environment env and return its status (128 and the number of
        the signal that ended it) and its output. When the shell ends, so does the whole group, by a
        signal that nothing can ignore: its leader sends it, being still there, so that the id of
        the group is no other's. It writes the status to the file status_path first.

        If it takes more than timeout seconds, or anything else goes wrong, the whole group is
        killed and the exception raised (subprocess.TimeoutExpired). Not for the thread that
        handles signals: one that comes inside Popen() leaves a shell that nobody knows of."""
        with self.lock_:
            if self.stopped_:
                raise RuntimeError("the runner is ending")
        proc = Leader(cmd, env, status_path)
        try:
            with self.lock_:
                self.running_.add(proc)
                if self.stopped_:  # since the shell was started
                    proc.kill_group()
            stdout, stderr = proc.communicate(timeout=timeout)
            status = proc.returncode
            # There is no file if cmd sent the whole group a signal.
            if status == -signal.SIGKILL and os.path.exists(status_path):
                with open(status_path) as f:
                    status = int(f.read())
                os.unlink(status_path)
            return subprocess.CompletedProcess(cmd, status, stdout, stderr)
        except BaseException:
            proc.kill_group()
            proc.stdout.close()
            proc.stderr.close()
            proc.wait()
            raise
        finally:
            with self.lock_:
                self.running_.discard(proc)

    def stop(self):
        """Kill all that runs, and let nothing start from now on."""
        with self.lock_:
            self.stopped_ = True
            for proc in self.running_:
                proc.signal_group()
            for proc in self.running_:
                proc.kill_group()

    @contextmanager
    def stopped_on_error(self):
        """A context that calls stop() if it is left by an exception. Inside the context of an
        executor, it lets the executor's threads end."""
        try:
            yield
        except BaseException:
            self.stop()
            raise


class FileCheckTest:
    """Represents a single test file"""

    def __init__(self, path: Path):
        self.path = path
        self.relative_path = None  # Set by test runner
        self.run_lines = []
        self.requires = []
        self.xfail = []
        self.parse_test_file()

    def parse_test_file(self):
        """Extract RUN, REQUIRES, XFAIL directives from test file"""
        try:
            with open(self.path, 'r') as f:
                line_count = 0
                for line in f:
                    line = line.strip()
                    line_count += 1

                    # Look for RUN directive
                    if '// RUN:' in line or '/* RUN:' in line:
                        run_match = re.search(r'RUN:\s*(.+?)(?:\*/)?$', line)
                        if run_match:
                            self.run_lines.append(run_match.group(1).strip())

                    # Look for REQUIRES directive
                    elif '// REQUIRES:' in line or '/* REQUIRES:' in line:
                        req_match = re.search(r'REQUIRES:\s*(.+?)(?:\*/)?$', line)
                        if req_match:
                            features = [f.strip() for f in req_match.group(1).split(',')]
                            self.requires.extend(features)

                    # Look for XFAIL directive
                    elif '// XFAIL:' in line or '/* XFAIL:' in line:
                        xfail_match = re.search(r'XFAIL:\s*(.+?)(?:\*/)?$', line)
                        if xfail_match:
                            conditions = [c.strip() for c in xfail_match.group(1).split(',')]
                            self.xfail.extend(conditions)

                    # Stop parsing after first 100 lines for efficiency
                    if line_count > 100:
                        break

        except IOError as e:
            raise RuntimeError(f"Failed to parse test file {self.path}: {e}")

    def should_run(self, available_features: set) -> Tuple[bool, str]:
        """Check if test should run based on REQUIRES"""
        if not self.requires:
            return True, ""

        missing = [f for f in self.requires if f not in available_features]
        if missing:
            return False, f"missing features: {', '.join(missing)}"

        return True, ""

    def is_expected_to_fail(self) -> bool:
        """Check if test is expected to fail on current platform"""
        if not self.xfail:
            return False

        current_platform = platform.system().lower()

        for condition in self.xfail:
            if condition == '*' or condition.lower() == current_platform:
                return True

        return False

    def execute(self, processes: RunningProcesses, substitutions: Dict[str, str],
                env: Dict[str, str], directory: str, timeout: float,
                verbose: bool = False) -> TestResult:
        """Run the test through processes in the environment env, each RUN line for at most
        timeout seconds, and return TestResult. The directory, which must exist, is the test's
        own; %subc must be in it."""
        start_time = time.time()
        failure = None if self.run_lines else "No RUN lines found in test file"
        ran = bool(self.run_lines)
        abnormal = []
        output = ""
        for run_line in self.run_lines:
            failure, output, ran = self.execute_line(run_line, processes, substitutions, env,
                                                     directory, timeout, verbose)
            abnormal = abnormal_ends(directory)
            if failure or abnormal:
                break
        return TestResult(
            test=self,
            passed=not failure and not abnormal,
            output="\n".join(abnormal + [failure or (output if verbose or abnormal else "")]),
            elapsed_time=time.time() - start_time,
            abnormal=bool(abnormal) or not ran
        )

    def execute_line(self, run_line: str, processes: RunningProcesses,
                     substitutions: Dict[str, str], env: Dict[str, str], directory: str,
                     timeout: float, verbose: bool) -> Tuple[Optional[str], str, bool]:
        """Run one RUN line; return why it failed, or None, its output, and whether it was executed
        and ran to its end"""
        cmd = run_line
        # %subc and %S (the absolute path of the directory of the test file, so that a test can give
        # it to SDKROOT, which must be absolute) go before %s.
        for key, value in {**substitutions,
                           '%subc': shlex.quote(os.path.join(directory, 'subc')),
                           '%S': str(self.path.parent.absolute()),
                           '%s': str(self.path),
                           '%t': os.path.join(directory, 't.s')}.items():
            cmd = cmd.replace(key, value)
        if verbose:
            print(f"Executing: {cmd}")
        try:
            # With pipefail a pipeline fails if any command in it does. The shell handles '!' for
            # expecting failure, so only the final status counts.
            result = processes.run(f"set -o pipefail; {cmd}", env, timeout,
                                   os.path.join(directory, 'status'))
        except subprocess.TimeoutExpired:
            return f"Test timed out after {timeout:g} seconds", "", False
        except Exception as e:
            return f"Failed to execute command: {e}", "", False
        if result.returncode != 0:
            return (f"Command failed with exit code {result.returncode}\n"
                    f"stdout:\n{result.stdout}\n"
                    f"stderr:\n{result.stderr}"), "", \
                result.returncode not in NOT_EXECUTED_STATUSES
        return None, result.stdout + result.stderr, True


def abnormal_ends(directory: str) -> List[str]:
    """The abnormal ends of subc that SUBC_WRAPPER recorded in the directory, a line for each"""
    res = []
    for name in sorted(os.listdir(directory)):
        if not name.startswith('ended.'):
            continue
        with open(os.path.join(directory, name), errors='surrogateescape', newline='') as f:
            fields = f.read().split('\0')[:-1]
        while fields:
            status, count = int(fields[0]), int(fields[1])
            args, fields = fields[2:2 + count], fields[2 + count:]
            command = ' '.join(['%subc'] + [shlex.quote(a) for a in args])
            res.append(f"subc ended abnormally ({abnormal_end(status)}): {command}")
    return res


@contextmanager
def scratch_directory() -> Iterator[str]:
    """A temporary directory; what cannot be removed at the end is left"""
    path = tempfile.mkdtemp(prefix='subc-filecheck-')
    try:
        yield path
    finally:
        shutil.rmtree(path, ignore_errors=True)


def discover_tests(root_path: Path, filter_pattern: Optional[str] = None) -> List[FileCheckTest]:
    """Find all .check.c files, optionally filtered"""
    tests = []

    # Get filter from environment if not provided
    if filter_pattern is None:
        filter_pattern = os.environ.get('FILECHECK_FILTER')

    filter_regex = re.compile(filter_pattern) if filter_pattern else None

    # Handle single file case
    if root_path.is_file() and root_path.suffix == '.c':
        test = FileCheckTest(root_path)
        test.relative_path = root_path.name
        tests.append(test)
    else:
        # Walk directory tree looking for .check.c files
        for path in root_path.rglob('*.check.c'):
            if path.is_file():
                test = FileCheckTest(path)
                test.relative_path = path.relative_to(root_path)

                # Apply filter if specified
                if filter_regex and not filter_regex.search(str(test.relative_path)):
                    continue

                tests.append(test)

    # Sort tests by path for consistent ordering
    tests.sort(key=lambda t: str(t.relative_path))

    return tests


def run_test_wrapper(test: FileCheckTest, processes: RunningProcesses,
                     substitutions: Dict[str, str], env: Dict[str, str],
                     available_features: set, wrapper: str, timeout: float,
                     verbose: bool) -> TestResult:
    """Wrapper function for running a single test with all checks, in a directory of its own beside
    wrapper, the file with SUBC_WRAPPER"""
    # Check if test should be skipped
    should_run, skip_reason = test.should_run(available_features)
    if not should_run:
        return TestResult(
            test=test,
            passed=True,  # Skipped tests don't count as failures
            output="",
            elapsed_time=0.0,
            was_skipped=True,
            skip_reason=skip_reason
        )

    # Run the test. %subc is a link, as no thread may write a file that is to be executed: another
    # thread's new process has it open for a moment, and it cannot be executed until then.
    directory = tempfile.mkdtemp(dir=os.path.dirname(wrapper))
    os.symlink(wrapper, os.path.join(directory, 'subc'))
    result = test.execute(processes, substitutions, env, directory, timeout, verbose)

    # Check if test was expected to fail, which covers no abnormal end
    if test.is_expected_to_fail() and not result.abnormal:
        result.was_xfailed = True
        # Flip the result for XFAIL tests
        result.passed = not result.passed

    return result


def as_they_complete(futures: Iterable[Future]) -> Iterator[Future]:
    """The futures as they complete, as from as_completed(), but a signal is handled within
    SIGNAL_DELAY, not only when the next one completes"""
    left = set(futures)
    while left:
        done, left = wait(left, timeout=SIGNAL_DELAY, return_when=FIRST_COMPLETED)
        yield from done


def run_tests(tests: List[FileCheckTest], parallelism: int, subc: Path,
              substitutions: Dict[str, str], env: Dict[str, str], available_features: set,
              timeout: float, verbose: bool = False,
              show_progress: bool = True) -> List[TestResult]:
    """Execute tests of subc with specified parallelism, each RUN line for at most timeout
    seconds, and return their results in the order of the tests"""
    total = len(tests)
    results = [None] * total
    processes = RunningProcesses()

    # Check for parallel override from environment
    env_parallel = os.environ.get('FILECHECK_PARALLEL')
    if env_parallel:
        try:
            parallelism = int(env_parallel)
        except ValueError:
            pass

    # One job has a thread of its own too: a signal then never interrupts the starting of a
    # process, nor the waiting for one, only this thread, which stops them all.
    with scratch_directory() as scratch, \
            ThreadPoolExecutor(max_workers=parallelism) as executor, processes.stopped_on_error():
        wrapper = os.path.join(scratch, 'subc')
        with open(wrapper, 'w') as f:
            f.write(SUBC_WRAPPER.format(subc=shlex.quote(str(subc.absolute()))))
        os.chmod(wrapper, 0o755)

        # Submit all tests
        future_to_index = {
            executor.submit(run_test_wrapper, test, processes, substitutions, env,
                            available_features, wrapper, timeout, verbose): i
            for i, test in enumerate(tests)
        }

        # Process results as they complete
        for completed, future in enumerate(as_they_complete(future_to_index), 1):
            index = future_to_index[future]
            test = tests[index]
            try:
                results[index] = future.result()
            except Exception as e:
                # Create a failure result for exceptions
                results[index] = TestResult(
                    test=test,
                    passed=False,
                    output=f"Test execution failed: {e}",
                    elapsed_time=0.0
                )

            if show_progress:
                progress = int((completed / total) * 50)
                bar = '=' * progress + '-' * (50 - progress)
                print(f'\r[{bar}] {completed}/{total} {test.relative_path}', end='', flush=True)

    if show_progress:
        print()  # New line after progress bar

    return results


def create_substitutions(build_dir: Path, source_dir: Path) -> Dict[str, str]:
    """Create substitution dictionary for test RUN lines, but for those that depend on the test:
    %bin is the directory of subc itself, for a test of how it is started"""
    return {
        '%bin': shlex.quote(str((build_dir / 'src').absolute())),
        '%filecheck': shlex.quote(sys.executable) + ' '
                      + str(source_dir / 'utils' / 'file-check.py'),
    }


def report_results(results: List[TestResult], verbose: bool = False,
                   output_on_failure: bool = False, show_time: bool = False) -> int:
    """Print test results and return exit code"""
    # Count results by type
    passed = 0
    failed = 0
    xfailed = 0
    xpassed = 0
    skipped = 0

    failed_tests = []
    xpassed_tests = []

    for result in results:
        if result.was_skipped:
            skipped += 1
        elif result.was_xfailed:
            if result.passed:
                xfailed += 1
            else:
                xpassed += 1
                xpassed_tests.append(result)
        else:
            if result.passed:
                passed += 1
            else:
                failed += 1
                failed_tests.append(result)

    total = len(results)
    total_time = sum(r.elapsed_time for r in results)

    # Print summary
    print("\n" + "=" * 79)
    print("FileCheck Test Results")
    print("=" * 79)
    print(f"Passed:           {passed:4d}")
    if failed > 0:
        print(f"Failed:           {failed:4d}")
    if xfailed > 0:
        print(f"Expected Fail:    {xfailed:4d}")
    if xpassed > 0:
        print(f"Unexpected Pass:  {xpassed:4d}")
    if skipped > 0:
        print(f"Skipped:          {skipped:4d}")
    print(f"Total:            {total:4d}")
    print(f"Time:             {total_time:.1f}s")
    print("=" * 79)

    # Show details for failures
    if failed_tests:
        print("\nFAILED TESTS:")
        for result in failed_tests:
            print(f"  {result.test.relative_path}")
            if show_time:
                print(f"    Time: {result.elapsed_time:.2f}s")
            if verbose or output_on_failure:
                # Indent output
                for line in result.output.splitlines():
                    print(f"    {line}")
            else:
                # Just show first line of error
                first_line = result.output.split('\n')[0] if result.output else "No output"
                print(f"    {first_line}")

    # Show unexpected passes
    if xpassed_tests:
        print("\nUNEXPECTED PASSES:")
        for result in xpassed_tests:
            print(f"  {result.test.relative_path} (marked XFAIL)")

    # Return appropriate exit code
    if failed > 0 or xpassed > 0:
        return 1
    return 0


# The signals that ask the runner to end
ENDING_SIGNALS = (signal.SIGINT, signal.SIGTERM, signal.SIGHUP)


class Interrupted(KeyboardInterrupt):
    """A signal asked the runner to end"""

    def __init__(self, signum: int):
        super().__init__()
        self.signum = signum


def raise_interrupted(signum: int, _frame):
    """Handle a signal: raise Interrupted, once; the signals after it are ignored while the
    processes of the tests are stopped"""
    for sig in ENDING_SIGNALS:
        signal.signal(sig, signal.SIG_IGN)
    raise Interrupted(signum)


def main():
    parser = argparse.ArgumentParser(
        description='Run FileCheck-style compiler tests',
        epilog='Set FILECHECK_FILTER environment variable to filter tests by regex pattern'
    )
    parser.add_argument(
        'test_directory',
        type=Path,
        help='Directory containing test files'
    )
    parser.add_argument(
        '--verbose', '-v',
        action='store_true',
        help='Show individual test output'
    )
    parser.add_argument(
        '--parallel', '-j',
        type=int,
        default=os.cpu_count() or 1,
        help='Number of parallel test jobs (default: CPU count)'
    )
    parser.add_argument(
        '--no-progress',
        action='store_true',
        help='Disable progress reporting'
    )
    parser.add_argument(
        '--output-on-failure',
        action='store_true',
        help='Only show output for failing tests'
    )
    parser.add_argument(
        '--time',
        action='store_true',
        help='Show execution time for each test'
    )
    parser.add_argument(
        '--timeout',
        type=float,
        default=DEFAULT_TIMEOUT,
        metavar='SECONDS',
        help='Time limit of each RUN line (default: %(default)s)'
    )
    parser.add_argument(
        '--build-dir',
        type=Path,
        default=Path.cwd(),
        help='Build directory (default: current directory)'
    )
    parser.add_argument(
        '--source-dir',
        type=Path,
        help='Source directory (default: derived from test directory)'
    )

    args = parser.parse_args()

    # Validate test directory or file
    if not args.test_directory.exists():
        print(f"Error: Test path '{args.test_directory}' does not exist", file=sys.stderr)
        sys.exit(1)

    # Determine source directory if not provided
    if args.source_dir is None:
        # Try to find source dir by looking for CMakeLists.txt
        current = args.test_directory.absolute()
        while current.parent != current:
            if (current / 'CMakeLists.txt').exists() and (current / 'src').exists():
                args.source_dir = current
                break
            current = current.parent

        if args.source_dir is None:
            print("Error: Could not determine source directory. Please specify --source-dir",
                  file=sys.stderr)
            sys.exit(1)

    # Discover tests
    print(f"Running FileCheck tests in {args.test_directory}")
    tests = discover_tests(args.test_directory)

    if not tests:
        print("No tests found!")
        return 0

    print(f"Found {len(tests)} tests")

    # Create substitutions
    substitutions = create_substitutions(args.build_dir, args.source_dir)

    # Define available features (can be extended later)
    available_features = set()
    # Add basic features that are always available
    available_features.add('filecheck')
    # The tests that only a Mac can run (the machine's SDK, xcrun)
    if sys.platform == 'darwin':
        available_features.add('macos')

    # Run tests. What would end the runner must end the processes of the tests too, which the
    # signals of the terminal do not reach.
    for sig in ENDING_SIGNALS:
        if signal.getsignal(sig) != signal.SIG_IGN:  # as under nohup
            signal.signal(sig, raise_interrupted)
    try:
        results = run_tests(
            tests,
            args.parallel,
            args.build_dir / 'src' / 'subc',
            substitutions,
            test_environment(args.source_dir),
            available_features,
            args.timeout,
            verbose=args.verbose,
            show_progress=not args.no_progress and not args.verbose
        )
    except Interrupted as e:
        print(f"\nInterrupted by {signal.Signals(e.signum).name}", file=sys.stderr)
        return 128 + e.signum

    # Report results
    exit_code = report_results(
        results,
        verbose=args.verbose,
        output_on_failure=args.output_on_failure,
        show_time=args.time
    )

    return exit_code


if __name__ == '__main__':
    sys.exit(main())
