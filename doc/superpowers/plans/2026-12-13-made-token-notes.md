# Notes for Tokens Made by # and ## Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A diagnostic in a token made by `#` or `##` gets a note at the operator in the macro definition and a note showing the made text, and re-lexing a pasted text never reports from `<scratch space>`.

**Architecture:** A scratch buffer records, per line, the location of the operator that made the line. The note walk in `SourceMgr` turns the single note of a made token into two. The lexer that re-lexes pasted text is made quiet, and a malformed result is an invalid paste.

**Tech Stack:** C11, CMake + Ninja, the unit-test harness in `tests/unit` and the FileCheck tests.

**Spec:** `doc/superpowers/specs/2026-12-12-macro-expansion-diagnostics-design.md`, section "Tokens made by `#` and `##`", the pasted-token example under "Examples", and the two "Testing" bullets about made tokens and re-lexing. The spec wins over this plan; report any disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function and field, private fields end in `_`, allocate with the `xmalloc` family, no state outside `SourceMgr` and `PP`.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang.
- Run `./utils/format.sh` before each commit.
- Comments describe the code. They do not refer to a plan, a task, a review or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- The `-E` output of every existing test stays byte-identical. Message texts, exactly: `expanded from here`, `expanded from macro '%s'`.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
/tmp/dz-audit/verify.sh                                      # gcc+clang, Debug+Release, ctest, FileCheck (about 15 min)
cmake --build /tmp/dz-audit/build-san && /tmp/dz-audit/build-san/tests/unit/all_tests <pattern>   # ASan+UBSan
```

## Review Focus

1. A made token whose line has no operator location (possible only for hand-built buffers and the single space) must keep the one note it has today. Task 1, `testReportMadeToken`.
2. The two notes must come in the order macro note, then `expanded from here`, and only the second may carry the range. Task 1.
3. A malformed operand must not be reported twice, and nothing may be reported at a location in `<scratch space>`. Task 2, the `checkDiags` rows.
4. A valid paste must behave exactly as before: the quiet lexer changes no token. Task 2, the existing paste tests in `tests/unit/test_pp_ops.c` pass unedited.
5. The operator location must survive the buffer being full and a new scratch buffer being started. Task 2, `test_operator_locs` with many pastes.

---

### Task 1: Operator locations and the two notes

**Files:**
- Modify: `src/SourceBuffer.h`, `src/SourceBuffer.c`, `src/SourceMgr.h`, `src/SourceMgrExpansion.c`
- Test: `tests/unit/test_sourcebuffer.c`, `tests/unit/test_expansion_loc.c`, `tests/unit/test_diagnostic_render.c`

**Interfaces:**
- Produces:

```c
// SourceBuffer.h
/// Record the location of the operator that made a physical line of \p sb: the line whose
/// number is the count of locations recorded so far. NULL records that the line was not made
/// by an operator.
void SourceBuffer_addOperatorLoc(SourceBuffer *sb, SMLoc operatorLoc);
/// \return the operator location recorded for the physical line of \p sb that contains
///   \p loc; NULL if there is none, or \p loc is NULL or outside the buffer.
SMLoc SourceBuffer_getOperatorLoc(const SourceBuffer *sb, SMLoc loc);

// SourceMgr.h
/// \return the operator location of the line that contains \p loc (see
///   SourceBuffer_addOperatorLoc()), or NULL.
SMLoc SourceMgr_getOperatorLoc(const SourceMgr *sm, SMLoc loc);
```

- The locations live behind a pointer in `SourceBuffer` that is NULL until the first one is added. `SourceBuffer_moveInit()` moves it, `SourceBuffer_done()` frees it and may be called again, `SourceBuffer_shrinkToFit()` covers it. `addOperatorLoc` asserts that the count stays within the number of physical lines.
- Reporting (in the note walk of `src/SourceMgrExpansion.c`): where a note is added for a body token at spelling location `S`, and `SourceMgr_getOperatorLoc(sm, S)` is not NULL, add two notes instead: `expanded from macro 'NAME'` at the operator location, without a range, and `expanded from here` at `S`, with the range the single note would have had. They are delivered in that order, and each counts as one note for `macroBacktraceLimit`.

- [ ] **Step 1: Write the failing tests.**

`tests/unit/test_sourcebuffer.c`, `test_operator_locs`: a buffer viewing `char text[] = "12zz\nab\ncd\n";` (three physical lines) and an unrelated `const char src[] = "0123456789";`.
- Before anything is added, `SourceBuffer_getOperatorLoc(&sb, text)` is NULL.
- After `SourceBuffer_addOperatorLoc(&sb, src + 3)` and `SourceBuffer_addOperatorLoc(&sb, NULL)`: `text + 0`, `text + 3` and `text + 4` (the new-line) give `src + 3`; `text + 5` and `text + 7` give NULL (recorded as NULL); `text + 8` and `text + 10` give NULL (the third line has no record); `NULL` and `src + 1` give NULL.
- After `SourceBuffer_shrinkToFit(&sb)` the answers are the same.
- Under `#ifndef NDEBUG`, on this live buffer and before any move: after a third `SourceBuffer_addOperatorLoc(&sb, src + 4)` (now `text + 8` gives `src + 4`), a fourth aborts.
- Then `SourceBuffer_moveInit(&dest, &sb)`: `dest` answers as `sb` did, `sb` answers NULL; `SourceBuffer_done()` twice on each does not crash.

`tests/unit/test_expansion_loc.c`, using `ExpFixture` (source `t.c` as in `testResolve`) plus a buffer named `<scratch space>` holding `12zz\nab\n`, registered with the `SourceMgr`, with operator location `at(f, 2, 20)` for its first line and NULL for its second. `sc` is the start of that buffer.

`testOperatorLoc`: `SourceMgr_getOperatorLoc()` is `at(2,20)` for `sc + 2`, NULL for `sc + 5`, for `at(1,1)`, for `NULL` and for the address of a local `char`.

`testReportMadeToken`, with one expansion line of macro `FOO` invoked at `at(3,2)` holding two body tokens: `m`, the text `12zz` with origin `sc`, and `n`, the text `ab` with origin `sc + 5`.
- `SourceMgr_reportErrorWithRange(sm, (SMRange){m, m + 3}, "bad")` captures exactly: ERROR `bad` at `at(3,2)` with range `{at(3,2), at(3,5)}`; NOTE `expanded from macro 'FOO'` at `at(2,20)` with no range; NOTE `expanded from here` at `sc` with range `{sc, sc + 3}`.
- An error at `n` (no range) captures: ERROR at `at(3,2)`; NOTE `expanded from macro 'FOO'` at `sc + 5`. One note, as before.
- With `macroBacktraceLimit = 1`, the error at `m` captures: ERROR; NOTE `(skipping 1 macro expansions)` with a NULL location; NOTE `expanded from here` at `sc`.
- With a second expansion line (macro `ADD`, in the other expansion buffer) holding an argument token `a` whose origin is `m`, and a third line holding an argument token `a2` whose origin is `a`: an error at `a2` (no range) captures ERROR at `at(3,2)` and the same two notes as the first case, the second without a range.
- A made token that is a macro name: a further expansion line of macro `BAD`, invoked at `m` (the made token in the line of `FOO`), holding a body token `z` with the text `12zz` and origin `at(1,20)`. `SourceMgr_reportErrorWithRange(sm, (SMRange){z, z + 2}, "bad")` captures: ERROR at `at(3,2)` with range `{at(3,2), at(3,5)}`; NOTE `expanded from macro 'FOO'` at `at(2,20)` with no range; NOTE `expanded from here` at `sc` with no range; NOTE `expanded from macro 'BAD'` at `at(1,20)` with range `{at(1,20), at(1,22)}`. (The range belongs to the note of the reported token only; the two notes of the made token come after a step to an invocation.)

`tests/unit/test_diagnostic_render.c`, `testMadeToken`: the same scratch buffer and the `FOO` line with `m`; an error `bad` with range `{m, m + 3}` renders exactly:

```
t.c:3:2: error: bad
;FOO("\xTT")
 ^~~
t.c:2:20: note: expanded from macro 'FOO'
#define FOO(a)     ADD(a, "\xNN")
                   ^
<scratch space>:1:1: note: expanded from here
12zz
^~~
```

- [ ] **Step 2: Run** the build. Expected: compile errors for the undeclared functions.

- [ ] **Step 3: Implement** the three functions and the change to the walk. Update the file comment of `src/SourceBuffer.h` and the doc-comments in `src/SourceMgr.h` that describe the notes.

- [ ] **Step 4: Run** `all_tests sourcebuffer`, `all_tests expansion_loc`, `all_tests diagnostic_render` in the debug and sanitizer builds, and the FileCheck tests. Expected: PASS; no FileCheck test changes yet, because the preprocessor records no operator location until Task 2.

- [ ] **Step 5: Commit** `SourceMgr: Two notes for a token made by an operator`.

---

### Task 2: The preprocessor records the operator and re-lexes quietly

**Files:**
- Modify: `src/PPLex.h`, `src/PPLex.c`, `src/PPInternal.h`, `src/PPBuffers.c`, `src/PP.c`, `src/PPExpand.c`, `src/PP.h` (file comment)
- Test: `tests/unit/test_pplex.c`, `tests/unit/test_pp_locations.c`, `tests/filecheck/macro-diag-paste.check.c`
- Tracker: `dz` issues `01a26cc9-5a4a` and `01a26cc9-5a61`

**Interfaces:**
- Consumes: Task 1.
- Produces:

```c
// PPLex.h
/// Make the lexer quiet or not. A quiet lexer reports no diagnostic; a malformed token still
/// gets TOKEN_FLAG_ERROR.
void PPLex_setQuiet(PPLex *plex, bool quiet);

// PPInternal.h (changed signature)
SMLoc PP_addScratchText(PP *pp, const char *text, size_t len, SMLoc operatorLoc);
```

Decisions:
- `PP_addScratchText()` records `operatorLoc` for the line it writes with `SourceBuffer_addOperatorLoc()`: NULL for the single space made in `PP_init()`, the location of the `#` for a stringified token, the location of the `##` for a pasted text.
- `PP::scratchLex_` is made quiet once, in `PP_init()`. It lexes nothing but pasted text.
- In `lexPasted()`, a result token with `TOKEN_FLAG_ERROR` makes the paste invalid, like a result that does not cover the whole text. The caller reports it as it reports any invalid paste and keeps both operands.

- [ ] **Step 1: Write the failing tests.**

`tests/unit/test_pplex.c`, `test_quiet`: for each place where the lexer reports a diagnostic, a source that triggers it, lexed to the end with a quiet lexer (no diagnostic captured, and the same tokens with the same kinds and flags as without quiet) and with a lexer that is not quiet (exactly the diagnostic it gives today). The sources: `''` (empty character constant), `"abc` (unterminated string literal), `'a` (unterminated character constant), the source of the existing unterminated-escape test in the same file (an opening quote, `a`, two backslashes, a new-line, another new-line, `x`: splicing removes one backslash and leaves the other before a new-line), whose message without quiet must be `unterminated escape sequence`, `/* x` (unterminated comment), a source with a NUL character between two tokens (the warning), and the three errors of `PPLex_scanIncludeName()` (no `<` or `"`, a missing terminator, an empty name). Also: after `PPLex_setQuiet(plex, false)` the lexer reports again, and quiet stays set across `PPLex_stopBuffer()` and a new `PPLex_startBuffer()`.

`tests/unit/test_pp_locations.c`:

`test_operator_locs`, with `op(tok)` = `SourceMgr_getOperatorLoc(sm, SourceMgr_getSpellingLoc(sm, tok->range.start))`, checked by line and column:
- `#define NUM(s) 12 ## s` / `NUM(zz)`: `op` of the token `12zz` is line 1 column 19.
- `#define S(x) #x` / `S(a)`: `op` of the token `"a"` is line 1 column 14.
- `#define EMPTY` / `#define F(x) x` / `F(EMPTY y)`: `op` of the leading white space token (spelled at the preprocessor's single space) is NULL, and `op` of `y` is NULL.
- Several scratch buffers: a source with `#define S(x) #x` on line 1, `#define T(x) # x` on line 2, and then 600 lines alternating `S(aaaaaaaaaaaaaaaaaaaa)` and `T(aaaaaaaaaaaaaaaaaaaa)`. Keep the spelling location of every string token in an array while preprocessing. After the last token, and again after `PP_stop()` and `PP_done()`, `SourceMgr_getOperatorLoc()` of each kept location is line 1 column 14 for the tokens of `S` and line 2 column 14 for the tokens of `T`. (The locations in the first scratch buffer are asked for after the preprocessor has moved on to the next one.)

New rows for `checkDiags` (format: `KIND L:C+N message`). For these rows also check, in the same test: the description of the output tokens (compare it before it is cleared, or with `checkPPDiags()`); that the primary location of every captured diagnostic is in the test buffer `test.c`, not in `<scratch space>`; and that a diagnostic with a range has the range starting at its primary location.

| Source | Expected diagnostics | Output |
|---|---|---|
| `#define P(a, b) a ## b` / `P(L, "abc` / `)` | `error 2:10 unterminated string literal` / `error 2:1+1 pasting formed 'L"abc', an invalid preprocessing token` / `note 1:19 expanded from macro 'P'` | `L "abc $` |
| `#define P(a, b) a ## b` / `P(L, '')` | `error 2:6+2 empty character constant` / `error 2:1+1 pasting formed 'L''', an invalid preprocessing token` / `note 1:19 expanded from macro 'P'` | `L '' $` |
| `#define P(a, b) a ## b` / `P(L, 'x')` | none | `L'x' $` |

`tests/filecheck/macro-diag-paste.check.c`: replace the expectations of the `WRAP(NUM(zz))` case by the three diagnostics of the spec's example (the error, the note at the `##`, `expanded from here` in `<scratch space>` with the text `12zz`), each with its source line and marker line anchored as the file does now, and add a stringified case: `#define S(x) #x` / `char *s = S(\q);` gives `unknown escape sequence '\q' in string literal` with its first line at the `S` of the use, a note `expanded from macro 'S'` at the `#`, and a note `expanded from here` in `<scratch space>` showing `"\q"` with the marker under `\q`. Match the scratch line number with `{{[0-9]+}}`. End the file with `// CHECK-NOT: expanded from`.

If a real result differs from these values, do not change the expectation to match: work out from the spec which is right, and report it.

- [ ] **Step 2: Run** the build and `all_tests pp`, the FileCheck tests. Expected: compile errors, then the new cases fail (no operator location; the old duplicate error located in `<scratch space>`).

- [ ] **Step 3: Implement** `PPLex_setQuiet()` (every diagnostic the lexer reports goes through the same switch), the new parameter of `PP_addScratchText()` and its three callers, and the error-flag test in `lexPasted()`. Update the doc-comments and the paragraph of the file comment of `src/PP.h` about tokens created by `#` and `##`.

- [ ] **Step 4: Run** `all_tests pp` in the debug and sanitizer builds, the FileCheck tests, and `/tmp/dz-audit/verify.sh`. Expected: all pass, `VERIFY: ALL OK`; the paste tests of `tests/unit/test_pp_ops.c` pass unedited.

- [ ] **Step 5: Measure** on `/tmp/ppbench/macro.c` and `plain.c` with the Release build (`cmake --build /tmp/dz-audit/build-gcc-Release --target subc`): `-E` and `-c`, best of 7, max RSS in MiB, against the numbers before this change: macro.c `-E` 1.52 s / 177 MiB, `-c` 1.17 s; plain.c `-E` 0.68 s, `-c` 0.16 s. From inside `/tmp/ppbench` (in a subshell), `-E` of both inputs must be byte-identical to `macro.old` and `plain.old`. Report the table. A slowdown beyond noise, or more than about 2 MiB more memory on macro.c, is a finding: report it and stop.

- [ ] **Step 6: Close the tracker issues** `01a26cc9-5a4a` and `01a26cc9-5a61` as fixed, each with a sentence saying what was done (run `dz help agents` first).

- [ ] **Step 7: Commit** `PP: Record the operator that made a token; re-lex pasted text quietly`.
