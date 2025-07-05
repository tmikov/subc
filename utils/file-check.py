#!/usr/bin/env python3
"""
file-check.py - A simplified FileCheck implementation for testing

Usage:
    file-check.py [--match-full-lines] check-file

Reads text from stdin and verifies it matches patterns in check-file.
Supports CHECK, CHECK-NEXT, CHECK-NOT directives.

Features:
- Patterns are literal text by default
- Use {{...}} for regex patterns
- Use [[@LINE]], [[@LINE+n]], [[@LINE-n]] for line numbers
"""

import sys
import re
import argparse


class FileCheckError(Exception):
    """Exception raised when a check fails."""
    pass


class FileCheck:
    def __init__(self, match_full_lines=False):
        self.match_full_lines = match_full_lines
        self.checks = []
        self.input_lines = []
        self.current_line = 0

    def parse_check_file(self, check_file_path):
        """Parse the check file and extract all CHECK directives."""
        try:
            with open(check_file_path, 'r') as f:
                check_lines = f.readlines()
        except IOError as e:
            raise FileCheckError(f"Error reading check file: {e}")

        for line_num, line in enumerate(check_lines, 1):
            line = line.rstrip('\n')

            # Look for CHECK directives (anywhere in the line, like LLVM FileCheck)
            # This allows for comment prefixes like // CHECK: or # CHECK:
            check_match = re.search(r'\bCHECK:', line)
            check_next_match = re.search(r'\bCHECK-NEXT:', line)
            check_not_match = re.search(r'\bCHECK-NOT:', line)

            if check_next_match:
                pattern = line[check_next_match.end():].strip()
                self.checks.append(('CHECK-NEXT', pattern, line_num))
            elif check_not_match:
                pattern = line[check_not_match.end():].strip()
                self.checks.append(('CHECK-NOT', pattern, line_num))
            elif check_match:
                pattern = line[check_match.end():].strip()
                self.checks.append(('CHECK', pattern, line_num))

    def process_line_variables(self, pattern, check_line_num):
        """Replace [[@LINE]] variables with actual line numbers."""
        # Replace [[@LINE+n]], [[@LINE-n]], and [[@LINE]]
        def replace_line_var(match):
            expr = match.group(1)  # Get the content inside [[ ]]
            if expr == '@LINE':
                return str(check_line_num)
            elif expr.startswith('@LINE+'):
                offset = int(expr[6:])
                return str(check_line_num + offset)
            elif expr.startswith('@LINE-'):
                offset = int(expr[6:])
                return str(check_line_num - offset)
            return match.group(0)  # Return unchanged if not recognized

        # Match [[@LINE]], [[@LINE+n]], [[@LINE-n]]
        pattern = re.sub(r'\[\[(@LINE(?:[+-]\d+)?)\]\]', replace_line_var, pattern)
        return pattern

    def compile_pattern(self, pattern, check_line_num):
        """Compile a CHECK pattern into a regex.

        By default, patterns are treated as literal text.
        To use regex, wrap the regex part in {{...}}.
        """
        # First process @LINE variables
        pattern = self.process_line_variables(pattern, check_line_num)

        # Process {{...}} regex markers
        processed_pattern = ''
        pos = 0

        while pos < len(pattern):
            # Look for {{
            regex_start = pattern.find('{{', pos)
            if regex_start == -1:
                # No more regex patterns, append the rest as literal
                processed_pattern += re.escape(pattern[pos:])
                break

            # Append literal text before {{
            processed_pattern += re.escape(pattern[pos:regex_start])

            # Find matching }}
            regex_end = pattern.find('}}', regex_start + 2)
            if regex_end == -1:
                # No matching }}, treat {{ as literal
                processed_pattern += re.escape('{{')
                pos = regex_start + 2
                continue

            # Extract and append the regex pattern
            regex_content = pattern[regex_start + 2:regex_end]
            processed_pattern += regex_content
            pos = regex_end + 2

        if self.match_full_lines:
            # In full line mode, anchor the pattern
            return re.compile(f'^{processed_pattern}$')
        else:
            # Normal mode - pattern can match anywhere in the line
            return re.compile(processed_pattern)

    def find_match(self, pattern, start_line, check_line_num):
        """Find the first line matching pattern starting from start_line."""
        regex = self.compile_pattern(pattern, check_line_num)

        for i in range(start_line, len(self.input_lines)):
            if regex.search(self.input_lines[i]):
                return i
        return -1

    def check_not_present(self, pattern, start_line, end_line, check_line_num):
        """Verify pattern is not present between start_line and end_line."""
        regex = self.compile_pattern(pattern, check_line_num)

        for i in range(start_line, min(end_line, len(self.input_lines))):
            if regex.search(self.input_lines[i]):
                return i
        return -1

    def run_checks(self, input_text):
        """Run all checks against the input text."""
        self.input_lines = input_text.splitlines()
        self.current_line = 0

        for check_type, pattern, check_line_num in self.checks:
            if check_type == 'CHECK':
                # Find pattern starting from current position
                match_line = self.find_match(pattern, self.current_line, check_line_num)
                if match_line == -1:
                    processed = self.process_line_variables(pattern, check_line_num)
                    raise FileCheckError(
                        f"CHECK: pattern '{pattern}' (expands to '{processed}') not found (check line {check_line_num})"
                    )
                self.current_line = match_line + 1

            elif check_type == 'CHECK-NEXT':
                # Pattern must match on the very next line
                if self.current_line >= len(self.input_lines):
                    raise FileCheckError(
                        f"CHECK-NEXT: reached end of input looking for '{pattern}' "
                        f"(check line {check_line_num})"
                    )

                regex = self.compile_pattern(pattern, check_line_num)
                if not regex.search(self.input_lines[self.current_line]):
                    actual_line = self.input_lines[self.current_line] if self.current_line < len(self.input_lines) else "<EOF>"
                    raise FileCheckError(
                        f"CHECK-NEXT: expected '{pattern}' on line {self.current_line + 1}, "
                        f"got '{actual_line}' (check line {check_line_num})"
                    )
                self.current_line += 1

            elif check_type == 'CHECK-NOT':
                # Pattern must not appear before the next CHECK/CHECK-NEXT
                # Find the range to check
                end_line = len(self.input_lines)

                # Look ahead for the next CHECK or CHECK-NEXT to bound the search
                for idx, (future_check_type, future_pattern, future_line_num) in enumerate(self.checks):
                    if idx <= self.checks.index((check_type, pattern, check_line_num)):
                        continue
                    if future_check_type in ['CHECK', 'CHECK-NEXT']:
                        # Find where this future check would match
                        future_match = self.find_match(future_pattern, self.current_line, future_line_num)
                        if future_match != -1:
                            end_line = future_match
                        break

                # Check that pattern doesn't appear in the range
                found_line = self.check_not_present(pattern, self.current_line, end_line, check_line_num)
                if found_line != -1:
                    raise FileCheckError(
                        f"CHECK-NOT: pattern '{pattern}' found on line {found_line + 1} "
                        f"(check line {check_line_num})"
                    )


def print_manual():
    """Print the detailed manual and exit."""
    manual = '''file-check.py - Pattern matching utility for testing

SYNOPSIS
    file-check.py [--match-full-lines] check-file
    file-check.py --man

DESCRIPTION
    file-check.py is a pattern matching utility that reads text from standard input
    and verifies it matches patterns specified in a check file. It is inspired by
    LLVM's FileCheck tool and is commonly used for testing compiler diagnostics,
    program output, and other text-based results.

BASIC USAGE
    command | file-check.py check-file
    command | file-check.py --match-full-lines check-file

CHECK DIRECTIVES
    The check file contains directives that specify patterns to match in the input.
    Directives can appear anywhere on a line, allowing them to be embedded in
    comments. For example:

        // CHECK: expected output
        # CHECK: another pattern
        ; CHECK: yet another pattern

    Supported directives:

    CHECK: pattern
        Searches for a line containing 'pattern'. The search starts from the
        current position (initially the beginning of the input) and proceeds
        forward. Once found, the current position advances past the matched line.

    CHECK-NEXT: pattern
        Verifies that 'pattern' appears on the line immediately following the
        previous match. Fails if the pattern is not found on the next line.

    CHECK-NOT: pattern
        Verifies that 'pattern' does NOT appear in the input between the current
        position and the next CHECK or CHECK-NEXT match (or end of input if no
        further matches exist).

PATTERN SYNTAX
    By default, patterns are treated as literal text. Special characters that would
    normally have meaning in regular expressions (like . * + ? [ ] ( ) { } ^ $ |)
    are automatically escaped and matched literally.

    To use regular expressions, wrap the regex portion in double curly braces:

        CHECK: error at line {{[0-9]+}}
        CHECK: file {{.*}}.c: warning
        CHECK: value = {{(0x)?[0-9a-fA-F]+}}

    Within {{...}}, standard Python regular expression syntax is supported.

LINE NUMBER VARIABLES
    The special variable [[@LINE]] and its variants are replaced with line numbers
    from the check file itself. This is useful for tests where error messages
    reference line numbers:

        [[@LINE]]     - Current line number in the check file
        [[@LINE+n]]   - Current line plus n (e.g., [[@LINE+5]])
        [[@LINE-n]]   - Current line minus n (e.g., [[@LINE-2]])

    Example:
        // CHECK: error at test.c:[[@LINE+2]]:10
        // The above expects "error at test.c:3:10" if the CHECK is on line 1

MATCHING MODES
    --match-full-lines
        When specified, patterns must match entire lines exactly (from start to
        end). Without this flag, patterns can match anywhere within a line.

EXAMPLES
    1. Basic usage - verify compiler output:

        $ cc -c test.c 2>&1 | file-check.py test.c

        Where test.c contains:
            int x = ;  // syntax error
            // CHECK: error: expected expression

    2. Using regex patterns:

        // CHECK: error at line {{[0-9]+}}, column {{[0-9]+}}
        // CHECK: undefined symbol '{{[a-zA-Z_][a-zA-Z0-9_]*}}'

    3. Using CHECK-NEXT to verify order:

        // CHECK: Starting compilation
        // CHECK-NEXT: Phase 1: Parsing
        // CHECK-NEXT: Phase 2: Analysis
        // CHECK-NEXT: Phase 3: Code generation

    4. Using CHECK-NOT to ensure absence:

        // CHECK: Optimization complete
        // CHECK-NOT: error
        // CHECK-NOT: warning
        // CHECK: Successfully compiled

    5. Using [[@LINE]] for maintainable tests:

        void bad_function() {
            error here;  // CHECK: [[@LINE]]:5: error: unknown identifier
        }

EXIT STATUS
    0 - All checks passed
    1 - One or more checks failed, file not found, or other error

ERROR MESSAGES
    When a check fails, file-check.py provides detailed error messages indicating:
    - Which check failed (CHECK, CHECK-NEXT, or CHECK-NOT)
    - The pattern that failed to match (or matched unexpectedly for CHECK-NOT)
    - The line number in the check file where the directive appears
    - For patterns with [[@LINE]], the expanded pattern is also shown

LIMITATIONS
    This implementation does not support all FileCheck features. Notable exclusions:
    - No support for CHECK-DAG (unordered matching)
    - No support for CHECK-LABEL (section matching)
    - No support for custom check prefixes
    - No support for numeric variables and expressions beyond [[@LINE]]
    - No support for CHECK-COUNT
    - No support for implicit check-not patterns

TIPS
    1. Place CHECK directives close to the code that generates the expected output
       for easier maintenance.

    2. Use regex patterns sparingly - literal patterns are clearer and less fragile.

    3. Use [[@LINE]] instead of hard-coded line numbers to make tests resilient
       to code changes.

    4. Use CHECK-NOT carefully - it only checks up to the next positive match.

    5. Remember that patterns are matched as substrings by default. Use --match-full-lines
       or anchor your regex patterns (^...$) if you need exact line matching.

SEE ALSO
    For the full LLVM FileCheck documentation, see:
    https://llvm.org/docs/CommandGuide/FileCheck.html
'''
    print(manual)
    sys.exit(0)


def main():
    parser = argparse.ArgumentParser(
        description='Simplified FileCheck implementation for testing',
        epilog='Use --man for detailed documentation'
    )
    parser.add_argument(
        '--match-full-lines',
        action='store_true',
        help='Require patterns to match full lines'
    )
    parser.add_argument(
        '--man',
        action='store_true',
        help='Show detailed manual page'
    )
    parser.add_argument(
        'check_file',
        nargs='?',
        help='Path to the check file containing CHECK directives'
    )

    args = parser.parse_args()

    # Handle --man option
    if args.man:
        print_manual()

    # Check that check_file is provided when not using --man
    if not args.check_file:
        parser.error("check_file is required unless using --man")

    # Read input from stdin
    try:
        input_text = sys.stdin.read()
    except IOError as e:
        print(f"Error reading stdin: {e}", file=sys.stderr)
        sys.exit(1)

    # Create FileCheck instance and run checks
    checker = FileCheck(match_full_lines=args.match_full_lines)

    try:
        checker.parse_check_file(args.check_file)
        checker.run_checks(input_text)
    except FileCheckError as e:
        print(f"FileCheck error: {e}", file=sys.stderr)
        sys.exit(1)

    # Success
    sys.exit(0)




if __name__ == '__main__':
    main()
