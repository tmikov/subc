#!/usr/bin/env python3
"""
Strip trailing spaces from files and ensure they end with a newline.
Works with files in any encoding by processing them as bytes.
"""

import sys
import os

def strip_trailing_spaces(filepath):
    """Strip trailing spaces from a file and ensure it ends with newline."""
    try:
        # Read file as bytes
        with open(filepath, 'rb') as f:
            content = f.read()

        if not content:
            # Empty file - just ensure it exists
            return True

        # Split into lines preserving line endings
        lines = content.splitlines(keepends=True)

        # Strip trailing spaces/tabs from each line
        processed_lines = []
        for line in lines:
            # Remove trailing spaces and tabs, but keep the line ending
            if line.endswith(b'\r\n'):
                line = line[:-2].rstrip(b' \t') + b'\r\n'
            elif line.endswith(b'\n'):
                line = line[:-1].rstrip(b' \t') + b'\n'
            else:
                # Last line without ending
                line = line.rstrip(b' \t')
            processed_lines.append(line)

        # Join lines
        result = b''.join(processed_lines)

        # Ensure file ends with newline
        if result and not result.endswith((b'\n', b'\r\n')):
            # Add appropriate line ending based on what's used in the file
            if b'\r\n' in result:
                result += b'\r\n'
            else:
                result += b'\n'

        # Write back
        with open(filepath, 'wb') as f:
            f.write(result)

        return True

    except Exception as e:
        print(f"Error processing {filepath}: {e}", file=sys.stderr)
        return False

def main():
    if len(sys.argv) < 2:
        print("Usage: strip-trailing-spaces.py <file1> [file2] ...", file=sys.stderr)
        sys.exit(1)

    failed = False
    for filepath in sys.argv[1:]:
        if not os.path.exists(filepath):
            print(f"Error: {filepath} does not exist", file=sys.stderr)
            failed = True
            continue

        if not os.path.isfile(filepath):
            print(f"Error: {filepath} is not a file", file=sys.stderr)
            failed = True
            continue

        if not strip_trailing_spaces(filepath):
            failed = True

    sys.exit(1 if failed else 0)

if __name__ == '__main__':
    main()
