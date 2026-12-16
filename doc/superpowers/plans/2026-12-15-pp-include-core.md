# `#include`, Stage 1, Part 1: the Core — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The preprocessor executes `#include` by asking a handler set by its embedder; diagnostics know the include chain and system headers; a guarded header is not loaded twice.

**Architecture:** A source buffer records where it was included from and whether it is a system header; the source manager prints the chain and drops warnings in system headers. The lexer stays a lexer of one buffer and learns to suspend and resume. The preprocessor keeps the stack of open files and a table of entered files keyed by the identity the handler reports. No file system and no directory appears anywhere in this part: the tests supply a handler that maps names to texts.

**Tech Stack:** C11, CMake + Ninja, the unit-test harness in `tests/unit`.

**Spec:** `doc/superpowers/specs/2026-12-15-pp-include-design.md`. The spec wins over this plan; report any disagreement. This plan is part 1 of 2 ("Order of work" in the spec): the search library, the driver and the FileCheck tests are part 2 and are not touched here.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function and field, private fields end in `_`, allocate with the `xmalloc` family.
- `c99core` never touches the file system for `#include`, never reads the working directory or the environment. Everything it learns about files comes through `PPIncludeHandler`.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang.
- Run `./utils/format.sh` before each commit. No line over 100 columns and no trailing white space.
- Comments describe the code. They do not refer to a plan, a task, a review, a stage or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- Message texts are exact; they are in the spec's diagnostics table and in the tables below.
- **Nothing is added to the path of an ordinary token.** The new checks sit where a line starts, where a directive is dispatched, where an argument list starts and ends, and where a buffer ends. Task 6 measures it.
- Every existing test passes without being edited, except the tests a task names.
- `src/subc.c` does not change in this part.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
/tmp/dz-audit/verify.sh                                      # gcc+clang, Debug+Release, ctest, FileCheck (about 15 min)
cmake --build /tmp/dz-audit/build-san && /tmp/dz-audit/build-san/tests/unit/all_tests <pattern>   # ASan+UBSan
```

## About the expected values

The tables were written from the spec and from runs of GCC 13 and Clang 18 on the same inputs. They have not been run against subc. If a real result differs from a table, do not change the expectation to match: work out from the spec which is right, and report the difference.

- Source column: the lines of a text, separated by ` / `; every text ends with a new-line unless the row says otherwise. The main buffer is named `test.c`.
- Files column: `name=text` for each file the test handler knows; `name#N=text` gives it identity N (otherwise its identity is its handle); `name!=text` marks a system header.
- Output column: as `PPFixture_run()` describes it (a `$` for every `TOK_EOL`).
- Diagnostics: `KIND L:C message` as `PPFixture_describeDiags()` gives them without ranges. A diagnostic in an included file has the fixture's form for a location outside the test buffer; the tables write it as `KIND b.h:L:C message`, and Task 3 extends the fixture to describe it so.
- Log column: what the test handler was asked, in order (defined in Task 3).

## Review Focus

1. A file entered from inside something else in progress: `#include` among macro arguments, in a skipped group, as the last line of a file without a new-line, on a spliced line. Tables I and D.
2. Every way an included file can end: without a new-line, inside a conditional, inside an argument list, right after a function-like macro name, inside a comment. Table I.
3. A header that includes itself, once and twice, guarded and not: the run ends, with one error at most. Rows D19, D20, G19.
4. Guards decided wrongly in either direction: a file treated as guarded that is not would silently lose text. Table G lists each way a file fails to be guarded, and the first group being skipped (G13).
5. Warnings dropped by where the macro invocation was written, not by where the token was spelled: all four combinations in Task 1.
6. The stop after a fatal error from a nested file: no second diagnostic of any kind, and `PP_stop()` and a new buffer still work. Rows I15 to I18.

---

### Task 1: Source buffers know their include location and system mark

**Files:**
- Modify: `src/SourceBuffer.h`, `src/SourceBuffer.c`, `src/SourceMgr.h`, `src/SourceMgr.c`
- Test: `tests/unit/test_sourcebuffer.c`, `tests/unit/test_sourcemgr.c`, `tests/unit/test_diagnostic_render.c`

**Interfaces:**
- Produces:
  - `void SourceBuffer_setIncludeLoc(SourceBuffer *sb, SMLoc includeLoc)`, `SMLoc SourceBuffer_getIncludeLoc(const SourceBuffer *sb)` (NULL if none).
  - `void SourceBuffer_setSystemHeader(SourceBuffer *sb, bool isSystem)`, `bool SourceBuffer_isSystemHeader(const SourceBuffer *sb)`.
  - `SourceBuffer *SourceMgr_getFileBuffer(const SourceMgr *sm, SMLoc loc)`: the buffer of the file that contains the expansion location of `loc` (`SourceMgr_getExpansionLocAndBuffer()`), where a buffer with a base buffer stands for its base. NULL if `loc` is in no buffer.
  - `SMLoc SourceMgr_getIncludeLoc(const SourceMgr *sm, SMLoc loc)`: the include location of that buffer, or NULL.
  - `bool SourceMgr_isInSystemHeader(const SourceMgr *sm, SMLoc loc)`: its system mark; false for NULL and for a location in no buffer.
  - `void SourceMgr_setSystemHeaderWarnings(SourceMgr *sm, bool report)`: default false.

Behaviour:

- Both facts are absent in a new buffer and travel with `SourceBuffer_moveInit()`. An include location is a location in a file's buffer or in a continuation buffer of it, never in an expansion buffer: whoever sets it resolves it first (the preprocessor does, in Task 3).
- The chain is found from the location the diagnostic is delivered at (after `SourceMgr_deliverResolved()` has resolved it). A macro invocation never spans two files, so that location and the expansion location are in the same file.
- `SourceMgr_reportDiagnostic()` drops a warning for which `SourceMgr_isInSystemHeader(primaryLoc)` holds, unless reporting was turned on. It is dropped right after the `WARN_STATE_DISABLED` test: not promoted, not counted, not checked against the limit, and its attached notes are not reported.
- The default rendering prints the include chain before an error, a warning or a fatal error. Let `inc` be `SourceMgr_getIncludeLoc()` of the diagnostic's location. If `inc` differs from the one remembered from the last such diagnostic, remember it, and if it is not NULL print one line per including file, outermost first:

  ```
  In file included from a.c:1:
  In file included from b.h:3:
  ```

  The name and line are the presumed ones of each include location (`SourceBuffer_getLineInfo()`); without `showLineNumbers` the line is `In file included from a.c:`. Plain text, no color. Notes neither print a chain nor change what is remembered. A custom diagnostic handler gets nothing.

- [ ] **Step 1: Write the failing tests.**
  - `test_sourcebuffer.c`: a new buffer has no include location and no mark; set, get; `moveInit` carries both.
  - `test_sourcemgr.c`, with three buffers `a.c`, `b.h` (include location in `a.c`, line 1) and `s.h` (include location in `a.c`, line 2, system):
    - `getFileBuffer`, `getIncludeLoc`, `isInSystemHeader` for a location in each; for a location in a continuation buffer based on `s.h` (`SourceBuffer_setBaseLocation()`); for NULL.
    - For locations in an expansion buffer (build it as the existing expansion tests of this file do): invocation in `a.c`, tokens spelled in `s.h` → not in a system header; invocation in `s.h`, tokens spelled in `a.c` → in a system header.
    - A warning at each of those four kinds of location: delivered or not accordingly; a dropped one leaves `SourceMgr_getWarningCount()` unchanged and its attached note undelivered; with `WARN_STATE_ERROR` it is still dropped and no error is counted; an error and a fatal error in `s.h` are delivered; after `SourceMgr_setSystemHeaderWarnings(sm, true)` the warning is delivered.
  - `test_diagnostic_render.c` (it captures the default rendering): an error in `a.c` prints no chain; an error in `b.h` prints one line; with `c.h` included from `b.h` line 3, two lines in the order above; two errors in a row in `c.h` print the chain once; error in `c.h`, error in `a.c`, error in `c.h` prints it twice; a note in `a.c` between two errors in `c.h` does not make it print again; a `#line 100 "x.c"` before the include location shows `x.c:100`; with `showLineNumbers` off.
- [ ] **Step 2: Run** `./cmake-build-debug/tests/unit/all_tests source` and `... render`: the build fails on the missing functions.
- [ ] **Step 3: Implement.** Document the two facts in the file comment of `SourceBuffer.h` and the chain and the dropping in `SourceMgr.h`.
- [ ] **Step 4: Run** the same tests, then the whole `all_tests`: all pass.
- [ ] **Step 5: Commit** `SourceMgr: Include locations and system headers`.

---

### Task 2: The lexer suspends, resumes, and looks one character ahead

**Files:**
- Modify: `src/PPLex.h`, `src/PPLex.c`
- Test: `tests/unit/test_pplex.c` (its four expectations of the old header-name messages change)

**Interfaces:**
- Produces:
  - `typedef struct PPLexPosition { PPLexBuffer buf; PPLexBuffer savedSource; } PPLexPosition;`
  - `void PPLex_suspendBuffer(PPLex *plex, PPLexPosition *pos)`: save the whole position of the active buffer and leave the lexer with no active buffer, as after `PPLex_stopBuffer()`. To be called between two tokens.
  - `void PPLex_resumeBuffer(PPLex *plex, const PPLexPosition *pos)`: no buffer may be active; the next `PPLex_next()` returns the token that would have followed when the position was saved. `plex->tok` is `TOK_INVALID` until then.
  - `void PPLex_skipToEnd(PPLex *plex)`: move to the end of the source buffer (leaving a continuation buffer if one is being lexed): every further `PPLex_next()` returns `TOK_EOF`, with no diagnostic.
  - `static inline char PPLex_peekChar(const PPLex *plex)`: the next unread character of the current buffer, 0 at its end. A spliced line is lexed from its continuation buffer, where the splices are already gone, so the function needs no care for them.
  - `bool PPLex_skipWhitespace(PPLex *plex)`: if white space or a comment starts at the current position (everything `PPLex_next()` would make part of a `TOK_WHITESPACE` token: space, tab, vertical tab, form feed, every carriage return, a NUL that is not the end of the buffer, comments), lex it into `plex->tok` and return true; otherwise leave the position and `plex->tok` unchanged and return false. It never lexes a token of another kind.
- Changes to `PPLex_scanIncludeName()`, messages only, at the places it reports today:

  | Old | New |
  |---|---|
  | `expected < or " after #include` | `expected "FILENAME" or <FILENAME>` |
  | `missing terminating > character` | `expected '>'`, with an attached note at the `<`: `to match this '<'` |
  | `missing terminating " character` | `missing terminating '"' character` |
  | `empty file name in #include` | `empty filename` |

  A quiet lexer reports neither the error nor the note.

- [ ] **Step 1: Write the failing tests** in `test_pplex.c`:
  - Suspend after the `TOK_EOL` of line 1 of `a\nb c\n`, start and lex a second buffer to its end, stop it, resume: the tokens are `b`, white space, `c`, `TOK_EOL`, `TOK_EOF`, with their ranges in the first buffer.
  - The same where line 1 is spliced (`a \\\n x\nb\n`), suspending after its `TOK_EOL`: the next token after resuming is `b`, located in the source buffer.
  - Suspend and resume twice, nested (three buffers).
  - `PPLex_skipToEnd()` in the middle of a line, and in the middle of a spliced line: the next token is `TOK_EOF` at the end of the source buffer, again on the next call, and no diagnostic is captured, also when the skipped text holds an unterminated comment.
  - `PPLex_peekChar()` after lexing `a` in `a<b`, at the end of a buffer, and after lexing `a` in the spliced line `a\\\n<b` (it is `<`).
  - `PPLex_skipWhitespace()`: at `  /* c */ // d` it lexes one white space token up to the line end; at `/**/<x>` the token is the comment and the next character is `<`; at `\v\f<x>` likewise; at `/ x`, `<x>` and at a line end it returns false and the next `PPLex_next()` returns the `/`, the `<` and the `TOK_EOL`; at `\r\n` it lexes the carriage return and leaves the line feed unread; at the end of the buffer it returns false and `plex->tok` is unchanged.
  - The four messages, the note of `expected '>'` (kind, location at the `<`), and that a quiet lexer captures nothing. Update lines 526, 531 and 676 to 679 of `test_pplex.c` to the new texts.
- [ ] **Step 2: Run** `./cmake-build-debug/tests/unit/all_tests pplex`: the build fails.
- [ ] **Step 3: Implement.** `reportAt()` cannot attach a note today: give the `<` case what it needs.
- [ ] **Step 4: Run** `all_tests`: all pass.
- [ ] **Step 5: Commit** `PPLex: Suspend and resume a buffer; Clang's messages for header names`.

---

### Task 3: The handler, entering and leaving a file

**Files:**
- Create: `src/PPInclude.h`, `src/PPInclude.c`, `tests/unit/test_pp_include.c`
- Modify: `src/PP.h`, `src/PP.c`, `src/PPInternal.h`, `src/PPDirective.c` (dispatch), `src/PPExpand.c` (`collectArgs()` only), `src/CMakeLists.txt`, `tests/unit/PPFixture.h`, `tests/unit/PPFixture.c`, `tests/unit/CMakeLists.txt`, `tests/unit/consolidated_tests.c`, `tests/unit/test_pp_macros.c` (line 268 only, see Step 1)

**Interfaces:**
- Consumes: Task 1 (`SourceBuffer_setIncludeLoc`, `SourceBuffer_setSystemHeader`, `SourceBuffer_isSystemHeader`, `SourceMgr_getFileBuffer`), Task 2 (`PPLexPosition`, `PPLex_suspendBuffer`, `PPLex_resumeBuffer`, `PPLex_skipToEnd`, `PPLex_peekChar`, `PPLex_skipWhitespace`).
- Produces, in `src/PPInclude.h` exactly as the spec's "Interface 1" gives them: `PPIncludeForm`, `PPIncludeFile`, `PPIncludeHandler`, `void PP_setIncludeHandler(PP *pp, const PPIncludeHandler *handler)` (the struct is copied; only before the first buffer is started, asserted), `void PP_startFile(PP *pp, SourceBuffer *sb, uintptr_t handle)`. `PP_start(pp, sb)` becomes `PP_startFile(pp, sb, 0)`.
- Produces, for Tasks 4 and 5, in `src/PPInternal.h`:
  - `void PP_processInclude(PP *pp)`: executes `#include`; the current token is the directive name. Called from `PP_processDirective()`.
  - `bool PP_leaveFile(PP *pp)`: at the end of an included file, restore the including file; false if no included file is open.
  - `void PP_enterInclude(PP *pp, StringRef name, PPIncludeForm form, SMLoc loc, SMRange range)`: steps 1 to 7 of the spec's "Entering a file" for a header name already read (Task 3 implements steps 1 and 5 to 7 and the bookkeeping of the table; Tasks 4 and 5 add steps 4, 3 and 2).
- Produces, in the fixture (`PPFixture.h`):
  ```c
  /// A file the test handler knows. Its handle is its index + 1.
  typedef struct PPTestFile {
    const char *name;    ///< The name find() matches, and reports
    const char *text;    ///< The NUL-terminated content; load() returns a copy
    uintptr_t identity;  ///< 0: the handle is the identity
    bool isSystem;
    bool unreadable;     ///< load() fails
    const char *error;   ///< The reason load() gives when unreadable, or NULL
  } PPTestFile;
  /// Set the files and install the test handler. \p files must outlive the fixture's use.
  void PPFixture_setFiles(PPFixture *f, const PPTestFile *files, size_t count);
  ```
  plus a `StringBuffer includeLog` and a `size_t maxLoads` (10,000 unless a test changes it) in the fixture. After `maxLoads` loads, `load` fails with the reason `too many loads`, so a test of runaway inclusion fails instead of running on. The handler appends, separated by single spaces: for `find`, `F"NAME"@H` for the quoted form or `F<NAME>@H` for the angled form, where H is the includer handle in decimal; for `load`, `LN` with the handle N. `find` matches the name exactly, whatever the form and the includer, and fails the test if `flags` is not 0.
- Fixture changes: `PPFixture_describeDiags()` describes a fatal error with the kind `fatal`, and a diagnostic located in a buffer that has an include location as `KIND NAME:L:C message` (presumed name, line, column).

**Reading the operand (this task: the written form only).** With `include` the current token:

1. `PPLex_skipWhitespace()`, then `c = PPLex_peekChar()`. White space of every kind and comments are passed this way, so `#include/**/<N.h>` is a written header name and `N` is not macro-expanded.
2. If `c` is `<` or `"`: `PPLex_scanIncludeName()`. On failure skip the line and return. On success the name is the token's text without its delimiters, the location and range are the token's; then `PP_nextTok()` and `PP_checkEndOfDirective(pp, "include")`, then `PP_enterInclude()`.
3. Otherwise: Task 4. Until then report `expected "FILENAME" or <FILENAME>` at the next token and skip the line.

**The stack of open files.** A vector in `PP` of entries holding, for the including file: its `PPLexPosition`, its `condBase_`, its handle. (Task 5 adds its identity and guard state.) `PP` also holds the current file's handle, and the copy of the handler.

**`PP_enterInclude()`** in this task: `find` with `flags` 0 (none set or false: the fatal error, then stop); intern `file.name` in `st_` at once, before any other call of the handler; `load` (false: the fatal error with the reason, or `cannot open file 'NAME'` alone if the reason is NULL, then stop); make the `SourceBuffer` (the interned name, include location = `SourceMgr_getExpansionLoc(sm, loc)`, which is `loc` itself for a written header name, system mark = `file.isSystem` or the mark of `SourceMgr_getFileBuffer(sm, loc)`), add it to the `SourceMgr`; push the entry; `PPLex_suspendBuffer()`, `PPLex_startBuffer()`; `condBase_ = conds_.size`; `atLineStart_ = true`.

**The end of a buffer.** In `PP_readSource()`, where the lexer returns `TOK_EOF` outside directive mode, and only when a file is open, `stopAtDirective` is false and no argument list is being collected (`PP::collecting_`, below):

- if the line has tokens (`!atLineStart_`): return a `TOK_EOL` with an empty range at the end of the buffer and set `atLineStart_`; the next read comes back here;
- otherwise report the open conditionals as today, call `PP_leaveFile()` (stop the lexer's buffer, pop the entry, resume, restore `condBase_` and the handle) and go on reading.

In every other case `TOK_EOF` is returned as today, so an invocation that looks ahead for `(` or collects arguments sees the end of the input at the end of the file it is in. `collectArgs()` sets `PP::collecting_` (a `const PPMacro *`, NULL when none) and `PP::collectingLoc_` (the macro name's location) on entry and restores the previous values on every return; nothing else is added to the expansion code.

**Stopping** (`PP_stopAtFatal()`, static in `PPInclude.c`): discard all open conditionals without reporting (`conds_` emptied, `condBase_` 0), drop the stack of open files without resuming anything, `PPLex_skipToEnd()` on the buffer being lexed, `atLineStart_ = true`, `lexPending_ = false`. `PP_stop()` drops the stack the same way before stopping the lexer.

Table I. `b.h` is handle 1 unless the row lists other files first.

| # | Files | Source (`test.c`) | Diagnostics | Output | Log |
|---|---|---|---|---|---|
| I1 | `b.h=int b;` | `#include "b.h"` / `x` | | `int b ; $ x $` | `F"b.h"@0 L1` |
| I2 | `b.h=b` | `#include <b.h>` | | `b $` | `F<b.h>@0 L1` |
| I3 | `a.h=#include "b.h" / a`, `b.h=b` | `#include "a.h"` / `x` | | `b $ a $ x $` | `F"a.h"@0 L1 F"b.h"@1 L2` |
| I4 | `b.h=int b` (no new-line) | `#include "b.h"` / `;` | | `int b $ ; $` | |
| I5 | `b.h=` (empty) | `#include "b.h"` / `x` | | `x $` | |
| I6 | `b.h=b` | `#include "b.h"` / `#include "b.h"` | | `b $ b $` | `F"b.h"@0 L1 F"b.h"@0 L1` |
| I7 | `b.h=#if 1 / b` | `#include "b.h"` / `x` | `error b.h:1:2 unterminated conditional directive` | `b $ x $` | |
| I8 | `b.h=#endif` | `#if 1` / `#include "b.h"` / `x` / `#endif` | `error b.h:1:2 #endif without #if` | `x $` | |
| I9 | `b.h=#define F(x) [x] / F` | `#include "b.h"` / `(1)` | | `F $ ( 1 ) $` | |
| I10 | `b.h=#define G(x) [x] / G(1,` | `#include "b.h"` / `2) e` | `error b.h:2:1 unterminated function-like macro invocation / note b.h:1:9 macro 'G' defined here` | ends with `2 ) e $` | |
| I11 | `b.h=__FILE__ __LINE__` | `#include "b.h"` / `__FILE__ __LINE__` | | `"b.h" 1 $ "test.c" 2 $` | |
| I12 | `b.h=#line 10 "z.h" / __FILE__ __LINE__` | `#include "b.h"` / `__LINE__` | | `"z.h" 10 $ 2 $` | |
| I13 | `b.h=#define M 7` | `#include "b.h"` / `M` | | `7 $` | |
| I14 | (no handler set) | `a` / `#include "b.h"` / `b` | `fatal 2:10 'b.h' file not found` | `a $` | |
| I15 | `b.h=b` | `a` / `#include "nope.h"` / `b` / `#error c` | `fatal 2:10 'nope.h' file not found` | `a $` | `F"nope.h"@0` |
| I16 | `u.h` unreadable, error `Permission denied` | `#include <u.h>` / `b` | `fatal 1:10 cannot open file 'u.h': Permission denied` | (empty) | `F<u.h>@0 L1` |
| I17 | `a.h=#if 1 / #include "nope.h" / y` | `#if 1` / `#include "a.h"` / `x` | `fatal a.h:2:10 'nope.h' file not found` | (empty) | |
| I21 | `b.h=b` | `#if 0` / `#include "nope.h"` / `#endif` / `x` | | `x $` | (empty) |
| I22 | `b.h=b` | `#include \` / `"b.h"` / `__LINE__` | | `b $ 3 $` | `F"b.h"@0 L1` |
| I23 | `b.h=/* open` (no new-line) | `#include "b.h"` / `x` | the lexer's unterminated-comment error, in `b.h` | `x $` | |
| I24 | `b.h=b` | `x #include "b.h"` | | `x # include "b.h" $` | (empty) |

For I10 take the part of the output before `2 ) e $` from what the same unterminated invocation gives today at the end of a main buffer.

- [ ] **Step 1: Extend the fixture** (`PPTestFile`, `PPFixture_setFiles()`, the log, `fatal`, `NAME:L:C`) and write `tests/unit/test_pp_include.c` with `int test_pp_include_main(void)`: a row type with files, source, diagnostics, output and log, and Table I. Register the test in the three places `CLAUDE.md` names. An empty log cell that is not marked `(empty)` is not checked. One existing test changes: `tests/unit/test_pp_macros.c:268` uses `#include <x>` as an example of a directive that is not implemented and expects the line after it; replace the `#include <x>` in it with `#pragma x` (still an invalid directive), keeping the expectation.
- [ ] **Step 2: Add the direct tests** (not rows):
  - I16b: `unreadable` with a NULL reason gives `fatal 1:10 cannot open file 'u.h'`.
  - I18: after I15's fatal error, `PP_next()` returns `TOK_EOF` again and again; then `PPFixture_startBuffer()` on a new buffer preprocesses normally. And `PP_stop()` called while two files are open (stop reading after the first token of a nested file), then a new buffer.
  - I19: the tokens of a file with `isSystem` satisfy `SourceMgr_isInSystemHeader()`; so do the tokens of a file that is not marked but is included from it; the tokens of `test.c` and of an unmarked file included from `test.c` do not. A macro redefinition in the system file (`#define A 1` / `#define A 2`) is not reported; the same text in the unmarked file is.
  - I20: `SourceMgr_getIncludeLoc()` of a token of `b.h` is the location of the `"` of the header name in `test.c`; of a token of a file included from `b.h`, the `"` in `b.h`.
  - I25: `PP_startFile(pp, sb, 5)`: the log of `#include "b.h"` is `F"b.h"@5 L1`.
  - I26: the handler's `name` may differ from what was asked: a handler that reports `dir/b.h` for `b.h` gives `__FILE__` `"dir/b.h"`. The handler keeps the name in one array that it overwrites with other text during `load`, and again on every later `find`: the names of the buffers and `__FILE__` are unaffected.
  - I27: 300 `#include "b.h"` lines of an unguarded `b.h` in one buffer: 300 loads, the number of buffers in the `SourceMgr` grows by 300, no assertion (each load returns its own copy).
  - I28: `PP_setIncludeHandler()` after a buffer was started is an assertion (a death test, as the existing ones for `PP_setDateTime()`). `PPFixture_setFiles()` must therefore come before the first buffer: the row runner uses `PPFixture_initUnstarted()`, `PPFixture_setFiles()`, `PPFixture_startBuffer()`.
- [ ] **Step 3: Run** `./cmake-build-debug/tests/unit/all_tests pp_include`: the build fails.
- [ ] **Step 4: Implement** as described above. `#include` in a skipped group stays ignored (nothing to do: `PPCond.c` does not dispatch it). Update the file comment of `PP.h`: `#include` is implemented through the handler; `#pragma` is still not.
- [ ] **Step 5: Run** `all_tests`, then the sanitizer build's `all_tests pp_`: all pass, no leak.
- [ ] **Step 6: Commit** `PP: #include through a handler set by the embedder`.

---

### Task 4: The operand from macro expansion; the nesting limit; `#include` among macro arguments

**Files:**
- Modify: `src/PPInclude.c`, `src/PP.c` (`PP_startFile()` clears `includeLimitHit_`), `src/PPInternal.h` if needed
- Test: `tests/unit/test_pp_include.c`

**Interfaces:**
- Consumes: Task 3 (`PP_enterInclude`, `PP::collecting_`, `PP::collectingLoc_`, the fixture).
- Produces: nothing new for later tasks, except that `PP` records that the nesting error has been reported (`PP::includeLimitHit_`), which Task 5 uses. The flag belongs to one top-level buffer: `PP_startFile()` clears it.

**The expanded form** (step 3 of Task 3's "Reading the operand"): `PP_beginDirectiveTokens()`, then read with `PP_expandNext()` up to the directive's end, skipping white space between tokens:

- The first token is a `TOK_STRING` without a prefix: the name is its text between the quotes, the form is quoted, the location and range are the token's.
- The first token is `<`: the name is the spellings of the following tokens up to the first `>`, with one space wherever white space came before one of them or before the `>` (so `< a.h >` names the file ` a.h `, as in Clang); the form is angled; the location is the `<`'s. No `>` before the end: `expected '>'` at the directive's end with the note `to match this '<'` at the `<`.
- Anything else, or nothing: `expected "FILENAME" or <FILENAME>` at that token, or at the directive's end if there is none.
- An empty name: `empty filename` at the name's location.
- A token after the name: the `WARN_EXTRA_TOKENS` warning `extra tokens at end of #include directive` at it, once.
- Decide after `PP_endDirectiveTokens()`. If it returns false (an expansion error or a malformed token anywhere on the line), the directive is cancelled and nothing more is reported: not the operand's own error, not the extra-tokens warning. Otherwise report the operand's error, or the warning and go on.
- Then `PP_enterInclude()`. The name is built in a `StringBuffer` owned by `PP`.

**Among macro arguments.** At the start of `PP_processInclude()`: if `PP::collecting_` is not NULL, report the error `embedding a #include directive within macro arguments is not supported` at the `include` token with the attached note `expansion of macro 'F' requested here` at `PP::collectingLoc_` (F is the macro's name), skip the line, return. The handler is not called.

**The nesting limit.** In `PP_enterInclude()`, after `find`: if 199 included files are open (200 with the main one), report the error `#include nested too deeply` at the header name, set `includeLimitHit_`, return. (Task 5 adds, before this check: if `includeLimitHit_` and this identity has been entered before, return.)

Table D. `b.h=b` is known in every row unless the row says otherwise.

| # | Source (`test.c`) | Diagnostics | Output | Log |
|---|---|---|---|---|
| D1 | `#define Q "b.h"` / `#include Q` | | `b $` | `F"b.h"@0 L1` |
| D2 | `#define S <b.h>` / `#include S` | | `b $` | `F<b.h>@0 L1` |
| D3 | `#define N b` / `#define A <N.h>` / `#include A` | | `b $` | `F<b.h>@0 L1` |
| D3b | `#define N b` / `#include <N.h>` (file `N.h=n`) | | `n $` | `F<N.h>@0 L1` |
| D4 | `#define SP <a  /  b.h>` / `#include SP` (file `a / b.h=s`) | | `s $` | `F<a / b.h>@0 L1` |
| D4b | `#define SP < a.h >` / `#include SP` (file ` a.h =s`, with the spaces in its name) | | `s $` | `F< a.h >@0 L1` |
| D5 | `#include<b.h>` / `#include"b.h"` | | `b $ b $` | `F<b.h>@0 L1 F"b.h"@0 L1` |
| D6 | `#include /* c */ <b.h>` / `#include/* c */<b.h>` | | `b $ b $` | `F<b.h>@0 L1 F<b.h>@0 L1` |
| D7 | `#include "b.h" x` | `warning 1:16 extra tokens at end of #include directive` | `b $` | |
| D8 | `#define Q "b.h"` / `#include Q x y` | `warning 2:12 extra tokens at end of #include directive` | `b $` | |
| D9 | `#include` | `error 1:9 expected "FILENAME" or <FILENAME>` | (empty) | (empty) |
| D9b | `#include foo` | `error 1:10 expected "FILENAME" or <FILENAME>` | (empty) | (empty) |
| D9c | `#define E` / `#include E` | `error 2:11 expected "FILENAME" or <FILENAME>` | (empty) | (empty) |
| D10 | `#include <b.h` | `error 1:14 expected '>' / note 1:10 to match this '<'` | (empty) | (empty) |
| D10b | `#define U <b.h` / `#include U` | `error 2:11 expected '>' / note 2:10 to match this '<' / note 1:11 expanded from macro 'U'` | (empty) | (empty) |
| D11 | `#include "b.h` | `error 1:14 missing terminating '"' character` | (empty) | (empty) |
| D12 | `#include ""` / `#include <>` | `error 1:10 empty filename / error 2:10 empty filename` | (empty) | (empty) |
| D12b | `#define Z <>` / `#include Z` | `error 2:10 empty filename / note 1:11 expanded from macro 'Z'` | (empty) | (empty) |
| D13 | `#include L"b.h"` | `error 1:10 expected "FILENAME" or <FILENAME>` | (empty) | (empty) |
| D14 | `#include "b.h" "c.h"` | `warning 1:16 extra tokens at end of #include directive` | `b $` | `F"b.h"@0 L1` |
| D15 | `#define Q "b.h" "c.h"` / `#include Q` | `warning 2:10 extra tokens at end of #include directive / note 1:17 expanded from macro 'Q'` | `b $` | `F"b.h"@0 L1` |
| D16 | `#define F(x) x` / `#include F(` | `unterminated function-like macro invocation` and its note, nothing else | (empty) | (empty) |
| D17 | `#define Q "b.h"` / `#include Q '` | the lexer's error for the `'`, nothing else | (empty) | (empty) |
| D18 | `#define F(x) [x]` / `F(1` / `#include "b.h"` / `)` | `error 3:2 embedding a #include directive within macro arguments is not supported / note 2:1 expansion of macro 'F' requested here` | `[ 1 ] $` | (empty) |
| D18b | `#define F(x) [x]` / `#define H "b.h"` / `#include H F(1)` | `warning 3:12 extra tokens at end of #include directive / note 1:14 expanded from macro 'F'` | `b $` | `F"b.h"@0 L1` |
| D22 | `#define Q "nope.h"` / `#include Q` | `fatal 2:10 'nope.h' file not found / note 1:11 expanded from macro 'Q'` | (empty) | `F"nope.h"@0` |
| D23 | `#define N x` / `#include/**/<N.h>` (file `N.h=n`) | | `n $` | `F<N.h>@0 L1` |
| D23b | `#define N x` / `#include`, a vertical tab, a form feed, `<N.h>` (file `N.h=n`) | | `n $` | `F<N.h>@0 L1` |

A diagnostic located in a macro expansion is delivered at the place of the invocation and followed by its "expanded from macro" notes, as everywhere else: the rows above include them. Where a row gives a diagnostic without `L:C`, check its kind and message and that no other diagnostic is present.

- [ ] **Step 1: Add Table D** to `test_pp_include.c`, and the direct tests:
  - D19: `r.h=#include "r.h" / #include "r.h" / x`, `o.h=o`; source `#include "r.h"` / `#include "o.h"`. After Task 5 the result is exactly one `#include nested too deeply` error, 199 `x $`, then `o $`, with 200 loads. In this task, without the rule of Task 5, it ends with `too many loads`: write the test now, leave it out of the run (with a comment saying what enables it), and test the limit here with D20.
  - D20: files `c1.h` … `c200.h`, built in a loop, each `#include "c<N+1>.h"` followed by a line `tN`; `c200.h` is just `t200`. Starting at `c2.h` (199 files nested): no diagnostic, 199 output lines. Starting at `c1.h`: one error `#include nested too deeply`, located in the file that is 199 deep at its header name, and the output has the lines of the 199 files that were entered.
  - D21: the include location of a file entered by `#include Q` (D1) is the location of `Q` in `test.c`, not a location in an expansion buffer; with a third file included from it and an error there, the rendered chain (default rendering into a stream, as `test_diagnostic_render.c` does) is `In file included from test.c:2:` and `In file included from b.h:1:`. The same with the `#include` on a spliced line.
- [ ] **Step 2: Run** `all_tests pp_include`: the new rows fail.
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run** `all_tests` and the sanitizer build's `all_tests pp_`: all pass.
- [ ] **Step 5: Commit** `PP: #include with a macro-expanded operand; the nesting limit`.

---

### Task 5: Include guards and the table of entered files

**Files:**
- Modify: `src/PP.h`, `src/PP.c`, `src/PPInclude.c`, `src/PPCond.c`, `src/PPDirective.c`, `src/PPInternal.h`
- Test: `tests/unit/test_pp_include.c`

**Interfaces:**
- Consumes: Tasks 3 and 4.
- Produces: no new public function. In `PP`: the table of entered files (`UintptrVoidTable`, key: identity; value: the guard macro's `UniqString *`, or a marker value distinct from every name for "entered, no guard"), the current file's identity, and its guard state.

**The state machine**, one state per open file, saved in the stack entry of the including file and restored on return. The main file's state is "not guarded" from the start.

| State | Meaning | Leaves it |
|---|---|---|
| `PP_GUARD_START` | Only white space and comments so far | `#ifndef M`, well formed (a name was read; extra tokens after it only warn) → `PP_GUARD_OPEN` with M. Any other directive, the null directive and a line marker included, or a line that starts with a token → `PP_GUARD_NONE`. |
| `PP_GUARD_OPEN` | Inside the conditional opened by that `#ifndef` | Its `#elif` or `#else` → `PP_GUARD_NONE`. Its `#endif` → `PP_GUARD_CLOSED`. |
| `PP_GUARD_CLOSED` | After that `#endif`, only white space and comments so far | Any directive or a line that starts with a token → `PP_GUARD_NONE`. The end of the file → the file's entry in the table gets M. |
| `PP_GUARD_NONE` | Not guarded | never |

Where the checks go:

- A line that starts with a token: the place in `PP_readSource()` that clears `atLineStart_` for it. One comparison per such line (`state >= PP_GUARD_START`, with `NONE` and `OPEN` ordered below `START` and `CLOSED`).
- Directives: `PP_processDirective()`, once the directive is known.
- "Its" `#elif`, `#else`, `#endif`: the conditional at index `condBase_` of `conds_`. Both places that handle these directives must be covered: `processElse()` for a processed group and `skippedDirective()` for a skipped one. The second is what happens when M is already defined the first time the file is read, and nested conditionals inside a skipped guard must not be mistaken for it.
- The end of the file: where Task 3 leaves a file.

**The table.** `PP_enterInclude()` becomes the spec's seven steps:

1. `find`.
2. If the identity's entry holds a guard macro and `PP_findMacro()` finds it: return.
3. If `includeLimitHit_` (set since the current top-level buffer was started) and the identity has an entry: return.
4. The limit check.
5. `load`.
6. The buffer.
7. Insert the identity's entry if it is new (keep an existing guard macro), push, start.

An identity of 0 or `UINTPTR_MAX` from the handler is a violation of its contract (the table cannot hold either): assert.

Table G. Files: `b.h#1` with the given text; the source is `#include "b.h"` / `#include "b.h"` unless given. "Loads" is the number of `L` entries in the log.

| # | `b.h` | Source | Output | Loads |
|---|---|---|---|---|
| G1 | `#ifndef B_H` / `#define B_H` / `b` / `#endif` | | `b $` | 1 |
| G2 | `/* c */` / (blank) / ` # ifndef B_H // x` / `#define B_H` / `b` / `# endif /* y */` / `// tail` / (blank) | | `b $` | 1 |
| G3 | as G1 | `#include "b.h"` / `#undef B_H` / `#include "b.h"` | `b $ b $` | 2 |
| G4 | `x` / then G1 | | `x $ b $ x $` | 2 |
| G5 | `#define X` / then G1 | | `b $` | 2 |
| G6 | `#` / then G1 | | `b $` | 2 |
| G6b | `# 1 "q.h"` / then G1 | | `b $` | 2 |
| G7 | G1 / then `x` | | `b $ x $ x $` | 2 |
| G8 | G1 / then `#define Y` | | `b $` | 2 |
| G9 | `#ifndef B_H` / `#define B_H` / `b` / `#else` / `c` / `#endif` | | `b $ c $` | 2 |
| G9b | `#ifndef B_H` / `#define B_H` / `b` / `#elif 1` / `c` / `#endif` | | `b $ c $` | 2 |
| G10 | `#ifdef B_H` / `#else` / `#define B_H` / `b` / `#endif` | | `b $` | 2 |
| G10b | `#if !defined(B_H)` / `#define B_H` / `b` / `#endif` | | `b $` | 2 |
| G11 | `#ifndef B_H` / `#define B_H` / `#if 0` / `p` / `#else` / `q` / `#endif` / `#endif` | | `q $` | 1 |
| G12 | `#ifndef B_H` / `b` / `#endif` | | `b $ b $` | 2 |
| G13 | as G1 | `#define B_H` / `#include "b.h"` / `#include "b.h"` | (empty) | 1 |
| G13b | `#ifndef B_H` / `#if 1` / `#else` / `#endif` / `b` / `#endif` | `#define B_H` / `#include "b.h"` / `#include "b.h"` | (empty) | 1 |
| G14 | as G1; also `c.h#1` with the same text | `#include "b.h"` / `#include "c.h"` | `b $` | 1 |
| G15 | as G1; also `d.h#2` with the same text | `#include "b.h"` / `#include "d.h"` | `b $` | 2 |
| G16 | `#ifndef` / `b` / `#endif` | | as today for this text, twice | 2 |
| G17 | `#ifndef B_H x` / `#define B_H` / `b` / `#endif` | | `b $`, one extra-tokens warning | 1 |
| G18 | `#ifndef B_H` / `#define B_H` / `b` | | `b $`, and `unterminated conditional directive` for each of the two loads | 2 |
| G19 | `#ifndef B_H` / `#define B_H` / `#include "b.h"` / `b` / `#endif` | `#include "b.h"` / `#include "b.h"` | `b $` | 2 (the inner include happens before the guard is recorded; the last one is not loaded) |
| G20 | `#ifndef B_H` / `#define B_H` / `#include "e.h"` / `b` / `#endif`; `e.h#3=e` | | `e $ b $` | 2 (one each) |
| G21 | `#ifndef B_H` / `#define B_H` / `b` / `#endif` / `#include "e.h"`; `e.h#3=e` | | `b $ e $ e $` | 4 |

For G16 take the diagnostics and the output of each load from what the same text gives today as a main buffer.

- [ ] **Step 1: Add Table G**, enable D19, and add the direct tests:
  - G23: guard state survives a nested include: `b.h` (guarded) includes `e.h` (unguarded, with tokens) inside its guard; `b.h` is still recorded as guarded (second include of `b.h`: no load).
  - G24: a guarded file whose last line has no new-line (`#endif` at the very end): guarded.
  - G25: D19 as specified in Task 4, and its variant with `r.h` guarded.
  - D24: the nesting flag does not outlive its buffer (the reset in `PP_startFile()` was written in Task 4; this is its test). First buffer: `#include "r2.h"`, then D20's chain started at `c1.h`, which ends in the nesting error; `r2.h` is unguarded and holds one token. Second buffer: `#include "r2.h"` twice: the token comes out twice. Without the reset it would not come out at all.
  - G26: lexical diagnostics around a guard are reported once: G1 followed by `/* open` without a new-line is guarded (1 load) and its unterminated-comment error is reported once; so is the warning of `#endif x`, and of `#ifndef B_H x`. The same three with `#define B_H` before the first include (the guard's group is skipped).
- [ ] **Step 2: Run** `all_tests pp_include`: the new rows fail (2 loads where 1 is expected), and D19 fails with `too many loads`.
- [ ] **Step 3: Implement.** Free the table in `PP_done()`. Update the file comment of `PP.h` with the guard rule.
- [ ] **Step 4: Run** `all_tests` and the sanitizer build's `all_tests`: all pass.
- [ ] **Step 5: Commit** `PP: A guarded header is not loaded again`.

---

### Task 6: Measurement, the full check, the tracker

**Files:**
- Modify: `dz/` through the `dz` tool only

The benchmark inputs are outside the repository, in `/tmp/ppbench` (`macro.c`, `plain.c`, `cond.c`, `assert.c`, `measure.sh`, the generators next to them). If `/tmp` was cleared, recreate them with the generators kept in `/tmp/mdx` or report that they are gone.

- [ ] **Step 1: Baseline.** Build the Release binary at commit `52e1a6b` (the commit before Task 1) into a scratch build directory under `/tmp`, and at `HEAD` into `/tmp/dz-audit/build-gcc-Release`. From inside `/tmp/ppbench` (a subshell with `cd` is right for this one command) run `./measure.sh <binary>` for both, and `perf stat -x, -e instructions:u <binary> -E assert.c` for both.
- [ ] **Step 2: Compare.** Instruction counts at `HEAD` are within 1% of the baseline for every input and mode; the `-E` output of `macro.c` and `plain.c` is byte-identical to `macro.old` and `plain.old`. If a count is beyond 1%, find the cause with `perf` and fix it; the constraint "nothing added to the path of an ordinary token" says where not to have put code.
- [ ] **Step 3: The full check.** `/tmp/dz-audit/verify.sh` prints `VERIFY: ALL OK`; the sanitizer build's whole `all_tests` passes.
- [ ] **Step 4: Tracker.** `dz comment 01a26cc9-5aa5 -m "..."`: the chain is implemented in the source manager and reachable once the driver can include (part 2); do not close it yet. `dz comment 01a25896-9379 -m "..."`: `#include` is implemented in the preprocessor; the driver's `-I` is part 2.
- [ ] **Step 5: Commit** `dz: #include in the preprocessor` with the measured numbers in the task report (not in the commit).
