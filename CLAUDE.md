# CLAUDE.md

**subc** is a C11 compiler written in C, intended to eventually compile itself. So far only the
support libraries, the preprocessor lexer (`PPLex`) and part of the preprocessor (`PP`) exist.

## Working directory

**Never `cd`.** Stay in the project root and use relative paths for everything. In the rare case
a directory change is unavoidable, use a subshell: `(cd dir && command)`.

## Commands

```bash
# Configure (once)
cmake -S . -B cmake-build-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug

# Build everything, including tests
cmake --build cmake-build-debug

# Run all tests / one test (names are listed in tests/unit/CMakeLists.txt)
ctest --test-dir cmake-build-debug --output-on-failure
ctest --test-dir cmake-build-debug -R rbtree

# Unit test runner directly (argument is a substring match)
./cmake-build-debug/tests/unit/all_tests [--list | <pattern>]

# FileCheck tests directly
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck

# Compiler driver
./cmake-build-debug/src/subc [-c | -E] [-D<macro>[=<value>]] [-I<dir>] [-iquote <dir>] \
    [-isystem <dir>] [-idirafter <dir>] [-Wsystem-headers] [--debug] <source-file>

# Sweep the system headers: compare `subc -E` with GCC on each header (not part of ctest). This
# form uses GCC as the reference; with `--cc clang --predef-from-cc` some headers fail (the
# promised `wchar.h` among them) because Clang does not define `__WCHAR_MIN__`, so the
# reference's macros must then be given with `--predef`. Without `--scan`, every `--dir` is
# swept; here the `--scan` options leave GCC's own directory out.
python3 utils/sweep-system-headers.py --subc cmake-build-debug/src/subc --cc gcc --predef-from-cc \
    --dir "$(gcc -print-file-name=include)" --dir /usr/local/include \
    --dir /usr/include/x86_64-linux-gnu --dir /usr/include \
    --scan /usr/local/include --scan /usr/include/x86_64-linux-gnu --scan /usr/include \
    --promised utils/sweep-promised.txt --expected utils/sweep-expected.txt

# Format modified/staged files (-a: all files, -i: interactive, -f: last commit)
./utils/format.sh

# Templates: check that generated files are up to date / regenerate them
cmake --build cmake-build-debug --target validate-templates
cmake --build cmake-build-debug --target gen-templates
```

## Rules

- Follow [`doc/CodingStyle.md`](doc/CodingStyle.md); it is the single source of truth for style,
  naming and doc-comments.
- Code must be plain C that subc itself will eventually be able to compile.
- `c99core` may be embedded in another process: never depend on process-wide or thread state it
  does not own (locale, signal handlers, floating-point environment, working directory,
  environment variables), and never assume nobody else changes it. If such state must be changed
  temporarily, restore it.
- The build uses `-Wall -Wextra -Werror`; zero warnings.
- Prefer source files under ~1000 lines; this is a guideline, not a hard limit (see
  `doc/CodingStyle.md`).
- All sources and headers live in `src/` (test-only code in `tests/unit/`).
- Allocate with `xmalloc`/`xcalloc`/`xrealloc`/`xstrdup` (they abort on failure, never return
  NULL); never call `malloc` directly and never check allocation results.
- Object-like APIs take a pointer to caller-provided storage: `Type_init(Type *, ...)` and
  `Type_done(Type *)`, rather than returning heap-allocated objects.
- Private struct fields have a trailing underscore (`curFrame_`).
- Write unit tests alongside new functionality.

## Layout

- `src/` - two static libraries and the driver. `c99core` is the compiler proper. `incsearch`
  finds included files for it: `IncludeSearch` (the lists of directories and the search rules),
  `FileAccess` (the two functions through which it reaches files) and `HostFileAccess` (the
  host's file system). `incsearch` uses `c99core`; `c99core` must never use `incsearch` or
  touch the file system for `#include`: it asks its embedder through `PPIncludeHandler`. The
  driver is `subc.c` with `PrintPreprocessed.c` (the `-E` printer). The `*.templ.c` templates
  are compiled separately (`template_check`) and linked only into the unit tests.
- `tests/unit/` - unit tests, compiled into the single executable `all_tests`, and test-only
  helpers such as `TestSourceMgr` (a SourceMgr that captures diagnostics) and `MemFileAccess`
  (a file system in memory).
- `tests/filecheck/` - `*.check.c` tests that run `subc` and match its output. Their input
  files (headers, trees of directories) live under `tests/filecheck/Inputs/` and must not be
  named `*.check.c`.
- `utils/` - `templ.py` (template processor), `file-check.py` (FileCheck clone, see `--man`),
  `run-filecheck-tests.py`, `format.sh`, `sweep-system-headers.py` (compares subc's
  preprocessor with a reference compiler on the machine's system headers; the headers that must
  match are in `sweep-promised.txt`, the known differences with their reasons in
  `sweep-expected.txt`).
- `doc/` - `CodingStyle.md`, `templ.md`, `c99-spec.md` (the C99 standard; huge, search it
  instead of reading it; subc targets C11, so check where C11 differs). SourceMgr is documented
  in `src/SourceMgr.h`.
- `external/` - third-party code; do not modify.
- `dz/` - issue tracker (ditz2). Use `dz list`, `dz show <id>`, `dz help agents`; one component
  per library.

## Generated files

These are generated from templates by `utils/templ.py` (see `doc/templ.md`). Never edit them by
hand: edit the template and run the `gen-templates` target. The substitutions are in the root
`CMakeLists.txt`.

| Template | Generated |
|---|---|
| `vector.templ.{h,c}` | `VoidVector.{h,c}` |
| `small_vector.templ.{h,c}` | `SmallVoidVector.{h,c}`, `StringRefVector.{h,c}` |
| `HashTable.templ.{h,c}` | `UintptrVoidTable.{h,c}`, `StringRefVoidTable.{h,c}` |

## Adding a module

1. `src/Module.h` (with doc-comments) and `src/Module.c`; add the `.c` to `src/CMakeLists.txt`.
2. `tests/unit/test_module.c` exposing `int test_module_main(void)`, using the macros in
   `tests/unit/test_common.h`.
3. Register the test in three places: the source list and an `add_test` line in
   `tests/unit/CMakeLists.txt`, and the table in `tests/unit/consolidated_tests.c`.

## FileCheck tests

```c
// RUN: { ! %subc %s 2>&1; } | %filecheck %s

"\xZZ"; // CHECK: {{.*}}.c:[[@LINE]]:2: error: \x used with no following hex digits
```

`%subc` is the compiler, `%filecheck` is `utils/file-check.py`, `%s` is the test file, `%S` its
directory. Supported directives: `RUN`, `REQUIRES`, `XFAIL`, `CHECK`, `CHECK-NEXT`, `CHECK-NOT`.
Matching is literal except for `{{regex}}` and `[[@LINE]]` / `[[@LINE+n]]` / `[[@LINE-n]]`.
