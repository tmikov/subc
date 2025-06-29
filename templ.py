#!/usr/bin/env python3
"""
Template processor for C code generation.

For detailed documentation, see doc/templ.md
"""

import sys
import os
import hashlib
import argparse
from typing import List, Tuple, Optional


def process_line(line: str, substitutions: List[Tuple[str, str]]) -> str:
    """Apply all substitutions to a line."""
    for old, new in substitutions:
        line = line.replace(old, new)
    return line


def process_template(input_file: str, substitutions: List[Tuple[str, str]], no_line_directive: bool = False) -> Tuple[str, str]:
    """
    Process a template file with substitutions.
    Returns (processed_content, hash_string).
    """
    # Read input file
    with open(input_file, 'r') as f:
        lines = f.readlines()

    # Calculate hash of input file and substitutions
    hasher = hashlib.md5()

    # Hash the input file content
    for line in lines:
        hasher.update(line.encode('utf-8'))

    # Hash the substitutions in deterministic order
    for old, new in substitutions:
        hasher.update(f"-D{old}={new}\n".encode('utf-8'))

    hash_value = hasher.hexdigest()

    # Process the file
    output_lines = []
    in_templ_block = False
    in_else_block = False

    for line in lines:
        stripped = line.strip()

        if stripped == '#ifdef TEMPL_TOOL':
            in_templ_block = True
            output_lines.append('\n')  # Replace with empty line
        elif stripped == '#else' and in_templ_block:
            in_else_block = True
            output_lines.append('\n')  # Replace with empty line
        elif stripped == '#endif' and in_templ_block:
            in_templ_block = False
            in_else_block = False
            output_lines.append('\n')  # Replace with empty line
        elif in_templ_block and not in_else_block:
            # Process lines inside TEMPL_TOOL block
            output_lines.append(process_line(line, substitutions))
        elif in_else_block:
            # Skip lines in else block (replace with empty lines)
            output_lines.append('\n')
        else:
            # Regular lines - process normally
            output_lines.append(process_line(line, substitutions))

    # Generate header
    header = f"/// Generated from {input_file}.\n"
    header += f"/// hash: {hash_value}\n"
    for old, new in substitutions:
        header += f"/// -D{old}={new}\n"
    header += "\n"
    if not no_line_directive:
        header += f'#line 1 "{input_file}"\n'

    return header + ''.join(output_lines), hash_value


def extract_hash_from_file(file_path: str) -> Optional[str]:
    """Extract the hash from a generated file."""
    if not os.path.exists(file_path):
        return None

    with open(file_path, 'r') as f:
        for line in f:
            if line.startswith('/// hash: '):
                return line.strip().split(': ')[1]
    return None


def main():
    parser = argparse.ArgumentParser(
        description='Template processor for C code generation',
        usage='%(prog)s [options] <input_file> <output_file>',
        epilog='''
Examples:
  %(prog)s -DELEMENT_TYPE=int -DVoidVector=MyVector void_vector.h my_vector.h
  %(prog)s --check -v -DELEMENT_TYPE=int void_vector.h my_vector.h
''',
        formatter_class=argparse.RawDescriptionHelpFormatter
    )

    parser.add_argument('input_file', help='Input template file')
    parser.add_argument('output_file', help='Output generated file')
    parser.add_argument('-D', dest='defines', action='append', default=[],
                        help='Define substitution from NAME to VALUE (-DNAME=VALUE)')
    parser.add_argument('--check', action='store_true',
                        help='Check if output file hash matches input (no generation)')
    parser.add_argument('-v', '--verbose', action='store_true',
                        help='Verbose output (print success messages)')
    parser.add_argument('--no-line-directive', action='store_true',
                        help='Suppress #line directive in generated output')

    # Show help if no arguments provided
    if len(sys.argv) == 1:
        parser.print_help()
        sys.exit(1)

    try:
        args = parser.parse_args()
    except SystemExit as e:
        # If parsing failed, show help
        if e.code != 0:
            print("\n", file=sys.stderr)
            parser.print_help(sys.stderr)
        raise

    # Parse substitutions
    substitutions = []
    for define in args.defines:
        if '=' not in define:
            print(f"Error: Invalid substitution format: -D{define}", file=sys.stderr)
            print("Expected format: -DNAME=VALUE", file=sys.stderr)
            print("\n", file=sys.stderr)
            parser.print_help(sys.stderr)
            sys.exit(1)

        name, value = define.split('=', 1)
        substitutions.append((name, value))

    # Process template
    try:
        processed_content, new_hash = process_template(args.input_file, substitutions, args.no_line_directive)
    except FileNotFoundError:
        print(f"Error: Input file not found: {args.input_file}", file=sys.stderr)
        sys.exit(1)
    except Exception as e:
        print(f"Error processing template: {e}", file=sys.stderr)
        sys.exit(1)

    if args.check:
        # Check mode - verify hash matches
        existing_hash = extract_hash_from_file(args.output_file)

        if existing_hash is None:
            print(f"Error: Output file does not exist or has no hash: {args.output_file}",
                  file=sys.stderr)
            sys.exit(1)

        if existing_hash != new_hash:
            print(f"Error: Hash mismatch for {args.output_file}", file=sys.stderr)
            print(f"  Expected: {new_hash}", file=sys.stderr)
            print(f"  Actual:   {existing_hash}", file=sys.stderr)
            sys.exit(1)

        if args.verbose:
            print(f"Hash match for {args.output_file}: {new_hash}")
    else:
        # Generate mode - write output file
        try:
            with open(args.output_file, 'w') as f:
                f.write(processed_content)

            if args.verbose:
                print(f"Generated {args.output_file} from {args.input_file}")
        except Exception as e:
            print(f"Error writing output file: {e}", file=sys.stderr)
            sys.exit(1)


if __name__ == '__main__':
    main()
