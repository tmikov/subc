# C99 Test System

The c99 project uses a consolidated test runner that compiles all unit tests into a single executable. This approach provides faster build times and better test organization.

## Features

- Single test executable (`all_tests`) containing all unit tests
- Pattern matching to run specific tests or groups of tests
- CTest integration for CI/CD compatibility
- Minimal code changes to existing test files

## Running Tests

### Run all tests
```bash
./cmake-build-debug/tests/unit/all_tests
```

### Run specific test
```bash
./cmake-build-debug/tests/unit/all_tests bufferz
```

### Run tests matching pattern
```bash
./cmake-build-debug/tests/unit/all_tests string   # Runs stringref, stringbuffer, string_table
```

### List available tests
```bash
./cmake-build-debug/tests/unit/all_tests --list
```

### Using CTest
```bash
# Run all tests
ctest --verbose --build-dir cmake-build-debug

# Run specific test
ctest -R bufferz --build-dir cmake-build-debug

# Run tests matching pattern
ctest -R string --build-dir cmake-build-debug
```

## Implementation Details

The consolidated test system works by:

1. **Wrapper Files**: Each `test_*.c` file has a corresponding `test_*_wrapper.c` that renames the `main()` function to `test_*_main()` using preprocessor macros.

2. **Consolidated Runner**: The `consolidated_tests.c` file contains the main test runner that:
   - Maintains an array of all test functions
   - Implements pattern matching for test selection
   - Provides consistent output formatting
   - Returns proper exit codes for CI integration

3. **CMake Integration**: The CMakeLists.txt builds all test wrappers into a single executable and registers both the consolidated runner and individual test patterns with CTest.

## Adding New Tests

To add a new test:

1. Create your test file following the existing pattern (e.g., `test_mymodule.c`)
2. Generate the wrapper file:
   ```bash
   echo '/* Auto-generated wrapper for test_mymodule.c */

   #define main test_mymodule_main
   #include "test_mymodule.c"
   #undef main' > test_mymodule_wrapper.c
   ```
3. Update `consolidated_tests.c`:
   - Add extern declaration: `extern int test_mymodule_main(void);`
   - Add to tests array: `{"mymodule", test_mymodule_main},`
4. Update `CMakeLists.txt`:
   - Add wrapper to `all_tests` executable sources
   - Add CTest entry: `add_test(NAME mymodule COMMAND all_tests mymodule)`

## Switching Between Test Modes

The CMake option `USE_CONSOLIDATED_TESTS` (ON by default) controls whether to use the consolidated runner or individual test executables:

```bash
# Use consolidated tests (default)
cmake -DUSE_CONSOLIDATED_TESTS=ON ..

# Use individual test executables
cmake -DUSE_CONSOLIDATED_TESTS=OFF ..
```

## Benefits

- **Faster Builds**: Single link step instead of 20+ individual executables
- **Less Disk Space**: One executable instead of many
- **Pattern Matching**: Run subsets of tests easily
- **Consistent Output**: Unified test reporting format
- **CTest Compatible**: Works seamlessly with existing CI/CD pipelines
