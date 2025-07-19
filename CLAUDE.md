# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## CRITICAL: Working Directory Policy

**NEVER change the working directory. ALWAYS stay in the project root directory and use relative paths.**

This is a fundamental rule for all operations in this project. See the "Directory Navigation Guidelines" section below for detailed explanation and examples.

## Project Overview

**c99** is a C compiler written in C for self-compilation, named for sentimental reasons. The project follows strict coding standards and is designed to be maintainable with small, focused files.

### Key Characteristics
- **Language**: C (C99 standard)
- **Build System**: CMake with Ninja as preferred generator
- **File Size Limit**: Keep source files under 1000 lines
- **Source Organization**: All source/include files under `src/` directory
- **Self-Compilation**: The compiler must be able to compile itself

## Development Commands

### Build System
```bash
# Build everything including tests
cmake --build cmake-build-debug

# Run all tests (21 test suites)
ctest --verbose --build-dir cmake-build-debug

# Run specific test
ctest -R <test_name> --build-dir cmake-build-debug
# Examples: ctest -R bufferz --build-dir cmake-build-debug, ctest -R stringref --build-dir cmake-build-debug

# Run main executables
./cmake-build-debug/src/c99 <source-file>
python3 utils/templ.py <template-file>
```

### Code Formatting
```bash
# Format modified/staged files (smart mode)
./utils/format.sh

# Format all files
./utils/format.sh -a

# Interactive formatting with diff preview
./utils/format.sh -i

# Force format last commit without prompting
./utils/format.sh -f
```

### Template Management
```bash
# Validate that generated files are up-to-date with templates
cmake --build cmake-build-debug --target validate-templates

# Regenerate all template files
cmake --build cmake-build-debug --target gen-templates
```

## Directory Navigation Guidelines

**CRITICAL RULE: NEVER use `cd` to change directories. This is non-negotiable.**

When working with the c99 project:

### Working Directory Best Practices
- **Stay in Project Root**: ALWAYS work from the project directory (`/Users/tmikov/prog/c99` or equivalent)
- **Use Relative Paths**: ALWAYS use relative paths from the project root for ALL operations
- **NEVER Use `cd` Commands**: Do NOT change the current directory. Period.
- **Rare Exceptions**: In the extremely rare case where a directory change is absolutely unavoidable (this should almost never happen), use a subshell: `(cd dir && command)`

### Examples
```bash
# GOOD: Using relative paths from project root
./utils/format.sh
cmake --build cmake-build-debug
./cmake-build-debug/src/c99 src/test.c
ctest --verbose --build-dir cmake-build-debug
python3 utils/templ.py src/vector.templ.h

# BAD: NEVER DO THIS
cd src && ../utils/format.sh && cd ..
cd cmake-build-debug && make && cd ..
cd tests && ./run_tests.sh && cd ..

# ONLY IF ABSOLUTELY NECESSARY (should almost never happen):
(cd some_dir && command)  # Subshell ensures automatic restoration
```

### Why This Matters
- **Predictable Behavior**: All commands work the same way from the same location
- **No State Confusion**: Never wonder "which directory am I in?"
- **Simpler Commands**: No need to adjust paths based on current location
- **Better Tool Integration**: Build systems and scripts expect consistent paths
- **Easier Debugging**: Issues are easier to reproduce when paths are consistent

**Remember: If you find yourself wanting to use `cd`, stop and reconsider. There's almost always a better way using relative paths from the project root.**

## Project Structure

```
subc/
├── CMakeLists.txt          # Root build configuration
├── .clang-format          # Code style configuration
├── doc/
│   └── CodingStyle.md      # Comprehensive coding standards
├── src/                    # All source and header files
│   ├── CMakeLists.txt      # Source build configuration
│   ├── subc.c             # Main compiler executable
│   ├── vector.templ.c/.h  # Template files for VoidVector generation
│   ├── BufferZ.h/.c        # Zero-terminated immutable buffers
│   ├── BumpAlloc.h/.c      # Bump pointer allocator
│   ├── FixedSizePool.h/.c  # Fixed-size object pool allocator
│   ├── GrowableBuffer.h/.c # Non-opaque dynamic buffer
│   ├── FileReader.h/.c     # File reading utilities
│   ├── RBTree.h/.c         # Red-black tree implementation
│   ├── SourceBuffer.h/.c   # Source location tracking with line mapping
│   ├── SourceMgr.h/.c      # Source manager with centralized diagnostic reporting
│   ├── StringBuffer.h/.c   # Dynamic string with small string optimization
│   ├── StringRef.h/.c      # Lightweight string references
│   ├── TypedPtrVector.h    # Type-safe wrappers for VoidVector
│   ├── UintptrTable.h/.c   # Hash table with uintptr_t keys
│   ├── VarSizeVector.h/.c  # Dynamic array for variable-width elements
│   ├── VoidVector.h/.c     # Dynamic array for void* elements
│   ├── Algo.h/.c           # Binary search algorithms with context support
│   ├── xmalloc.h/.c        # Fail-fast memory allocation wrappers
│   ├── Terminal.h/.c       # Terminal utilities for dimensions and colors
│   ├── StringTable.h/.c    # String interning table
│   ├── StringRefVoidTable.h/.c # Hash table with StringRef keys
│   ├── PPLex.h/.c          # Preprocessor lexer
│   ├── ParseString.h/.c    # String/character literal parser
│   ├── ParseHostFloat.h/.c # Floating-point literal parser
│   ├── ParseHostInt.h/.c   # Integer literal parser
│   ├── TestSourceMgr.h/.c  # Testing utilities for SourceMgr
│   ├── HashTable.templ.h/.c # Template for generating hash tables
│   ├── CompilerSupport.h   # Compiler-specific macros
│   └── HostTypes.h         # Host-specific type definitions
├── tests/                  # Unit test infrastructure
│   ├── CMakeLists.txt      # Test build configuration
│   ├── test_common.h       # Test macros and utilities
│   ├── test_*.c            # Individual module tests
│   └── filecheck/          # FileCheck integration tests
│       ├── diagnostics/    # Diagnostic test cases
│       │   ├── lexer/
│       │   ├── parser/
│       │   └── semantic/
│       └── codegen/        # Code generation tests
└── utils/
    ├── format.sh           # Code formatting script
    ├── file-check.py       # Pattern matching utility for testing (similar to LLVM FileCheck)
    ├── run-filecheck-tests.py # FileCheck test runner
    └── templ.py           # Template processor script
```

## Coding Standards

**IMPORTANT**: All coding style guidelines, naming conventions, formatting rules, and documentation requirements are defined in [`doc/CodingStyle.md`](doc/CodingStyle.md). This is the single source of truth for code style in this project.

## Architecture Overview

### Core Design Philosophy
- **Self-Compiling C Compiler**: All code must be C99-compatible
- **Fail-Fast Memory Management**: Uses xmalloc wrappers that abort on allocation failure
- **Template System**: C code generation via string substitution (templ tool)
- **Modular Components**: Small, focused files with clear responsibilities

### Build Architecture
- **Static Library**: `c99core` contains all foundational modules
- **Executables**: `c99` (main compiler)
- **Scripts**: `utils/templ.py` (template processor)
- **Testing**: CMake/CTest with 21 comprehensive test suites (100% pass rate)

### Memory Management Strategy
The project uses a fail-fast approach through xmalloc wrappers:
- `xmalloc()`, `xcalloc()`, `xrealloc()`, `xstrdup()` never return NULL
- Eliminates error checking throughout codebase (~20+ lines saved per module)
- Modern systems with overcommit make allocation failures rare
- Philosophy: Better to fail-fast than have unpredictable behavior

## Implemented Components

### BufferZ - Zero-Terminated Immutable Buffer Abstraction
- **Purpose**: Manages ownership of zero-terminated string-like data
- **Key Feature**: Takes ownership without copying data
- **Custom Destructors**: Supports custom cleanup functions with context
- **API Functions**:
  - `BufferZ_create(start, end, id, customDestroy, context)`
  - `BufferZ_getStart()`, `BufferZ_getEnd()`, `BufferZ_getId()`
  - `BufferZ_destroy()`
- **Validation**: Asserts that end pointer points to null terminator

### GrowableBuffer - Dynamic Buffer Management
- **Purpose**: Non-opaque struct for accumulating data of unknown size
- **Key Features**:
  - Automatic growth (doubles capacity when needed)
  - Direct field access (data, capacity, used)
  - Fail-fast behavior with xmalloc integration
- **API Functions**:
  - `GrowableBuffer_init(gb, initialCapacity)` - void return (never fails)
  - `GrowableBuffer_ensureCapacity(gb, requiredCapacity)` - void return
  - `GrowableBuffer_append(gb, data, size)` - void return
  - `GrowableBuffer_appendChar(gb, ch)` - void return
  - `GrowableBuffer_clear(gb)`, `GrowableBuffer_done(gb)`
- **Design**: Non-opaque for efficiency and direct field access

### FileReader - File Reading Utilities
- **Purpose**: Read files and file descriptors into BufferZ instances
- **Key Features**:
  - Handles both seekable files and non-seekable inputs (pipes, stdin)
  - Optimized buffer utilization (reads into full available capacity)
  - Zero-terminated output guaranteed
- **API Functions**:
  - `FileReader_readFd(fd, id)` - Reads from file descriptor
  - `FileReader_readPath(path, id)` - Reads from file path
- **Performance**: Uses full buffer capacity rather than fixed chunks

### SourceBuffer - Source Location Tracking with Line Mapping
- **Purpose**: Tracks source locations and provides line/column information with #line directive support
- **Key Features**:
  - Lazy physical line discovery and caching
  - Support for C preprocessor #line directives
  - Efficient binary search for logical line mapping
  - Zero-copy line content retrieval via StringRef
- **API Functions**:
  - `SourceBuffer_init(sb, buffer, linePointers)` - Initialize with BufferZ (takes ownership)
  - `SourceBuffer_appendLogicalLineMapping(sb, loc, logicalLine, filename)` - Add #line mapping
  - `SourceBuffer_getPhysicalLineNumber(sb, loc)` - Get physical line from SMLoc
  - `SourceBuffer_getLogicalLineInfoForLoc(sb, loc, &line, &filename)` - Get logical line info
  - `SourceBuffer_getLineContentsForLoc(sb, loc)` - Get line contents as StringRef
  - `SourceBuffer_getColumnNumber(sb, loc)` - Get column number
- **Use Cases**: Error reporting with accurate line/column info, source location tracking in lexer/parser

### StringRef - Lightweight String References
- **Purpose**: Non-owning string references (like `std::string_view`)
- **Key Features**: Lightweight, no memory allocation, substring operations
- **Use Case**: Parsing and tokenization without copying strings

### VoidVector - Dynamic Array Implementation
- **Purpose**: Dynamic array for void* elements (similar to `std::vector<void*>`)
- **API Functions**: `VoidVector_pushBack()`, `VoidVector_get()`, etc.

### UintptrTable - Hash Table Implementation
- **Purpose**: Hash table with uintptr_t keys using quadratic probing
- **Use Case**: Symbol tables and identifier mapping

### xmalloc - Fail-Fast Memory Allocation
- **Purpose**: Eliminate complex allocation error handling throughout codebase
- **Philosophy**: Modern systems with overcommit make malloc failures rare
- **Key Features**:
  - Never return NULL - abort() on allocation failure
  - GCC `malloc` attributes for optimization
  - Clear error messages to stderr before abort
- **API Functions**:
  - `xmalloc(size)`, `xcalloc(nmemb, size)`, `xrealloc(ptr, size)`, `xstrdup(s)`
- **Impact**: Eliminated ~20+ lines of error checking code throughout project

### BumpAlloc - Bump Pointer Allocator
- **Purpose**: Fast memory allocation using bump pointer strategy
- **Key Features**:
  - Configurable segment sizes (initial, max, separate threshold)
  - Automatic segment growth (doubles up to max size)
  - Large allocations get separate segments
  - Always aligned to max_align_t
- **API Functions**:
  - `BumpAlloc_init(alloc, initialSize, maxSize, threshold)`
  - `BumpAlloc_alloc(alloc, size)` - inline fast path
  - `BumpAlloc_done(alloc)`
- **Design**: Allocation-only, no deallocation, optimal for compiler phases

### StringBuffer - Dynamic String with Small String Optimization
- **Purpose**: std::string-like interface for C with automatic memory management
- **Key Features**:
  - Small string optimization (16-byte embedded buffer)
  - Automatic growth strategy
  - Null-terminated strings for C compatibility
  - Comprehensive string operations
- **API Functions**:
  - `StringBuffer_init(sb)`, `StringBuffer_initFromCString(sb, str)`
  - `StringBuffer_append(sb, str)`, `StringBuffer_pushBack(sb, ch)`
  - `StringBuffer_insert(sb, index, str)`, `StringBuffer_remove(sb, start, len)`
  - `StringBuffer_done(sb)`
- **Performance**: Avoids heap allocation for strings ≤15 characters

### TypedPtrVector - Type-Safe VoidVector Wrappers
- **Purpose**: Compile-time type safety for VoidVector operations
- **Key Features**:
  - Zero-cost abstraction (pure casting)
  - Generated via macros for any pointer type
  - Eliminates manual casting and type errors
- **Usage**: `DECLARE_TYPED_PTR_VECTOR(MyStruct, MyStructVector)`
- **Generated Functions**: Type-safe versions of all VoidVector operations
- **Benefits**: Clean code, compile-time safety, no runtime overhead

### VarSizeVector - Variable-Width Element Vector
- **Purpose**: Dynamic array for elements of variable width specified at construction
- **Key Features**:
  - Elements can be any size (specified at initialization)
  - Fast inline pushBack with slow-path growth
  - Complete set of vector operations (insert, erase, resize)
  - Direct element access via pointer arithmetic
- **API Functions**:
  - `VarSizeVector_init(vector, elementWidth)` - Initialize with element size
  - `VarSizeVector_pushBack(vector, element)` - Add element (inline fast path)
  - `VarSizeVector_at(vector, index)` - Access element by index
  - `VarSizeVector_front/back(vector)` - Access first/last elements
- **Use Cases**: Storing structs, records, or variable-length data efficiently

### Algo - Binary Search Algorithms
- **Purpose**: Generic binary search algorithms with context support
- **Key Features**:
  - STL-compatible semantics (lower_bound, upper_bound, equal_range)
  - Context pointer support for stateful comparisons
  - Works with any element type and size
  - O(log n) efficient binary search implementation
- **API Functions**:
  - `Algo_lowerBound(base, nel, width, value, less, context)` - First element >= value
  - `Algo_upperBound(base, nel, width, value, less, context)` - First element > value
  - `Algo_binarySearch(base, nel, width, value, less, context)` - Find exact match
  - `Algo_equalRange(base, nel, width, value, less, context)` - Range of equal elements
- **Use Cases**: Efficient lookups in sorted arrays, symbol tables, line mapping

### SourceMgr - Source Manager with Centralized Diagnostic Reporting
- **Purpose**: Central hub for managing source buffers and providing unified diagnostic reporting
- **Key Features**:
  - Manages all SourceBuffers in the compilation unit
  - Maps source locations (SMLoc) to their containing buffers
  - Unified diagnostic system with error/warning/note/fatal support
  - Warning control system with per-warning configuration
  - Customizable diagnostic presentation (colors, carets, context lines)
  - Default terminal handler with smart line centering
- **API Functions**:
  - `SourceMgr_init(sm)`, `SourceMgr_done(sm)`
  - `SourceMgr_addBuffer(sm, buffer, displayName)` - Add buffer (takes ownership)
  - `SourceMgr_findBufferContainingLoc(sm, loc)` - Find buffer by location
  - `SourceMgr_reportError/Warning/Note/Fatal()` - Report diagnostics
  - `SourceMgr_setWarningState()` - Control warning behavior
  - `SourceMgr_setDiagnosticHandler()` - Custom diagnostic handling
  - `SourceMgr_getErrorCount()`, `SourceMgr_hasErrors()` - Check compilation status
- **Use Cases**: Centralized error reporting, warning management, IDE integration

### Terminal - Terminal Utilities
- **Purpose**: Terminal utilities for querying dimensions and controlling text attributes
- **Key Features**:
  - Query terminal dimensions with sensible defaults
  - Control text colors (normal, red, green)
  - Control text attributes (bold)
  - Automatic TTY detection for safe output redirection
  - No initialization or cleanup required
- **API Functions**:
  - `Terminal_getSize()` - Get terminal dimensions
  - `Terminal_setNormal/Red/Green()` - Set text colors
  - `Terminal_setBold()` - Enable bold text

### StringTable - String Interning Table
- **Purpose**: String interning table that returns unique string instances
- **Key Features**:
  - String deduplication: identical strings share the same memory
  - O(1) lookup after initial interning
  - Uses external BumpAlloc for efficient memory allocation
  - Non-owning: does not manage the BumpAlloc lifetime
- **API Functions**:
  - `StringTable_init/initWithCapacity()` - Initialize table
  - `StringTable_getString()` - Get or create interned string
  - `StringTable_done()` - Finalize table
- **Design**: Returns UniqString pointers containing both StringRef and actual string data

### StringRefVoidTable - Hash Table with StringRef Keys
- **Purpose**: Hash table with StringRef keys and void* values using open addressing
- **Key Features**:
  - Generated from HashTable template
  - Quadratic probing for collision resolution
  - Support for tombstone entries
  - Iterator support for enumeration
- **API Functions**:
  - `StringRefVoidTable_init/initWithCapacity()` - Initialize
  - `StringRefVoidTable_insertKey/set()` - Insert/update entries
  - `StringRefVoidTable_find/remove()` - Find/remove entries
  - Iterator functions for traversal
- **Note**: This is a generated file from HashTable.templ.h

### PPLex - Preprocessor Lexer
- **Purpose**: C99 preprocessor lexer that tokenizes source code
- **Key Features**:
  - Handles line continuation, comments, identifiers, numbers
  - Character/string constants and all C99 punctuators including digraphs
  - Support for preprocessor-specific tokens (whitespace, EOL)
  - Special handling for #include header names
  - Error recovery with skipPastEOL
- **API Functions**:
  - `PPLex_init()` - Initialize with allocator and source buffer
  - `PPLex_next()` - Advance to next token
  - `PPLex_scanIncludeName()` - Parse include file names
  - `PPLex_skipPastEOL()` - Error recovery
- **Design**: Maintains buffer stack for handling includes and line continuations

### ParseString - C String/Character Literal Parser
- **Purpose**: Parse C string and character literals, converting escape sequences
- **Key Features**:
  - Handles all C99 escape sequences
  - Simple escapes: \' \" \? \\ \a \b \f \n \r \t \v
  - Octal: \nnn (up to 3 digits)
  - Hexadecimal: \xhh (unlimited hex digits, truncated to byte)
  - Universal character names: \uhhhh and \Uhhhhhhhh (converted to UTF-8)
- **API Functions**:
  - `parseCString()` - Parse string/char literal contents
- **Integration**: Works with SourceMgr for error reporting

### ParseHostFloat - Floating-Point Literal Parser
- **Purpose**: Parse C99 floating-point literals from source text
- **Key Features**:
  - Decimal floating-point with optional decimal point
  - Optional exponent notation (e/E)
  - Type suffixes (f/F for float, l/L for long double)
  - Uses C locale for consistent parsing
  - Integrated error reporting through SourceMgr
- **API Functions**:
  - `parseHostFloat()` - Parse floating-point literal
- **Design**: Returns ParsedFloat with appropriate type based on suffix

### ParseHostInt - Integer Literal Parser
- **Purpose**: Parse C99 integer literals from source text
- **Key Features**:
  - Decimal, hexadecimal (0x/0X), and octal (0 prefix) formats
  - Integer suffixes (u/U, l/L, ll/LL and combinations)
  - Overflow checking using hostmax_t type
  - Integrated error reporting through SourceMgr
- **API Functions**:
  - `parseHostInt()` - Parse integer literal
- **Design**: Returns ParsedInt with value and suffix information

### TestSourceMgr - Testing Utilities for SourceMgr
- **Purpose**: Specialized SourceMgr configuration for unit testing
- **Key Features**:
  - Captures all diagnostics in structured format
  - Convenient verification methods for errors/warnings
  - Location-based diagnostic checking
  - Support for test source buffer management
  - Diagnostic count and content verification
- **API Functions**:
  - `TestSourceMgr_init/done()` - Initialize/cleanup
  - `TestSourceMgr_setSource()` - Set test source code
  - `TestSourceMgr_hasErrors/Warnings()` - Check diagnostics
  - `TestSourceMgr_hasErrorAt/WarningAt()` - Location-based checks
  - `TestSourceMgr_hasDiagnosticContaining()` - Content checks
- **Use Case**: Unit testing compiler components that emit diagnostics

### FixedSizePool - Fixed-Size Object Pool
- **Purpose**: Efficient allocation/deallocation of fixed-size objects using a free list
- **Key Features**:
  - Pre-allocated chunks of memory for objects
  - O(1) allocation and deallocation
  - Free list for recycling deallocated objects
  - Never shrinks - retains memory until pool destruction
  - Automatic chunk allocation when current chunk is exhausted
- **API Functions**:
  - `FixedSizePool_init(pool, elementSize, chunkSize)` - Initialize pool
  - `FixedSizePool_alloc(pool)` - Allocate an element
  - `FixedSizePool_zalloc(pool)` - Allocate zero-initialized element
  - `FixedSizePool_free(pool, elem)` - Return element to free list
  - `FixedSizePool_done(pool)` - Destroy pool and free all chunks
- **Design**: Optimized for scenarios with many same-sized allocations/deallocations
- **Use Cases**: Node allocation in trees, graph structures, compiler AST nodes

### RBTree - Red-Black Tree Implementation
- **Purpose**: Self-balancing binary search tree with O(log n) operations
- **Key Features**:
  - Generic payload storage (size specified at initialization)
  - Payloads stored inline with nodes for cache locality
  - Three-way comparison function (-1/0/+1) for efficiency
  - Custom comparison function with user context support
  - Full iterator support (first/last/next/prev)
  - Lower/upper bound operations for range queries
  - Uses FixedSizePool for efficient node allocation
- **API Functions**:
  - `RBTree_init(tree, payloadSize, cmp, context)` - Initialize tree
  - `RBTree_insert(tree, payload, &inserted)` - Insert or find element
  - `RBTree_find(tree, payload)` - Find node by payload
  - `RBTree_findWithCmp(tree, key, cmp, context)` - Find with custom comparison
  - `RBTree_removeNode(tree, node)` - Remove a node
  - `RBTree_first/last(tree)` - Get min/max elements
  - `RBTree_next/prev(node)` - Iterate through tree
  - `RBTree_lowerBound/upperBound(tree, payload)` - Range operations
  - `RBTree_nodeData(node)` - Get payload from node
  - `RBTree_clear(tree)` - Remove all elements
  - `RBTree_done(tree)` - Destroy tree
- **Design**: Nodes allocated from internal FixedSizePool for performance
- **Use Cases**: Symbol tables, ordered collections, interval trees

### Template System
The `templ` tool enables generic programming in C:
- Template files: `.templ.h/.templ.c` with preprocessor-controlled sections
- String substitution generates specialized versions
- Example: `VectorTempl` → `VoidVector` with `ELEMENT_TYPE=void*`


## Testing Infrastructure

### Test Structure
- **Framework**: CMake/CTest integration with custom macros and FileCheck tests
- **Test Count**: 27 unit test suites + FileCheck integration tests
- **Test Macros**: Defined in `tests/test_common.h`
  - `TEST_ASSERT(condition, message)`
  - `TEST_FAIL(message)`, `TEST_PASS()`
  - `TEST_ASSERT_PTR_EQ/NE`, `TEST_ASSERT_INT_EQ`
- **Coverage**: Every core module has comprehensive tests
- **Current Status**: All unit test suites passing (100% success rate)

### Unit Test Commands

The project uses a consolidated test runner that compiles all tests into a single executable for faster builds and better organization.

```bash
# Run all tests
./cmake-build-debug/tests/unit/all_tests
# Or via CTest
ctest --verbose --build-dir cmake-build-debug

# Run specific test
./cmake-build-debug/tests/unit/all_tests bufferz
# Or via CTest
ctest -R bufferz --build-dir cmake-build-debug

# Run tests matching pattern (substring match)
./cmake-build-debug/tests/unit/all_tests string  # Runs stringref, stringbuffer, string_table
# Or via CTest
ctest -R string --build-dir cmake-build-debug

# List available tests
./cmake-build-debug/tests/unit/all_tests --list

# Individual test names for CTest (ALWAYS include --build-dir)
ctest -R bufferz --build-dir cmake-build-debug
ctest -R bumpallocator --build-dir cmake-build-debug
ctest -R growable_buffer --build-dir cmake-build-debug
ctest -R file_reader --build-dir cmake-build-debug
ctest -R sourcebuffer --build-dir cmake-build-debug
ctest -R sourcemgr --build-dir cmake-build-debug
ctest -R xmalloc --build-dir cmake-build-debug
ctest -R uintptr_table --build-dir cmake-build-debug
ctest -R stringbuffer --build-dir cmake-build-debug
ctest -R stringref --build-dir cmake-build-debug
ctest -R void_vector --build-dir cmake-build-debug
ctest -R varsizevector --build-dir cmake-build-debug
ctest -R typed_ptr_vector --build-dir cmake-build-debug
ctest -R algo --build-dir cmake-build-debug
ctest -R template_validation --build-dir cmake-build-debug
ctest -R terminal --build-dir cmake-build-debug
ctest -R string_table --build-dir cmake-build-debug
ctest -R stringref_void_table --build-dir cmake-build-debug
ctest -R parsestring --build-dir cmake-build-debug
ctest -R parsehostfloat --build-dir cmake-build-debug
ctest -R parsehostint --build-dir cmake-build-debug
ctest -R small_vector --build-dir cmake-build-debug
ctest -R fixedsizepool --build-dir cmake-build-debug
ctest -R rbtree --build-dir cmake-build-debug
```

### FileCheck Integration Tests

The project includes a FileCheck test runner (`utils/run-filecheck-tests.py`) for testing compiler diagnostics and output.

#### Running FileCheck Tests
```bash
# Run all FileCheck tests
ctest -R filecheck_all --build-dir cmake-build-debug

# Run specific category
ctest -R filecheck_diagnostics --build-dir cmake-build-debug
ctest -R filecheck_codegen --build-dir cmake-build-debug

# Run tests directly with various options
python3 utils/run-filecheck-tests.py tests/filecheck --verbose
python3 utils/run-filecheck-tests.py tests/filecheck --output-on-failure
python3 utils/run-filecheck-tests.py tests/filecheck --parallel 4

# Filter tests by pattern
FILECHECK_FILTER="parser" ctest -R filecheck_all --build-dir cmake-build-debug
```

#### FileCheck Test Format
Test files use `.check.c` extension with embedded directives:

```c
// RUN: %c99 -c %s 2>&1 | %filecheck %s
// REQUIRES: parser
// XFAIL: *

int main() {
    int x = ;  // CHECK: [[@LINE]]:14: error: expected ';'
}
```

**Directives**:
- `RUN`: Command to execute (`%c99` = compiler, `%filecheck` = file-check.py, `%s` = test file)
- `REQUIRES`: Features needed (tests skip if unavailable)
- `XFAIL`: Expected failures (`*` = always, or platform-specific)
- `CHECK`: Pattern to find in output
- `CHECK-NEXT`: Must appear on next line
- `CHECK-NOT`: Must not appear

**Test Organization**:
```
tests/filecheck/
├── diagnostics/
│   ├── lexer/
│   ├── parser/
│   └── semantic/
└── codegen/
```

## Development Patterns Established

### Memory Management Philosophy
- **Fail-Fast Approach**: Use xmalloc family instead of malloc/realloc/calloc
- **No Error Checking**: xmalloc functions never return NULL
- **Ownership Transfer**: BufferZ takes ownership without copying
- **Custom Destructors**: Handle specialized cleanup with user context

### Error Handling Patterns
- **Assertions**: Use `assert()` for contract verification and debugging
- **Input Validation**: Check parameters before processing, return NULL for invalid inputs
- **Allocation**: Never check allocation results - let xmalloc handle failures

### API Design Patterns
- **Object Initialization**: Object-like APIs should take a pointer to initialize rather than returning heap-allocated objects
- **Naming Convention**: Use `TypeName_init()` for initialization and `TypeName_done()` for cleanup/finalization
- **Flexibility Benefits**: This approach allows objects to be stack-allocated, embedded in other structures, or placed in custom memory pools
- **Example**: `GrowableBuffer_init(GrowableBuffer *gb, size_t initialCapacity)` and `GrowableBuffer_done(GrowableBuffer *gb)` allow the caller to control object placement and lifetime

### Performance Optimizations
- **Buffer Utilization**: Read into full available buffer space, not fixed chunks
- **Growth Strategy**: Double capacity to minimize reallocations
- **Non-Opaque Structs**: Allow direct field access when beneficial (GrowableBuffer)


## Development Workflow

### Adding New Modules
1. Create `ModuleName.h` with full Doxygen documentation (see [`doc/CodingStyle.md`](doc/CodingStyle.md))
2. Implement `ModuleName.c` following coding standards
3. Add to `src/CMakeLists.txt` (including xmalloc.c dependency)
4. Create `test_modulename.c` in `tests/`
5. Add test to `tests/CMakeLists.txt`
6. Build and ensure all tests pass


### Key Development Insights
- **Non-Opaque Benefits**: GrowableBuffer's non-opaque design allows efficient direct field access and buffer optimization
- **Allocation Simplification**: xmalloc integration dramatically simplified codebase by eliminating error propagation
- **Performance**: Reading full buffer capacity vs fixed chunks significantly reduces syscalls for large files
- **Testing**: Comprehensive test coverage prevents regressions during refactoring

## Current Implementation Status

### ✅ Complete Foundation
- Basic project structure
- BufferZ abstraction for string handling
- GrowableBuffer for dynamic data accumulation
- FileReader for loading source files
- SourceBuffer for source location tracking with line mapping
- SourceMgr for centralized diagnostic reporting and buffer management
- StringRef for lightweight string operations
- StringBuffer for dynamic string management
- BumpAlloc for fast temporary allocation
- VoidVector and UintptrTable data structures
- TypedPtrVector for type-safe vector operations
- xmalloc for simplified memory management
- Terminal utilities for output formatting
- StringTable for string interning
- StringRefVoidTable hash table implementation
- FixedSizePool for efficient fixed-size allocations
- RBTree red-black tree implementation
- PPLex preprocessor lexer (major compiler component)
- Parsing utilities for strings, integers, and floats
- TestSourceMgr for testing diagnostics
- Template system (templ tool)
- Comprehensive coding standards
- Complete unit testing infrastructure (27 test suites)
- Code formatting automation

### 🚧 Missing Compiler Components
- Parser (syntax analysis)
- Abstract Syntax Tree (AST) representation
- Semantic analysis
- Code generation
- Symbol table management

## Important Development Notes

- **Self-Compilation Goal**: Any new code must be compilable by a C99 compiler
- **Zero Warnings**: All code must compile with zero compiler warnings
- **Coding Standards**: Follow [`doc/CodingStyle.md`](doc/CodingStyle.md) for all style, naming, and documentation requirements
- **Test-Driven**: Create tests alongside new functionality
- **Memory Management**: Always use xmalloc family, never malloc/realloc directly
- **Performance**: Consider buffer utilization patterns and growth strategies

## Current State

The project builds successfully with CMake and all 27 test suites pass (100% success rate). The main executable currently reads and processes source files using FileReader. Documentation is comprehensive and up-to-date. Memory management is simplified and consistent. File reading is optimized for performance. Source location tracking is now available through SourceBuffer with full support for #line directives. Centralized diagnostic reporting with customizable presentation is provided by SourceMgr.

The foundation is robust and ready for compiler-specific components. The memory management, I/O, and testing infrastructure provide a solid base for implementing lexical analysis and parsing components. The codebase exemplifies clean, maintainable C development practices suitable for a self-compiling compiler.

The foundational infrastructure is complete and ready for implementing the actual compiler components using the existing abstractions. The PPLex preprocessor lexer represents significant progress toward a complete C99 compiler, providing the tokenization foundation needed for parsing.

## Template Validation System

The project includes a CMake-based template validation system that automatically checks if generated files are up-to-date with their templates using MD5 hash comparison.

### CMake Functions

Two functions are available in `cmake/TemplateValidation.cmake`:

#### `validate_template_file()`
Creates a validation target that runs `templ --check` and generates a stamp file.

```cmake
validate_template_file(
  INPUT_FILE "src/vector.templ.h"
  OUTPUT_FILE "src/VoidVector.h"
  SUBSTITUTIONS "-DELEMENT_TYPE=void*" "-DVoidVector=VoidVector"
  TARGET_NAME validate_void_vector  # Optional
)
```

#### `add_template_validation_dependency()`
Convenience function that adds template validation as a dependency to an existing target.

```cmake
add_template_validation_dependency(my_target
  INPUT_FILE "src/vector.templ.h"
  OUTPUT_FILE "src/VoidVector.h"
  SUBSTITUTIONS "-DELEMENT_TYPE=void*" "-DVoidVector=VoidVector"
)
```

### Key Features

- **Efficient**: Only runs when template files or substitutions change
- **Dependency Tracking**: Integrates with CMake's build system
- **Stamp Files**: Creates witness files in `${CMAKE_BINARY_DIR}/template_checks/`
- **Clear Errors**: Shows hash mismatches with expected vs actual values
- **Parallel Safe**: Works correctly in parallel builds

### Usage Notes

- **Avoid Circular Dependencies**: Don't add validation to targets that `templ` depends on (like `c99core`)
- **Use for High-Level Targets**: Add validation dependencies to application targets or create separate validation targets
- **Hash-Based Detection**: Uses MD5 hashes to detect changes in both template content and substitutions

### Template Validation Details
- Checking or regenerating the templates is done using the cmake targets `validate-templates` and `gen-templates`.

## Testing Utilities

### file-check.py - Pattern Matching for Tests

The project includes `utils/file-check.py`, a simplified implementation of LLVM's FileCheck tool for writing robust tests that verify compiler output.

**Key Features**:
- Pattern matching with CHECK, CHECK-NEXT, and CHECK-NOT directives
- Literal text matching by default, regex support with `{{...}}` syntax
- Line number variables: `[[@LINE]]`, `[[@LINE+n]]`, `[[@LINE-n]]`
- Can be embedded in test source files as comments
- Full manual available with `--man` option

**Example Usage**:
```bash
# Basic usage - verify compiler output
./cmake-build-debug/src/c99 test.c 2>&1 | ./utils/file-check.py test.c

# Where test.c contains:
int x = ;  // syntax error
// CHECK: error: expected expression
```

**Example with line numbers**:
```c
void bad_function() {
    error here;  // CHECK: [[@LINE]]:5: error: unknown identifier
}
```

This tool is particularly useful for testing compiler diagnostics, ensuring error messages appear at the correct locations and contain the expected text.
