# CLAUDE.md

**subc** is a C11 compiler written in C, intended to eventually compile itself. So far its
preprocessor reads the system headers of Linux and of macOS as a plain C11 compiler (on macOS it
says it is GCC 4.2.1 and answers "no" to every `__has_feature`); there is no parser yet.

## Working directory

**Never `cd`.** Stay in the project root and use relative paths for everything. In the rare case
a directory change is unavoidable, use a subshell: `(cd dir && command)`.

## Commands

```bash
# Configure (once)
cmake -S . -B cmake-build-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug

# Build everything, including tests
cmake --build cmake-build-debug

# Run all tests / one test (names are in tests/unit/CMakeLists.txt and tests/CMakeLists.txt)
ctest --test-dir cmake-build-debug --output-on-failure
ctest --test-dir cmake-build-debug -R rbtree

# Unit test runner directly (argument is a substring match)
./cmake-build-debug/tests/unit/all_tests [--list | <pattern>]

# FileCheck tests directly
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck

# Install bin/subc and its own headers, lib/subc/include, under <dir>
cmake --install cmake-build-debug --prefix <dir>

# Compiler driver
./cmake-build-debug/src/subc [-c | -E | -fsyntax-only] [-dM] [-D<macro>[=<value>]] [-U<macro>] \
    [-I<dir>] [-iquote <dir>] [-isystem <dir>] [-idirafter <dir>] [-Wsystem-headers] \
    [-nostdinc] [-nostdlibinc] [--sysroot=<dir>] [-isysroot <dir>] [-resource-dir <dir>] \
    [--target=<name>] [-mmacosx-version-min=<version>] [-undef] [-v] [--debug] <source-file>

# Sweep the system headers: compare `subc -E` with a reference compiler on each header of the
# C library and the kernel (not part of ctest; the script's own tests are, as `sweep_script`).
# `--native` runs subc with nothing but `-E`: its own macros and directories, which the
# reference gets too (the directories from `subc -E -v`); `--cc clang` works too. For AArch64:
# `--subc-arg=--target=aarch64-linux-gnu --cc aarch64-linux-gnu-gcc` (or `--cc "clang
# --target=aarch64-linux-gnu"`). Instead of `--native`, `--dir` (repeated) and one of
# `--predef-from-subc`, `--predef-from-cc` or `--predef FILE` give the directories and the
# macros explicitly (`--predef-from-cc` not with Clang: it does not define `__WCHAR_MIN__`, and
# glibc's `wchar.h` then needs a wide character constant in `#if`); `--scan` limits the
# directories swept, `--glob` the names (`**` recurses), `--exclude` (repeated, same syntax)
# leaves names out. In every mode the reference is told to answer 0 to the feature tests
# (`__has_feature`, `__has_builtin`, ...), as subc answers "no".
python3 -B utils/sweep-system-headers.py --subc cmake-build-debug/src/subc --native --cc gcc \
    --promised utils/sweep-promised.txt --expected utils/sweep-expected.txt

# Sweep the macOS SDK, on a Mac: every header of the SDK but the C++ ones, with its own lists.
# For x86-64: `--subc-arg=--target=x86_64-apple-macos --cc "cc -arch x86_64"`.
python3 -B utils/sweep-system-headers.py --subc cmake-build-debug/src/subc --native --cc cc \
    --glob '**/*.h' --exclude 'c++/**' \
    --promised utils/sweep-promised-macos.txt --expected utils/sweep-expected-macos.txt

# Measure the layout fixtures with GCC and Clang and regenerate their expectations (x86-64
# Linux only: needs gcc, aarch64-linux-gnu-gcc and clang; not part of ctest; its tests, with a
# fake compiler, are, as `measure_script`). It writes nothing if anything fails. `--only NAME...`
# measures some fixtures (not with `--expect`), `--c NAME` prints one fixture's C, `--md`/`--json`
# write the report and the raw results.
python3 -B utils/measure-layout.py tests/layout/fixtures.txt --expect tests/layout/expected.txt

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
- All sources and headers live in `src/` (test-only code in `tests/unit/`), except the headers
  subc ships, in `lib/include/`: a new one must be added to `SUBC_OWN_HEADERS` in
  `src/CMakeLists.txt` to be copied and installed.
- Allocate with `xmalloc`/`xcalloc`/`xrealloc`/`xstrdup` (they abort on failure, never return
  NULL); never call `malloc` directly and never check allocation results.
- Object-like APIs take a pointer to caller-provided storage: `Type_init(Type *, ...)` and
  `Type_done(Type *)`, rather than returning heap-allocated objects.
- Private struct fields have a trailing underscore (`curFrame_`).
- Write unit tests alongside new functionality.

## Layout

- `src/` - two static libraries and the driver. `c99core` is the compiler proper, with `Target`
  (the description of a target machine and its predefined macros), `IdentTable` (the compiler
  proper's record of each identifier, and the keywords, listed in `c-kw.def`) and `TokenStream`
  (the C tokens between the preprocessor and the parser: keywords, converted constants, joined
  strings, `#pragma pack` as a token), `Type` (the `TypeTable` of a compilation: unique types,
  typedef sugar, sizes and alignments; `TypeCompat.c` compatible and composite types,
  `TypePrint.c` the spellings of Clang's diagnostics, `RecordLayout.c` the layout of records and
  enumerations, GCC's on Linux and Clang's on macOS, `TypeInternal.h` the representation they
  share) and `PragmaPack` (the `#pragma pack` value and stack). Each `UniqString` of the string
  table has two user slots: slot 0 (`PP_IDENT_SLOT`) is claimed by the preprocessor for the macro
  definitions, slot 1 (`IDENT_TABLE_SLOT`) by the identifier table for its records. `incsearch`
  finds included files for `c99core`: `IncludeSearch` (the lists of directories and the search
  rules), `FileAccess` (the two functions through which it reaches files), `HostFileAccess` (the
  host's file system) and `IncludeDefaults` (the default directories of a target: Linux's, subc's
  own headers then the C library's; macOS's, `<sysroot>/usr/local/include`, subc's own,
  `<sysroot>/usr/include`). `incsearch` uses `c99core`; `c99core` must never use `incsearch` or
  touch the file system for `#include`: it asks its embedder through `PPIncludeHandler`. The driver
  is `subc.c` (`-c` and `-fsyntax-only` run the token stream to the end of the file),
  `DriverOptions.c` (the command line, with `-resource-dir`), `ResourceDir.c` (finds the resource
  directory, `../lib/subc` next to the executable, when `-resource-dir` is not given),
  `DeploymentTarget.c` (decides the deployment target of a macOS target from the target name,
  `-mmacosx-version-min=`, the environment and the SDK's default, which `subc.c` gives it once it
  has read the SDK's settings), `MacosSdk.c` (runs `/usr/bin/xcrun --show-sdk-path` on a Mac and
  parses the text of the SDK's `SDKSettings.json` for its default deployment target; `subc.c` reads
  the file, and takes the SDK of a macOS target from `-isysroot`, `--sysroot`, `SDKROOT`, then
  `xcrun`) and `PrintPreprocessed.c` (the `-E` printer and `-dM`; with `--debug`, the printing of
  every token to stderr: the preprocessor's with `-E`, the token stream's with `-c` and
  `-fsyntax-only`). The `*.templ.c` templates are compiled separately (`template_check`) and linked
  only into the unit tests.
- `lib/include/` - subc's own standard headers, the ones the C library expects from the compiler:
  plain C11 for any compiler, no `#if` on the architecture (one `#ifdef __APPLE__`), only the
  target's predefined macros and the `__builtin_va_*` and `__builtin_offsetof` names. The build
  copies them to `lib/subc/include/` next to the executable's directory. `tests/headers/probe.c`
  checks them against the building compiler (the ctest test `own_headers_compile`; on macOS
  `own_headers_compile_arm64` and `own_headers_compile_x86_64`).
- `tests/unit/` - unit tests, compiled into the single executable `all_tests`, and test-only
  helpers such as `TestSourceMgr` (a SourceMgr that captures diagnostics), `MemFileAccess` (a
  file system in memory) and `LayoutFixture` (builds the layout fixtures of
  `tests/layout/expected.txt` with a `TypeTable` and compares them with their expectations).
- `tests/filecheck/` - `*.check.c` tests that run `subc` and match its output. Their input
  files (headers, trees of directories) live under `tests/filecheck/Inputs/` and must not be
  named `*.check.c`. The runner sets `SDKROOT` to `Inputs/macos-bare-sdk` for every test and
  removes `MACOSX_DEPLOYMENT_TARGET`; `REQUIRES: macos` runs a test only on a Mac.
- `tests/sweep/` - `test_sweep.py`, the tests of `utils/sweep-system-headers.py`, with
  `fake_pp.py`, a small preprocessor that plays the reference compiler and subc.
- `tests/layout/` - `fixtures.txt`, records, typedefs, enumerations and objects in a line-based
  format (described in `utils/measure-layout.py`), and `expected.txt`, the same fixtures with
  the layouts GCC and Clang give them on the four targets (GCC's on Linux where the two differ,
  Clang's on macOS). `expected.txt` is the output of `utils/measure-layout.py`: never edit it by
  hand; edit `fixtures.txt` and regenerate it.
- `tests/measure/` - `test_measure.py`, the tests of `utils/measure-layout.py`, with
  `fake_cc.py`, a fake compiler that plays Clang and GCC.
- `utils/` - `templ.py` (template processor), `file-check.py` (FileCheck clone, see `--man`),
  `run-filecheck-tests.py`, `format.sh`, `sweep-system-headers.py` (compares subc's
  preprocessor with a reference compiler on the machine's system headers; the headers that must
  match are in `sweep-promised.txt`, the known differences with their reasons in
  `sweep-expected.txt`, and for macOS in `sweep-promised-macos.txt` and
  `sweep-expected-macos.txt`), `measure-layout.py` (measures the layout fixtures with GCC and
  Clang and writes `tests/layout/expected.txt`).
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

`%subc` is the compiler, `%filecheck` is `utils/file-check.py` (run by the runner's Python),
`%s` is the test file, `%S` its directory as an absolute path. Supported directives: `RUN`,
`REQUIRES`, `XFAIL`, `CHECK`, `CHECK-NEXT`, `CHECK-NOT`. Matching is literal except for
`{{regex}}` and `[[@LINE]]` / `[[@LINE+n]]` / `[[@LINE-n]]`.
