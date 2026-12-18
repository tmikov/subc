# `#import` and `#pragma mark` — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The preprocessor has `#import`, which reads a file at most once, and treats `#pragma mark` as a comment, on every target, as Clang does.

**Architecture:** `#import` is `#include` with one more rule applied after the embedder's `find`: a file entered before is not entered, and the file is marked "read once" in the table of entered files, the mark `#pragma once` sets. The handler is not told. `#pragma mark` is recognized by the directive after its first token, and the rest of the line is then skipped as text by a new function of the lexer; a `_Pragma("mark ...")` run is consumed where `once` is.

**Tech Stack:** C11 as the project builds it, CMake + Ninja, the unit-test harness in `tests/unit`, the FileCheck tests, GCC 13 and Clang 18 as oracles.

**Spec:** `doc/superpowers/specs/2026-12-17-pp-macos-headers-design.md`: "Part 2: `#import` and `#pragma mark`", "Testing", "Decisions". The spec wins over this plan; report any disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, allocate with the `xmalloc` family.
- `c99core` never touches the file system or process-wide state.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang. The code is also built with Apple clang 21, which no one can run here: initialize every local whose address is passed to a function taking a pointer to const, and name nothing `TARGET_OS_*`.
- The tests also run on macOS: a RUN line of a FileCheck test uses only what BSD and GNU tools share.
- Run `./utils/format.sh` before each commit. No line over 100 columns and no trailing white space, except RUN and CHECK lines of FileCheck tests.
- Comments and the names of tests describe the code. They do not refer to a plan, a task, a table row, a review, a stage or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- Commit only your task's files with `git add <paths>`. Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- Message texts are exact; they are in the tables below.
- Every existing test passes without being edited, except the tests a task names.
- **Clang is the oracle** for what a valid input gives: `clang -std=c11 -E -P` (Clang 18). Where a table says "unlike Clang", it means it. If Clang's result for a valid input contradicts a table, stop and report it.
- No measurable slowdown: Task 3 checks that the existing benchmarks stay within 1% of their instruction counts.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
ctest --test-dir cmake-build-debug --output-on-failure
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
```

Test conventions (see `tests/unit/PPFixture.h`; `tests/unit/test_pp_include.c` and `tests/unit/test_pp_pragma.c` are the working examples to follow):

- `PPFixture_run()` describes the output: tokens separated by spaces, white space dropped, `$` for every `TOK_EOL`, `#pragma[` and `]` around a pragma run.
- `PPFixture_describeDiags()` describes diagnostics as `KIND L:C message`, with KIND one of `error`, `warning`, `note` and `fatal`, separated by ` / `; in an included file `KIND NAME:L:C message`.
- The fixture's include handler logs `F"name"@H` and `F<name>@H` for a `find` from the file with handle H, and `LN` for a load of the file with handle N. The handle of a file is its index in the list plus one; the main file has 0. Two entries with the same `identity` are one file under two names.
- Every row is independent and gets a fresh fixture.
- The columns in the tables are 1-based, as the fixture prints them.

## Review Focus

- **One file reached under two names** (a symbolic link, a second directory, `./a.h` against `a.h`) is one file for `#import`: the test is the identity the handler reports, not the name. Task 1 has the unit row, Task 3 the FileCheck test with a real link.
- **A guarded header that is imported again after its guard macro was undefined** is not read again: the mark of `#import` is stronger than the guard, as for `#pragma once`. Task 1.
- **`#pragma mark` lines as Apple's headers write them:** an apostrophe (`#pragma mark - Don't`), a lone double quote, the start of a comment, a backslash at the end that continues the line, nothing at all after `mark`, and the directive as the last line of a file without a final new-line. None reports anything, and the line after is read normally. Task 2.
- **Names that only start like `mark`** (`#pragma marker`, `#pragma mark2`, `#pragma MARK`, `#pragma M` with `M` defined as `mark`) are ordinary pragmas and are delivered. Task 2.
- **The lines after a consumed directive keep their numbers:** a diagnostic, `__LINE__` and the line markers of `-E` after a `#pragma mark` (also one continued with a backslash) and after an `#import` that did nothing are what they are without it. Tasks 2 and 3.

---

### Task 1: `#import`

**Files:**
- Modify: `src/pp-kw.def` (the identifier `import`), `src/PPDirective.c` (`PP_processDirective()`), `src/PPInternal.h` and `src/PPInclude.c` (`PP_processInclude()`, `PP_enterInclude()`), `src/PP.h` (the file comment)
- Test: `tests/unit/test_pp_include.c`

**Interfaces:**
- Changes, in `src/PPInternal.h`: `PP_processInclude()` and `PP_enterInclude()` learn which of the three directives runs. Replace the `bool next` of `PP_processInclude()` by an enumeration with three values (`#include`, `#include_next`, `#import`), and give `PP_enterInclude()` what it needs to know (that the directive is `#import`); the `flags` passed to the handler's `find` stay what they are (`#import` asks with 0).
- Produces nothing that later tasks consume.

**The rules** (spec, "`#import`"):

- `#import` reads its operand exactly as `#include` does (a header name as written, or a macro-expanded operand), with the same diagnostics, in which the directive is named `import`.
- After `find` has found the file: if the table of entered files (`PP::enteredFiles_`) has an entry for its identity, the file has been entered before in this translation unit: the entry is marked "read once" (the mark of `#pragma once`, `ONCE_MARK` in `src/PPInclude.c`) and nothing else happens. Otherwise the file is entered as by `#include`, and its entry is marked "read once" as soon as it exists, before the first token of the file is read, so that the file can import itself.
- A file that is not found, or cannot be loaded, is the same fatal error as for `#include`.
- Among the arguments of a macro invocation it is the error of `#include` there, with the directive's name. In a skipped group it is ignored.
- There is no `#import_next`: it stays an invalid directive.

- [ ] **Step 1: Write the tests** as rows in `tests/unit/test_pp_include.c`, in the style of its tables (output, diagnostics, log, and the number of loads where the table has it). Files, unless a row says otherwise: `a.h` is `a` and a new-line (handle 1).

| Text | Output | Diagnostics | Log |
|---|---|---|---|
| `#import "a.h"` / `#import "a.h"` / `x` | `a $ x $` | none | `F"a.h"@0 L1 F"a.h"@0` |
| `#import <a.h>` / `x` | `a $ x $` | none | `F<a.h>@0 L1` |
| `#include "a.h"` / `#import "a.h"` / `#include "a.h"` / `x` | `a $ x $` | none | `F"a.h"@0 L1 F"a.h"@0 F"a.h"@0` |
| `#import "a.h"` / `#include "a.h"` / `x` | `a $ x $` | none | `F"a.h"@0 L1 F"a.h"@0` |
| `#include "a.h"` / `#include "a.h"` / `#import "a.h"` / `s` / `#include "a.h"` | `a $ a $ s $` | none | two loads |
| file `g.h`: `#ifndef G` / `#define G` / `g` / `#endif`; text `#import "g.h"` / `#undef G` / `#import "g.h"` / `#include "g.h"` / `x` | `g $ x $` | none | one load |
| `#include "g.h"` / `#import "g.h"` / `#undef G` / `#include "g.h"` / `x` (the entry holds the guard when the import marks it) | `g $ x $` | none | one load |
| `#import "g.h"` / `#undef G` / `#include "g.h"` / `x` (the mark survives the end of the guarded file) | `g $ x $` | none | one load |
| `#include "g.h"` / `#undef G` / `#import "g.h"` / `#include "g.h"` / `x` (the guard is no longer defined when the import marks the entry) | `g $ x $` | none | one load |
| files `a.h` and `b.h` (`b`) with the same identity; text `#import "a.h"` / `#import "b.h"` / `#include "b.h"` / `x` | `a $ x $` | none | one load |
| `#define H "a.h"` / `#import H` / `#import H` / `x` | `a $ x $` | none | one load |
| file `s.h`: `#import "s.h"` / `s`; text `#import "s.h"` / `x` | `s $ x $` | none | `F"s.h"@0 L1 F"s.h"@1` |
| file `s.h`: `#include "s.h"` / `s`; text `#import "s.h"` / `x` (the file is marked before its first line is read, so its own `#include` of itself does nothing) | `s $ x $` | none | `F"s.h"@0 L1 F"s.h"@1` |
| files `self.c` (`v` / `#include "self.h"`) and `self.h` (`#import "self.c"`); text, the same two lines as `self.c`: `v` / `#include "self.h"` (the top-level buffer has no identity: the file of that name is entered once; `self.h`, which is not marked, is read twice, and its second import does nothing) | `v $ v $` | none | `F"self.h"@0 L2 F"self.c"@2 L1 F"self.h"@1 L2 F"self.c"@2` |
| files `p.h` (`#import "q.h"` / `p`) and `q.h` (`#import "p.h"` / `q`); text `#import "p.h"` / `x` | `q $ p $ x $` | none | two loads |
| file `o.h`: `#pragma once` / `o`; text `#import "o.h"` / `#import "o.h"` / `#include "o.h"` / `x` | `o $ x $` | none | one load |
| file `inc.h`: `#import "a.h"` / `i`; text `#include "inc.h"` / `#import "a.h"` / `x` | `a $ i $ x $` | none | the `find` from `inc.h` has its handle; one load of `a.h` |
| `#import "a.h" extra` / `x` | `a $ x $` | `warning 1:15 extra tokens at end of #import directive` | one load |
| `#import` / `x` | `x $` | the error `#include` alone gets (`expected "FILENAME" or <FILENAME>`), at the column this line gives | empty |
| `#import "nosuch.h"` / `x` | empty | `fatal 1:9 'nosuch.h' file not found` | `F"nosuch.h"@0` |
| `#define ID(x) x` / `ID(1` / `#import "a.h"` / `2)` | `1 2 $` | `error 3:2 embedding a #import directive within macro arguments is not supported` / `note 2:1 expansion of macro 'ID' requested here` | empty |
| `#if 0` / `#import "nosuch.h"` / `#import` / `#endif` / `x` | `x $` | none | empty |
| `#import_next "a.h"` / `x` | `x $` | `error 1:2 invalid preprocessing directive` | empty |
| `#import __has_include("a.h")` / `x` | `x $` | `error 1:9 '__has_include' must be used within a preprocessing directive` only | empty |

Also, next to the existing tests of the nesting limit in the same file (the ones around `#include nested too deeply`; extend them or add siblings in their style). The error's text stays `#include nested too deeply` for `#import`, as in Clang:
  - at the deepest level allowed, `#import` of a file that was entered before does nothing and reports no nesting error;
  - at the deepest level allowed, `#import` of a file never entered reports the nesting error and does not record the file as entered: after the nesting has unwound, the same file can be imported, and is read;
  - after the nesting error, a file entered before is still not entered again by `#include` (the existing rule) or by `#import`.

- [ ] **Step 2: Run them and see them fail** (`invalid preprocessing directive`).
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run** `./cmake-build-debug/tests/unit/all_tests pp_include`, then `ctest`: everything passes, the existing rows unedited.
- [ ] **Step 5: Update the file comment of `src/PP.h`:** a paragraph on `#import` next to the one on `#pragma once` (what it does, that the test is the file's identity, that the top-level buffer has none, so a header that imports the main file enters it once).
- [ ] **Step 6: Commit** — `PP: #import`.

### Task 2: `#pragma mark`

**Files:**
- Modify: `src/pp-kw.def` (the identifier `mark`), `src/PPLex.h` and `src/PPLex.c` (a function that skips the rest of a line as text), `src/PPPragma.c` (`PP_processPragmaDirective()`, `executeOnce()` or a sibling of it, `lexDestringized()`), `src/PP.h` (the file comment)
- Test: `tests/unit/test_pp_pragma.c`, `tests/unit/test_pplex.c`

**Interfaces:**
- Produces, in `src/PPLex.h`:

```c
/// Skip the rest of the current line as text, without lexing it: nothing in it is a token, so a
/// quote or the start of a comment means nothing and nothing is reported. A backslash followed
/// by a new-line continues the line, as everywhere (C11 5.1.1.2p1 phase 2). Afterwards plex->tok
/// is the TOK_EOL that ends the line, or TOK_EOF at the end of the buffer, as after
/// PPLex_skipPastEOL().
void PPLex_skipLineAsText(PPLex *plex);
```

**The rules** (spec, "`#pragma mark`"):

- **The directive.** `PP_processPragmaDirective()` reads the first token after `pragma` (white space and comments before it are skipped as today). If it is the identifier `mark`, the rest of the line is skipped with `PPLex_skipLineAsText()`, no run is made, and the function returns false. Everything else is as today: among the arguments of a macro invocation the directive is the existing error, `mark` or not, as in Clang; in a skipped group it is ignored like every directive.
- **The operator.** A run made by `_Pragma` whose first token is the identifier `mark` is consumed where a run that starts with `once` is executed, and nothing is delivered. Nothing about its text is reported: the "unterminated comment" error of `lexDestringized()` is not given for such a run.
- The name is compared as an identifier, not macro-expanded and case-sensitive.
- The line counts as a directive for the detection of include guards, like every directive (no special case).

- [ ] **Step 1: Write the tests of the lexer** in `tests/unit/test_pplex.c`, in its style: after the first token of a line, `PPLex_skipLineAsText()` leaves `TOK_EOL` and the next `PPLex_next()` gives the first token of the next line, for a rest of line that is: empty; ordinary words; `it's`; `"open`; `/* open`; `// c`; ends in a backslash (the next physical line is skipped too, and the line count is right: the token after it has the line number it has in the file); ends in backslash, carriage return, new-line; and for a last line without a new-line (`TOK_EOF`). No diagnostics in any of them.
- [ ] **Step 2: Write the tests of the pragma** as rows in `tests/unit/test_pp_pragma.c`:

| Text | Output | Diagnostics |
|---|---|---|
| `#pragma mark foo` / `x` | `x $` | none |
| `#pragma mark` / `x` | `x $` | none |
| `#pragma mark - it's "unterminated` / `x` | `x $` | none |
| `#pragma mark /* x` / `int d;` | `int d ; $` | none |
| `# pragma /* c */ mark // d` / `x` | `x $` | none |
| `#pragma mark a \` / `b` / `c __LINE__` | `c 3 $` | none |
| `#pragma mark last` (no new-line at the end of the buffer) | empty | none |
| `#pragma mark a` / `#pragma pack(1)` / `#pragma mark b` / `x` | `#pragma[ pack ( 1 ) ] x $` | none |
| `#pragma marker` / `#pragma mark2` / `#pragma MARK x` | `#pragma[ marker ] #pragma[ mark2 ] #pragma[ MARK x ]` | none |
| `#define M mark` / `#pragma M z` | `#pragma[ M z ]` | none |
| `#define mark other` / `#pragma mark it's` / `x` | `x $` | none |
| `a _Pragma("mark x") b` | `a b $` | none |
| `a _Pragma("mark /* open") b _Pragma("mark") c` | `a b c $` | none |
| `a _Pragma("mark \"") b` (the text of the run is `mark "`) | `a b $` | none |
| `_Pragma("marker /* open")` and a new-line | `#pragma[ marker ] $` | `error 1:1 unterminated comment` |
| `#if 0` / `#pragma mark it's /*` / `#endif` / `x` | `x $` | none |
| `#define ID(x) x` / `ID(1` / `#pragma mark x` / `2)` | `1 2 $` | `error 3:2 embedding a #pragma directive within macro arguments is not supported` / `note 2:1 expansion of macro 'ID' requested here` |
| `#pragma mark x` / `#error here` | empty | `error 2:2 here` |
| `#pragma mark a \` / `b` / `#error here` | empty | `error 3:2 here` |

Also as rows of its included-file table: a header whose last line is `#pragma mark end` without a final new-line, then `m` in the main file: `m $`. And the three cases that the file already has for a delivered pragma next to an include guard (before the guard's `#ifndef`, inside the guarded group, after its `#endif`), repeated with `#pragma mark`: the header included twice is loaded twice, once and twice, as for any directive there, and nothing is delivered.

- [ ] **Step 3: Run them and see them fail.**
- [ ] **Step 4: Implement.**
- [ ] **Step 5: Run** the two test files' tests and `ctest`: everything passes, the existing rows unedited.
- [ ] **Step 6: Update the file comment of `src/PP.h`** (the paragraph on pragmas: `mark` is consumed, the directive's line is not lexed, the operator's run is dropped quietly).
- [ ] **Step 7: Commit** — `PP: #pragma mark is a comment`.

### Task 3: The driver, the sweep and the measurements

**Files:**
- Create: `tests/filecheck/import.check.c`, `tests/filecheck/pragma-mark.check.c`, and their inputs under `tests/filecheck/Inputs/import/`

**Interfaces:**
- Consumes: the finished preprocessor of Tasks 1 and 2. No code of the compiler changes.

- [ ] **Step 1: `tests/filecheck/import.check.c`**, with `-E -nostdinc` and the whole-output bracket of the `include-*.check.c` tests. The link is a relative symbolic link kept in the repository, as `tests/filecheck/Inputs/include/once/link.h` is: `tests/filecheck/Inputs/import/link.h` points to `one.h`. Two parts, each with status 0 and nothing on stderr (`CHECK-NOT` for `warning:` and `error:` after each `BEGIN`), and each with the whole output pinned line by line (`CHECK-NEXT`), line markers and blank lines included:
  - A header `Inputs/import/one.h` declares one variable. The test imports it by name, imports it again, includes it, and imports it through the link; then it declares a variable of its own. The header's declaration is printed once, with its markers once, and the test's own declaration follows on the line it has in the source (the marker or the blank lines before it say so).
  - The source given to subc is `Inputs/import/self.c`, which declares one variable and includes `self.h`, which imports `self.c`. The declaration is printed twice and not a third time: the top-level buffer has no identity, so the header's import enters the file once; inside it `self.h` is read again (nothing marks it), and its import of `self.c` then does nothing. A comment in the test says that Clang does not enter the main file there.
- [ ] **Step 2: `tests/filecheck/pragma-mark.check.c`**, `-E`, the whole output pinned line by line: a file with `#pragma mark` lines of each kind of Task 2's first six rows between declarations, a `_Pragma("mark x")` in the middle of a line, and one ordinary `#pragma pack(1)`. The output has the declarations, each on the line the printer gives it (the blank lines or the marker before it are checked, also after the `#pragma mark` line that a backslash continues), and the `#pragma pack(1)` line; no line of it is a `#pragma mark` line (`CHECK-NOT: {{^#pragma mark}}`; the name of the test file itself contains `mark` and is in the first line marker). One declaration is `int line = __LINE__;`, placed after the continued line, and prints the number of its own line. A further RUN line: if an existing pragma test checks that the output of `-E` is accepted by another compiler (look in `tests/filecheck/` for `-fpreprocessed` or `cpp-output`), do the same here; if none does, leave it out.
- [ ] **Step 3: Prove both tests can fail,** and restore (`git diff --stat src/` empty).
- [ ] **Step 4: The sweep.** Build a Release subc under `/tmp` and run the four native sweeps of `CLAUDE.md` (x86-64 with `gcc` and with `clang`; AArch64 with `aarch64-linux-gnu-gcc` and with `clang --target=aarch64-linux-gnu`, both with `--subc-arg=--target=aarch64-linux-gnu`), each with `--promised utils/sweep-promised.txt --expected utils/sweep-expected.txt`. Expected: unchanged, 1211 same / 1 different / 173 skipped for x86-64 and 1180 / 1 / 168 for AArch64, `SWEEP: OK` four times (no Linux header uses either directive). Report the four lines. If a header changes its verdict, do not list it: report it with the smallest input that shows the difference.
- [ ] **Step 5: Benchmarks.** As in the earlier plans: Release builds of the commit before this plan's first commit and of the tip under `/tmp` (a worktree for the baseline, removed afterwards); `/tmp/ppbench/measure.sh <binary>` for both from inside `/tmp/ppbench` (in a subshell), and the include benchmark trees of `/tmp/ppbench/gen-include.py`. Report every instruction count. Required: each within 1% of the baseline.
- [ ] **Step 6: Run everything** (`ctest`, the FileCheck tests) and **commit** — `tests: #import and #pragma mark in the driver`.
