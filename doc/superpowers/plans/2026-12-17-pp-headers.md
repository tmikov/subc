# subc's Own Headers and the Default Directories — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** `subc -E file.c` on Linux finds the system's headers and subc's own with no options, and the sweep of the real headers passes with subc running natively, for x86-64 and AArch64.

**Architecture:** Seven headers written for subc live in `lib/include/` and are copied by the build to `lib/subc/include/` next to the build's `src/`, the layout of an installation. The driver finds that resource directory from the path of its executable. A function of the `incsearch` library adds the default directories of a target (the resource directory's `include`, then four directories of the C library under the sysroot) to the system group of an `IncludeSearch`. The driver gains the options that steer this, and `-v`, which prints the search list.

**Tech Stack:** C11 as the project builds it, CMake + Ninja, the unit-test harness in `tests/unit`, the FileCheck tests, the sweep script `utils/sweep-system-headers.py` with its tests in `tests/sweep/`, GCC 13 and Clang 18 as oracles.

**Spec:** `doc/superpowers/specs/2026-12-16-pp-linux-headers-design.md`: "Part 4: the headers", "The sweep", "Testing", "Decisions". The spec wins over this plan; report any disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md` for the C sources of subc: plain C, doc-comments on every function, field and type, private fields end in `_`, allocate with the `xmalloc` family.
- `c99core` and `incsearch` never touch the file system directly, the environment or other process-wide state. `incsearch` reaches files only through its `FileAccess`. Finding the executable is driver code.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang.
- Run `./utils/format.sh` before each commit. No line over 100 columns and no trailing white space, except RUN lines of FileCheck tests.
- Comments and the names of tests describe the code. They do not refer to a plan, a task, a table row, a review, a stage or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- Commit only your task's files with `git add <paths>`. Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- Message texts and output formats are exact; they are in the tables below.
- Every existing test passes without being edited, except the tests a task names.
- The test suite must pass on a host that subc does not describe (macOS) and on a machine without a C library's headers: a test that depends on a target names it with `--target`, and a test never depends on a header of the machine. Tests of the default directories use a constructed sysroot.
- The headers in `lib/include/` are C that every C11 compiler can read: no `#if` on the architecture, no extension except the built-in names the design allows (`__builtin_va_list`, `__builtin_va_start`, `__builtin_va_arg`, `__builtin_va_end`, `__builtin_va_copy`, `__builtin_offsetof`) and the predefined macros of the target.
- No measurable slowdown: the last task checks the existing benchmarks.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
ctest --test-dir cmake-build-debug --output-on-failure
python3 -B utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
```

## Review Focus

- A program that includes the same standard header twice, in both orders with a C library header that asks for single definitions (`#define __need_size_t` / `#include <stddef.h>`): every type is defined once in the output and nothing is missing.
- subc run through a symbolic link, by a relative path, from another working directory, or from a build tree that was moved: its own headers are found; when they cannot be, the message is "file not found" for the header, never a crash.
- A sysroot or a resource directory that does not exist, is a file, or has a trailing slash: the directories that do not exist are dropped silently, as every other missing directory.
- `-nostdinc`, `-nostdlibinc`, `--sysroot`, `-isysroot`, `-resource-dir` and `-isystem` in every order: the order on the command line does not change which directories are searched, only `-isystem`, `-I`, `-iquote` and `-idirafter` keep their own order.
- A header of the machine with the name of one of subc's seven (a C library that ships its own `stddef.h`): subc's is found first.

---

### Task 1: The seven headers

**Files:**
- Create: `lib/include/stddef.h`, `stdarg.h`, `float.h`, `stdbool.h`, `stdalign.h`, `stdnoreturn.h`, `iso646.h`
- Modify: the root `CMakeLists.txt` or `src/CMakeLists.txt` (copy the headers into the build tree; install rules), `tests/CMakeLists.txt` (the compile check)
- Create: `tests/headers/probe.c` (the compile check), FileCheck tests `tests/filecheck/own-stddef.check.c`, `own-stdarg.check.c`, `own-float.check.c`, `own-keywords.check.c`

**Interfaces:**
- Produces: the headers, and their place in the build tree: `${CMAKE_BINARY_DIR}/lib/subc/include/`, which is `../lib/subc/include` relative to the directory of the built `subc`. The copy is part of the default build (a custom target that `subc` depends on, re-run when a header changes). Install rules: the `subc` executable to `bin`, the headers to `lib/subc/include`.
- In this task the driver does not find the directory yet (Task 3). The FileCheck tests reach the headers with `-isystem %S/../../lib/include`.

Each header starts with a one-line comment saying what it is. The texts of `stddef.h` and `stdarg.h` are fixed, because the C library depends on their exact behaviour:

```c
/* stddef.h: common definitions (C11 7.19). */

/* The C library asks for single definitions by defining __need_NAME before the include. Without
   a request everything is defined. */
#if !defined(__need_size_t) && !defined(__need_ptrdiff_t) && !defined(__need_wchar_t) && \
    !defined(__need_NULL) && !defined(__need_wint_t)
#ifndef _STDDEF_H
#define _STDDEF_H
#define __need_size_t
#define __need_ptrdiff_t
#define __need_wchar_t
#define __need_NULL
#define __subc_need_rest
#endif
#endif

#ifdef __need_size_t
#undef __need_size_t
#ifndef _SIZE_T
#define _SIZE_T
typedef __SIZE_TYPE__ size_t;
#endif
#endif

#ifdef __need_ptrdiff_t
#undef __need_ptrdiff_t
#ifndef _PTRDIFF_T
#define _PTRDIFF_T
typedef __PTRDIFF_TYPE__ ptrdiff_t;
#endif
#endif

#ifdef __need_wchar_t
#undef __need_wchar_t
#ifndef _WCHAR_T
#define _WCHAR_T
typedef __WCHAR_TYPE__ wchar_t;
#endif
#endif

/* wint_t is not part of stddef.h; it is defined only on request. */
#ifdef __need_wint_t
#undef __need_wint_t
#ifndef _WINT_T
#define _WINT_T
typedef __WINT_TYPE__ wint_t;
#endif
#endif

#ifdef __need_NULL
#undef __need_NULL
#undef NULL
#define NULL ((void *)0)
#endif

#ifdef __subc_need_rest
#undef __subc_need_rest
typedef struct {
  long long __max_align_ll;
  long double __max_align_ld;
} max_align_t;
#define offsetof(type, member) __builtin_offsetof(type, member)
#endif
```

```c
/* stdarg.h: variable arguments (C11 7.16). */

/* The C library includes this header with __need___va_list defined to get only the type
   __gnuc_va_list, and tests __GNUC_VA_LIST to see that it got it. */
#ifndef __GNUC_VA_LIST
#define __GNUC_VA_LIST
typedef __builtin_va_list __gnuc_va_list;
#endif

#ifdef __need___va_list
#undef __need___va_list
#else
#ifndef _STDARG_H
#define _STDARG_H
#ifndef _VA_LIST_DEFINED
#define _VA_LIST_DEFINED
typedef __gnuc_va_list va_list;
#endif
#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type) __builtin_va_arg(ap, type)
#define va_end(ap) __builtin_va_end(ap)
#define va_copy(dest, src) __builtin_va_copy(dest, src)
#endif
#endif
```

The guard names `_SIZE_T`, `_PTRDIFF_T`, `_WCHAR_T`, `_WINT_T` and `_VA_LIST_DEFINED` are the ones GCC's headers and glibc use for these types, so that a C library header that defines one of the types itself under the same guard does not define it twice.

`float.h` (guard `_FLOAT_H`) defines every macro of C11 5.2.4.2.2, each from the predefined macro of the target:

| Macro | Definition |
|---|---|
| `FLT_ROUNDS` | `1` |
| `FLT_EVAL_METHOD` | `__FLT_EVAL_METHOD__` |
| `FLT_RADIX` | `__FLT_RADIX__` |
| `DECIMAL_DIG` | `__DECIMAL_DIG__` |
| for X in `FLT`, `DBL`, `LDBL`: `X_MANT_DIG`, `X_DIG`, `X_DECIMAL_DIG`, `X_MIN_EXP`, `X_MIN_10_EXP`, `X_MAX_EXP`, `X_MAX_10_EXP`, `X_MAX`, `X_EPSILON`, `X_MIN` | `__X_MANT_DIG__` and so on, the same name between double underscores |
| `X_TRUE_MIN` | `__X_DENORM_MIN__` |
| `X_HAS_SUBNORM` | `__X_HAS_DENORM__` |

`stdbool.h` (guard `_STDBOOL_H`): `bool` is `_Bool`, `true` is `1`, `false` is `0`, `__bool_true_false_are_defined` is `1`. `stdalign.h` (guard `_STDALIGN_H`): `alignas` is `_Alignas`, `alignof` is `_Alignof`, `__alignas_is_defined` and `__alignof_is_defined` are `1`. `stdnoreturn.h` (guard `_STDNORETURN_H`): `noreturn` is `_Noreturn`. `iso646.h` (guard `_ISO646_H`): `and` `&&`, `and_eq` `&=`, `bitand` `&`, `bitor` `|`, `compl` `~`, `not` `!`, `not_eq` `!=`, `or` `||`, `or_eq` `|=`, `xor` `^`, `xor_eq` `^=`.

- [ ] **Step 1: Write the failing FileCheck tests** (each with `--target=x86_64-linux-gnu`, and where the result depends on the target a second command with `--target=aarch64-linux-gnu`; all with `-isystem %S/../../lib/include`, whole-output brackets):
  - `own-stddef.check.c`: a full include gives, in this order, exactly `typedef long unsigned int size_t;`, `typedef long int ptrdiff_t;`, `typedef int wchar_t;` (AArch64: `unsigned int`), the `max_align_t` struct, and then `NULL` expands to `((void *)0)` and `offsetof(struct s, m)` to `__builtin_offsetof(struct s, m)`; no `wint_t`. Then the request sequences, each as its own command or section, checking the whole output: one request alone (each of the five) defines only that; two requests at once; the same request twice (one definition); a request and then a full include (everything once); a full include and then a request (nothing more, and `NULL` still defined); a full include twice; `__need_wint_t` after a full include adds `wint_t`. After every sequence the request macro is no longer defined (`#ifdef __need_size_t` prints nothing).
  - `own-stdarg.check.c`: a full include gives `typedef __builtin_va_list __gnuc_va_list;`, `typedef __gnuc_va_list va_list;`, and the four macros expand to the built-ins with their arguments; `__need___va_list` alone gives only the first typedef, defines `__GNUC_VA_LIST`, undefines the request and defines neither `va_list` nor `va_start`; request then full, full then request, each definition once. And the sequence glibc's `err.h` uses: `#define __need___va_list` / `#include <stdarg.h>` / `#ifndef __GNUC_VA_LIST` / `# define __gnuc_va_list void *` / `#endif` / `__gnuc_va_list x;` prints `__gnuc_va_list x;`. And glibc's `stdio.h` sequence: after the request, `#ifndef _VA_LIST_DEFINED` / `typedef __gnuc_va_list va_list;` / `#define _VA_LIST_DEFINED` / `#endif`, then a full `#include <stdarg.h>`: `va_list` is defined once.
  - `own-float.check.c`: every macro of the table, one per line, expands to the value of the target: for x86-64 the 41 values from the macro list of the target (`FLT_MAX` is `3.40282347e+38F`, `LDBL_MANT_DIG` is `64`, `DECIMAL_DIG` is `21`, `FLT_EVAL_METHOD` is `0`, `FLT_ROUNDS` is `1`, ...), and for AArch64 the lines that differ (`LDBL_MANT_DIG` `113`, `LDBL_DIG` `33`, `DECIMAL_DIG` `36`, `LDBL_MAX`, `LDBL_MIN`, `LDBL_EPSILON`, `LDBL_TRUE_MIN`, `LDBL_DECIMAL_DIG`). Take each expected value from `subc -E -dM --target=<name>` for the predefined macro it maps to, and write it literally in the test.
  - `own-keywords.check.c`: the macros of `stdbool.h`, `stdalign.h`, `stdnoreturn.h` and `iso646.h`, each expanding as specified; each header included twice defines nothing twice (`-E -dM -undef` of a file that includes all four twice lists each macro once).
- [ ] **Step 2: Run them and see them fail** (file not found).
- [ ] **Step 3: Write the headers and the CMake rules.**
- [ ] **Step 4: The compile check.** `tests/headers/probe.c` includes the seven headers and asserts, with `_Static_assert` and `_Generic`: `sizeof(0)` has type `size_t`; the difference of two `char *` has type `ptrdiff_t`; `L'a'` has type `wchar_t`; `sizeof(max_align_t) == 32` and `_Alignof(max_align_t) == 16`; `offsetof` of the second member of a struct of two `int` is `sizeof(int)`; a function with `...` that uses `va_start`, `va_arg`, `va_copy` and `va_end` compiles; every macro of `float.h` has the type C11 gives it (`_Generic(FLT_MAX, float: 1, default: 0)`, `double` and `long double` for the others, `int` for the integer ones) and **equals the building compiler's own predefined macro of the expected name**: `_Static_assert(FLT_MAX == __FLT_MAX__, "FLT_MAX")`, `_Static_assert(LDBL_TRUE_MIN == __LDBL_DENORM_MIN__, ...)`, `_Static_assert(FLT_HAS_SUBNORM == __FLT_HAS_DENORM__, ...)` and so on for all of them, which catches a macro mapped to the wrong name; `FLT_ROUNDS == 1` is asserted on its own. A comparison of floating constants in `_Static_assert` relies on GCC's and Clang's constant folding, which both do in `-std=c11` mode without `-pedantic-errors`; that is acceptable here, since the test exists only for those two compilers; `bool`, `true`, `false`, `alignas`, `alignof`, `noreturn` and the `iso646.h` spellings compile. It is registered as the ctest test `own_headers_compile`: the building compiler with `-std=c11 -fsyntax-only -nostdinc -isystem <source dir>/lib/include tests/headers/probe.c`, only when `CMAKE_C_COMPILER_ID` is GNU or Clang and the system is Linux on x86-64 or AArch64 (elsewhere the test is not registered). Prove it can fail (change `_SIZE_T`'s type in a scratch copy, or an assertion).
- [ ] **Step 5: Compare with the compilers.** `gcc -E -undef -nostdinc -isystem lib/include` after a file with subc's macros (`subc -E -dM --target=x86_64-linux-gnu` minus the `-undef` lines) on each FileCheck input gives the same tokens as subc. Report it.
- [ ] **Step 6: Run everything, commit** — `lib: subc's own standard headers`.

### Task 2: The default directories

**Files:**
- Create: `src/IncludeDefaults.h`, `src/IncludeDefaults.c` (add to the `incsearch` library in `src/CMakeLists.txt`)
- Test: create `tests/unit/test_include_defaults.c` (registered as usual; it uses `MemFileAccess` and the helpers in `tests/unit/SearchFixture.{h,c}`)

**Interfaces:**
- Consumes: `IncludeSearch_addDir(IncludeSearch *, IncludeDirGroup, StringRef path)`, `Target` (`Target::name`, `Target::os`).
- Produces, in `src/IncludeDefaults.h`:

```c
/// Which of the default directories to add.
typedef enum IncludeDefaultsKind {
  /// subc's own headers and the C library's.
  INCLUDE_DEFAULTS_ALL,
  /// Only subc's own headers.
  INCLUDE_DEFAULTS_OWN,
} IncludeDefaultsKind;

/// Add the default directories for \p target at the end of the system group of \p is. Call it
/// after the directories of the command line have been added and before the first lookup.
///
/// \param is The search (must not be NULL), whose lists are not fixed.
/// \param target The target, or NULL for none: then only subc's own directory is added.
/// \param resourceDir subc's resource directory, whose "include" subdirectory holds its own
///   headers, or an empty string if there is none.
/// \param sysroot The directory in front of the C library's directories; empty for none.
/// \param kind Which directories to add.
void IncludeDefaults_add(
    IncludeSearch *is,
    const Target *target,
    StringRef resourceDir,
    StringRef sysroot,
    IncludeDefaultsKind kind);
```

The directories, in this order, all in `INCLUDE_DIR_SYSTEM`:

1. `<resourceDir>/include` — if `resourceDir` is not empty.
2. `<sysroot>/usr/local/include`
3. `<sysroot>/usr/<target name>/include`
4. `<sysroot>/usr/include/<target name>`
5. `<sysroot>/usr/include`

2 to 5 only for `INCLUDE_DEFAULTS_ALL` and a target whose OS is Linux. Paths are joined with exactly one `/`: a trailing `/` of `resourceDir` or `sysroot` is not doubled, and an empty sysroot gives `/usr/local/include`. The function adds the paths without looking at the file system; directories that do not exist are dropped by `IncludeSearch` as always.

- [ ] **Step 1: Write the failing tests**: for each of the two targets, with `IncludeSearch_getDirCount()`/`IncludeSearch_getDir()` on a `MemFileAccess` that has every directory: the five paths in order, after one `-isystem`-style directory added before the call and before one added to `INCLUDE_DIR_AFTER`; with resource directory `/r` and sysroot `/sr` or `/sr/`: `/r/include`, `/sr/usr/local/include`, `/sr/usr/<name>/include`, `/sr/usr/include/<name>`, `/sr/usr/include` (the sysroot does not apply to the resource directory); with resource directory `/r/` (the same first path); with an empty resource directory (four paths); with `INCLUDE_DEFAULTS_OWN` (one path); with a NULL target (one path, also for `INCLUDE_DEFAULTS_ALL`); with only some directories existing (the others are dropped, the order of the rest is kept); with a default directory that is also given by the command line as `-I` (the duplicate rules of the library decide: write the expected list from those rules and check it against the library's documentation in `src/IncludeSearch.h`); a lookup of `<x.h>` that exists in `/usr/include/<name>` and in `/usr/include` finds the first and reports a system header; a header that exists in the resource directory and in `/usr/include` is found in the resource directory.
- [ ] **Step 2: Run them and see them fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run `ctest`, commit** — `IncludeDefaults: The default directories of a target`.

### Task 3: The driver finds its headers and the system's

**Files:**
- Modify: `src/DriverOptions.h`, `src/DriverOptions.c` (options, help), `src/subc.c` (wiring), a new driver file `src/ResourceDir.h`, `src/ResourceDir.c` (added to the `subc` executable, and compiled into the unit tests too so that its two pure functions are tested: `tests/unit/test_resource_dir.c`, registered as usual), `CLAUDE.md` (the usage line)
- Modify: `utils/sweep-system-headers.py` and `tests/sweep/test_sweep.py` (subc gets `-nostdinc` whenever the directories are given to it explicitly)
- Modify the existing FileCheck tests whose result depends on their constructed tree being everything that is searched (see Step 4)
- Test: FileCheck tests `tests/filecheck/default-dirs.check.c`, `default-dirs-options.check.c`, `own-headers-found.check.c`, `driver-v.check.c`, with a constructed tree `tests/filecheck/Inputs/sysroot/`; `tests/filecheck/driver-options.check.c` (usage and help)

**Interfaces:**
- Consumes: `IncludeDefaults_add()`, the headers in the build tree (Task 1).
- Produces, in `src/ResourceDir.h` (driver code; it may read the process):

```c
/// Find subc's resource directory: "../lib/subc" relative to the directory of the running
/// executable.
/// \param argv0 argv[0] of the process, used if the system cannot tell the path.
/// \param out Receives the directory, or stays empty if the executable cannot be located.
void ResourceDir_find(const char *argv0, StringBuffer *out);

/// The path of the executable named by \p argv0, with every symbolic link, "." and ".."
/// resolved, or nothing if \p argv0 has no '/' or does not name an existing file.
/// \param out Receives the absolute path, or stays empty.
void ResourceDir_resolveArgv0(const char *argv0, StringBuffer *out);

/// The resource directory for an executable at a resolved absolute path: the path without
/// its last two components, followed by "/lib/subc".
/// \param out Receives the directory, or stays empty if \p exePath has fewer than two
///   components.
void ResourceDir_fromExecutable(StringRef exePath, StringBuffer *out);
```

  `ResourceDir_find()` gets a **resolved** absolute path of the executable and hands it to `ResourceDir_fromExecutable()`. On Linux that path is what the link `/proc/self/exe` points to (the kernel resolves it). If that cannot be read, and on other systems, it is `ResourceDir_resolveArgv0(argv0)`, which uses `realpath()`. Removing two components from the text is right only for a resolved path: `/prefix/bin/./subc` or a symbolic link must be resolved first, never stripped as text. For `/prefix/bin/subc` the result is `/prefix/lib/subc`; for `/subc` (an executable in the root directory) there is no result.

Options:

| Option | Effect |
|---|---|
| (none) | `IncludeDefaults_add()` with the target, the resource directory and an empty sysroot, `INCLUDE_DEFAULTS_ALL` |
| `-nostdinc` | no call: none of the default directories |
| `-nostdlibinc` | `INCLUDE_DEFAULTS_OWN`; `-nostdinc` wins over it |
| `--sysroot=<dir>` | the sysroot |
| `-isysroot <dir>`, `-isysroot<dir>` | the sysroot; it wins over `--sysroot` whatever the order |
| `-resource-dir <dir>`, `-resource-dir=<dir>` | the resource directory, instead of the one found |
| `-v` | before the source is read, print the search list to stderr in the form GCC and Clang print: the line `#include "..." search starts here:`, the quote directories each on a line after one space, the line `#include <...> search starts here:`, the other directories in search order each after one space, and `End of search list.` The list is the one after duplicates and missing directories were removed (`IncludeSearch_getDirCount()` and `IncludeSearch_getDir()`). |

An option that needs an argument and has none is a usage error in the wording the other options use.

- [ ] **Step 1a: Write the failing unit tests** in `tests/unit/test_resource_dir.c`: `ResourceDir_fromExecutable()` for `/prefix/bin/subc` (`/prefix/lib/subc`), `/a/b/c/subc` (`/a/b/lib/subc`), `/bin/subc` (`/lib/subc`), `/subc` and the empty path (nothing); `ResourceDir_resolveArgv0()` in a temporary directory made by the test (with the helpers the file-reader tests use for temporary files) that holds `bin/subc` and a symbolic link `link -> bin/subc`: the absolute path with `/./` in it, the path through `bin/../bin/subc`, and the link all give the same resolved path of `bin/subc`; a name without `/` and a path that does not exist give nothing. The test removes what it created.

- [ ] **Step 1: Write the failing FileCheck tests.** The tree `Inputs/sysroot/` has `usr/include/common.h`, `usr/include/both.h`, `usr/include/x86_64-linux-gnu/both.h`, `usr/include/x86_64-linux-gnu/arch.h`, `usr/include/aarch64-linux-gnu/arch.h`, `usr/aarch64-linux-gnu/include/cross.h`, `usr/local/include/local.h`, each declaring one variable named after its place.
  - `default-dirs.check.c`: `--target=x86_64-linux-gnu --sysroot=%S/Inputs/sysroot -E` on a file that includes `<local.h>`, `<arch.h>`, `<both.h>`, `<common.h>`: each is found in the expected directory (the markers name the paths and carry flag 3), `both.h` in the multiarch directory; `<cross.h>` is not found there. With `--target=aarch64-linux-gnu`: `cross.h` and AArch64's `arch.h` are found. Whole output, anchored.
  - `default-dirs-options.check.c`: `-nostdinc` (nothing found, the fatal error names the header); `-nostdlibinc` (a header of the sysroot is not found, `<stddef.h>` is); `-isysroot` in both spellings and against `--sysroot` in both orders; `-isystem` given by the user is searched before the defaults and `-idirafter` after them (`-v` shows the order); a sysroot that does not exist (nothing of it in the `-v` list, no diagnostic); `-resource-dir %S/Inputs/sysroot/res` with a fake `include/stddef.h` there is used instead of subc's.
  - `own-headers-found.check.c`: with no directory option at all and `-nostdlibinc --target=x86_64-linux-gnu`, a file that includes the seven headers preprocesses without error, and `size_t` is defined; the marker of `stddef.h` names a path that ends in `lib/subc/include/stddef.h` and has no `..` in it. This tests the default resource directory of the build tree.
  - `driver-v.check.c`: `-v` with `--target=x86_64-linux-gnu --sysroot=%S/Inputs/sysroot -iquote %S/Inputs/vdirs/q -I %S/Inputs/vdirs/i -isystem %S/Inputs/vdirs/s -idirafter %S/Inputs/vdirs/a` (the four directories exist under `tests/filecheck/Inputs/vdirs/`, each with one file so that git keeps it): the exact block of lines, in order: the `q` path; then the `i` path, the `s` path, subc's own, the three sysroot directories that exist for the target, the `a` path. The paths are matched with `{{.*}}` in front of the part below `Inputs/`.
  - The four detailed tests of the headers (`own-stddef.check.c`, `own-stdarg.check.c`, `own-float.check.c`, `own-keywords.check.c`) switch from `-isystem %S/../../lib/include` to `-nostdlibinc`: from now on they read the copied headers through the default resource directory. Their expectations do not change.
- [ ] **Step 2: Run them and see them fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: The existing tests and the machine's headers.** From now on every run without `-nostdinc` also searches the machine's directories, among them `/usr/local/include`, whose contents nobody controls. Every existing FileCheck test that contains an `#include` or passes a directory option (`-I`, `-iquote`, `-isystem`, `-idirafter`) gets `-nostdinc` in its RUN lines, so that its constructed tree is everything that is searched; their expectations do not change (a test whose expected output would change with `-nostdinc` is a finding: report it). List the files you changed in the report. The default directories are tested only by this task's new tests, which use a constructed sysroot or `-nostdlibinc`.

- [ ] **Step 4b: The sweep script.** In the modes where the directories are given on the command line (`--dir`), subc must not search anything else: pass `-nostdinc` to subc in every such run, as the reference already gets it. Add a case to `tests/sweep/test_sweep.py`: a fake subc that would find a header in a "default" directory unless it is given `-nostdinc`, and a header that is absent from `--dir`: the result is *absent*. Re-run the documented x86-64 sweep: `SWEEP: OK`, same 912, different 2, skipped 160.
- [ ] **Step 5: Try the real thing.** `subc -E` with no option on `#include <stdio.h>` / `int main(void) { printf("%d\n", EOF); }` exits 0; so does `--target=aarch64-linux-gnu` (its headers are in `/usr/aarch64-linux-gnu/include`). Compare the tokens of the first with `gcc -E -undef -nostdinc -std=gnu11` given subc's macros and the directories `subc -v` prints, and report. Then run subc through a symbolic link in `/tmp`, by a relative path, and from another working directory, and from a copy of the build tree's `src/subc` and `lib/` in `/tmp`: `<stddef.h>` is found each time.
- [ ] **Step 6: Run everything, commit** — `driver: The default directories, the resource directory, -nostdinc, --sysroot, -v`.

### Task 4: The native sweep, the measurements and the documentation

**Files:**
- Modify: `utils/sweep-system-headers.py`, `tests/sweep/test_sweep.py` and its fake programs, `utils/sweep-expected.txt`, `utils/sweep-promised.txt` if a promised header moved, `CLAUDE.md` (Commands: the driver's usage line and the sweep entry; Layout: `lib/include/`, `IncludeDefaults`, `ResourceDir.c`), the tracker item of the C11 inventory through `dz` (a log entry: subc reads the Linux system headers as a plain C11 compiler; what is left for the GCC-compatible stage)

**Interfaces:**
- Consumes: `subc -v`, `subc -E -dM`, `--target`.
- The sweep's domain grows to what the design asks for, the headers of the C library and of the kernel under the directories: the default patterns become `*.h` and, recursively, everything under `sys/`, `bits/`, `gnu/`, `net/`, `netinet/`, `arpa/`, `linux/`, `asm/` and `asm-generic/` (`sys/**/*.h` and so on; a new option value syntax is not needed: a pattern with `**` is recursive). Headers of other packages below `/usr/include` in their own subdirectories are not swept. The old, shallow set of eight patterns stays available by giving the eight `--glob` options, and is used for the comparison with the previous part.
- Produces, in the script, a third way to get the directories: `--native`. subc is run as `SUBC <subc args> -E <file>` with nothing else: its own macros and its own directories. The script reads the directories from `SUBC <subc args> -E -v` on an empty file (the block between `#include <...> search starts here:` and `End of search list.`), gives them to the reference as `-isystem` in that order, and scans them (every one, subc's own included) unless `--scan` says otherwise. The macros come from subc as with `--predef-from-subc`, which `--native` implies. `--dir` is not allowed with `--native`.

- [ ] **Step 0: The baseline.** Before changing anything, run the sweep of the previous part with `-v` and keep its per-header results under `/tmp` (x86-64, gcc, `--predef-from-subc`, the documented command with its shallow patterns: same 912, different 2, skipped 160). It is what Step 2 compares with.

- [ ] **Step 1: Extend the script and `tests/sweep/test_sweep.py`** (recursive patterns find a nested header and a shallow pattern does not; a fake subc that answers `-v`; the reference gets exactly those directories in order; subc gets none; `--dir` with `--native` is an argument error; a `-v` output without the block is a failure of the run with the script's ordinary failure line).
- [ ] **Step 2: Run the native sweeps** and report the counts of each:

| # | Target | Reference | Command |
|---|---|---|---|
| 1 | x86-64 | `gcc` | `--native` (subc with no arguments at all) |
| 2 | x86-64 | `clang` | `--native` |
| 3 | AArch64 | `aarch64-linux-gnu-gcc` | `--native --subc-arg=--target=aarch64-linux-gnu` |
| 4 | AArch64 | `clang --target=aarch64-linux-gnu` | the same |

Required: each prints `SWEEP: OK`; every promised header is *same* (the promised list has the seven own headers; `tgmath.h` and `stdatomic.h` are not promised). Two comparisons:

  - **With the baseline of Step 0**, on the same names (run 1 again with the eight shallow `--glob` patterns): for every header whose result changed, find out why and report it. A header that is now *different* because of subc's own headers is a defect of those headers unless the reason is that GCC's header did something only GCC can do.
  - **The new names** that the recursive patterns add: every *different* one is examined. A difference caused by a defect of subc (the preprocessor, the macros, the headers, the directories) is reported under the heading "Defects found by the sweep" with the smallest input, and fixed in this task's commit if it is in this plan's code; if it is in the code of an earlier part (the preprocessor's extensions, the target's macros), report it and do not fix it here: the controller has it fixed where it belongs. A difference that needs GCC compatibility gets a line in `utils/sweep-expected.txt` with its reason. If there are many of one kind (one cause, dozens of headers), list the cause once and the headers under it.

Report, for each of the four runs, the counts (same, different, skipped, absent, crashed) in the form they are to appear in the commit message.

- [ ] **Step 3: Benchmarks.** As in the previous parts: Release builds of the commit before this plan's first commit and of the tip under `/tmp`; `/tmp/ppbench/measure.sh` from inside `/tmp/ppbench` (in a subshell) for both, and the include benchmark trees (`ifndef`, `ifdefined`, `once`): the baseline with `-I <tree>` only (it has no default directories and does not know `-nostdinc`), the tip both with `-nostdinc -I <tree>` and with `-I <tree>` alone, each compared with that baseline. Accept a measurement only if the run exited with status 0. The benchmark inputs include nothing from the system, so the default directories must cost nothing measurable: every count within 0.5% of the baseline. `#pragma once` must cost no more than an include guard (the `once` tree against the `ifndef` tree). Report every count.

- [ ] **Step 3b: The verification script.** `/tmp/dz-audit/verify.sh` (outside the repository) runs the build matrix; add to it, after the FileCheck line, the native x86-64 sweep with gcc when `gcc` and the C library's headers exist, counted as a failure if it does not print `SWEEP: OK`. Say in the report what you added.

- [ ] **Step 4: Documentation** as listed under Files. The sweep entry of CLAUDE.md shows the native form.

- [ ] **Step 5: Run everything, commit** — `utils: The sweep runs subc natively`.
