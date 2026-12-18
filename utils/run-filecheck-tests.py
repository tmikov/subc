#!/usr/bin/env python3
"""
run-filecheck-tests.py - Test runner for FileCheck-style compiler tests

This script discovers and runs compiler tests that use file-check.py to verify
compiler output against expected patterns.
"""

import os
import sys
import re
import shlex
import subprocess
import tempfile
import time
import argparse
import platform
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor, as_completed
from dataclasses import dataclass
from typing import List, Dict, Optional, Tuple


# Variables of the environment that would change the result of a test (the deployment target
# of a macOS target). They are removed from the environment of every test; a test that wants one
# sets it in its RUN line.
REMOVED_ENVIRONMENT_VARIABLES = ('MACOSX_DEPLOYMENT_TARGET',)

# The constructed SDK, relative to the source directory, that SDKROOT names for every test: an
# SDK without settings, so that a test of a macOS target that names no SDK gets the same search
# list and deployment target on every host, and a macOS host does not ask xcrun for the
# machine's SDK. A test that wants another value sets the variable in its RUN line.
TEST_SDK = Path('tests') / 'filecheck' / 'Inputs' / 'macos-bare-sdk'


def test_environment(source_dir: Path) -> Dict[str, str]:
    """The environment of the runner without REMOVED_ENVIRONMENT_VARIABLES, with SDKROOT set to
    the absolute path of TEST_SDK under source_dir"""
    env = dict(os.environ)
    for name in REMOVED_ENVIRONMENT_VARIABLES:
        env.pop(name, None)
    env['SDKROOT'] = str((source_dir / TEST_SDK).absolute())
    return env


@dataclass
class TestResult:
    """Results from a single test execution"""
    test: 'FileCheckTest'
    passed: bool
    output: str
    elapsed_time: float
    was_xfailed: bool = False
    was_skipped: bool = False
    skip_reason: str = ""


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

    def execute(self, substitutions: Dict[str, str], env: Dict[str, str],
                verbose: bool = False) -> TestResult:
        """Run the test in the environment env and return TestResult"""
        if not self.run_lines:
            return TestResult(
                test=self,
                passed=False,
                output="No RUN lines found in test file",
                elapsed_time=0.0
            )

        start_time = time.time()

        # Create temporary file for %t substitution
        with tempfile.NamedTemporaryFile(mode='w', suffix='.s', delete=False) as tmp:
            temp_path = tmp.name

        try:
            # Run each RUN line
            for run_line in self.run_lines:
                # Apply substitutions
                cmd = run_line
                for key, value in substitutions.items():
                    cmd = cmd.replace(key, value)

                # Special substitutions. %S (the absolute path of the directory of the test
                # file, so that a test can give it to SDKROOT, which must be absolute) goes
                # before %s, and after %subc, which contains %s.
                cmd = cmd.replace('%S', str(self.path.parent.absolute()))
                cmd = cmd.replace('%s', str(self.path))
                cmd = cmd.replace('%t', temp_path)

                if verbose:
                    print(f"Executing: {cmd}")

                # Execute the command
                try:
                    # Use 'set -o pipefail' for bash to fail on any command in pipeline
                    # This ensures that if any command in a pipe fails, the whole pipeline fails
                    full_cmd = f"set -o pipefail; {cmd}"

                    result = subprocess.run(
                        full_cmd,
                        shell=True,
                        executable='/bin/bash',  # Ensure we use bash for pipefail
                        env=env,
                        capture_output=True,
                        text=True,
                        timeout=30  # 30 second timeout per test
                    )

                    # The shell handles '!' for expecting failure, so we just check the final exit code
                    if result.returncode != 0:
                        return TestResult(
                            test=self,
                            passed=False,
                            output=f"Command failed with exit code {result.returncode}\n"
                                   f"stdout:\n{result.stdout}\n"
                                   f"stderr:\n{result.stderr}",
                            elapsed_time=time.time() - start_time
                        )

                    # If we get here, the test passed this RUN line
                    output = result.stdout + result.stderr

                except subprocess.TimeoutExpired:
                    return TestResult(
                        test=self,
                        passed=False,
                        output="Test timed out after 30 seconds",
                        elapsed_time=time.time() - start_time
                    )
                except Exception as e:
                    return TestResult(
                        test=self,
                        passed=False,
                        output=f"Failed to execute command: {e}",
                        elapsed_time=time.time() - start_time
                    )

            # All RUN lines passed
            return TestResult(
                test=self,
                passed=True,
                output=output if verbose else "",
                elapsed_time=time.time() - start_time
            )

        finally:
            # Clean up temporary file
            if os.path.exists(temp_path):
                os.unlink(temp_path)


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


def run_test_wrapper(test: FileCheckTest, substitutions: Dict[str, str], env: Dict[str, str],
                    available_features: set, verbose: bool) -> TestResult:
    """Wrapper function for running a single test with all checks"""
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

    # Run the test
    result = test.execute(substitutions, env, verbose)

    # Check if test was expected to fail
    if test.is_expected_to_fail():
        result.was_xfailed = True
        # Flip the result for XFAIL tests
        result.passed = not result.passed

    return result


def run_tests(tests: List[FileCheckTest], parallelism: int, substitutions: Dict[str, str],
              env: Dict[str, str], available_features: set, verbose: bool = False,
              show_progress: bool = True) -> List[TestResult]:
    """Execute tests with specified parallelism"""
    results = []
    total = len(tests)
    completed = 0

    # Check for parallel override from environment
    env_parallel = os.environ.get('FILECHECK_PARALLEL')
    if env_parallel:
        try:
            parallelism = int(env_parallel)
        except ValueError:
            pass

    if parallelism == 1:
        # Sequential execution
        for i, test in enumerate(tests):
            if show_progress:
                progress = int((i / total) * 50)
                bar = '=' * progress + '-' * (50 - progress)
                print(f'\r[{bar}] {i+1}/{total} {test.relative_path}', end='', flush=True)

            result = run_test_wrapper(test, substitutions, env, available_features, verbose)
            results.append(result)
            completed += 1
    else:
        # Parallel execution
        with ThreadPoolExecutor(max_workers=parallelism) as executor:
            # Submit all tests
            future_to_test = {
                executor.submit(run_test_wrapper, test, substitutions, env,
                               available_features, verbose): test
                for test in tests
            }

            # Process results as they complete
            for future in as_completed(future_to_test):
                test = future_to_test[future]
                try:
                    result = future.result()
                    results.append(result)
                    completed += 1

                    if show_progress:
                        progress = int((completed / total) * 50)
                        bar = '=' * progress + '-' * (50 - progress)
                        print(f'\r[{bar}] {completed}/{total} {test.relative_path}',
                              end='', flush=True)

                except Exception as e:
                    # Create a failure result for exceptions
                    results.append(TestResult(
                        test=test,
                        passed=False,
                        output=f"Test execution failed: {e}",
                        elapsed_time=0.0
                    ))
                    completed += 1

    if show_progress:
        print()  # New line after progress bar

    return results


def create_substitutions(build_dir: Path, source_dir: Path) -> Dict[str, str]:
    """Create substitution dictionary for test RUN lines"""
    return {
        '%subc': str(build_dir / 'src' / 'subc'),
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

    # Run tests
    results = run_tests(
        tests,
        args.parallel,
        substitutions,
        test_environment(args.source_dir),
        available_features,
        verbose=args.verbose,
        show_progress=not args.no_progress and not args.verbose
    )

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
