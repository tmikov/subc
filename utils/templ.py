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


def calculate_file_hash(file_path: str, hasher) -> None:
    """Add file content to hash calculation."""
    with open(file_path, 'r') as f:
        content = f.read()
        hasher.update(content.encode('utf-8'))


def process_template_recursive(input_file: str, substitutions: List[Tuple[str, str]],
                              no_line_directive: bool, visited_files: set,
                              current_dir: str, hasher, depth: int = 0) -> List[str]:
    """
    Process a template file with substitutions, handling #import directives recursively.
    Returns the processed lines.
    """
    if depth > 100:  # Prevent infinite recursion
        raise RuntimeError(f"Maximum import depth exceeded at {input_file}")

    # Track visited files to avoid processing the same file multiple times
    abs_path = os.path.abspath(input_file)
    if abs_path in visited_files:
        raise RuntimeError(f"Circular import detected: {input_file}")
    visited_files.add(abs_path)

    # Read input file
    with open(input_file, 'r') as f:
        lines = f.readlines()

    # Hash this file's content in processing order
    calculate_file_hash(input_file, hasher)

    # Process the file
    output_lines = []
    in_templ_block = False
    in_else_block = False
    line_num = 0

    for line in lines:
        line_num += 1

        # Apply substitutions first
        processed_line = process_line(line, substitutions)
        stripped = processed_line.strip()

        # Check for #import directive in the processed line
        if stripped.startswith('#import '):
            # Extract the file path (handle both quoted and unquoted)
            import_path = stripped[8:].strip()
            if import_path.startswith('"') and import_path.endswith('"'):
                import_path = import_path[1:-1]
            elif import_path.startswith('<') and import_path.endswith('>'):
                import_path = import_path[1:-1]

            # Resolve relative to current file's directory. current_dir is relative when the
            # input file was given as a relative path, so the #line directives below don't embed
            # an absolute, machine-specific path.
            if not os.path.isabs(import_path):
                import_path = os.path.normpath(os.path.join(current_dir, import_path))

            # Emit line directive for imported file if needed
            if not no_line_directive:
                output_lines.append(f'#line 1 "{import_path}"\n')

            # Recursively process the imported file
            import_dir = os.path.dirname(import_path)
            imported_lines = process_template_recursive(import_path, substitutions,
                                                       no_line_directive, visited_files,
                                                       import_dir, hasher, depth + 1)

            # Ensure imported content ends with newline
            if imported_lines and not imported_lines[-1].endswith('\n'):
                imported_lines[-1] += '\n'

            output_lines.extend(imported_lines)

            # Restore line directive after import if needed
            if not no_line_directive:
                output_lines.append(f'#line {line_num + 1} "{input_file}"\n')

            continue

        # For TEMPL_TOOL directives, check the original line (not processed)
        original_stripped = line.strip()

        if original_stripped == '#ifdef TEMPL_TOOL':
            in_templ_block = True
            output_lines.append('\n')  # Replace with empty line
        elif original_stripped == '#else' and in_templ_block:
            in_else_block = True
            output_lines.append('\n')  # Replace with empty line
        elif original_stripped == '#endif' and in_templ_block:
            in_templ_block = False
            in_else_block = False
            output_lines.append('\n')  # Replace with empty line
        elif in_templ_block and not in_else_block:
            # Lines inside TEMPL_TOOL block are already processed
            output_lines.append(processed_line)
        elif in_else_block:
            # Skip lines in else block (replace with empty lines)
            output_lines.append('\n')
        else:
            # Regular lines - already processed
            output_lines.append(processed_line)

    return output_lines


def process_template(input_file: str, substitutions: List[Tuple[str, str]], no_line_directive: bool = False) -> Tuple[str, str]:
    """
    Process a template file with substitutions.
    Returns (processed_content, hash_string).
    """
    # Initialize hasher
    hasher = hashlib.md5()

    # Process the template recursively (files will be hashed as they're processed). Keep the
    # directory as given (possibly relative or empty) so that generated #line paths are
    # reproducible on any machine.
    input_dir = os.path.dirname(input_file)
    visited_files = set()
    output_lines = process_template_recursive(input_file, substitutions,
                                            no_line_directive, visited_files,
                                            input_dir, hasher)

    # Hash the substitutions after all files
    for old, new in substitutions:
        hasher.update(f"-D{old}={new}\n".encode('utf-8'))

    hash_value = hasher.hexdigest()

    # Generate header
    header = f"/// Generated from {input_file}.\n"
    header += f"/// hash: {hash_value}\n"
    for old, new in substitutions:
        header += f"/// -D{old}={new}\n"
    header += "\n"
    if not no_line_directive:
        header += "// clang-format off\n\n"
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
