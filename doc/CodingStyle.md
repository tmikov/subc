# Coding Style Guide

This document outlines the coding standards and conventions for the subc compiler project.
subc is a C11 compiler, and its own sources are written in C11 so that
it can eventually compile itself.

## General Principles

- Aim to keep source files under about 1000 lines, so an agent can read a whole file in one go
  along with its neighbours. When a file grows past that, split it along a natural seam (a
  separate phase, data structure or group of entry points). Don't split a cohesive unit only to
  meet the number; a file may run longer when splitting would just add a private header between
  the pieces, but stay well under 2000 lines.
- All source and include files go under the `src/` directory
- Use the CMake build system with Ninja as the preferred generator
- Code is written in C to enable self-compilation

## Documentation

All function declarations (or definitions if no separate declaration exists), structs, and struct fields **must** have doc-comments using Doxygen style. This means that if something is declared in a `.h` but defined in a `.c` file, only the declaration in the `.h` has a doc-comment. If something is forward declared and implemented in the same file, only the forward declaration gets a doc-comment. We don't want to maintain more than one doc-comment for a function and keep them in sync.

Example of doc-comments in Doxygen style:

```c
/// This function does bla.
///
/// \param p1 does this and that
/// \param p2 is also there
void bla(int p1, int p2);
```

### File-Level Documentation
- Every header file should have a `\file` comment explaining its purpose
- File comments go **inside** the header guard, not before it
- Example:
```c
#ifndef MODULE_H
#define MODULE_H

/// \file module.h
/// Brief description of what this module provides.
///
/// Longer description if needed.
```

### Internal Functions
- Even static/internal functions should have full doc-comments
- This helps with code maintenance and understanding

## Naming Conventions

### Functions, Fields, and Variables
- Use camelCase starting with a lowercase letter
- Examples: `parseExpression`, `tokenType`, `currentPosition`
- **Methods**: Functions that operate on a specific type should be prefixed with the type name, which will typically start with uppercase (e.g., `BufferZ_init`, `VoidVector_pushBack`, `UintptrVoidTable_insert`)
- Exception: Variables can be all capitals for common abbreviations like `BB` (BasicBlock), `I` (Instruction)

### Struct Types
- Use CamelCase starting with an uppercase letter
- Always provide a typedef after the struct definition
- Example:
```c
/// Represents a parse tree node.
struct ParseNode {
  /// The type of this node.
  int nodeType;
  /// Pointer to the next sibling.
  struct ParseNode *next;
};
typedef struct ParseNode ParseNode;
```

### Numeric Types
- Use snake_case for numeric typedefs
- The inline helpers that operate on the `host*_t` types in `HostTypes.h` (`hostmax_add`,
  `hostmax_from_int`, `host8_from_max`, ...) are an exception to the camelCase rule: they are
  named `<type>_<operation>` after the snake_case type they belong to
- Examples: `number_t`, `size_t`, `offset_t`

### Function Prefixes
- Use module prefixes to avoid naming conflicts
- Pattern: `TypeName_functionName` where TypeName matches the file name
- Examples: `BufferZ_init`, `BufferZ_getStart`, `Parser_parseExpression`
- This prevents global namespace pollution in C

## Formatting

The project uses clang-format with the configuration in `.clang-format`. Key formatting rules:

- **Indentation**: 2 spaces, no tabs
- **Column limit**: 100 characters
- **Brace style**: Attach (opening brace on same line)
- **Pointer alignment**: Right (`int *ptr` not `int* ptr`)
- **Function parameters**: Each on new line if they don't fit
- **No short functions on single line** (except empty functions)

### Increment/Decrement Operators
- Prefer pre-increment and pre-decrement in standalone statements
- Example:
```c
// BAD!
x++;

// Preferred
++x;
```

### Control Flow Statements
- Simple if/while statements don't require a block if the consequent comfortably fits on one line
- Example:
```c
// Not preferred
if (x) {
  --x;
}

// Preferred
if (x)
  --x;
```

### Loop Structure
- In loops, if the body of an `if` is the entirety of the loop, use `continue` instead to avoid excessive nesting
- Example:
```c
// BAD
while (check(x)) {
  if (x > 0) {
    ++x;
    if (x < 10) {
       ++x;
       printf("%u\n", x);
    }
  }
}

// Preferred
while (check(x)) {
  if (x <= 0)
    continue;
  ++x;
  if (x >= 10)
    continue;
  ++x;
  printf("%u\n", x);
}
```

## Build System

- Use CMake with Ninja generator when possible
- Keep CMakeLists.txt files clean and well-organized
- All build configuration goes through CMake

## Code Organization

- Prefer multiple smaller files over large monolithic files
- Group related functionality together
- Use clear, descriptive file names that reflect their purpose
- File names should match the primary type they implement (e.g., `BufferZ.h/c` for the `BufferZ` type)

### Include Order

All C source files must follow this strict include order to prevent clang-format reordering:

1. **Module's own header** (if applicable) - followed by blank line
2. **Project includes** (`#include "..."`) - followed by blank line
3. **System includes** (`#include <...>`)

Example:
```c
/// \file FileReader.c
/// Implementation of file reading utilities.

#include "FileReader.h"

#include "GrowableBuffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
```

**Important**: The blank lines between include groups prevent clang-format from reordering them. This ensures consistent organization across the codebase.

## Assertions and Error Handling

- Use `assert()` for debugging and contract verification
- Assert format: `assert(condition && "explanation")`
- Example: `assert(*end == '\0' && "end pointer must point to null terminator")`
- The explanation string helps identify which assertion failed

## Testing

The project uses CMake/CTest for unit testing:

- Tests go in the `tests/` directory
- Each module gets a corresponding `test_modulename.c` file
- Use the test macros in `tests/test_common.h`:
  - `TEST_ASSERT(condition, message)` - Basic assertion
  - `TEST_FAIL(message)` - Explicit failure
  - `TEST_ASSERT_PTR_EQ/NE` - Pointer comparisons
  - `TEST_ASSERT_INT_EQ` - Integer comparisons
- Tests return 0 for success, non-zero for failure
- Run tests with `ctest` or `ctest -R testname`
