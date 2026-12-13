# #undef, #error and Reserved Macro Names Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The preprocessor executes `#undef` and `#error`, and diagnoses `#define`/`#undef` of `defined` and of the predefined macro names.

**Architecture:** Two new directive handlers in `src/PPDirective.c` and a check of the macro name shared by `#define` and `#undef`. `#error` lexes the rest of its line with the lexer made quiet and builds its message from the tokens.

**Tech Stack:** C11, CMake + Ninja, the unit-test harness in `tests/unit` and the FileCheck tests.

**Spec:** `doc/superpowers/specs/2026-12-13-pp-undef-error-design.md`. The spec wins over this plan; report any disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function and field, private fields end in `_`, allocate with the `xmalloc` family, no state outside `SourceMgr` and `PP`.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang.
- Run `./utils/format.sh` before each commit.
- Comments describe the code. They do not refer to a plan, a task, a review or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- Message texts, exactly: `macro name missing`, `macro name must be an identifier`, `extra tokens at end of #undef directive`, `'defined' cannot be used as a macro name`, `redefining builtin macro`, `undefining builtin macro`, `ISO C requires whitespace after the macro name`.
- Every existing test passes without being edited, except a test that pins the text `ISO C99 requires whitespace after the macro name`.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
/tmp/dz-audit/verify.sh                                      # gcc+clang, Debug+Release, ctest, FileCheck (about 15 min)
cmake --build /tmp/dz-audit/build-san && /tmp/dz-audit/build-san/tests/unit/all_tests <pattern>   # ASan+UBSan
```

## Review Focus

1. The record of an undefined macro must never be reused: an expansion that started before the `#undef` still marks it disabled. Cases 11 and 12 show a wrong result if it is reused; case 13 stops the preprocessor while such an expansion is in progress.
2. The lexer must be quiet only for the tokens of the `#error` line, and report again afterwards. Case 22 and `test_error_quiet_ends`.
3. A comment that continues on the next line belongs to the `#error` directive, and the line after it does not. Case 19.
4. A reserved-name warning must not stop the directive from taking effect, and the `defined` error must stop it. Cases 27 to 30.
5. A name that only resembles a predefined one must not be reserved. Case 31.

---

### Task 1: `#undef`, `#error`, reserved names

**Files:**
- Modify: `src/PPDirective.c`, `src/pp-kw.def` (or a new `.def` file for the reserved names), `src/PP.h` (the keyword fields come from the `.def` file; the file comment says what is implemented), `src/SourceMgr.h` (the new warning ID and the comment of `WARN_OBJMACRO_NO_SPACE`)
- Test: a new `tests/unit/test_pp_directives.c` registered as `pp_directives`; `tests/unit/PPFixture.{h,c}`, `tests/unit/test_pp_locations.c` (the diagnostic helpers move); FileCheck tests `tests/filecheck/pp-error.check.c`, `pp-undef.check.c`, `pp-reserved-names.check.c`, `driver-defines-reserved.check.c`
- Tracker: a comment on `dz` issue `01a25896-9379`

**Interfaces:**
- Consumes: `PPLex_setQuiet()` (exists); `checkDiagsOutput()` and `checkDiags()` of `tests/unit/test_pp_locations.c`.
- Produces: `WARN_BUILTIN_MACRO_REDEFINED` in `WarningID`. In `tests/unit/PPFixture.h`, `checkDiagsOutput()` and `checkDiags()` moved there (not copied), no longer `static`, plus `PPFixture_initLen(PPFixture *f, const char *src, size_t len)` and `checkDiagsOutputLen(const char *src, size_t len, const char *expected, const char *output)` for a source that contains NUL characters; the existing string versions call them with `strlen()`.

Decisions:
- `#undef` removes the name from `PP::macros_` and leaves the `PPMacro` record allocated. Nothing is returned to `PP::macroPool_` before `PP_done()`.
- One function checks a macro name for both directives: it reports the `defined` error (the caller then skips the directive), or the builtin-name warning (the caller goes on), and the existing `__VA_ARGS__` warning.
- The reserved names are interned once in `PP_init()`, like the other preprocessor keywords, and compared by pointer.
- `#error`: make `PP::lex_` quiet, lex the tokens up to the `TOK_EOL` or `TOK_EOF` that ends the directive, make the lexer report again, then report with `SourceMgr_reportError()` at the `error` identifier, the message passed through `"%s"`. The message is built in a `StringBuffer`: each token's spelling, with every NUL byte in it replaced by a space, preceded by one space if it is not the first token of the message and a `TOK_WHITESPACE` token came between it and the one before.
- The moved `checkDiagsOutput()` keeps its check that every diagnostic is located in the test buffer, extended to accept a location in a continuation buffer whose base buffer (`SourceBuffer_getBaseBuffer()`) is the test buffer: a directive on a spliced line is lexed there.

- [ ] **Step 1: Move the helpers and add the warning ID.** Move `checkDiagsOutput()` and `checkDiags()` to `tests/unit/PPFixture.{h,c}` with the extension above; add `WARN_BUILTIN_MACRO_REDEFINED` to `WarningID` with a doc-comment. Build and run `all_tests pp`: everything passes as before.

- [ ] **Step 2: Write the failing tests** in `tests/unit/test_pp_directives.c`, with `checkDiagsOutput(source, diagnostics, output)` (diagnostics as `KIND L:C+N message` joined by ` / `; output as described by `PPFixture_run()`). In the tables `/` separates source lines, and every source ends with a new-line unless the row says otherwise.

`test_undef`:

| # | Source | Diagnostics | Output |
|---|---|---|---|
| 1 | `#define A 1` / `#undef A` / `A` | none | `A $` |
| 2 | `#define F(x) x` / `#undef F` / `F(1)` | none | `F ( 1 ) $` |
| 3 | `#undef NOPE` / `x` | none | `x $` |
| 4 | `#undef` / `x` | `error 1:7 macro name missing` | `x $` |
| 5 | `#undef 3` / `x` | `error 1:8 macro name must be an identifier` | `x $` |
| 6 | `#define FOO 1` / `#undef FOO extra` / `FOO` | `warning 2:12 extra tokens at end of #undef directive` | `FOO $` |
| 7 | `#undef __VA_ARGS__` | `warning 1:8 __VA_ARGS__ can only appear in the expansion of a variadic macro` | empty |
| 8 | `#define A 1` / `#undef A` / `#define A 2` / `A` | none | `2 $` |
| 9 | `#define F(x) [x]` / `F(1` / `#undef F` / `) F(2)` | none | `[ 1 ] F ( 2 ) $` |
| 10 | `#define F(x) [x]` / `F(1` / `#undef F` / `#define F(x) <x>` / `) F(2)` | none | `[ 1 ] < 2 > $` |
| 11 | `#define F(x) F(x)` / `F(1` / `#undef F` / `#define F(x) <x>` / `) F(2)` | none | `< 1 > < 2 > $` |
| 12 | `#define F(x) G(x)` / `F(1` / `#undef F` / `#define G(x) <x>` / `) G(2)` | none | `< 1 > < 2 > $` |

Cases 11 and 12 are the ones that show a reused record: with the record of the old `F` handed to the new definition, the expansion in progress would disable the new macro, and the outputs would be `F ( 1 ) < 2 > $` and `G ( 1 ) < 2 > $`.

Case 13, `test_undef_stop` (it includes `PPInternal.h` to look at the preprocessor's state): `#define F(x) a b c` / `marker` / `F(1` / `#undef F` / `)`.
- Read tokens up to `marker`; `old = PP_findMacro()` of `F` is not NULL.
- Read on to the first `a`: no diagnostic has been captured, `PP_findMacro()` of `F` is NULL, `old->disabled` is true and the context stack (`PP::ctx_`) is not empty.
- `PP_stop()`: the context stack is empty and `old->disabled` is false.
- `PP_done()`. The test also runs in the sanitizer build.

`test_error`:

| # | Source | Diagnostics | Output |
|---|---|---|---|
| 14 | `#error this is "an error 'x` / `y` | `error 1:2 this is "an error 'x` | `y $` |
| 15 | two spaces, `#`, two spaces, `error   spaced   out   /* c */ text`, two spaces | `error 1:6 spaced out text` | empty |
| 16 | `#error a+b  -  c` | `error 1:2 a+b - c` | empty |
| 17 | `#error` | `error 1:2 ` (an empty message) | empty |
| 18 | `#define M 5` / `#error M is M` | `error 2:2 M is M` | empty |
| 19 | `#error before /* comment` / `*/ after` / `next` | `error 1:2 before after` | `next $` |
| 20 | `#error a \` (a splice) / `b` / `z` | `error 1:2 a b` | `z $` |
| 21 | `#error a \` (a splice) / `b` with no new-line at the end of the buffer | `error 1:2 a b` | empty |
| 22 | `#error 'x` / `'y` | `error 1:2 'x / error 2:3 unterminated character constant` | `'y $` |
| 23 | `#error abc` CR LF / `x` CR LF | `error 1:2 abc` | `x $` |
| 24 | `#error a`, a NUL character, `b c` (a source given with its length) | `error 1:2 a b c` | empty |
| 26 | `#error "a`, a NUL character, `b" tail` (a source given with its length) | `error 1:2 "a b" tail` | empty |
| 25 | `#define F(x) [x]` / `F(1` / `#error trouble` / `) F(2)` | `error 3:2 trouble` | `[ 1 ] [ 2 ] $` |

In case 22 the unmatched quote of the `#error` line reports nothing, and the one on the next line is reported as usual: the lexer is quiet for the directive only. `test_error_quiet_ends` asserts the same after a `#error` that is the last line of the buffer, and after one among macro arguments: a following `'y` is reported.

`test_reserved_names`:

| # | Source | Diagnostics | Output |
|---|---|---|---|
| 27 | `#define defined 1` / `defined` | `error 1:9 'defined' cannot be used as a macro name` | `defined $` |
| 28 | `#undef defined` | `error 1:8 'defined' cannot be used as a macro name` | empty |
| 29 | `#define __LINE__ 3` / `__LINE__` | `warning 1:9 redefining builtin macro` | `3 $` |
| 30 | `#define __STDC__ 2` / `#undef __STDC__` / `__STDC__` | `warning 1:9 redefining builtin macro / warning 2:8 undefining builtin macro` | `__STDC__ $` |
| 31 | `#define __STDC_FOO__ 1` / `#undef __LINE` | none | empty |

- For each of the 19 names of the spec's list, `#undef NAME` gives exactly `warning 1:8 undefining builtin macro`.
- With `WARN_BUILTIN_MACRO_REDEFINED` set to `WARN_STATE_DISABLED` (through `SourceMgr_setWarningState()` on the fixture's `SourceMgr` before preprocessing), case 29 gives no diagnostic and the output `3 $`; with `WARN_STATE_ERROR` it gives `error 1:9 redefining builtin macro` and the output `3 $`.

`test_other_directives`:
- `#define A+1` / `A` gives `warning 1:10 ISO C requires whitespace after the macro name` and the output `+ 1 $`.
- `#if 1` gives `error 1:2 invalid preprocessing directive`.

FileCheck tests, with the message line, the source line and the marker line of each diagnostic, anchored with `{{^}}...{{$}}` as `tests/filecheck/macro-diag-body.check.c` does:
- `pp-error.check.c`: cases 14, 15 and 17, and a line after them that must still be preprocessed (run with `-E`; check the diagnostics and that the following line is in the output);
- `pp-undef.check.c`: cases 4, 5 and 6;
- `pp-reserved-names.check.c`: cases 27, 29 and 30;
- `driver-defines-reserved.check.c`: a `-D__LINE__=3` option, with the warning located in the buffer of that option (see `tests/filecheck/driver-defines.check.c` for how such a test is run).

Write the expected text from the rules of the spec, then compare with the real output. If a real result differs from the values of this plan, do not change the expectation to match: work out from the spec which is right, and report it.

- [ ] **Step 3: Run** the build and `all_tests pp_directives`. Expected: the new directives fail with `invalid preprocessing directive`, the reserved names with no diagnostic, the reworded message with its old text.
- [ ] **Step 4: Implement** the two handlers, the name check and the rewording. Update the file comments of `src/PPDirective.c` and `src/PP.h` (the lists of what is and is not implemented).
- [ ] **Step 5: Run** `all_tests pp` in the debug and sanitizer builds, the FileCheck tests, and `/tmp/dz-audit/verify.sh`. Expected: all pass, `VERIFY: ALL OK`, no sanitizer report.
- [ ] **Step 6: Tracker.** `dz comment 01a25896-9379 -m "..."`: `#undef`, `#error`, the reserved macro names and the "ISO C99" wording are done (run `dz help agents` first). The issue stays open.
- [ ] **Step 7: Commit** `PP: #undef, #error, and reserved macro names`.
