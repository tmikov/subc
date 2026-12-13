# Diagnostics in Macro Expansions Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A diagnostic at a token from a macro expansion is reported in the code the user wrote, followed by `expanded from macro 'X'` notes that lead into the definitions.

**Architecture:** `PP` writes the result of every macro expansion as a line of text in a `<macro expansion>` buffer owned by `SourceMgr`, and the tokens' ranges point into it. The buffer records, per line, the macro and its invocation, and per run of tokens where they came from. `SourceMgr` resolves any such location and adds the notes when it reports a diagnostic, so nothing above the preprocessor changes.

**Tech Stack:** C11, CMake + Ninja, the project's own unit-test harness (`tests/unit`, `all_tests`) and FileCheck tests (`tests/filecheck`).

**Spec:** `doc/superpowers/specs/2026-12-12-macro-expansion-diagnostics-design.md`. Read it before any task: this plan gives names, files and tests, and the spec gives the rules. Where the two disagree, the spec wins; report the disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function and field, private fields end in `_`, allocate with `xmalloc`/`xcalloc`/`xrealloc`, no state outside `SourceMgr` and `PP`.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang.
- Keep source files under about 1000 lines.
- Run `./utils/format.sh` before each commit.
- Do not modify `external/` or the generated files listed in `CLAUDE.md`.
- A new test file is registered in three places: the source list and an `add_test` line in `tests/unit/CMakeLists.txt`, and the table in `tests/unit/consolidated_tests.c`.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- The `-E` output of every existing test stays byte-identical.

Commands:

```bash
cmake --build cmake-build-debug                              # build
./cmake-build-debug/tests/unit/all_tests <pattern>           # one unit suite, e.g. sourcemgr
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
/tmp/dz-audit/verify.sh                                      # gcc+clang, Debug+Release, ctest, FileCheck (about 15 min)
cmake --build /tmp/dz-audit/build-san && /tmp/dz-audit/build-san/tests/unit/all_tests <pattern>   # ASan+UBSan
```

## Review Focus

Inputs the spec implies and that are most likely to bite. Each has a test in the task named.

1. A location one past the end of a token (an unterminated literal, later "expected ';'") must resolve to the end of that token's spelling, not to the next token. Task 4, `checkLocs()` checks it for every output token.
2. White space in a definition wider than the text between two arguments in the source (`#define F(x,y) x                y`) must not produce an address outside the source buffer. Task 4, case 9, and the sanitizer run.
3. A diagnostic reported after the preprocessor is gone must still resolve. Task 4, `test_location_after_done`.
4. A handler must never receive a location in an expansion buffer, including the `diagnostic limit reached` note. Task 3, `testLimitNoteInExpansion`.
5. A deep chain of macros must not recurse in C or print without bound. Task 3, `testBacktraceLimit` (and the walk uses a vector, not recursion).

## File Structure

| File | Responsibility |
|---|---|
| `src/SourceBuffer.h/.c` | The expansion data of a buffer: writing it and looking a location up in it (Task 1) |
| `src/SourceMgrExpansion.c` (new) | The resolution functions, and resolving and annotating a diagnostic (Tasks 2, 3) |
| `src/SourceMgrInternal.h` (new) | Declarations shared by `SourceMgr.c` and `SourceMgrExpansion.c` (Task 3) |
| `src/SourceMgr.h/.c` | Public declarations; `SourceMgr_reportDiagnostic()` calls into the new file (Tasks 2, 3) |
| `src/PPBuffers.c` (new) | The buffers the preprocessor writes: scratch texts and expansion lines (Task 4) |
| `src/PP.h`, `PPInternal.h`, `PP.c`, `PPExpand.c`, `PPLex.h`, `PPLex.c` | Use the above; `Token::macroInvocation` goes away (Tasks 4, 5) |
| `src/subc.c` | `-E` and `--debug` use the expansion location (Task 4) |
| `tests/unit/test_sourcebuffer.c` | Task 1 tests |
| `tests/unit/test_expansion_loc.c` (new) | Tasks 2 and 3 tests on hand-built expansion buffers |
| `tests/unit/test_diagnostic_render.c` | Task 3 rendering test |
| `tests/unit/test_pp_locations.c` (new) | Tasks 4 and 5 tests through the real preprocessor |
| `tests/filecheck/macro-diag-*.check.c` (new), `error-in-expansion.check.c` | Rendered output (Tasks 4, 5) |

---

### Task 1: Expansion data in SourceBuffer

**Files:**
- Modify: `src/SourceBuffer.h`, `src/SourceBuffer.c`
- Test: `tests/unit/test_sourcebuffer.c`

**Interfaces:**
- Consumes: nothing new.
- Produces (in `SourceBuffer.h`):

```c
/// The largest size of an expansion buffer and of an origin entry's length, so that offsets
/// and lengths fit in 32 bits.
#define SOURCEBUFFER_MAX_EXPANSION_SIZE ((size_t)INT32_MAX)

/// What SourceBuffer_getExpansionInfo() reports about a location in an expansion.
typedef struct SourceExpansionInfo {
  UniqString *macroName; ///< The macro whose expansion contains the location (borrowed)
  SMLoc invocationLoc;   ///< The start of the macro name token of the invocation
  SMLoc originLoc;       ///< The origin of the queried location (spec: "What the buffer records")
  bool isArgument;       ///< Whether the location is in an argument token
} SourceExpansionInfo;

void SourceBuffer_enableExpansions(SourceBuffer *sb);
static inline bool SourceBuffer_hasExpansions(const SourceBuffer *sb);
void SourceBuffer_addExpansion(SourceBuffer *sb, UniqString *macroName, SMLoc invocationLoc);
void SourceBuffer_addOriginEntry(SourceBuffer *sb, SMLoc start, size_t length, SMLoc origin, bool isArgument);
void SourceBuffer_setLastOriginLength(SourceBuffer *sb, size_t length);
bool SourceBuffer_getExpansionInfo(const SourceBuffer *sb, SMLoc loc, SourceExpansionInfo *info);
```

Semantics the signatures do not show:
- `enableExpansions`: asserts the buffer is at most `SOURCEBUFFER_MAX_EXPANSION_SIZE` bytes and has no expansion data yet.
- `addExpansion`: describes physical line number N, where N is the number of expansions added so far; asserts N is less than the line count. (The preprocessor calls it for the last physical line, the one it is about to write.)
- `addOriginEntry`: `start` is in the line of the last added expansion and after the start of the previous entry (asserted); `length` at most `SOURCEBUFFER_MAX_EXPANSION_SIZE`.
- `getExpansionInfo`: false if the buffer has no expansion data, `loc` is NULL or outside the buffer, or its physical line has no expansion. Otherwise it applies the mapping of the spec: the last entry whose start is not after `loc`, `k = loc - start` limited to the length, `originLoc = origin + k`, computed on `uintptr_t`.
- The data is a pointer in `SourceBuffer` (`expansions_`, NULL for every other buffer) to a heap block holding two `VarSizeVector`s: per-line records, and 16-byte origin entries (`uint32_t` start offset, `uint32_t` length and flag, `SMLoc` origin). `SourceBuffer_moveInit()` moves the pointer and clears the source's; `SourceBuffer_done()` frees it and may be called again.

- [ ] **Step 1: Write the failing tests** in `tests/unit/test_sourcebuffer.c`, called from `test_sourcebuffer_main`.

`testExpansionData`: a buffer viewing `char text[] = "ab cd\nx z\n    ";` (lines found by scanning: 3 lines, the last one unused), an origin `const char src[] = "0123456789";`, two interned names `M` and `N`, two arbitrary invocation locations `inv0 = src + 9`, `inv1 = src + 8`. Build:

```c
SourceBuffer_enableExpansions(&sb);
SourceBuffer_addExpansion(&sb, nameM, inv0);                      // line 0: "ab cd"
SourceBuffer_addOriginEntry(&sb, text + 0, 2, src + 0, false);    // "ab", then unmapped " "
SourceBuffer_addOriginEntry(&sb, text + 3, 1, src + 5, true);     // "c"
SourceBuffer_setLastOriginLength(&sb, 2);                         // grows to "cd"
SourceBuffer_addExpansion(&sb, nameN, inv1);                      // line 1: "x z"
SourceBuffer_addOriginEntry(&sb, text + 6, 3, src + 2, false);    // white space inside the length
```

Assertions (`info` from `SourceBuffer_getExpansionInfo(&sb, loc, &info)`):

| `loc` | result | `macroName` | `invocationLoc` | `originLoc` | `isArgument` |
|---|---|---|---|---|---|
| `text + 0` | true | `nameM` | `inv0` | `src + 0` | false |
| `text + 1` | true | `nameM` | `inv0` | `src + 1` | false |
| `text + 2` (end of `ab`, white space) | true | `nameM` | `inv0` | `src + 2` | false |
| `text + 3` | true | `nameM` | `inv0` | `src + 5` | true |
| `text + 4` | true | `nameM` | `inv0` | `src + 6` | true |
| `text + 5` (the new-line) | true | `nameM` | `inv0` | `src + 7` | true |
| `text + 6` | true | `nameN` | `inv1` | `src + 2` | false |
| `text + 7` (white space inside the length) | true | `nameN` | `inv1` | `src + 3` | false |
| `text + 8` | true | `nameN` | `inv1` | `src + 4` | false |
| `text + 9` (the new-line) | true | `nameN` | `inv1` | `src + 5` | false |
| `text + 10` (unused line) | false | | | | |
| `NULL`, `src + 1` | false | | | | |

Also: `SourceBuffer_hasExpansions()` is false before `enableExpansions` and true after; `getExpansionInfo` on a buffer without expansion data is false.

`testExpansionDataMove`: after the build above, `SourceBuffer_moveInit(&dest, &sb)`: `hasExpansions(&dest)` is true and `text + 3` still maps to `src + 5`; `hasExpansions(&sb)` is false; `SourceBuffer_done(&sb)` twice and `SourceBuffer_done(&dest)` twice do not crash (run under the sanitizer build too).

Under `#ifndef NDEBUG`: `TEST_ASSERT_ABORTS` for `addExpansion` when every line already has one, and for `addOriginEntry` with a start before the previous entry's start.

- [ ] **Step 2: Run** `cmake --build cmake-build-debug`. Expected: compile errors for the undeclared functions.

- [ ] **Step 3: Implement** the declarations above in `SourceBuffer.h` (with doc-comments) and the functions in `SourceBuffer.c`. Find the entry with `Algo_upperBound` over the entry vector. Update `initFields`, `SourceBuffer_moveInit` and `SourceBuffer_done`. Add a paragraph to the file comment of `SourceBuffer.h`.

- [ ] **Step 4: Run** `./cmake-build-debug/tests/unit/all_tests sourcebuffer` and the same suite in `/tmp/dz-audit/build-san`. Expected: PASS, no sanitizer report.

- [ ] **Step 5: Commit** `SourceBuffer: Record macro expansions and the origins of their tokens`.

---

### Task 2: Resolution functions in SourceMgr

**Files:**
- Create: `src/SourceMgrExpansion.c` (add to `src/CMakeLists.txt`), `tests/unit/test_expansion_loc.c` (register it as `expansion_loc`)
- Modify: `src/SourceMgr.h`

**Interfaces:**
- Consumes: Task 1.
- Produces (declared in `SourceMgr.h`, defined in `SourceMgrExpansion.c`):

```c
bool SourceMgr_getExpansionInfo(const SourceMgr *sm, SMLoc loc, SourceExpansionInfo *info);
SMLoc SourceMgr_getSpellingLoc(const SourceMgr *sm, SMLoc loc);
SMLoc SourceMgr_getFileLoc(const SourceMgr *sm, SMLoc loc);
SMLoc SourceMgr_getExpansionLoc(const SourceMgr *sm, SMLoc loc);
SMLoc SourceMgr_getExpansionLocAndBuffer(const SourceMgr *sm, SMLoc loc, SourceBuffer **buffer);
SMRange SourceMgr_getSpellingRange(const SourceMgr *sm, SMRange range);
```

- The three locations are defined in the spec under "Terms". For `NULL` they return `NULL`; for a location in no buffer, the location itself.
- `getExpansionLocAndBuffer` also stores the buffer containing the result, or `NULL` if none does. For a location that is not in an expansion buffer it must do exactly one buffer lookup.
- `getSpellingRange`: `{NULL, NULL}` stays so. Otherwise `start` is the spelling of `range.start`; `end` is the spelling of `range.end - 1` plus one if the range is not empty, else the spelling of `range.end`. If the two are not in the same buffer, or `end < start`, the result is `{NULL, NULL}`.

- [ ] **Step 1: Write the fixture and failing tests** in `tests/unit/test_expansion_loc.c`.

The fixture `ExpFixture` holds a `TestSourceMgr`, a second source buffer `u.c` with the text `zz` (its start is `f->other`), two writable expansion buffers of 4096 spaces each, registered with the `SourceMgr` and named `<macro expansion>`, and a source buffer `t.c` with this text (set last with `TestSourceMgr_setSource`, so it is `f->tsm.testBuffer`):

```
#define ADD(a, b)  (a + b)
#define FOO(a)     ADD(a, "\xNN")
;FOO("\xTT")
```

Helpers, written for this file (Task 3 reuses them):

```c
/// \return the location of line \p line, column \p col (both 1-based) of t.c.
static SMLoc at(ExpFixture *f, unsigned line, unsigned col);
/// Begin an expansion line of macro \p name invoked at \p invocation, in expansion buffer
/// \p buf (0 or 1). The other helpers work on the line begun last.
static void lineBegin(ExpFixture *f, unsigned buf, const char *name, SMLoc invocation);
/// Append \p text as a new origin entry (after a separator space unless it is first in the
/// line) with the given origin and flag. \return its location in the expansion buffer.
static SMLoc lineAdd(ExpFixture *f, const char *text, SMLoc origin, bool isArgument);
/// End the line: write the new-line and start the next physical line.
static void lineEnd(ExpFixture *f);
```

`buildFoo(f)` builds the two expansions of `FOO("\xTT")` and stores the locations used below:

```c
lineBegin(f, 0, "FOO", at(f, 3, 2));
f->add  = lineAdd(f, "ADD(", at(f, 2, 20), false);
f->tt1  = lineAdd(f, "\"\\xTT\"", at(f, 3, 6), true);
f->nn1  = lineAdd(f, ", \"\\xNN\")", at(f, 2, 25), false) + 2;   // the literal
lineEnd(f);
lineBegin(f, 1, "ADD", f->add);          // a chain across two expansion buffers
f->lp   = lineAdd(f, "(", at(f, 1, 20), false);
f->tt2  = lineAdd(f, "\"\\xTT\"", f->tt1, true);
f->plus = lineAdd(f, "+", at(f, 1, 23), false);
f->nn2  = lineAdd(f, "\"\\xNN\"", f->nn1, true);
f->zz   = lineAdd(f, "zz", f->other, false);
lineEnd(f);
```

`testResolve` asserts:

| Location | spelling | file | expansion |
|---|---|---|---|
| `f->nn2 + 1` | `at(2,28)` | `at(3,2)` | `at(3,2)` |
| `f->tt2 + 1` | `at(3,7)` | `at(3,7)` | `at(3,2)` |
| `f->plus` | `at(1,23)` | `at(3,2)` | `at(3,2)` |
| `f->nn1` | `at(2,27)` | `at(3,2)` | `at(3,2)` |
| `f->nn2 + 6` (end of the token) | `at(2,33)` | | |
| `at(2,5)` | itself | itself | itself |
| `NULL` | `NULL` | `NULL` | `NULL` |
| the address of a local `char` | itself | itself | itself |

and: `SourceMgr_getExpansionInfo(sm, f->nn2, &info)` is true with `macroName` "ADD", `invocationLoc == f->add`, `originLoc == f->nn1`, `isArgument`; it is false for `at(2,5)`; `SourceMgr_getExpansionLocAndBuffer(sm, f->plus, &buf)` returns `at(3,2)` and `buf == f->tsm.testBuffer`; for the local `char`, `buf == NULL`.

`testSpellingRange` asserts:
- `{f->nn2 + 1, f->nn2 + 3}` gives `{at(2,28), at(2,30)}`;
- `{f->tt2, f->tt2 + 7}`, which ends at the separator after the token plus one (the start of `+`), gives `{at(3,6), at(3,13)}`;
- `{f->lp, f->zz + 2}` (the ends are spelled in different buffers) gives `{NULL, NULL}`;
- `{f->tt2, f->plus + 1}` (spelled in line 3 and line 1: the end is before the start) gives `{NULL, NULL}`;
- `{f->lp, f->tt2 + 3}` (different tokens, same buffer, in order) gives `{at(1,20), at(3,9)}`;
- `{at(1,1), at(1,8)}` is returned unchanged; `{NULL, NULL}` stays.

- [ ] **Step 2: Run** the build. Expected: compile errors for the undeclared functions.

- [ ] **Step 3: Implement** the six functions. Each is a loop over `SourceBuffer_getExpansionInfo`; none recurses.

- [ ] **Step 4: Run** `./cmake-build-debug/tests/unit/all_tests expansion_loc`. Expected: PASS.

- [ ] **Step 5: Commit** `SourceMgr: Resolve locations in macro expansions`.

---

### Task 3: Reporting

**Files:**
- Create: `src/SourceMgrInternal.h`
- Modify: `src/SourceMgr.h`, `src/SourceMgr.c`, `src/SourceMgrExpansion.c`
- Test: `tests/unit/test_expansion_loc.c`, `tests/unit/test_diagnostic_render.c`

**Interfaces:**
- Consumes: Tasks 1 and 2.
- Produces:
  - `DiagnosticOptions::macroBacktraceLimit` (`unsigned int`, default 6 set by `SourceMgr_init()`, 0 for no limit).
  - In `SourceMgrInternal.h`:

```c
/// Pass a diagnostic to the custom handler, or render it. (Was the static emitDiagnostic().)
void SourceMgr_deliver(SourceMgr *sm, const DiagnosticInfo *info);
/// Steps 1 to 4 of "Reporting" in the spec: resolve the locations of \p info, deliver it, and
/// deliver its expansion notes.
void SourceMgr_deliverResolved(SourceMgr *sm, const DiagnosticInfo *info);
```

`SourceMgr_reportDiagnostic()` calls `SourceMgr_deliverResolved()` where it called `emitDiagnostic()` for the diagnostic itself, and delivers the `diagnostic limit reached` note at `SourceMgr_getFileLoc()` of the primary location.

Behaviour, all from the spec's "Reporting" section:
- If the primary location, both ends of the primary range and every secondary location are outside expansion buffers, the diagnostic is delivered untouched: `SourceMgr_deliverResolved()` forwards the object it was given, without copying it. (`SourceMgr_reportDiagnostic()` still copies a warning it promotes to an error, as before.)
- A diagnostic whose primary location is in the source but whose primary range is in an expansion gets the spelling range (its file location is its spelling location).
- First-line range: if the file location equals the spelling location, the spelling range of the primary range; otherwise the macro name, `strlen` of the name of the last expansion whose invocation the file-location walk followed.
- The notes come from the walk in the spec, collected in a vector and delivered in reverse. The first note the walk adds carries the spelling range of the primary range, but only if the walk has not yet taken a step to an invocation.
- Limit `m > 0` and `n > m` notes: deliver the first `m / 2`, then `(skipping N macro expansions)` with `N = n - m` and a `NULL` location, then the last `m - m / 2`.
- Message texts, exactly: `expanded from macro '%s'` and `(skipping %u macro expansions)`.

- [ ] **Step 1: Write the failing tests.** In `test_expansion_loc.c`, using the Task 2 fixture and the captured diagnostics of `TestSourceMgr` (`kind`, `message`, `primaryLoc`, `primaryRange`):

`testReportBodyToken`: `SourceMgr_reportErrorWithRange(sm, (SMRange){f->nn2 + 1, f->nn2 + 3}, "bad")` captures exactly:
1. ERROR `bad` at `at(3,2)`, range `{at(3,2), at(3,5)}` (the name `FOO`);
2. NOTE `expanded from macro 'FOO'` at `at(2,28)`, range `{at(2,28), at(2,30)}`.

`testReportArgument`: the same call for `{f->tt2 + 1, f->tt2 + 3}` captures exactly one diagnostic: ERROR at `at(3,7)`, range `{at(3,7), at(3,9)}`.

`testReportMacroName`: an error at `f->plus` (no range) captures ERROR at `at(3,2)` with range `{at(3,2), at(3,5)}`, NOTE `expanded from macro 'FOO'` at `at(2,20)` with no range, NOTE `expanded from macro 'ADD'` at `at(1,23)` with no range.

`testReportSecondaryAndNotes`: a `DiagnosticInfo` error at `f->nn2` with a secondary location `f->plus` ("sec") and one note in `notes` at `f->tt2` ("own note"). Captured order: ERROR at `at(3,2)`; NOTE `sec` at `at(3,2)`; NOTE `expanded from macro 'FOO'`; NOTE `own note` at `at(3,6)`. A `SourceMgr_reportNote()` at `f->nn2` is itself followed by `expanded from macro 'FOO'`.

`testBacktraceLimit`: a second fixture builder makes a chain of eight object-like macros `M0` to `M7` over the source `#define M0 M1` ... `#define M7 @` and a use `M0` on line 9 (each expansion line holds one body token whose origin is the token in the definition, and whose invocation is the previous line's token). An error at the `@` of the last line:
- limit 0: 8 notes, `M0` first, `M7` last;
- limit 6 (the default; assert `SourceMgr_getDiagnosticOptions(sm)->macroBacktraceLimit == 6` on a fresh `SourceMgr`): notes for `M0`, `M1`, `M2`, then `(skipping 2 macro expansions)` with a `NULL` location, then `M5`, `M6`, `M7`;
- limit 5: `M0`, `M1`, `(skipping 3 macro expansions)`, `M5`, `M6`, `M7`;
- limit 8: 8 notes and no skipping note.

`testLimitNoteInExpansion`: with `maxDiagnostics = 1`, two errors at `f->nn2`: the second is replaced by NOTE `diagnostic limit reached` at `at(3,2)`, and nothing follows it. Repeat with the second diagnostic being a warning in `WARN_STATE_ERROR`. In both, assert that no captured `primaryLoc` and no end of a captured range is in the expansion buffer.

`testUntouchedOutsideExpansion`: with a handler of its own that records the `info` pointer it receives, a `DiagnosticInfo` error with a location and range in `t.c` is delivered as the same object that was passed to `SourceMgr_reportDiagnostic()`.

`testRangeInExpansionOnly`: a `DiagnosticInfo` error with `primaryLoc = at(1,1)` and `primaryRange = {f->tt2, f->tt2 + 6}` is captured at `at(1,1)` with range `{at(3,6), at(3,12)}` and no notes.

In `test_diagnostic_render.c`, `testMacroExpansion`: build the same `FOO` expansion in a render fixture (copy the three helpers; the fixture's source is the three lines above) and report an error `bad` with range `{nn2 + 1, nn2 + 3}`. Expected output, exactly:

```
t.c:3:2: error: bad
;FOO("\xTT")
 ^~~
t.c:2:28: note: expanded from macro 'FOO'
#define FOO(a)     ADD(a, "\xNN")
                           ^~
```

`testLimitNoteInMacroExpansion`, in the same file: with `maxDiagnostics = 1`, the error above twice. The second is rendered as exactly:

```
t.c:3:2: note: diagnostic limit reached
;FOO("\xTT")
 ^
```

and nothing after it. The same when the second diagnostic is a warning in `WARN_STATE_ERROR`.

- [ ] **Step 2: Run** the build and the two suites. Expected: a compile error for `macroBacktraceLimit`, then failures.

- [ ] **Step 3: Implement.** Move `emitDiagnostic()` out of `static` as `SourceMgr_deliver()`. Write `SourceMgr_deliverResolved()` in `SourceMgrExpansion.c`. Update the doc-comments of `DiagnosticHandler`, `DiagnosticOptions` and `SourceMgr_reportDiagnostic()` and the file comment of `SourceMgr.h` (the rendered example there gains the notes).

- [ ] **Step 4: Run** `all_tests expansion_loc`, `all_tests diagnostic_render`, `all_tests sourcemgr`, `all_tests testsourcemgr`, and the first two in the sanitizer build. Expected: PASS.

- [ ] **Step 5: Commit** `SourceMgr: Report diagnostics in macro expansions like Clang`.

---

### Task 4: The preprocessor writes expansion lines

**Files:**
- Create: `src/PPBuffers.c` (add to `src/CMakeLists.txt`), `tests/unit/test_pp_locations.c` (register as `pp_locations`), `tests/filecheck/pp-output-cr-ws.check.c`
- Modify: `src/PP.h`, `src/PPInternal.h`, `src/PP.c`, `src/PPExpand.c`, `src/PPLex.h`, `src/PPLex.c`, `src/subc.c`, `tests/unit/test_pp_macros.c`, `tests/unit/test_pp_ops.c`, `tests/filecheck/error-in-expansion.check.c`

**Interfaces:**
- Consumes: Tasks 1 to 3.
- Produces:
  - `Token::macroInvocation` is removed.
  - `PPLex.h`: `TOKEN_FLAG_PP_ARGUMENT = 16`: "Reserved for the preprocessor, never set on a token it returns: marks a token copied from a macro argument while an expansion is being built."
  - `PP.h`, before `struct PP`, which embeds two of them (private to the implementation, like `struct PPContext`):

```c
/// A series of buffers of the SourceMgr that the preprocessor writes line by line.
typedef struct PPLineBuffer {
  UniqString *name;  ///< The file name of the buffers
  size_t chunkSize;  ///< The size of a buffer, unless a line needs a larger one
  bool expansions;   ///< Whether the buffers record expansions
  SourceBuffer *buf; ///< The buffer being filled, or NULL
  char *cur;         ///< Where the next line starts in \c buf
  size_t left;       ///< Number of bytes from \c cur to the end of \c buf
} PPLineBuffer;
```

  - `PPInternal.h`:

```c
/// Reserve a line of up to \p maxLen bytes and its new-line. \return where to write it.
char *PP_beginLine(PP *pp, PPLineBuffer *lb, size_t maxLen);
/// End the line begun with PP_beginLine() after \p len bytes (at most the reserved ones).
void PP_endLine(PPLineBuffer *lb, size_t len);
/// Write the expansion line of \p toks (spec: "The expansion line") and point their ranges
/// into it. \return false if the expansion is too large: the error is reported and \p toks
/// is emptied.
bool PP_writeExpansionLine(PP *pp, const PPMacro *macro, const Token *name, VarSizeVector *toks);
/// For tests: set the largest length of an expansion line, not counting its new-line.
void PP_setExpansionLineLimit(PP *pp, size_t limit);
```

  - `PP` fields `scratchName_`, `scratchBuf_`, `scratchCur_`, `scratchLeft_` are replaced by `PPLineBuffer scratch_` and `PPLineBuffer expansions_` (name `<macro expansion>`, chunk 65536, `expansions = true`), plus `size_t expansionLineLimit_` (initially `SOURCEBUFFER_MAX_EXPANSION_SIZE - 1`). `PP_addScratchText()` keeps its signature and moves to `PPBuffers.c`.

Decisions:
- `substitute()` and its helpers take the macro name token `const Token *name` instead of `SMLoc invLoc`. The invocation location of the line is `name->range.start`. `invocationLoc()` is deleted.
- Wherever a token is copied from an argument into the result vector (the pre-expanded tokens, `appendRawArg()`, the operand and the rest of an argument in `pasteOperator()`), set `TOKEN_FLAG_PP_ARGUMENT` on the copy. `PP_writeExpansionLine()` uses it for the entry flag and clears it on every token.
- After the placemarkers are removed, `substitute()` calls `PP_writeExpansionLine()` if the vector is not empty.
- `PP_writeExpansionLine()` applies rules 1 to 4 of "What the buffer records" in two passes that share the rule logic, with all address arithmetic on `uintptr_t`. The first pass computes the exact length of the line (the widths of the tokens plus the separators the rules really write) without writing, with an accumulation that cannot overflow. The second reserves exactly that length and writes.
- `expansionLineLimit_` is the largest length a line may have, not counting its new-line. If the exact length exceeds it: `SourceMgr_reportErrorWithRange(sm, name->range, "macro expansion is too large")`, empty the vector, return false. A line of exactly the limit is accepted. With the initial value, a line with its new-line is at most `SOURCEBUFFER_MAX_EXPANSION_SIZE` bytes, under 2 GiB as the spec requires.
- `subc.c`: the `-E` loop gets the location with `SourceMgr_getExpansionLocAndBuffer()` and the line with `SourceBuffer_getLineInfo()` on the returned buffer. `debugToken()` prints the token's own position at `SourceMgr_getSpellingLoc(tok->range.start)`, and the "macro invocation at" line when `SourceMgr_getExpansionLoc()` differs from `tok->range.start`.

- [ ] **Step 1: Move the scratch writer**, before any new test is added. Create `PPBuffers.c` with `PP_beginLine()`, `PP_endLine()` and `PP_addScratchText()` on top of them, and `PPLineBuffer` in `PP.h`. This step changes no behaviour: `all_tests pp` and the FileCheck tests pass as before.

- [ ] **Step 2: Write the failing tests** in `tests/unit/test_pp_locations.c`.

`checkLocs(src, expected)` preprocesses `src` with a `PPFixture` and describes every token up to `TOK_EOF`, separated by single spaces:
- `TOK_EOL`: `$`
- white space: `_W=sL:sC,fL:fC,eL:eC`, where `W` is the size of the token's range, with the spelling, file and expansion locations of its start
- any other token: `TEXT=sL:sC,fL:fC,eL:eC` with the same three locations.

`L:C` is the logical line and 1-based column from `SourceMgr_getLineInfo()` of the resolved location, prefixed with the file name and a colon when the file is not `test.c`. It compares with `expected` and fails with both strings printed.

For every token that is not white space or `TOK_EOL` it also asserts, with `s = SourceMgr_getSpellingLoc(tok->range.start)` and `n = SMRange_size(tok->range)`:
- `SourceMgr_getSpellingLoc(tok->range.start + i) == s + i` for every `i` from 0 to `n` inclusive (so the end of the token maps to the end of its spelling);
- `memcmp(s, tok->range.start, n) == 0`;
- `tok->flags & TOKEN_FLAG_PP_ARGUMENT` is 0.

`test_locations` calls it with (`\n` written as a line break here):

| # | Source | Expected |
|---|---|---|
| 1 | `#define M x` / ` M` | `_1=2:1,2:1,2:1 x=1:11,2:2,2:2 $` |
| 2 | `#define ID(a) a` / `ID(y)` | `y=2:4,2:4,2:1 $` |
| 3 | `#define ADD(a, b) (a + b)` / `#define FOO(a) ADD(a, 7)` / `FOO(5)` | `(=1:19,3:1,3:1 5=3:5,3:5,3:1 _1=3:6,3:6,3:1 +=1:22,3:1,3:1 _1=1:23,3:1,3:1 7=2:23,3:1,3:1 )=1:25,3:1,3:1 $` |
| 4 | `#define A 1` / `#define ID(x) x` / `ID(A)` | `1=1:11,3:4,3:1 $` |
| 5 | `#define A B` / `#define B 1` / `A` | `1=2:11,3:1,3:1 $` |
| 6 | `#define G F` / `#define F(a) a` / `G(9)` | `9=3:3,3:3,3:1 $` |
| 7 | `#define NUM(s) 12 ## s` / `NUM(zz)` | `12zz=<scratch space>:2:1,2:1,2:1 $` |
| 8 | `#define F(a, b) a b` / `F(1,` / `  2) x` | `1=2:3,2:3,2:1 _1=2:4,2:4,2:1 2=3:3,3:3,2:1 _1=3:5,3:5,3:5 x=3:6,3:6,3:6 $` |
| 9 | `#define F(x,y) x                y` (16 spaces) / `F(a,b)` | `a=2:3,2:3,2:1 _16=2:4,2:4,2:1 b=2:5,2:5,2:1 $` |
| 10 | `#define F(x,y) x y` / `F(a,b)` | `a=2:3,2:3,2:1 _1=2:4,2:4,2:1 b=2:5,2:5,2:1 $` |
| 11 | `#define F(a) a` / `#define G F` / `G x` | `F=2:11,3:1,3:1 _1=3:2,3:2,3:2 x=3:3,3:3,3:3 $` |
| 12 | `#define A A + 1` / `A` | `A=1:11,2:1,2:1 _1=1:12,2:1,2:1 +=1:13,2:1,2:1 _1=1:14,2:1,2:1 1=1:15,2:1,2:1 $` |
| 13 | `#define C(a, b) a ## b` / `C(, z)` | `z=2:5,2:5,2:1 $` |
| 14 | `#define C(a, b) a ## b` / `C(-, +)` (one error) | `-=2:3,2:3,2:1 +=2:6,2:6,2:1 $` |
| 15 | `#define F(a) [a]` / `#define G F` / ` G(1)` | `_1=3:1,3:1,3:1 [=1:14,3:2,3:2 1=3:4,3:4,3:2 ]=1:16,3:2,3:2 $` |
| 16 | `#define NUM(s) 12 ## s` / `#define WRAP(x) x` / `WRAP(NUM(zz))` | `12zz=<scratch space>:2:1,3:6,3:1 $` |
| 17 | `#define G F` / `#define F(a) a` / `#define A 1` / `G(A)` | `1=3:11,4:3,4:1 $` |

How the white space values come about, so that a difference can be judged:
- Case 3, the first white space: it follows the argument `5`, whose entry maps only one byte, so it maps to the end of `5`'s spelling in the line of `FOO`, and from there to 3:6. Its entry is an argument entry, so its file location follows the origin. The second follows the body token `+` and maps to the end of its spelling, 1:23.
- Cases 8 and 9: the white space is after the mapped byte of the first argument's entry, so it maps to the end of that argument's spelling (2:4). The second argument does not continue the entry.
- Case 10: the second argument continues the entry, so the white space is inside the length and maps to the comma, also 2:4.
- Case 12: the body tokens share one entry, and each white space maps to the white space of the definition.

If a real result differs from this table, do not change the expectation to match: work out from the spec which is right, and report it.

`test_shared_entry` looks at the layout of the line, which the table cannot show. With `a`, `ws` and `b` the three tokens of the expansion:
- case 10 (`#define F(x,y) x y`, `F(a,b)`): `b.range.start == a.range.start + 2` (no separator: one entry);
- case 9 (16 spaces): `SMRange_size(ws.range) == 16`, `b.range.start == a.range.start + 18` (a separator before `b`), and `SourceMgr_getSpellingLoc(ws.range.start + 5)` is line 2 column 4 (after the mapped byte: limited to the length);
- `#define F(x,y) x  y` (two spaces) with `F(a, b)`: `b.range.start == a.range.start + 3`, `SourceMgr_getSpellingLoc(ws.range.start)` is line 2 column 4 and `SourceMgr_getSpellingLoc(ws.range.start + 1)` is line 2 column 5 (white space inside the length maps byte by byte).

`test_location_after_done`: preprocess case 3 keeping the range start of the `7` token; call `PP_stop()` and `PP_done()`; then `SourceMgr_getSpellingLoc()` of it is still line 2 column 23, and `SourceMgr_getExpansionInfo()` gives a `macroName` equal to `ADD`. (Finish the fixture by hand in the right order: string tables and allocator after these checks.)

`test_expansion_too_large`, with `PP_setExpansionLineLimit()`:
- `#define M abcdefghij` / `M x` (a line of 10 bytes): limit 9 gives the output `x $` with exactly one error, `macro expansion is too large`, at line 2 column 1 with a range of 1 byte; limit 10 gives `abcdefghij x $` and no error.
- `#define M a+b+c` / `M x` (five tokens next to each other in the definition: one entry, a line of 5 bytes without separators): limit 5 gives `a + b + c x $` and no error (the description puts a space between tokens); limit 4 gives `x $` and one error.
- `#define F(x,y) x y` / `F(a, b) x` (the arguments are three bytes apart in the source, so `b` does not continue the entry: the line is `a`, a space, a separator, `b`, 4 bytes): limit 4 gives `a b x $` and no error; limit 3 gives `x $` and one error.

In `test_pp_macros.c`, rewrite `checkInvocationLoc()` to compare `SourceMgr_getExpansionLoc(sm, tok->range.start)` with the expected line and column, keeping its five cases, and replace the `macroInvocation != NULL` assertion with "the range is in an expansion" (`SourceMgr_getExpansionInfo()` is true). In `test_pp_ops.c`, `test_stringify` and `test_scratch_buffers` take `SourceMgr_getSpellingLoc(tok->range.start)` once and use that location everywhere they look at where the token is: the line lookup, the comparison with the start of the line, and the count of scratch buffers. The checks of the token's text and length keep using `tok->range`.

`tests/filecheck/pp-output-cr-ws.check.c`: a `-E` test for a replacement list whose white space starts with a carriage return, `#define A (<CR> )` with a literal CR byte (see `pplex-splice-cr.check.c` for how such a file is kept). A use of `A` must print `( )`. Before this task it prints `()`.

`tests/filecheck/error-in-expansion.check.c`: replace the expectations with the output in the spec's "Examples" (two errors, one note).

- [ ] **Step 3: Run** the build. Expected: compile errors (`PP_setExpansionLineLimit`, and the removed field in the old tests once it is removed).

- [ ] **Step 4: Write expansion lines.** Add `TOKEN_FLAG_PP_ARGUMENT`, `PP_writeExpansionLine()`, `PP_setExpansionLineLimit()`; change `substitute()` and its helpers; remove `Token::macroInvocation` and its uses in `PPLex.c`, `PPExpand.c`, `subc.c` and the tests. Update the file comments of `PP.h` (the paragraph about `Token::macroInvocation`, and the lifetime of the identifier table in `PP_init()`) and of `PPLex.h` (`Token`).

- [ ] **Step 5: Run** `all_tests pp`, `all_tests expansion_loc`, the FileCheck tests, then `/tmp/dz-audit/verify.sh`, then `all_tests pp` in the sanitizer build. Expected: all pass; every FileCheck test other than the two named above passes without being edited.

- [ ] **Step 6: Commit** `PP: Give macro expansions their own source locations`.

---

### Task 5: The preprocessor's own diagnostics

**Files:**
- Modify: `src/PPExpand.c`, `tests/unit/test_pp_locations.c`, `tests/unit/test_pp_macros.c`
- Create: `tests/filecheck/macro-diag-body.check.c`, `macro-diag-arg.check.c`, `macro-diag-nested.check.c`, `macro-diag-paste.check.c`, `macro-diag-pp-errors.check.c`

**Interfaces:**
- Consumes: Task 4 (`name` token available in `substitute()` and its helpers).
- Produces: no new API.

Decisions (spec: "The preprocessor"):
- `reportMacroError()` gains an `SMRange range` parameter and delivers `macro 'X' defined here` as a note in `DiagnosticInfo::notes` instead of a secondary location.
- `unterminated function-like macro invocation`: location `name->range.start`, range `name->range`.
- The invalid paste: `DIAG_KIND_ERROR` at `name->range.start` with range `name->range`, and one note in `notes`: `expanded from macro 'X'` at the `##`.
- The `#` warning: the same shape, at the name, with the note at the `#`. `stringify()` gains the parameters it needs.
- The other diagnostics keep their locations.

- [ ] **Step 1: Write the failing tests** in `test_pp_locations.c`. `checkDiags(src, expected)` preprocesses `src` and describes the captured diagnostics as `KIND L:C+N message` lines, where `N` is the size of the range (omitted with the `+` when there is no range) and `KIND` is `error`, `warning` or `note`.

| Source | Expected diagnostics |
|---|---|
| `#define PASTE(a, b) a ## b` / `#define INNER(x) PASTE(x, +)` / `int v = INNER(-);` | `error 3:9+5 pasting formed '-+', an invalid preprocessing token` / `note 2:18+5 expanded from macro 'INNER'` / `note 1:23 expanded from macro 'PASTE'` |
| `#define PASTE(a, b) a ## b` / `PASTE(-, +)` | `error 2:1+5 pasting formed '-+', an invalid preprocessing token` / `note 1:23 expanded from macro 'PASTE'` |
| `#define STR(x) # x` / `STR(\)` | `warning 2:1+3 invalid string literal, ignoring final '\'` / `note 1:16 expanded from macro 'STR'` |
| `#define G F` / `#define F(a) a` / ` G(1` | `error 3:2+1 unterminated function-like macro invocation` / `note 1:11+1 expanded from macro 'G'` / `note 2:9 macro 'F' defined here` |
| `#define F(a) a` / `F(1` | `error 2:1+1 unterminated function-like macro invocation` / `note 1:9 macro 'F' defined here` |
| `#define ID(x) x` / `#define F(a) a` / `ID(F)(1` | `error 3:4+1 unterminated function-like macro invocation` / `note 2:9 macro 'F' defined here` |
| `#define F(a, b) a` / `#define H F(1)` / `H` | `error 3:1+1 too few arguments provided to function-like macro invocation` / `note 2:14 expanded from macro 'H'` / `note 1:9 macro 'F' defined here` |
| `#define V(a, ...) a` / `#define H V(1)` / `H` | `warning 3:1+1 ISO C requires at least one argument for the "..." in a variadic macro` / `note 2:14 expanded from macro 'H'` |
| `#define V(a, ...) a` / `V(1)` | `warning 2:4 ISO C requires at least one argument for the "..." in a variadic macro` |
| `#define F(a, b) a` / `F(1)` | `error 2:4 too few arguments provided to function-like macro invocation` / `note 1:9 macro 'F' defined here` |
| `#define F(a) a` / `F(1, 2)` | `error 2:6 too many arguments provided to function-like macro invocation` / `note 1:9 macro 'F' defined here` |
| `#define F(a) a` / `#define H F(1, 2)` / `H` | `error 3:1+1 too many arguments provided to function-like macro invocation` / `note 2:16 expanded from macro 'H'` / `note 1:9 macro 'F' defined here` |
| `#define STR(x) # x` / `#define H STR(\)` / `H` | `warning 3:1+1 invalid string literal, ignoring final '\'` / `note 2:11+3 expanded from macro 'H'` / `note 1:16 expanded from macro 'STR'` |

The nesting error, with the source built in a string buffer: line 1 is `#define F(x) x`; the text `T` is `F(` 1025 times, `1`, then `)` 1025 times.
- Directly, line 2 is `T`: `error 2:2051 macro arguments nested too deeply (the limit is 1024)` and nothing else. (The 1025th `F` has its argument, the `1`, expanded at depth 1024.)
- Inside a macro, line 2 is `#define H ` followed by `T`, line 3 is `H`: `error 3:1+1 macro arguments nested too deeply (the limit is 1024)` / `note 2:2061 expanded from macro 'H'`.

The note for the reported token carries the spelling range of the diagnostic's range (spec: "Reporting"). The invalid paste, the `#` warning and the unterminated invocation are reported with the macro name token as their range, so the first note of their nested cases has that token's size. The argument-count diagnostics and the nesting error are reported without a range, as today; their first line gets the size of the outermost macro name only when it is resolved to one.

`test_unterminated_invocation` in `test_pp_macros.c` keeps its expected location (line 4 column 2); update its comment.

FileCheck tests, each with exact `CHECK`/`CHECK-NEXT` lines for the message line, the source line and the marker line (run with `-c`, where a stray `@` and a bad escape are errors):
- `macro-diag-body.check.c`: the `BAD` example of the spec; and `#define A B` / `#define B "\q"` / `A` (two notes).
- `macro-diag-arg.check.c`: `ID(A)` with `#define A "\q"` (one note); `G(@)` with `#define G F` / `#define F(a) a` (note for `G`); `G(A)` (one note, for `A`; none for `G`); a stray `@` written directly as an argument, `ID(@)` (no note).
- `macro-diag-nested.check.c`: `CALL(BADF)` with `#define CALL(f) f(1)` / `#define BADF(x) @` (first line at the `BADF` in the call with `^~~~`, one note at the `@`).
- `macro-diag-paste.check.c`: the `WRAP(NUM(zz))` example of the spec, with the note in `<scratch space>`.
- `macro-diag-pp-errors.check.c`: the paste error with `INNER`, the `#` warning, and the unterminated invocation with `G` (last in the file, since it swallows the rest).

A positive match does not exclude extra notes. Wherever a case must have no note, or no further note, put `// CHECK-NOT: expanded from macro` after its last expected line: it holds up to the next `CHECK` match or the end of the output. Order the cases in each file so that this is possible, with the no-note case last where needed.

Write the expected text from the spec's rules, then compare with the real output; a difference is either a bug or a finding to report.

- [ ] **Step 2: Run** `all_tests pp_locations` and the FileCheck tests. Expected: the new cases fail (old locations, a secondary note instead of the notes).

- [ ] **Step 3: Implement** the decisions above in `PPExpand.c`.

- [ ] **Step 4: Run** `all_tests pp`, the FileCheck tests, `/tmp/dz-audit/verify.sh`, and `all_tests pp` in the sanitizer build. Expected: all pass.

- [ ] **Step 5: Commit** `PP: Report expansion errors at the invocation, with notes into the definitions`.

---

### Task 6: Documentation, tracker and measurement

**Files:**
- Modify: `CLAUDE.md` (the first paragraph and the Layout section if they are now inaccurate), `src/PP.h`, `src/SourceMgr.h` (only what Tasks 3 to 5 left stale), `dz/` (through the `dz` tool)

- [ ] **Step 1: Read through** the file comments of `PP.h`, `PPLex.h`, `SourceMgr.h` and `SourceBuffer.h` against the code as it is now, and fix anything stale (search for `macroInvocation`, `scratch`, `secondary`).

- [ ] **Step 2: File the non-goals.** Run `dz help agents` first. Create one issue for each item under "Non-goals" in the spec (six issues, component of the library concerned, type feature), each with a short description and a pointer to the spec.

- [ ] **Step 3: Measure.** `/tmp/mdx/subc-base` is a Release build of the code before this work; `/tmp/dz-audit/build-gcc-Release/src/subc` is the Release build after it. Generate two inputs in `/tmp/mdx` with a script:
  - macro-heavy: about 200 function-like macros that call each other three deep with two or three arguments, used about 200,000 times;
  - macro-free: about 200,000 lines of ordinary declarations and expressions, no `#define`.

  Run `-E` to `/dev/null` five times each with both binaries (`perf stat -r 5` or `time`), and record wall time and peak memory (`/usr/bin/time -v`). Report the numbers. A slowdown beyond noise on the macro-free input, or more than about 1.5 times on the macro-heavy one, is a finding: report it and stop.

- [ ] **Step 4: Run** `/tmp/dz-audit/verify.sh` and the whole unit suite in the sanitizer build (`/tmp/dz-audit/build-san/tests/unit/all_tests`). Expected: `VERIFY: ALL OK`, no sanitizer report.

- [ ] **Step 5: Commit** `doc, dz: Macro expansion diagnostics: comments and follow-up issues`.
