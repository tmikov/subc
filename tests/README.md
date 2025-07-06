# C99 Tests

This directory contains all tests for the c99 compiler project.

## Structure

- **`unit/`** - Unit tests for individual modules
  - Consolidated test runner with pattern matching
  - See [unit/README.md](unit/README.md) for details

- **`filecheck/`** - FileCheck integration tests
  - `diagnostics/` - Tests for compiler diagnostics
    - `lexer/` - Lexer error tests
    - `parser/` - Parser error tests
    - `semantic/` - Semantic analysis tests
  - `codegen/` - Code generation tests

## Running Tests

### All Tests
```bash
ctest --verbose --build-dir cmake-build-debug
```

### Unit Tests Only
```bash
# Run all unit tests
./cmake-build-debug/tests/unit/all_tests

# Run specific unit test
./cmake-build-debug/tests/unit/all_tests bufferz

# Run unit tests matching pattern
./cmake-build-debug/tests/unit/all_tests string
```

### FileCheck Tests Only
```bash
ctest -R filecheck --build-dir cmake-build-debug
```

See individual subdirectory READMEs for more detailed information.
