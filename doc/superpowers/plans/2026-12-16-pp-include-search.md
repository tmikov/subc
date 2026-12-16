# `#include`, Stage 1, Part 2: the Search Library and the Driver — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** `subc` finds included files through directories given on the command line (`-I`, `-iquote`, `-isystem`, `-idirafter`), marks system headers, and prints `-E` line markers with the flags 1, 2 and 3.

**Architecture:** A second static library, `incsearch`, holds the lists of directories and the search rules (`IncludeSearch`) on top of a two-function file-access interface (`FileAccess`), with a host implementation (`HostFileAccess`) and an in-memory one for tests (`MemFileAccess`). `IncludeSearch` implements the `PPIncludeHandler` that the preprocessor already calls. The driver creates the three, fills the lists from its options, and its `-E` printer derives enter and return markers from the include locations that source buffers already record.

**Tech Stack:** C11 as the project builds it (`-std=gnu11`: `CMAKE_C_STANDARD 11` with compiler extensions on), POSIX `stat()`, CMake + Ninja, the unit-test harness in `tests/unit`, the FileCheck tests. POSIX functions are declared by the default feature environment, as for `src/FileReader.c` and `tests/unit/test_file_reader.c`: do not define `_POSIX_C_SOURCE` or any other feature-test macro (on macOS it would hide declarations).

**Spec:** `doc/superpowers/specs/2026-12-15-pp-include-design.md`: "Interface 2: the include-search library", "Interface 3: file access", "The driver", "Testing". The spec wins over this plan; report any disagreement. Part 1 (the core) is commit `7251d3e`.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, allocate with the `xmalloc` family, object-like APIs take caller-provided storage (`Type_init(Type *, ...)`, `Type_done(Type *)`).
- **`c99core` does not change**, except where a task names a file of it. It must not call or include anything of `incsearch`. `incsearch` may use `c99core`.
- Only `HostFileAccess` and the driver touch the file system. `IncludeSearch` reaches files only through its `FileAccess`.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang.
- Run `./utils/format.sh` before each commit. No line over 100 columns and no trailing white space.
- Comments describe the code. They do not refer to a plan, a task, a review, a stage or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- Message texts and output formats are exact; they are in the spec and in the tables below.
- Every existing test passes without being edited, except the tests a task names.
- The `-E` output for input without `#include` does not change by a single byte (the existing FileCheck tests, and `macro.old` / `plain.old` in Task 5, show it).

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
/tmp/dz-audit/verify.sh                                      # gcc+clang, Debug+Release, ctest, FileCheck (about 15 min)
cmake --build /tmp/dz-audit/build-san && /tmp/dz-audit/build-san/tests/unit/all_tests <pattern>   # ASan+UBSan
```

**FileCheck conventions for this plan.** `utils/file-check.py` matches a `CHECK` pattern anywhere in a line, takes all `CHECK` lines of a file for every `%filecheck %s`, and has no check prefixes. Therefore:

- One configuration per test file; a test with several commands uses one RUN line that runs them all in a group and pipes the combined output to one `%filecheck` (as `tests/filecheck/driver-options.check.c` does).
- Where a line must match exactly, anchor it: `{{^}}text{{$}}`; an empty line is `{{^$}}`.
- Where the whole output must match, bracket it: `{ echo BEGIN; %subc ... 2>&1; echo END; } | %filecheck %s`, with `CHECK: {{^}}BEGIN{{$}}` first, `CHECK-NEXT` for every line, and `CHECK-NEXT: {{^}}END{{$}}` last. With `2>&1` a diagnostic would break the sequence, which is how "no diagnostic" is checked.
- An exit status is checked explicitly (`; echo "status=$?"` and a `CHECK` for it), not with `!` alone.
- A test's input files live under `tests/filecheck/Inputs/include/<tree>/` and are named `*.c` and `*.h`, never `*.check.c` (the runner would run them). When the line numbers of the main file appear in output that is matched in full (the marker tests), the main file is a plain `m.c` in the tree and the `.check.c` file holds only the RUN and CHECK lines. A test whose main file is the `.check.c` file itself names its lines with `[[@LINE]]`, `[[@LINE+n]]` or `[[@LINE-n]]`.
- Git does not keep an empty directory: a directory that must exist gets a file `.keep` in it.

## About the expected values

The tables were written from the spec and from runs of GCC 13 and Clang 18 on the same trees. They have not been run against subc. If a real result differs from a table, do not change the expectation to match: work out from the spec which is right, and report the difference.

## Review Focus

1. The search order when the same name exists in several places, for both forms, and the including file's directory at depth. Table S.
2. One path found through two places (two handles, two marks, one identity) and two paths to one file (two handles, one identity). Table H.
3. Duplicate directories: a `-I` directory that is also a system directory must end up a system directory. Table U.
4. `-E` markers stay balanced in every sequence of entering and returning, including a file passed through without tokens, the first token coming from an included file, and the last token coming from one. Table M.
5. The lifetime of everything `IncludeSearch` hands to the preprocessor: names (valid until the next call), loaded memory (a copy of its own per load), the search object outliving the preprocessor.
6. The driver's output for programs without `#include` is unchanged, and the printer does no extra lookup per token.

---

### Task 1: The library `incsearch`, `FileAccess` and `HostFileAccess`

**Files:**
- Create: `src/FileAccess.h`, `src/HostFileAccess.h`, `src/HostFileAccess.c`, `tests/unit/test_host_file_access.c`
- Modify: `src/CMakeLists.txt`, `tests/unit/CMakeLists.txt`, `tests/unit/consolidated_tests.c`

**Interfaces:**
- Produces, in `src/FileAccess.h`, exactly as the spec's "Interface 3" gives them: `FileKind` (`FILE_KIND_REGULAR`, `FILE_KIND_DIRECTORY`, `FILE_KIND_OTHER`), `FileStatus` (`kind`, `device`, `inode`), `FileAccess` (`context`, `status`, `read`).
- Produces, in `src/HostFileAccess.h`:
  ```c
  /// The host's file system as a FileAccess. All fields are private.
  typedef struct HostFileAccess {
    /// The reason of the last failed read, NUL-terminated.
    char error_[128];
  } HostFileAccess;
  void HostFileAccess_init(HostFileAccess *hfa);
  void HostFileAccess_done(HostFileAccess *hfa);
  /// Fill in \p fa so that it uses \p hfa, which must outlive every use of \p fa.
  void HostFileAccess_getFileAccess(HostFileAccess *hfa, FileAccess *fa);
  ```
- Build: a static library `incsearch` in `src/CMakeLists.txt` with `HostFileAccess.c` (Task 2 adds `IncludeSearch.c`), `target_link_libraries(incsearch PUBLIC c99core)`. `subc` and `all_tests` link `incsearch`. `c99core`'s source list does not change.

Behaviour of the host implementation:

- `status`: `stat()` (it follows symbolic links). False if it fails. `kind` from `S_ISREG` / `S_ISDIR`, anything else `FILE_KIND_OTHER`; `device` and `inode` from `st_dev` and `st_ino`.
- `read`: `FileReader_readPath(path, FILE_READER_DEFAULT, content)`. On failure copy `strerror(errno)` into `error_` at once and return it as the reason.
- Relative paths mean what the operating system says at the moment of the call; the file comment says so, and that an embedder that cannot accept this supplies absolute paths or its own `FileAccess`.

- [ ] **Step 1: Write the failing test** `tests/unit/test_host_file_access.c` (`int test_host_file_access_main(void)`, registered in the three places `CLAUDE.md` names). It makes a directory with `mkdtemp()` under `/tmp` and removes everything it made, also when a check fails. `TEST_ASSERT` exits at once, so do not assert in the middle: record the first failed check in a local variable, remove the files and the directory, then assert once on what was recorded:
  - a regular file: `status` true, `FILE_KIND_REGULAR`; `read` returns its bytes followed by a zero byte, and two reads return two different addresses;
  - a directory: `FILE_KIND_DIRECTORY`; `read` of it fails with a reason that is not empty;
  - a path that does not exist: `status` false; `read` fails with the reason `strerror(ENOENT)`;
  - a symbolic link to the regular file: `status` gives the same `device` and `inode` as the file; a second regular file gives a different pair;
  - a FIFO made with `mkfifo()`: `FILE_KIND_OTHER` (do not read it).
- [ ] **Step 2: Build** (`cmake --build cmake-build-debug`): it fails to compile, because the headers do not exist. (Running `all_tests <pattern>` alone proves nothing: it runs the old executable and succeeds when no test matches.)
- [ ] **Step 3: Implement** the two headers, `HostFileAccess.c` and the build changes.
- [ ] **Step 4: Run** `all_tests`, and check the layering: `nm -u cmake-build-debug/src/libc99core.a | grep -c -i "HostFileAccess\|IncludeSearch"` prints 0.
- [ ] **Step 5: Commit** `incsearch: File access, and the host's implementation`.

---

### Task 2: `IncludeSearch` and `MemFileAccess`

**Files:**
- Create: `src/IncludeSearch.h`, `src/IncludeSearch.c`, `tests/unit/MemFileAccess.h`, `tests/unit/MemFileAccess.c`, `tests/unit/test_include_search.c`
- Modify: `src/CMakeLists.txt`, `tests/unit/CMakeLists.txt`, `tests/unit/consolidated_tests.c`

**Interfaces:**
- Consumes: Task 1 (`FileAccess`), and from part 1 `src/PPInclude.h` (`PPIncludeHandler`, `PPIncludeFile`, `PPIncludeForm`, `PP_setIncludeHandler`, `PP_startFile`).
- Produces, in `src/IncludeSearch.h` (`struct IncludeSearch` is defined there for caller-provided storage; all its fields are private):
  ```c
  typedef enum IncludeDirGroup {
    INCLUDE_DIR_QUOTE,  ///< -iquote: only for #include "name"
    INCLUDE_DIR_ANGLED, ///< -I: for both forms
    INCLUDE_DIR_SYSTEM, ///< -isystem: both forms, system headers
    INCLUDE_DIR_AFTER,  ///< -idirafter: both forms, system headers, searched last
  } IncludeDirGroup;

  void IncludeSearch_init(IncludeSearch *is, const FileAccess *fa);   // copies *fa
  void IncludeSearch_done(IncludeSearch *is);
  /// Add a directory at the end of its group: the path is copied. Not after the first lookup.
  void IncludeSearch_addDir(IncludeSearch *is, IncludeDirGroup group, StringRef path);
  /// Make the main file known: the path is copied. \return its handle, for PP_startFile().
  uintptr_t IncludeSearch_addMainFile(IncludeSearch *is, StringRef path);
  /// Fill in the handler for PP_setIncludeHandler(). It refers to \p is.
  void IncludeSearch_getHandler(IncludeSearch *is, PPIncludeHandler *handler);
  /// The number of directories searched, after the duplicates were removed. The first call of
  /// this function, of IncludeSearch_getDir() or of the handler fixes the lists.
  size_t IncludeSearch_getDirCount(IncludeSearch *is);
  /// \return the path of the directory searched at position \p index (0 is searched first).
  StringRef IncludeSearch_getDir(IncludeSearch *is, size_t index, IncludeDirGroup *group);
  ```
- Produces, test-only, in `tests/unit/MemFileAccess.h`:
  ```c
  void MemFileAccess_init(MemFileAccess *mfa);
  void MemFileAccess_done(MemFileAccess *mfa);
  /// Add a regular file; every directory part of \p path becomes a directory.
  void MemFileAccess_addFile(MemFileAccess *mfa, const char *path, const char *text);
  void MemFileAccess_addDir(MemFileAccess *mfa, const char *path);
  /// Make \p path name the same object as the existing \p target (same device and inode).
  void MemFileAccess_addAlias(MemFileAccess *mfa, const char *path, const char *target);
  /// Make reads of \p path fail with \p reason.
  void MemFileAccess_setUnreadable(MemFileAccess *mfa, const char *path, const char *reason);
  void MemFileAccess_getFileAccess(MemFileAccess *mfa, FileAccess *fa);
  ```
  plus public counters `statusCalls` and `readCalls`. Paths are compared as written, without normalization, with one exception: a directory is also found with one `/` after its name (`i/` is the directory `i`), as `stat()` does. A path that is not registered does not exist, also when it would name a registered file after resolving `..`. `read` returns a `BufferZ` that owns a copy of the text of its own on every call and does not refer to the `MemFileAccess` afterwards.

**The search**, as the spec's "Interface 2" states it. In short:

1. The lists are fixed at the first lookup: the quote group, then the angled, system and after groups, each in the order its directories were added. Duplicates are removed in three passes, in this order ("the same directory" is equal `device` and `inode`):
   1. drop every directory whose `status` fails or is not a directory (an empty path is dropped here: its `status` fails);
   2. drop every angled directory that is the same directory as a system or after directory;
   3. within the quote group, and within the angled, system and after groups taken together, drop every directory that is the same as an earlier one.
2. `find(name, form, includer, flags)`; `flags` must be 0 (asserted):
   - a name that starts with `/`: that path, no place;
   - else, for the quoted form and an includer that is not 0: the includer's path up to and including its last `/` (nothing if it has none), followed by the name; no place;
   - else, and if that is not a regular file: each directory from the start of the lists (quoted) or from the first directory that is not a quote directory (angled): the directory, a `/` unless it ends with one, the name.
   A candidate counts only if `status` says `FILE_KIND_REGULAR`.
3. The result: `name` is the candidate path, as built; `isSystem` is true exactly when the place is a system or after directory (a file found with no place is reported as not a system header: the preprocessor adds the mark of the including file); `handle` is the number of the record for (path, place), a new record if there is none; `identity` is the number the library gave to the file's (`device`, `inode`), a new number if it has none. Numbers start at 1.
4. `load`: `read` of the record's path; the reason is passed on.
5. `IncludeSearch_addMainFile()`: a record with no place for the path; its identity from `status`, or a new number if `status` fails.

Table S, the search order. Files in the `MemFileAccess`: `cur/x.h`, `q/x.h`, `i/x.h`, `s/x.h`, `after/x.h` unless the row removes some; main file `cur/o.c`. Directories added: after `after`, system `s`, angled `i`, quote `q`, in this scrambled order.

| # | Present | Lookup (includer) | Found | System |
|---|---|---|---|---|
| S1 | all | `"x.h"` (`cur/o.c`) | `cur/x.h` | no |
| S2 | all but `cur/x.h` | `"x.h"` (`cur/o.c`) | `q/x.h` | no |
| S3 | `i`, `s`, `after` | `"x.h"` (`cur/o.c`) | `i/x.h` | no |
| S4 | `s`, `after` | `"x.h"` (`cur/o.c`) | `s/x.h` | yes |
| S5 | `after` | `"x.h"` (`cur/o.c`) | `after/x.h` | yes |
| S6 | none | `"x.h"` (`cur/o.c`) | not found | |
| S7 | all | `<x.h>` (`cur/o.c`) | `i/x.h` | no |
| S8 | `cur`, `q`, `s`, `after` | `<x.h>` (`cur/o.c`) | `s/x.h` | yes |
| S9 | `cur`, `q`, `after` | `<x.h>` (`cur/o.c`) | `after/x.h` | yes |
| S10 | `cur`, `q` | `<x.h>` (`cur/o.c`) | not found | |
| S11 | all | `"x.h"` (includer 0) | `q/x.h` | no |
| S12 | `i/d/y.h`, `i/d/z.h`, `i/z.h` | `"z.h"` (the handle of `i/d/y.h`, found by `<d/y.h>`) | `i/d/z.h` | no |
| S13 | `m.c` main, `b.h` | `"b.h"` (`m.c`) | `b.h` | no |
| S14 | `/abs/x.h` | `"/abs/x.h"` and `</abs/x.h>` (`cur/o.c`) | `/abs/x.h` | no |
| S15 | all; directory added as `i/` | `<x.h>` | `i/x.h` | no |
| S16 | `i/x.h` is a directory, `s/x.h` a file | `<x.h>` | `s/x.h` | yes |
| S17 | two angled directories `i`, `j`, `x.h` in both | `<x.h>` | `i/x.h` | no |
| S18 | `s/sub/a.h`, `s/sub/b.h` | `"b.h"` (the handle of `s/sub/a.h`, found by `<sub/a.h>`) | `s/sub/b.h` | no (reported; see step 3) |
| S19 | a file registered as `cur/../i/x.h` | `"../i/x.h"` (`cur/o.c`) | `cur/../i/x.h`, as built | no |
| S20 | all | `<x.h/>` (`cur/o.c`) | not found (`i/x.h/` is no regular file) | |

Table U, duplicates. The lists after they are fixed (`IncludeSearch_getDirCount()` / `_getDir()`):

| # | Added, in this order | Lists |
|---|---|---|
| U1 | `-I i`, `-I i` | `i` (angled) |
| U2 | `-I s`, `-isystem s`, `-I i`, `-I i`, `-I nonexist` | `i` (angled), `s` (system) |
| U3 | `-I i`, `-idirafter i` | `i` (after) |
| U4 | `-iquote q`, `-iquote q`, `-I q` | `q` (quote), `q` (angled) |
| U5 | `-I i`, `-I ./i`, where `./i` is an alias of `i` | `i` (angled) |
| U6 | `-I f`, where `f` is a regular file | (empty) |
| U7 | `-isystem s`, `-idirafter s` | `s` (system) |
| U8 | `-I a1`, `-isystem a2`, `-idirafter a3`, three aliases of one directory | `a2` (system) |
| U9 | `-I ""` (an empty path), `-I i` | `i` (angled) |
| U10 | `-iquote i`, `-I i/`, `-I i` | `i` (quote), `i/` (angled) |

For U2 also: `<x.h>` with the file `s/x.h` is found as a system header.

Table H, handles and identities. With `-isystem sys`, and in the `MemFileAccess` the files `m.c` (the main file), `sys/x.h`, `a/x.h`, and `b/x.h` an alias of `a/x.h`:

| # | Lookups | Handles | Identities | Names | System |
|---|---|---|---|---|---|
| H1 | `"sys/x.h"` (`m.c`), then `<x.h>` | different | equal | both `sys/x.h` | no, yes |
| H2 | `<x.h>` twice | equal | equal | `sys/x.h` | yes |
| H3 | `"a/x.h"`, `"b/x.h"` (`m.c`) | different | equal | `a/x.h`, `b/x.h` | no |
| H4 | `"a/x.h"`, `<x.h>` | different | different | | |
| H5 | `IncludeSearch_addMainFile("m.c")`, then `"m.c"` (`m.c`) | equal (the same path with no place) | equal | `m.c` | no |
| H6 | `IncludeSearch_addMainFile("gone.c")` for a path that is not in the `MemFileAccess` | a handle that is not 0; `"x.h"` from it searches the lists | | | |

- [ ] **Step 1: Write `MemFileAccess`** and its own small test inside `test_include_search.c`: kinds, the identity of an alias, the unreadable reason, the counters, a copy per read.
- [ ] **Step 2: Write the failing tests** `tests/unit/test_include_search.c` (`int test_include_search_main(void)`, registered in the three places), calling the handler's `find` and `load` directly: Tables S, U and H, and:
  - L1: `load` twice of one handle: equal texts at different addresses; `load` of an unreadable file fails with the reason given to `MemFileAccess_setUnreadable()`.
  - L2: the `name` of a result stays valid at least until the next call of the handler (read it after the call returns; then call again).
  - L3: `IncludeSearch_addDir()` after a lookup is an assertion (a death test, as the existing ones).
  - L4: integration with the preprocessor: a `PP` (as `tests/unit/PPFixture.c` sets one up) with the handler of an `IncludeSearch` over a `MemFileAccess` holding `m.c`, `b.h` next to it, `sys/s.h` and `sys/t.h`, where `s.h` includes `"t.h"` and both redefine a macro with another value, a guarded `inc/g.h`, and `-I inc -isystem sys`. `m.c` includes `"b.h"`, `<s.h>`, `<g.h>` twice. Check: the output tokens; `__FILE__` in `b.h` is `"b.h"` and in `s.h` is `"sys/s.h"`; no warning from `s.h` or `t.h` and one from the same redefinition placed in `b.h`; `g.h` is read once (`readCalls`). The test sets the objects up itself (not with `PPFixture`, whose `PPFixture_done()` releases everything at once) and releases them in this order: `PP_stop()` and `PP_done()`; `IncludeSearch_done()` and `MemFileAccess_done()`; then a diagnostic is rendered at a location in an included buffer (its name and text must still be there); then `SourceMgr_done()`; then the string tables and the allocator. The sanitizer build shows a leak or a use after release.
- [ ] **Step 3: Build** (`cmake --build cmake-build-debug`): it fails to compile, because `IncludeSearch.h` does not exist.
- [ ] **Step 4: Implement** `IncludeSearch`. Everything it allocates is released in `IncludeSearch_done()`.
- [ ] **Step 5: Run** `all_tests`, the sanitizer build's `all_tests include_search`, and the layering check of Task 1.
- [ ] **Step 6: Commit** `incsearch: The search for included files`.

---

### Task 3: The driver's options, and `%S` in the FileCheck runner

**Files:**
- Modify: `src/subc.c`, `utils/run-filecheck-tests.py`, `utils/file-check.py` only if its `--man` text lists the substitutions, `tests/filecheck/driver-options.check.c` (it matches the whole usage line: update that line and nothing else), `CLAUDE.md` (the `%S` substitution only)
- Create: FileCheck tests `tests/filecheck/include-*.check.c` and their trees under `tests/filecheck/Inputs/include/`

**Interfaces:**
- Consumes: Task 1 (`HostFileAccess`), Task 2 (`IncludeSearch`), and from part 1 `PP_setIncludeHandler()`, `PP_startFile()`, `SourceMgr_setSystemHeaderWarnings()`.
- Produces: the options below; `%S` in RUN lines: the directory of the test file (replaced before `%s`; note that `%subc` is replaced first and contains `%s`).

Options (the help text lists them, and the usage line names `[-I<dir>]...`):

| Option | Meaning |
|---|---|
| `-I<dir>`, `-I <dir>` | add to the angled group |
| `-iquote <dir>`, `-iquote<dir>` | add to the quote group |
| `-isystem <dir>`, `-isystem<dir>` | add to the system group |
| `-idirafter <dir>`, `-idirafter<dir>` | add to the after group |
| `-Wsystem-headers` | report warnings in system headers |

A missing directory argument is `Error: <option> requires an argument` and exit status 1, like `-D`. Directories keep the order of the command line within their group.

Wiring in `processFile()`: a `HostFileAccess` and an `IncludeSearch` live from before `PP_init()` until after `SourceMgr_done()`; `PP_setIncludeHandler()` is called before the first `-D` buffer; the main file is read as today, then `IncludeSearch_addMainFile(sourcePath)` gives the handle for `PP_startFile()`; the `-D` buffers keep `PP_start()`.

The `-E` printer is not changed in this task: it prints a plain marker when the presumed file name changes, as today. Task 4 gives it the flags, so the tests of this task that look at `-E` output check the tokens and do not match marker lines.

FileCheck tests, following the conventions at the top of this plan (the main file is the `.check.c` file itself where line numbers do not matter; trees under `tests/filecheck/Inputs/include/<tree>/`; match directories with `{{.*}}`):

| Test | What it shows |
|---|---|
| `include-basic` | `#include "Inputs/include/basic/b.h"` next to the test, nested once more; tokens of all three files in order; `__FILE__` of the header ends in `Inputs/include/basic/b.h` |
| `include-order-quoted` | tree `order` with `x.h` in `q`, `i`, `s`, `after`: `-idirafter %S/…/after -isystem %S/…/s -I %S/…/i -iquote %S/…/q` and `#include "x.h"` gives `q`'s; a second and third `#include` of names present only in `s` and only in `after` are found |
| `include-order-angled` | the same options, `#include <x.h>` gives `i`'s |
| `include-options-joined` | the joined spellings `-I%S/…`, `-iquote%S/…`, `-isystem%S/…`, `-idirafter%S/…` give the same results |
| `include-relative` | RUN preprocesses `%S/Inputs/include/rel/sub/a.c`, which includes `"y.h"`, which includes `"z.h"`; `z.h` exists in `sub/` and one level up: `sub/`'s is taken |
| `include-chain` | an error in a header nested two deep: `In file included from {{.*}}.check.c:[[@LINE-n]]:` (the main file is the `.check.c` file itself here; the line is given relative to the CHECK line), `In file included from {{.*}}b.h:1:`, then the error; a second error in the same header without the chain |
| `include-system-warnings` | a macro redefinition in a header found through `-isystem`: no warning; the same in a header found through `-I`: a warning; a warning caused by a macro of the system header used in the main file (`#if` of `(0x7fffffffffffffff + 1)`): reported |
| `include-system-inherit` | a system header includes a header from the `-I` directory, which redefines a macro: no warning |
| `include-wsystem-headers` | `-Wsystem-headers`: the warning of `include-system-warnings` in the system header is reported |
| `include-dup-system` | `-I %S/…/s -isystem %S/…/s`: the redefinition in `s/x.h` is not reported |
| `include-missing` | `fatal error: 'nope.h' file not found`, `status=1`, the text after it is not preprocessed (an `#error` after it is not reported), the `-E` output before it is printed |
| `include-dir-not-file` | a directory named `x.h` (holding a `.keep` file) in the first `-I` directory, a file `x.h` in the second: the file is found |
| `include-dotdot` | `#include "../up.h"` from a header in a subdirectory: found, and `__FILE__` there keeps the `..` as written |
| `include-option-errors` | `-I`, `-iquote`, `-isystem`, `-idirafter` as the last argument: one RUN line runs the four commands, each followed by `echo "status=$?"`; the four errors and `status=1` four times, in order |

- [ ] **Step 1: `%S`.** Add it to `utils/run-filecheck-tests.py` and to the list of substitutions in `CLAUDE.md`'s "FileCheck tests" section. Check by hand that a `.check.c` under a subdirectory would get its own directory.
- [ ] **Step 2: Write the trees and the tests.** Run them: they fail (`'…' file not found`, unknown options).
- [ ] **Step 3: Implement** the options and the wiring.
- [ ] **Step 4: Run** the FileCheck tests and `all_tests`; all pass. The tests that existed before pass unedited.
- [ ] **Step 5: Commit** `driver: -I, -iquote, -isystem, -idirafter and -Wsystem-headers`.

---

### Task 4: `-E` line markers with flags

**Files:**
- Modify: `src/subc.c`
- Create: FileCheck tests `tests/filecheck/include-markers-*.check.c`, `tests/filecheck/include-sysroot.check.c`, trees under `tests/filecheck/Inputs/include/`

**Interfaces:**
- Consumes: from part 1 `SourceMgr_getFileBuffer()`, `SourceBuffer_getIncludeLoc()`, `SourceBuffer_isSystemHeader()`, `SourceBuffer_getBaseBuffer()`.

The printer keeps the **output file**: the file buffer that the markers printed so far say the output is in (none before the first marker). A token's **file buffer** is the buffer of the file its expansion location is in. `findOutputLine()` already looks up the buffer of a source token and of an expansion line; it returns the file buffer along with the line (through the base buffer for a continuation buffer) and caches it with the line of an expansion, so no lookup is added for any token.

A **transition** happens only at a token that starts a new output line, in the branch that today ends the current line and prints a marker or new-lines. It is never caused by a white space token, and never by a `#` that today's rule keeps on the current output line (a `#` produced by a macro must not start a line): such a `#` is printed where it is, the output file does not change, and the next token that starts a line makes the transition, if its file buffer still differs from the output file. So a header whose only token is such a `#`, or which holds only white space or an empty macro invocation, gets no markers.

At a transition from the output file L to a token's file buffer F (F differs from L):

1. End the open output line, if any, with `endOutputLine()` as today (it protects a trailing backslash).
2. Print the markers, each on its own line. "The chain of X" is X, the buffer that holds X's include location, and so on up to a buffer without one. Every marker that names a file while the output is in a buffer with the system mark ends with ` 3`.
   - **Nothing printed yet** (L is none) and F has an include location: a plain marker for the root of F's chain, with the presumed line and name of the include location in the root (`# 1 "m.c"` when the `#include` is on line 1; `# 10 "q.c"` after `#line 10 "q.c"`), then enter markers down to F. If F has none: today's behaviour.
   - **Otherwise** find the first buffer A common to the chains of L and F. If there is none, behave as today for a change of file name (no flags).
     - Leaving: for each buffer X from L up to, not including, A, a return marker for the buffer P that includes X. If P is F, it is `# LINE "NAME" 2`, with the presumed line and name of the token about to be printed. Otherwise P is passed through: `# N "NAME" 2`, where N is the presumed line of X's include location plus one and NAME the presumed name there.
     - Entering: for each buffer X below A down to F: `# 1 "NAME" 1` with X's own file name.
3. The output file is now F. The printer's state is that of a fresh output line in F: the current presumed name and line are those of the last marker printed (line 1 of F's own name after an enter marker; the token's line and name after the return marker for F), nothing is printed on the line, no `#` is pending a marker (`needMarker` is consumed), there is no previous token on the line, and pending white space that was collected in another file buffer is dropped (pending white space belongs to a file buffer as well as to a line).
4. Today's logic for a new line, a line jump or a changed presumed name then runs from that state. It may print a further marker: `# 20` when the first token of the file is on line 20 (a line jump prints no name today, and so no flag), or `# 50 "z.h" 3` after a `#line` in a system header.

**At the end of the output** (also when it ends early after a fatal error): first end the open output line as today; then, if the output file has an include location, print return markers up to the root, each `# N "NAME" 2` as for a file passed through.

A marker without a file name (`# N`) gets no flag.

Table M. The main file is `m.c`; `s/` is given by `-isystem`; names are shown without their directories.

| # | Tree | Output (`$` ends a line) |
|---|---|---|
| M1 | `m.c`: `#include "a.h"` / `int m;`; `a.h`: `int a;` | `# 1 "m.c"$# 1 "a.h" 1$int a;$# 2 "m.c" 2$int m;$` |
| M2 | `m.c`: `int m;` / `#include "a.h"`; `a.h`: `int a;` | `# 1 "m.c"$int m;$# 1 "a.h" 1$int a;$# 3 "m.c" 2$` |
| M3 | `m.c`: `#include <e2.h>` / `int b;`; `s/e2.h`: `#ifndef E2` / `#define E2` / `#include "e2b.h"` / `#endif`; `s/e2b.h`: `int e2b;` | `# 1 "m.c"$# 1 "e2.h" 1 3$# 1 "e2b.h" 1 3$int e2b;$# 4 "e2.h" 2 3$# 2 "m.c" 2$int b;$` |
| M4 | `m.c`: `int a;` / `#include "n.h"` / `int c;`; `n.h`: `#define N 1` | `# 1 "m.c"$int a;$$int c;$` |
| M5 | `m.c`: `#include "a.h"` / `#include "b.h"` / `int m;`; `a.h`: `int a;`; `b.h`: `int b;` | `# 1 "m.c"$# 1 "a.h" 1$int a;$# 2 "m.c" 2$# 1 "b.h" 1$int b;$# 3 "m.c" 2$int m;$` |
| M6 | `m.c`: `#include "a.h"` / `int m;`; `a.h`: 19 blank lines, then `int a;` | `# 1 "m.c"$# 1 "a.h" 1$# 20$int a;$# 2 "m.c" 2$int m;$` |
| M7 | `m.c`: `#include <t.h>` / `int m;`; `s/t.h`: 19 blank lines, then `int t;` | `# 1 "m.c"$# 1 "t.h" 1 3$# 20$int t;$# 2 "m.c" 2$int m;$` |
| M8 | `m.c`: `#include "a.h"`; `a.h`: `#include "b.h"`; `b.h`: `int b;` (the output ends in `b.h`) | `# 1 "m.c"$# 1 "a.h" 1$# 1 "b.h" 1$int b;$# 2 "a.h" 2$# 2 "m.c" 2$` |
| M9 | `m.c`: `#include "a.h"` / `X`; `a.h`: `#define X int x;` (a token from a macro defined in a header, used in `m.c`) | `# 2 "m.c"$int x;$` |
| M10 | `m.c`: `#include "a.h"` / `int m;`; `a.h`: `#line 50 "z.h"` / `int a;` | `# 1 "m.c"$# 1 "a.h" 1$# 50 "z.h"$int a;$# 2 "m.c" 2$int m;$` |
| M10b | as M10 with `a.h` in `s/` and `#include <a.h>` | `# 1 "m.c"$# 1 "a.h" 1 3$# 50 "z.h" 3$int a;$# 2 "m.c" 2$int m;$` |
| M11 | `m.c`: `#include "a.h"` / `#include "a.h"`; `a.h`: `int a;` (the same file twice, unguarded) | `# 1 "m.c"$# 1 "a.h" 1$int a;$# 2 "m.c" 2$# 1 "a.h" 1$int a;$# 3 "m.c" 2$` |
| M12 | `m.c`: `#define H #` / `int m;` / `#include "a.h"` / `int n;`; `a.h`: `H` (a header whose only token is a macro-made `#`) | `# 2 "m.c"$int m; #$# 4 "m.c"$int n;$` |
| M13 | `m.c`: `#define H #` / `int m;` / `#include "a.h"`; `a.h`: `H` / `int a;` | `# 2 "m.c"$int m; #$# 1 "a.h" 1$$int a;$# 4 "m.c" 2$` (after the enter marker the output is at line 1 of `a.h`; the token is on line 2, one empty line later) |
| M14 | `m.c`: `#define H #` / `#include "a.h"` / `H` / `int n;`; `a.h`: `int a;` (a `#` on returning to the parent) | `# 2 "m.c"$# 1 "a.h" 1$int a; #$# 4 "m.c" 2$int n;$` (the `#include` is on line 2) |
| M15 | `m.c`: `#define E` / `int m;` / `#include "a.h"` / `int n;`; `a.h`: `  E  ` (white space and an empty macro only) | `# 2 "m.c"$int m;$$int n;$` |
| M16 | `m.c`: `#include "a.h"` / `int m;`; `a.h`: `    int a;` (four spaces first) | `# 1 "m.c"$# 1 "a.h" 1$    int a;$# 2 "m.c" 2$int m;$` |
| M17 | `m.c`: `#include "a.h"` / `int m;`; `a.h`: the text `int a;`, a space and one backslash character, then the end of the file (a stray backslash last, no new-line) | `# 1 "m.c"$# 1 "a.h" 1$int a; B $# 2 "m.c" 2$int m;$` where B stands for the one backslash: a space follows it, as `endOutputLine()` adds today. No diagnostic: `-E` does not report a stray backslash. |
| M18 | `m.c`: `#include "a.h"` / `int m;`; `a.h`: `int a;` / `#include "nope.h"` (a fatal error inside a header) | `# 1 "m.c"$# 1 "a.h" 1$int a;$# 2 "m.c" 2$` on stdout, the fatal error with its chain on stderr, exit status 1 |

In M2, M8 and M11 the last marker is the return at the end of the output. In M5 and M11 the return marker to `m.c` before the next file is one for a file passed through (line of the first include plus one). In M4 and M9 no marker is printed for `n.h` and `a.h`, which contribute no tokens of their own; M9's first marker is today's marker for a first token on line 2. In M12 to M14 the `#` stays on the line before it, as today, and the transition waits for the next token that starts a line; M12 to M18 were derived from the rules above and from reading `preprocess()`; where the existing code prints a detail differently (the exact form of the marker after a kept `#`, the space before it), the existing behaviour for the same tokens in a single file decides, and the report says what differed.

**The constructed system tree** `tests/filecheck/Inputs/include/sysroot/include/`: an imitation of a C library's headers, written for this test and using only what subc and C11 provide (no platform macros, no extensions): `stddef.h`, `stdint.h`, `stdio.h`, `assert.h`, `bits/types.h`, `bits/config.h`. It must contain: guards on every header but `assert.h`; headers that include each other (`stdio.h` includes `stddef.h` and `bits/types.h`; `stdint.h` includes `bits/types.h`; `bits/types.h` includes `bits/config.h`); `assert.h` meant to be included repeatedly (it undefines and redefines `assert` according to `NDEBUG`); object-like and function-like macros used by the test program; a macro redefinition with another value and extra tokens after an `#endif` (two warnings that must stay silent); a `#line`-free layout so that line numbers can be checked. The test `include-sysroot.check.c` includes all of it through `-isystem`, including `stdio.h` twice and `assert.h` twice with `NDEBUG` defined in between, uses the macros, and checks the whole `-E` output between `BEGIN` and `END` with anchored `CHECK-NEXT` lines and `2>&1`, so that any diagnostic fails the test.

- [ ] **Step 1: Write the marker tests**: one FileCheck test per row of Table M (the tree of row Mn under `Inputs/include/markers/mN/`, with a literal `m.c`; the `.check.c` file holds the RUN and CHECK lines), each checking the whole output between `BEGIN` and `END` with anchored lines, as the conventions at the top say. Run: they fail on the missing flags.
- [ ] **Step 2: Implement** the printer changes.
- [ ] **Step 3: Write the system tree and `include-sysroot.check.c`.** Before fixing the expected output, compare subc's token stream with Clang's for the same tree: `clang -E -P -undef -nostdinc -isystem <tree> test.c` against `subc -E -isystem <tree> test.c` with the marker lines removed, both split into tokens by white space after putting a space around every punctuator (a throwaway script under `/tmp`); they must agree, and the task report says so.
- [ ] **Step 4: Run** the FileCheck tests and `all_tests`. Every FileCheck test that existed before this plan passes unedited: for input without `#include` the output is the same byte for byte.
- [ ] **Step 5: Commit** `driver: Line markers of -E say when a file is entered and left`.

---

### Task 5: Benchmark, the full check, documentation, the tracker

**Files:**
- Modify: `CLAUDE.md`, `dz/` through the `dz` tool only

- [ ] **Step 1: `CLAUDE.md`.** The driver line of "Commands" (`[-I<dir>] [-iquote <dir>] [-isystem <dir>] [-idirafter <dir>] [-Wsystem-headers]`); "Layout": `src/` builds two libraries, `c99core` and `incsearch` (the search for included files: `IncludeSearch`, `FileAccess`, `HostFileAccess`), and `c99core` must not use `incsearch`; `tests/unit/` has `MemFileAccess`; "FileCheck tests": `%S`, and trees of input files live under `tests/filecheck/Inputs/`. The intro sentence that says only "part of the preprocessor" exists stays true.
- [ ] **Step 2: The include benchmark.** A generator `/tmp/ppbench/gen-include.py` (outside the repository, next to the other generators) that writes a tree of 2,000 guarded headers, each 20 lines of declarations and macros: 100 base headers that include nothing, and 1,900 headers that each include 5 of the base headers (so the nesting is 2 deep and most includes hit a header already read), and a main file that includes all 2,000; a second tree identical except that every guard is written `#if !defined(H)` / `#define H`, which subc does not recognize. Check first that both trees preprocess without a diagnostic. Measure `-E` on both with subc (gcc Release), and with `gcc -E` and `clang -E` on the first: best wall time of 7 and user instructions. Report the numbers; there is no pass mark, but subc on the first tree more than twice Clang's instructions needs an explanation in the report.
- [ ] **Step 3: The existing benchmarks.** As in part 1: baseline at commit `7251d3e` built into a scratch directory under `/tmp`, `HEAD` in `/tmp/dz-audit/build-gcc-Release`; `perf stat -x, -e instructions:u` for `-E` and `-c` of `macro.c`, `plain.c`, `cond.c`, `assert.c` from inside `/tmp/ppbench` (a subshell with `cd` is right for this one command). `-c` within 0.5% (the core did not change), `-E` within 1%; `-E` of `macro.c` and `plain.c` byte-identical to `macro.old` and `plain.old`.
- [ ] **Step 4: The full check.** `/tmp/dz-audit/verify.sh` prints `VERIFY: ALL OK`; the sanitizer build's whole `all_tests` passes; run the FileCheck tests against the sanitizer build's `subc` too if that build has one.
- [ ] **Step 5: Tracker.** `dz close 01a26cc9-5aa5 --as fixed -m "..."` (the chain is printed for included files; name the test). `dz comment 01a25896-9379 -m "..."`: `#include` with `-I`, `-iquote`, `-isystem`, `-idirafter` is done; what remains of the inventory's preprocessor items.
- [ ] **Step 6: Commit** `doc: The include-search library and the driver's include options`.
