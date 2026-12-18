# The Feature Tests — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The preprocessor has `__has_feature`, `__has_extension` and `__has_include` built in, on every target, with Clang's rules.

**Architecture:** The three names join the predefined macros of `pp-builtin.def` as function-like ones, so `defined`, the "redefining builtin macro" warning and `-dM` treat them as they treat `__LINE__`. The expander handles an invocation itself: it reads the parenthesized operand, computes `0` or `1`, and returns that as a number made in the scratch buffer, like the token of `__LINE__`. `__has_feature` and `__has_extension` look their name up in two lists that the embedder sets before the first buffer; the driver sets none. `__has_include` is expanded only while the expression of `#if` or `#elif` is read, reads its operand as `#include` does, and asks the embedder's `find`.

**Tech Stack:** C11 as the project builds it, CMake + Ninja, the unit-test harness in `tests/unit`, the FileCheck tests, Python 3 for the sweep, GCC 13 and Clang 18 as oracles.

**Spec:** `doc/superpowers/specs/2026-12-17-pp-macos-headers-design.md`: "Part 1: the feature tests", "Testing", "Decisions". The spec wins over this plan; report any disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, allocate with the `xmalloc` family.
- `c99core` never touches the file system or process-wide state.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang. The code is also built with Apple clang 21, which no one can run here: initialize every local whose address is passed to a function taking a pointer to const, and name nothing `TARGET_OS_*`.
- Run `./utils/format.sh` before each commit. No line over 100 columns and no trailing white space, except RUN lines of FileCheck tests.
- Comments and the names of tests describe the code. They do not refer to a plan, a task, a table row, a review, a stage or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- Commit only your task's files with `git add <paths>`. Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- Message texts are exact; they are in the tables below.
- Every existing test passes without being edited, except the tests a task names.
- **Clang is the oracle** for how a valid input is read and expanded: run `clang -std=c11 -E -P` (Clang 18) on it. It is not the oracle for which names answer 1: that comes from the lists a test sets (Clang has its own features, and knows none called `alpha`). For the errors the tables are the oracle; where a table says "unlike Clang", it means it. If Clang reads a valid input differently than a table says, stop and report it.
- **The `$` marks of a table are not exact.** `PPFixture_run()` prints `$` for each `TOK_EOL`. Where an invocation spans lines, take the marks from what an ordinary macro with the same result gives for the same text (`#define ORD(x) 1`), and say so in the test.
- No measurable slowdown: Task 3 checks that the existing benchmarks stay within 1% of their instruction counts.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
ctest --test-dir cmake-build-debug --output-on-failure
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
```

Test conventions (see `tests/unit/PPFixture.h` and `tests/unit/test_pp_include.c` for working examples):

- `PPFixture_run()` describes the output: tokens separated by spaces, white space dropped, `$` for every `TOK_EOL`.
- `PPFixture_describeDiags()` describes diagnostics as `KIND L:C message`, with KIND one of `error`, `warning`, `note` and `fatal`, separated by ` / `; a note follows its diagnostic the same way. In an included file it is `KIND NAME:L:C message`.
- The fixture's include handler logs `F"name"@H` and `F<name>@H` for a `find` from the file with handle H, and `LN` for a load.
- Every row of a table is independent and gets a fresh fixture. The new test file has one helper that makes a row's fixture: `PPFixture_initUnstarted()`, then the row's lists (`PP_setFeatures()`) and files (`PPFixture_setFiles()`), then the row's definitions, if any, as a buffer of their own named `defs.c`, and then the row's text as `test.c`, both with `PPFixture_startBuffer()`. So the row's text starts at line 1. Do not use `PPFixture_initAfterDefs()` here: it initializes the fixture again and would lose the lists and the files.
- The columns in the tables are 1-based, as the fixture prints them.

## Review Focus

- **The fallback that Apple's and glibc's headers carry** (`#ifndef __has_feature` / `#define __has_feature(x) 0` / `#endif`): the group is skipped, without a diagnostic, and the built-in stays. Task 1 and Task 2 each have the row.
- **A program that defines one of the names itself** (`#define __has_include(x) 0`, which is also what the sweep does to a reference compiler): one warning, then the name is the user's macro everywhere, in `#if` too, and `find` is not called. Rows in both tasks.
- **`__has_include("x.h")` in an included file** finds a file next to that file: the includer handle passed to `find` is the handle of the file that contains the directive, also when the invocation comes out of a macro defined in another file. Task 2 has both unit rows, Task 3 a FileCheck test with real directories for the first.
- **An invocation that is cut off by the end of the line or of the file,** in the main file and in an included file without a final new-line: one error for the invocation (and, in an included file that ends there, the error for its open `#if`), the directive's group is not taken, and the lines that follow are read normally. Rows in both tasks.
- **A feature test in a line that is not read:** in a skipped group, and in an `#elif` after a group that was taken, nothing is reported whatever follows the name, and nothing is looked up. Rows in both tasks.

---

### Task 1: `__has_feature` and `__has_extension`

**Files:**
- Modify: `src/pp-builtin.def`, `src/PPInternal.h` (`PPPredefinedKind`), `src/PP.h` (the setter, two fields, the file comment), `src/PP.c` (the records, the setter), `src/PPExpand.c` (the expansion)
- Create: `tests/unit/test_pp_feature_tests.c`, exposing `int test_pp_feature_tests_main(void)`
- Modify: `tests/unit/CMakeLists.txt` (the source list and an `add_test` line), `tests/unit/consolidated_tests.c`
- Modify: `tests/unit/test_pp_dump.c`: `PP_getMacroNames()` lists every macro that is defined, the predefined ones too, so the two lists of names that this test spells out gain `__has_extension` and `__has_feature`. Nothing else in it changes.

**Interfaces:**
- Produces, in `src/PP.h`:

```c
/// Set the names for which __has_feature() and __has_extension() answer 1. May be called only
/// before the first PP_start() or PP_startFile(). Without a call both lists are empty.
/// \param features The names of the language features; may be NULL if \p featureCount is 0.
/// \param extensions The names of the extensions offered beyond them; may be NULL likewise.
/// The arrays and the characters of the names must stay valid until PP_done().
void PP_setFeatures(
    PP *pp,
    const StringRef *features,
    size_t featureCount,
    const StringRef *extensions,
    size_t extensionCount);
```

- Produces, for Task 2: two new kinds of `PPPredefinedKind`, `PP_PREDEF_HAS_FEATURE` and `PP_PREDEF_HAS_EXTENSION`; the entries `HAS_FEATURE` (`"__has_feature"`) and `HAS_EXTENSION` (`"__has_extension"`) of `pp-builtin.def`, whose records have `funcLike` set; and in `PPExpand.c` a static function that makes the result token, which Task 2 reuses:

```c
/// Replace \p tok, the name token of an invocation of the built-in function-like macro \p macro,
/// by the preprocessing number `0` or `1`, written as an expansion line that starts at the name
/// and ends at \p end. \return false if the expansion line is too long (reported; \p tok is
/// unchanged).
static bool makeFeatureTestResult(PP *pp, const PPMacro *macro, Token *tok, SMLoc end, bool value);
```

**The rules** (spec, "`__has_feature` and `__has_extension`"):

- In `expandNext()`, a function-like macro whose `predefined` is set is one of these. It does not go through `collectArgs()` and `substitute()`, and no context is pushed.
- The `(` is looked for as for any function-like macro (`findLParen()`). The operand is then read with `PP_readToken(pp, false)`, without macro expansion, white space and new-lines skipped. While it is read, `PP::collecting_` and `PP::collectingLoc_` are set as `collectArgs()` sets them, so a directive among the operand behaves as among the arguments of any macro.
- The operand is one identifier. The name looked up is its spelling; a spelling that starts and ends with `__` and is at least four characters long is looked up without the two pairs. `__has_feature` is 1 if the name is in the features; `__has_extension` if it is in the features or in the extensions.
- After an error, the tokens up to the `)` that closes the invocation are skipped (nested parentheses are matched; the end of the input stops the skipping), and the result is `0`. When no `(` follows the name, nothing after the name is consumed.
- Every error counts as an expansion error (`PP::expandErrors_`), so that an `#if` whose expression contains it is invalid, like after any other error of macro expansion.

**The errors.** `NAME` is the macro's name. Each row is one error, and the invocation gives `0`:

| Input | Diagnostic | Located at |
|---|---|---|
| `NAME` not followed by `(` | `missing '(' after 'NAME'` | the end of the name (the position after its last character) |
| `NAME()` | `too few arguments provided to function-like macro invocation` | the `)` |
| the first token is `(` | `nested parentheses not permitted in 'NAME'` | that `(` |
| the first token is anything else that is not an identifier, not `,` and not `)` | `builtin feature check macro requires a parenthesized identifier` | that token |
| a `,` first or right after the identifier | `too many arguments provided to function-like macro invocation` | the `,` |
| any other token after the identifier, `X` being the identifier's spelling | `missing ')' after 'X'`, with the note `to match this '('` at the `(` | that token |
| the end of the input before the `)` | `unterminated function-like macro invocation`, with the name's range | the name |

These are Clang's messages. Unlike Clang, subc reports one error for an invocation and gives `0` after every error (Clang answers for the identifier after `missing ')'`), and after a name without `(` it leaves the next token alone.

- [ ] **Step 1: Write the tests** in `tests/unit/test_pp_feature_tests.c`. A helper starts a fixture with `PPFixture_initUnstarted()`, calls `PP_setFeatures()` with the features `alpha` and `c_alignas` and the extension `beta` unless the row says "no lists", and then runs the row's definitions and text. The rows:

| Text | Output | Diagnostics |
|---|---|---|
| `__has_feature(alpha) __has_feature(beta) __has_feature(gamma)` | `1 0 0 $` | none |
| `__has_extension(alpha) __has_extension(beta) __has_extension(gamma)` | `1 1 0 $` | none |
| `__has_feature(__alpha__) __has_extension(__beta__) __has_feature(__alpha) __has_feature(alpha__) __has_feature(____)` | `1 1 0 0 0 $` | none |
| definitions `#define alpha nope`; text `__has_feature(alpha) __has_extension(alpha)` | `1 1 $` | none |
| no lists: `__has_feature(alpha) __has_extension(beta)` | `0 0 $` | none |
| `__has_feature(if) __has_feature(defined)` | `0 0 $` | none |
| `#if __has_feature(alpha)` / `yes` / `#else` / `no` / `#endif` | `yes $` | none |
| `#if __has_feature(beta) \|\| __has_extension(gamma)` / `yes` / `#else` / `no` / `#endif` | `no $` | none |
| `#if defined(__has_feature) && __has_feature(modules)` / `yes` / `#else` / `no` / `#endif` | `no $` | none |
| `#ifdef __has_feature` / `a` / `#endif` / `#if defined __has_extension && defined(__has_extension)` / `b` / `#endif` | `a $ b $` | none |
| `#ifndef __has_feature` / `#define __has_feature(x) 0` / `#endif` / `__has_feature(alpha)` | `1 $` | none |
| definitions `#define F(x) __has_feature(x)`; text `F(alpha) F(zz)` | `1 0 $` | none |
| definitions `#define ID(x) x`; text `ID(__has_feature(alpha))` | `1 $` | none |
| definitions `#define S(x) #x` and `#define T(x) S(x)`; text `S(__has_feature(alpha)) T(__has_feature(alpha))` | `"__has_feature(alpha)" "1" $` | none |
| definitions `#define CAT0(a,b) a##b` and `#define CAT(a,b) CAT0(a,b)`; text `CAT(__has_feature(alpha),0)` | `10 $` | none |
| `__has_feature /* c */ (` new-line ` alpha /* d */` new-line `) x` | `1 x` with the marks of an ordinary macro | none |
| `#if 0` / `#if __has_feature(` / `#endif` / `#elif 1` / `a` / `#elif __has_feature(` / `#endif` | `a $` | none |
| `int b = __has_feature;` | `int b = 0 ; $` | `error 1:22 missing '(' after '__has_feature'` |
| `__has_extension() + 1` | `0 + 1 $` | `error 1:17 too few arguments provided to function-like macro invocation` |
| `__has_feature(1) + 1` | `0 + 1 $` | `error 1:15 builtin feature check macro requires a parenthesized identifier` |
| `__has_feature("s") + 1` | `0 + 1 $` | the same message at 1:15 |
| `__has_feature((alpha)) + 1` | `0 + 1 $` | `error 1:15 nested parentheses not permitted in '__has_feature'` |
| `__has_feature(alpha b) + 1` | `0 + 1 $` | `error 1:21 missing ')' after 'alpha'` and the note `note 1:14 to match this '('` |
| `__has_feature(alpha, b) + 1` | `0 + 1 $` | `error 1:20 too many arguments provided to function-like macro invocation` |
| `__has_feature(,) + 1` | `0 + 1 $` | the same message at 1:15 |
| `x __has_feature(alpha` (the end of the buffer) | `x 0` and the mark the fixture gives | `error 1:3 unterminated function-like macro invocation` |
| `#if __has_feature` / `yes` / `#else` / `no` / `#endif` | `no $` | `error 1:18 missing '(' after '__has_feature'` only |
| `#if !__has_feature(1)` / `yes` / `#else` / `no` / `#endif` | `no $`: the expression is invalid, although `!0` is true | `error 1:20 builtin feature check macro requires a parenthesized identifier` only |
| `#if 1 \|\| __has_extension()` / `yes` / `#else` / `no` / `#endif` | `no $`, for the same reason | `error 1:26 too few arguments provided to function-like macro invocation` only |
| `#if __has_feature(alpha` / `yes` / `#endif` / `after` | `after $` | `error 1:5 unterminated function-like macro invocation` only |
| `#define __has_feature(x) 7` / `__has_feature(alpha)` | `7 $` | `warning 1:9 redefining builtin macro` |
| `#undef __has_extension` / `#ifdef __has_extension` / `a` / `#endif` / `#if __has_extension(alpha)` / `#endif` | empty | `warning 1:8 undefining builtin macro` / `error 5:5 function-like macro '__has_extension' is not defined` |
| `#undef __has_feature` / `#ifndef __has_feature` / `a` / `#endif` / `__has_feature(alpha)` | `a $ __has_feature ( alpha ) $` | `warning 1:8 undefining builtin macro` |
| `#define __has_extension` / `[__has_extension]` | `[ ] $` | `warning 1:9 redefining builtin macro` |

Also, not as rows: `PP_formatMacroDefinition()` returns false for the two names while they are the built-in ones and gives `__has_feature(x) 7` after the `#define` above (see `tests/unit/test_pp_dump.c` for the calls); the same included file gives the same results as the main file for the first and the unterminated row (the fixture's files, `test_pp_include.c` shows how), the unterminated one in a file without a final new-line.

- [ ] **Step 2: Register the test** in the three places, build, run `./cmake-build-debug/tests/unit/all_tests pp_feature_tests`, and see the rows fail.
- [ ] **Step 3: Implement.** In `pp-builtin.def`, document the two new values of `how`. In `PP_init()`, the records of the two kinds get `funcLike = true`. `PP_expandPredefinedText()` and `PP_predefinedConstText()` are not called for them (assert it in the first; the second returns NULL through the table, which is what keeps them out of `-dM`). The text of `0` and of `1` is made once per preprocessor in the scratch buffer, as the text of a predefined constant is.
- [ ] **Step 4: Run** the new tests, then `ctest --test-dir cmake-build-debug --output-on-failure`: everything passes.
- [ ] **Step 5: Update the file comment of `src/PP.h`:** a paragraph on the two macros next to the one on the predefined macros (what they expand to, that the operand is not expanded, where the names come from, that `#define` and `#undef` replace them like a predefined macro).
- [ ] **Step 6: Commit** — `PP: __has_feature and __has_extension`.

### Task 2: `__has_include`

**Files:**
- Modify: `src/pp-builtin.def`, `src/PPInternal.h`, `src/PP.h` (one field, the file comment), `src/PP.c`, `src/PPExpr.c` (`PP_evalCondition()`), `src/PPExpand.c`, `src/PPInclude.c` (the reading of a macro-expanded header name, shared)
- Test: `tests/unit/test_pp_feature_tests.c`; `tests/unit/test_pp_dump.c` (its two lists of names gain `__has_include`)

**Interfaces:**
- Consumes: Task 1's `makeFeatureTestResult()` and the way `expandNext()` reaches a built-in function-like macro.
- Produces: `PP_PREDEF_HAS_INCLUDE`, the entry `HAS_INCLUDE` (`"__has_include"`) of `pp-builtin.def`, and a field of `PP` that is true while `PP_evalCondition()` reads its expression.

**The rules** (spec, "`__has_include`"):

- **Outside the expression of `#if` and `#elif`**, an identifier `__has_include` that reaches `expandNext()` and names the built-in is not expanded: the error `'__has_include' must be used within a preprocessing directive` at the name, counted as an expansion error, and the identifier is returned as it is. Nothing after it is read. (An argument that is stringized or not used never reaches `expandNext()`, so it is no error.)
- **Inside it**, the `(` is looked for with `findLParen()`. Then:
  - If no context is active after the `(` (it came from the lexer), white space and comments are skipped with `PPLex_skipWhitespace()`, and if the next character is `<` or `"`, the header name is lexed with `PPLex_scanIncludeName()`: the operand as written, in which nothing is expanded. This is what `PP_processInclude()` does after the directive name.
  - In every other case the operand is the tokens up to the `)`, read with `PP_expandNext()` and put together as `processExpandedInclude()` in `src/PPInclude.c` puts together the operand of `#include`. Take the loop of that function out into a helper with two callers, declared in `src/PPInternal.h`, with this contract:
    - it reads tokens with `PP_expandNext()` and builds a header name by the existing rules (a string literal, or `<` up to `>`, the spelling of the tokens with one space where there was white space);
    - it writes the name into a `StringBuffer` that the caller passes, not into `PP::includeName_`: an invocation of `__has_include` can occur while another name is being built (`#define OUT <d/__has_include(H).h>` and `__has_include(OUT)`), so each invocation has storage of its own;
    - it always reads to the end of the input. A flag (for `__has_include`) makes it also stop at the `)` that closes the invocation: a `)` where the name should start, or one after the name or after a token that cannot start a name, not counting those that match a `(` read since. Inside `<`...`>` a `)` is part of the name;
    - it returns the form, the range of the name's first token, how the reading ended (a name; nothing at all; a first token that cannot start a name; a `<` without `>`), the range of the first token after a complete name if there was one (`#include` warns about it; for `__has_include` it is the token where the `)` was expected), and the token it stopped at; it reports nothing itself;
    - it neither begins nor ends the reading of a directive's tokens (`PP_beginDirectiveTokens()`, `PP_endDirectiveTokens()`), and it does not enter a file. `processExpandedInclude()` keeps doing those around it, and keeps its own diagnostics, texts and locations unchanged.
  - After the header name, white space aside, comes the `)`.
- The name is looked up only after the `)` has been read, with the handler's `find`, with `PP::fileHandle_` as the includer and no flag, and with the same assertions on the result as in `PP_enterInclude()`. Nothing is loaded. Without a handler the answer is `0`.
- The result is made with `makeFeatureTestResult()`.
- After an error the tokens up to the `)` that closes the invocation, or to the end of the line, are skipped, the result is `0`, and the error counts as an expansion error. When no `(` follows the name, nothing after the name is consumed, as in Task 1.

**The errors**, each one error:

| Input | Diagnostic | Located at |
|---|---|---|
| `__has_include` not followed by `(` | `missing '(' after '__has_include'` | the end of the name |
| the operand is missing or does not start a header name (`__has_include()`, `__has_include(1)`, a macro that expands to `1`) | `expected "FILENAME" or <FILENAME>` | the token, or the end of the line |
| `<>` or `""` | `empty filename` | the header name |
| a `<` without its `>` on the line | what `#include` reports for the same operand today (as written: the lexer's error; expanded: `expected '>'` with the note `to match this '<'`) | as for `#include` |
| something else than `)` after the header name, the end of the line included | `missing ')' after '__has_include'`, with the note `to match this '('` at the `(` | that token, or the end of the line |

- [ ] **Step 1: Write the tests.** The fixture's files are `a.h` (`int a;`) and `inc.h` (three lines: `#if __has_include("a.h")`, `in_inc`, `#endif`), unless the row says otherwise. The fixture's handle of a file is its index in the list plus one, and the main file has 0. "yes/no" stands for the five lines `#if EXPR` / `yes` / `#else` / `no` / `#endif`.

| Text | Output | Diagnostics | Log |
|---|---|---|---|
| yes/no with `__has_include(<a.h>)` | `yes $` | none | `F<a.h>@0` |
| yes/no with `__has_include("a.h")` | `yes $` | none | `F"a.h"@0` |
| yes/no with `__has_include(<no.h>)` | `no $` | none | `F<no.h>@0` |
| yes/no with `__has_include ( /* c */ <a.h> )` | `yes $` | none | `F<a.h>@0` |
| yes/no with `__has_include(<a.h>) && __has_include("no.h")` | `no $` | none | `F<a.h>@0 F"no.h"@0` |
| definitions `#define H <a.h>`; yes/no with `__has_include(H)` | `yes $` | none | `F<a.h>@0` |
| definitions `#define Q "a.h"`; yes/no with `__has_include(Q)` | `yes $` | none | `F"a.h"@0` |
| definitions `#define HAS(h) __has_include(h)`; yes/no with `HAS(<a.h>)` | `yes $` | none | `F<a.h>@0` |
| definitions `#define ID(x) x`; yes/no with `ID(__has_include(<a.h>))` | `yes $` | none | `F<a.h>@0` |
| definitions `#define a nope`; yes/no with `__has_include(<a.h>)` | `yes $` | none | `F<a.h>@0` |
| definitions `#define a nope` and `#define ID(x) x`; yes/no with `ID(__has_include(<a.h>))` | `no $` | none | `F<nope.h>@0` |
| definitions `#define CAT0(a,b) a##b` and `#define CAT(a,b) CAT0(a,b)`; yes/no with `CAT(__has_include(<a.h>),0) == 10` | `yes $` | none | `F<a.h>@0` |
| yes/no with `0 && __has_include(<a.h>)` | `no $` | none | `F<a.h>@0` |
| `#if 0` / `#if __has_include(<a.h>)` / `#endif` / `#elif 1` / `x` / `#elif __has_include(` / `#endif` | `x $` | none | empty |
| `#if 0` / `#elif __has_include(<a.h>)` / `yes` / `#endif` | `yes $` | none | `F<a.h>@0` |
| `#include "inc.h"` | `in_inc $` | none | `F"inc.h"@0 L2 F"a.h"@2` |
| files `a.h`, `defs.h` (`#define PROBE __has_include("a.h")`) and `user.h` (`#if PROBE` / `in_user` / `#endif`); text `#include "defs.h"` / `#include "user.h"` | `in_user $` | none | the `find` of `"a.h"` has the handle of `user.h`, not that of `defs.h` |
| `#if defined(__has_include) && defined __has_include` / `a` / `#endif` | `a $` | none | empty |
| no handler: yes/no with `__has_include(<a.h>)` | `no $` | none | — |
| `#ifdef __has_include` / `a` / `#endif` / `#ifndef __has_include` / `#define __has_include(x) 0` / `#endif` / yes/no with `__has_include(<a.h>)` | `a $ yes $` | none | `F<a.h>@0` |
| `#define __has_include(x) 0` / yes/no with `__has_include(<a.h>)` | `no $` | `warning 1:9 redefining builtin macro` | empty |
| `int x = __has_include(<a.h>);` | `int x = __has_include ( < a . h > ) ; $` | `error 1:9 '__has_include' must be used within a preprocessing directive` | empty |
| `#include __has_include(<a.h>)` | empty | that error, at 1:10, and no other | empty |
| `#if 1` / `#endif` / `__has_include("a.h")` | `__has_include ( "a.h" ) $` | `error 3:1 '__has_include' must be used within a preprocessing directive`: the expression of line 1 is over | empty |
| `#if 1 +` / `#endif` / `__has_include("a.h")` | `__has_include ( "a.h" ) $` | the error that `#if 1 +` gets today, then the same error at 3:1: it is over after an invalid expression too | empty |
| `#line __has_include(<a.h>)` | empty | that error, at 1:7, and no other (an expansion error cancels `#line`) | empty |
| definitions `#define S(x) #x` and `#define DROP(x) 1`; text `S(__has_include(<a.h>)) DROP(__has_include(<a.h>))` | `"__has_include(<a.h>)" 1 $` | none | empty |
| yes/no with `__has_include` | `no $` | `error 1:18 missing '(' after '__has_include'` only | empty |
| yes/no with `__has_include \|\| __has_include("a.h")` | `no $` | `error 1:18 missing '(' after '__has_include'` only: the second invocation is not swallowed | `F"a.h"@0` |
| yes/no with `__has_include(1) \|\| __has_include("a.h")` | `no $` | `error 1:19 expected "FILENAME" or <FILENAME>` only: the skipping ends at the first invocation's `)` | `F"a.h"@0` |
| yes/no with `1 \|\| __has_include(1)` | `no $`: the expression is invalid, although its value would be true | `error 1:24 expected "FILENAME" or <FILENAME>` only | empty |
| yes/no with `__has_include(` | `no $` | `error 1:19 expected "FILENAME" or <FILENAME>` only | empty |
| yes/no with `__has_include()` | `no $` | the same message at 1:19 (the `)`), only | empty |
| yes/no with `__has_include(1)` | `no $` | the same message at 1:19, only | empty |
| definitions `#define H 1`; yes/no with `__has_include(H)` | `no $` | `error 1:19 expected "FILENAME" or <FILENAME>` and the note that `#include H` gets today for a token from a macro of `defs.c` (`note defs.c1 expanded from macro 'H'` in the fixture's form) | empty |
| yes/no with `__has_include(<>)`, and with `__has_include("")` | `no $` | `error 1:19 empty filename` only | empty |
| yes/no with `__has_include(<a.h)` (written: no `>` on the line) | `no $` | `error 1:24 expected '>'` / `note 1:19 to match this '<'` | empty |
| definitions `#define LT <`; yes/no with `__has_include(LT a.h)` | `no $` | `error 1:26 expected '>'` / `note 1:19 to match this '<'` / `note defs.c< expanded from macro 'LT'` | empty |
| yes/no with `__has_include(<a.h>` | `no $` | `error 1:24 missing ')' after '__has_include'` / `note 1:18 to match this '('` | empty |
| yes/no with `__has_include("a.h" x)` | `no $` | `error 1:25 missing ')' after '__has_include'` / `note 1:18 to match this '('` | empty |
| file `cut.h`: `#if __has_include(<a.h>` as its only line, without a final new-line; text `#include "cut.h"` / `after` | `after $` | `error cut.h:1:24 missing ')' after '__has_include'` / `note cut.h:1:18 to match this '('` / `error cut.h:1:2 unterminated conditional directive` | — |
| `#undef __has_include` / `#ifdef __has_include` / `a` / `#endif` / yes/no with `__has_include(<a.h>)` | `no $` | `warning 1:8 undefining builtin macro` / `error 5:5 function-like macro '__has_include' is not defined` | empty |

- [ ] **Step 2: Run them and see them fail.**
- [ ] **Step 3: Implement.** `PP_evalCondition()` sets the field before it reads the first token and clears it after `PP_endDirectiveTokens()`, on every path.
- [ ] **Step 4: Run** the new tests and `ctest`: everything passes. In particular every row of `test_pp_include.c` about a macro-expanded operand still passes unchanged.
- [ ] **Step 5: Update the file comment of `src/PP.h`** (where the macro works, how its operand is read, that `find` is called whenever it is expanded, the error elsewhere) and the comment of `PPIncludeHandler::find` in `src/PPInclude.h` (it is also called for `__has_include`, without a `load`).
- [ ] **Step 6: Commit** — `PP: __has_include`.

### Task 3: The driver, the sweep and the measurements

**Files:**
- Create: `tests/filecheck/has-include.check.c`, `tests/filecheck/feature-tests.check.c`, `tests/filecheck/Inputs/has-include/inc/found.h`, `tests/filecheck/Inputs/has-include/inc/asks.h`, `tests/filecheck/Inputs/has-include/inc/sibling.h`
- Modify: `utils/sweep-expected.txt`

**Interfaces:**
- Consumes: the finished preprocessor of Tasks 1 and 2. The driver is not changed: it sets no lists.

- [ ] **Step 1: `tests/filecheck/has-include.check.c`**, with the whole-output bracket of the `include-*.check.c` tests. `found.h` and `sibling.h` each declare one variable; `asks.h` holds `#if __has_include("sibling.h")` / `int asks_found_sibling;` / `#endif`. Two RUN lines, status 0 and nothing on stderr in both:
  - `-E -nostdinc -I %S/Inputs/has-include/inc`: `__has_include(<found.h>)` and `__has_include("found.h")` are true (the quoted form goes on to the `-I` directories), `__has_include(<missing.h>)` is false, and nothing of `found.h` is in the output (it is not read).
  - `-E -nostdinc -DNO_DIRS`, with no `-I`: under `#ifdef NO_DIRS` the test file asks `__has_include("sibling.h")`, which is false (its own directory has none), and includes `"Inputs/has-include/inc/asks.h"`, which prints `int asks_found_sibling;`: the file next to the asking file is found, through nothing but the includer.
- [ ] **Step 2: `tests/filecheck/feature-tests.check.c`:**
  - `-E`: `int a = __has_feature(c_alignas) + __has_extension(c_alignas);` prints `int a = 0 + 0;`.
  - `-E -dM` on the same file: no line contains `__has_feature`, `__has_extension` or `__has_include` (`CHECK-NOT`), and `#define __STDC__ 1` is there.
  - `-E -undef`: `#ifdef` of each of the three is true.
  - `-E -D'__has_feature(x)=1'`: the warning `<command-line>:1:9: warning: redefining builtin macro`, and `__has_feature(q)` prints `1`.
  - A file that uses `__has_include` in text: the error, status 1.
- [ ] **Step 3: Prove both tests can fail** (for example by making `find` always answer "found" in the expander, and by listing the names in `-dM`), and restore.
- [ ] **Step 4: The sweep.** Remove the line of `sys/mount.h` from `utils/sweep-expected.txt`. Build a Release subc under `/tmp` and run the four native sweeps of `CLAUDE.md` (x86-64 with `gcc` and with `clang`; AArch64 with `aarch64-linux-gnu-gcc` and with `clang --target=aarch64-linux-gnu`, both with `--subc-arg=--target=aarch64-linux-gnu`), each with `--promised utils/sweep-promised.txt --expected utils/sweep-expected.txt`. Before this plan they gave 1210 same / 2 different / 173 skipped for x86-64 and 1179 / 2 / 168 for AArch64. Expected now: `SWEEP: OK` four times, with one header more that is the same and one less that differs. Report the four lines of counts. If any other header changes its verdict, do not list it: report it with the smallest input that shows the difference.
- [ ] **Step 5: Benchmarks.** As in the earlier plans: Release builds of the commit before this plan's first commit and of the tip under `/tmp`; `/tmp/ppbench/measure.sh <binary>` for both from inside `/tmp/ppbench` (in a subshell), and the include benchmark trees of `/tmp/ppbench/gen-include.py`. Report every instruction count. Required: each within 1% of the baseline. If one is over, find the cause with `perf` and fix it in the commit of the task that caused it, or report it.
- [ ] **Step 6: Run everything** (`ctest`, the FileCheck tests) and **commit** — `tests, utils: The feature tests in the driver and in the sweep`.
