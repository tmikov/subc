# Preprocessor Extensions for the Linux Headers — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The preprocessor accepts what the headers of glibc and the Linux kernel use beyond C11: named variadic parameters with the comma rule, `#warning`, `#include_next`, and all of C11's pragma handling (`#pragma`, `_Pragma`) with `#pragma once`.

**Architecture:** Each extension is built from end to end. Macro definitions learn a named variable parameter, and the paste operator learns the comma rule. `#include_next` is a flag on the existing `find` call, which the search library answers from the place of the including file. A pragma becomes a run of tokens between `TOK_PRAGMA` and `TOK_PRAGMA_END` in the stream of `PP_next()`; the `-E` printer prints a run as a `#pragma` line, and `#pragma once` is consumed inside the preprocessor through the table of entered files that include guards already use. A script sweeps the real headers of the machine and compares subc with a reference compiler.

**Tech Stack:** C11 as the project builds it, CMake + Ninja, the unit-test harness in `tests/unit`, the FileCheck tests, Python 3 for the sweep script, GCC 13 and Clang 18 as oracles.

**Spec:** `doc/superpowers/specs/2026-12-16-pp-linux-headers-design.md`: "Part 2: the preprocessor extensions", "The sweep", "Testing", "Decisions". The spec wins over this plan; report any disagreement. Stage 1 is described in `doc/superpowers/specs/2026-12-15-pp-include-design.md`.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, allocate with the `xmalloc` family.
- `c99core` never touches the file system or process-wide state. `incsearch` reaches files only through its `FileAccess`.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang.
- Run `./utils/format.sh` before each commit. No line over 100 columns and no trailing white space, except RUN lines of FileCheck tests.
- Comments and the names of tests describe the code. They do not refer to a plan, a task, a table row, a review, a stage or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- Commit only your task's files with `git add <paths>`. Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- Message texts are exact; they are in the tables below.
- Every existing test passes without being edited, except the tests a task names.
- **Clang is the oracle.** Where a table says "as Clang", run `clang -E` (Clang 18) on the input, and take the token sequence, the diagnostics and the exit status from it. Where subc deliberately differs, the table says so and gives the expected result. If Clang's result contradicts a result written in a table, stop and report it; do not adapt silently.
- **Tables give outputs in the fixture's form, and that form is exact.** If a run of the finished code gives another sequence of `$` (new-line) marks than a table, do not change ordinary new-line behaviour to match the table: work out which is right from the rule that every source line that produced tokens ends with a `TOK_EOL`, and report it.
- No measurable slowdown: Task 8 checks that the existing benchmarks stay within 1% of their instruction counts.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
ctest --test-dir cmake-build-debug --output-on-failure
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
```

Test conventions used below:

- `PPFixture_run()` describes the output of the preprocessor: tokens separated by spaces, white space dropped, `$` for every `TOK_EOL`. A source line whose tokens were all consumed (by a macro invocation that ends on it, or by `_Pragma`) still gives its `$`; a directive line gives none. Task 5 adds `#pragma[` for `TOK_PRAGMA` and `]` for `TOK_PRAGMA_END`.
- `PPFixture_describeDiags()` describes diagnostics as `KIND L:C message`, separated by ` / `; in an included file `KIND NAME:L:C message`.
- The fixture's include handler logs `F"name"@H` (find of a quoted name from the file with handle H), `F<name>@H`, and `L<handle>` (load). Task 4 adds `N` in place of `F` for a find with `PP_INCLUDE_FLAG_NEXT`.
- Every row of a table is independent: it gets a fresh fixture, so that no macro of one row reaches another. Where a table has shared macro definitions, each row's fixture first runs them as a buffer of their own (`PPFixture_initUnstarted()` and `PPFixture_startBuffer()`) and then the row's text as a second buffer, so that the row's own text starts at line 1. Only the rows that say they test what survives across buffers reuse a fixture.
- Whole-output FileCheck tests use the bracket `{ echo BEGIN; %subc ... 2>&1; echo "status=$?"; echo END; } | %filecheck %s` with anchored lines, like the existing `include-*.check.c` tests.

## Review Focus

- A macro defined in one of the new forms and invoked across lines, with comments, or with nested invocations as arguments: the result is the same as on one line.
- An extension inside a skipped group (`#if 0`): it is ignored and reports nothing, whatever follows the directive name.
- An extension at the very end of a file without a final new-line, in the main file and in an included file.
- `#include_next` and `#pragma once` in a file reached under two names, through two directories, or through a symbolic link.
- A pragma or `_Pragma` next to an include guard, to `#line`, and at the first and last line of a file: the `-E` output stays readable by GCC and Clang (`gcc -fpreprocessed -fsyntax-only` or `clang -x cpp-output -fsyntax-only` report no error about a line marker).

---

### Task 1: Named variadic parameters

**Files:**
- Modify: `src/PPInternal.h` (`PPMacro`), `src/PPDirective.c` (`parseParameterList()`, `collectReplacementList()`, `equalMacros()`), `src/PP.h` (file comment: the list of what is implemented)
- Test: `tests/unit/test_pp_macros.c`

**Interfaces:**
- Produces: `PPMacro` gains `bool namedVariadic;` — true if the variable arguments are named by a parameter written `name...`. Its name is stored in `PP::paramNames_` right after the `paramCount` named ones, at index `paramStart + paramCount`; for a macro without a named variable parameter nothing is stored there. In the replacement list the name becomes `TOK_PP_MACRO_VA_ARGS` with `u.ppParamIndex == paramCount`, exactly as `__VA_ARGS__` does in a macro declared with `...`.

Rules:

- `name...` (white space is allowed between the name and the `...`) must be followed by `)`. Otherwise it is the error the code already reports after a plain `...`: `expected ')' after '...' in macro parameter list`, at the offending token.
- The name must differ from the earlier parameters: the existing error `duplicated macro parameter name 'a'`.
- In such a macro, `__VA_ARGS__` in the replacement list is an ordinary identifier and gets the existing warning (`__VA_ARGS__ can only appear in the expansion of a variadic macro`), at the definition.
- `#name` and `name ## x` work as for `__VA_ARGS__`.
- Two definitions are the same only if `namedVariadic` is equal and, when set, the names are equal.

- [ ] **Step 1: Write the failing tests** as a test function for named variadic parameters, named like its neighbours.

| Source | Expected output | Diagnostics |
|---|---|---|
| `#define f(a, args...) g(a, args) h(#args)` then `f(1) f(1, 2, 3) f(1,)` | `g ( 1 , ) h ( "" ) g ( 1 , 2 , 3 ) h ( "2, 3" ) g ( 1 , ) h ( "" ) $` | the existing warning for `f(1)` only (`ISO C requires at least one argument ...`) |
| `#define v(args...) args` then `v() v(1,2) v((a,b),c)` | `1 , 2 ( a , b ) , c $` | none (an empty argument is given for `v()`) |
| `#define w(args ...) [args]` then `w(x)` | `[ x ] $` | none |
| `#define v(args...) __VA_ARGS__ args` then `v(1)` | `__VA_ARGS__ 1 $` | one warning at the `__VA_ARGS__` of the definition |
| `#define z(args..., b) args` | (nothing) | `error 1:18 expected ')' after '...' in macro parameter list` |
| `#define r(a, a...) 1` | (nothing) | `error 1:14 duplicated macro parameter name 'a'` |
| `#define s(x...) x` / `#define s(x...) x` | (nothing) | none: the same definition |
| `#define s(x...) x` / `#define s(y...) y` | (nothing) | the existing redefinition warning with its note |
| `#define s(x...) 1` / `#define s(...) 1` | (nothing) | the existing redefinition warning with its note |
| `#define n(a, b...) a ## b` then `n(x, y z)` | `xy z $` | none |
| `#define c(x...) #x` then `c( a , "b" )` | as Clang | as Clang |

- [ ] **Step 2: Run them and see them fail** with `expected ',' or ')' in macro parameter list`.
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run the suite, then `ctest`.** All pass.
- [ ] **Step 5: Commit** — `PP: Named variadic parameters`.

### Task 2: The comma rule

**Files:**
- Modify: `src/PPInternal.h` (`PPArgs`), `src/PPExpand.c` (`collectArgsUntracked()`, `pasteOperator()`), `src/PP.h` (file comment)
- Test: `tests/unit/test_pp_ops.c`

**Interfaces:**
- Consumes: Task 1's named variable parameter (`TOK_PP_MACRO_VA_ARGS` either way).
- Produces: `PPArgs` gains `bool vaOmitted;`. `collectArgsUntracked()` assigns it on every collection (the records are reused, not zeroed): true for a variadic macro when the invocation has no argument for the variable parameter, that is when the number of arguments collected equals `paramCount` (the case that gets the "requires at least one argument" warning today), or when `paramCount == 0` and the single argument has no tokens (`g()`, `g( )`); false otherwise.

Rule, in `pasteOperator()`, when the macro is variadic, the right operand of the `##` is the variable parameter (`TOK_PP_MACRO_VA_ARGS`) and the left operand (the last token of the expansion so far, after dropping white space) is a comma:

1. If the argument has tokens: no paste. The comma stays and the argument's tokens are appended unexpanded (as any `##` operand), each marked as argument tokens the way `appendRawArg()` does. A `##` that follows continues with the last of them, as today.
2. Else, if `vaOmitted` and the token after the variable parameter in the replacement list (skipping white space) is not `##`: remove the comma. Nothing is appended.
3. Else: today's behaviour (a paste with a placemarker, which leaves the comma).

- [ ] **Step 1: Write the failing tests** as a test function for the comma rule. `EMPTY` is defined as nothing. The outputs below were produced by Clang 18 on 2026-12-16 and 2026-12-17. GCC 13 gives the same outputs; where its diagnostics differ, the row says so and subc follows Clang.

```c
#define f(a, args...) k(a, ## args)
#define e(fmt, ...) p(fmt, ## __VA_ARGS__)
#define g(...) x(a, ## __VA_ARGS__)
#define h(args...) y(a,##args)
#define m(a, ...) q(a , ## __VA_ARGS__ , z)
#define n(a, b...) r(a ## b) s(b ## a) t(, ## a) u(a, ## b ## c)
#define c(a, args...) k(a, ## args ## _t)
#define R(...) __VA_ARGS__, ## __VA_ARGS__
```

| Invocations | Expected output | Diagnostics |
|---|---|---|
| `f(1) f(1,) f(1, EMPTY) f(1, 2) f(1, 2, 3)` | `k ( 1 ) k ( 1 , ) k ( 1 , ) k ( 1 , 2 ) k ( 1 , 2 , 3 ) $` | the zero-argument warning for `f(1)` only |
| `e(1) e(1,) e(1, EMPTY) e(1, 2)` | `p ( 1 ) p ( 1 , ) p ( 1 , ) p ( 1 , 2 ) $` | the zero-argument warning for `e(1)` only |
| `g() g( ) g(EMPTY) g(1) g(,)` | `x ( a ) x ( a ) x ( a , ) x ( a , 1 ) x ( a , , ) $` | none |
| `h() h(EMPTY) h(1)` | `y ( a ) y ( a , ) y ( a , 1 ) $` | none |
| `m(1) m(1,) m(1,2)` | `q ( 1 , z ) q ( 1 , , z ) q ( 1 , 2 , z ) $` | the zero-argument warning for `m(1)` only |
| `f(1, f(2))` | `k ( 1 , f ( 2 ) ) $` | none: the argument is not expanded before it is appended, and `f` is not expanded again in the rescan |
| `R(R(1))` | `1 , 1 , R ( 1 ) $` | none: the first use is the expanded argument, the one after `, ##` the unexpanded one, whose `R` stays painted |
| `n(1)` | `r ( 1 ) s ( 1 ) t ( , 1 ) u ( 1 , c ) $` | errors as Clang: `pasting formed ',1', an invalid preprocessing token` for `t`, and `pasting formed ',c', an invalid preprocessing token` for `u`; plus the zero-argument warning |
| `n(1,2)` | `r ( 12 ) s ( 21 ) t ( , 1 ) u ( 1 , 2c ) $` | one error, for `t` (GCC also reports the paste in `u`) |
| `n(,2)` | `r ( 2 ) s ( 2 ) t ( , ) u ( , 2c ) $` | none (GCC reports the paste in `u`) |
| `c(1,x) c(1,x y)` | `k ( 1 , x_t ) k ( 1 , x y_t ) $` | none (GCC reports an invalid paste here) |
| `c(1)` | `k ( 1 , _t ) $` | one error: `pasting formed ',_t', an invalid preprocessing token`; plus the zero-argument warning |

For the rows with errors, write the diagnostics in the form `PPFixture_describeDiags()` gives, with the locations subc reports for an invalid paste today (the invocation, with the note in the definition); take them from a run and check that they are the locations of the same error in an ordinary invalid paste.

One more test has `f(1) f(1,) f(1)` in one buffer and expects `k ( 1 ) k ( 1 , ) k ( 1 ) $`: the middle invocation gives an empty argument, so it shows that `vaOmitted` does not survive from one invocation to the next.

- [ ] **Step 2: Run them and see them fail** (`pasting formed ',2'...` on the rows with arguments, a kept comma on the omitted ones).
- [ ] **Step 3: Implement.** Do not change what the zero-argument warning says or when it is given.
- [ ] **Step 4: Compare with Clang.** Put the definitions and every invocation above in a scratch file under `/tmp`, run `clang -E -P` and `cmake-build-debug/src/subc -E` on it, and compare the token sequences (ignore white space) and which invocations report an error. Report any difference.
- [ ] **Step 5: Run `ctest`.** All pass.
- [ ] **Step 6: Commit** — `PP: The comma before ## and the variable arguments is removed when they are omitted`.

### Task 3: `#warning`

**Files:**
- Modify: `src/pp-kw.def` (`PP_KW(pp_warning, "warning")`), `src/PPDirective.c` (`processErrorDirective()` takes `bool warning`; `PP_processDirective()`), `src/SourceMgr.h` (`WARN_PP_WARNING_DIRECTIVE`, documented as "a #warning directive", before `WARN_COUNT`), `src/PP.h` (file comment)
- Test: `tests/unit/test_pp_directives.c` (next to the tests of `#error`); `tests/filecheck/pp-warning.check.c`

**Interfaces:**
- Produces: the directive. The message is built exactly as for `#error` (the same function). It is reported with `SourceMgr_reportWarning()` under `WARN_PP_WARNING_DIRECTIVE`, located at the directive name.

- [ ] **Step 1: Write the failing tests.**

| Source | Expected output | Diagnostics |
|---|---|---|
| `#warning this is   a "warning" text` + new-line + `x` | `x $` | `warning 1:2 ` + the same text `#error` gives for that line |
| `#warning` + new-line + `x` | `x $` | `warning 1:2 ` (empty text, as `#error` with no text) |
| `#if 0` / `#warning no` / `#endif` / `x` | `x $` | none |
| `#warning 'unterminated` | (nothing) | one warning, no error about the character constant (as `#error`) |
| a file marked as a system header that contains `#warning sys`, included from the main file | the tokens of both | none: dropped like every warning in a system header |
| `#define warning error` / `#warning w` | (nothing) | the warning: directive names are not macro-expanded |

- [ ] **Step 2: Run them and see them fail** with `invalid preprocessing directive`.
- [ ] **Step 3: Implement.**
- [ ] **Step 4: FileCheck test** `tests/filecheck/pp-warning.check.c`: `#warning` in the main file prints `{{.*}}.c:[[@LINE]]:2: warning: ...` and the exit status is 0; with `-E` the directive leaves no token.
- [ ] **Step 5: Run everything, commit** — `PP: #warning`.

### Task 4: `#include_next`

**Files:**
- Modify: `src/pp-kw.def` (`PP_KW(pp_include_next, "include_next")`), `src/PPInclude.h` (`PP_INCLUDE_FLAG_NEXT`, the documentation of `find`'s `flags`), `src/PPInclude.c` (`PP_processInclude()`, `PP_enterInclude()`, the message of `reportIncludeInArgs()`), `src/PPInternal.h` (their declarations), `src/PPDirective.c` (`PP_processDirective()`), `src/SourceMgr.h` (`WARN_INCLUDE_NEXT_OUTSIDE_HEADER`), `src/PP.h` (file comment)
- Modify: `src/IncludeSearch.c` (`searchFind()`), `src/IncludeSearch.h` (file comment: the search with the flag)
- Modify: `tests/unit/PPFixture.c`, `tests/unit/PPFixture.h` (the handler logs the flag)
- Test: `tests/unit/test_pp_include.c`, `tests/unit/test_include_search.c`; `tests/filecheck/include-next.check.c` with a tree under `tests/filecheck/Inputs/include/next/`

**Interfaces:**
- Produces, in `src/PPInclude.h`:

```c
/// Bits of the \c flags argument of PPIncludeHandler::find.
enum {
  /// The directive is #include_next: search after the place where the including file was found.
  PP_INCLUDE_FLAG_NEXT = 1,
};
```

- `PP_processInclude(PP *pp, bool next)` and `PP_enterInclude(PP *pp, StringRef name, PPIncludeForm form, unsigned flags, SMLoc loc, SMRange range)`.

Core rules:

- `#include_next` has the operand forms, the diagnostics and the effects of `#include` in every respect (operand from macro expansion, extra tokens, nesting limit, guards, fatal error when not found, ignored in a skipped group, the include location).
- Among macro arguments it is the same error as `#include`, at the same place (the directive name), with the directive's own name in the message: `embedding a #include_next directive within macro arguments is not supported`.
- In the top-level buffer (no file is open above it): the warning `#include_next in primary source file; will search from start of include path`, under `WARN_INCLUDE_NEXT_OUTSIDE_HEADER`, at the directive name; then `find` is called with `flags == 0`.
- In an included file `find` is called with `PP_INCLUDE_FLAG_NEXT`, and the handle of the including file as today.
- The fixture's handler logs such a find as `N"name"@H` or `N<name>@H`, and otherwise behaves as for `F` (it has no directories).

Search rules, in `searchFind()` with the flag (replace the assertion that `flags` is 0 by one that only known bits are set):

- An absolute name is looked up directly, as without the flag.
- The lookup in the directory of the including file is left out.
- If the record of the including file has a place `p`, the lists are searched from `p + 1` to the end, for both forms. Otherwise (no place, or `includer` is 0) they are searched from index 0 to the end, for both forms.

- [ ] **Step 1: Write the failing core tests** in `tests/unit/test_pp_include.c`.

| Files | Expected output | Log / diagnostics |
|---|---|---|
| main `#include_next "a.h"` / `m`; `a.h` = `a` | `a $ m $` | log `F"a.h"@0 L1`; `warning 1:2 #include_next in primary source file; will search from start of include path` |
| main `#include "a.h"`; `a.h` = `#include_next <b.h>` / `a`; `b.h` = `b` | `b $ a $` | log `F"a.h"@0 L1 N<b.h>@1 L2`; no diagnostics |
| main `#include "a.h"`; `a.h` = `#define H "b.h"` / `#include_next H`; `b.h` = `b` | `b $` | log `F"a.h"@0 L1 N"b.h"@1 L2` |
| main `#include "a.h"`; `a.h` = `#include_next <nope.h>` | (nothing) | `fatal a.h:1:15 'nope.h' file not found`; log ends with `N<nope.h>@1` |
| main `#include "a.h"`; `a.h` = `#if 0` / `#include_next <b.h>` / `#endif` / `a` | `a $` | log `F"a.h"@0 L1` |
| main `#include "a.h"`; `a.h` = `#define ID(x) x` / `ID(1` / `#include_next <b.h>` / `2)` | `1 2 $` | `error a.h:3:2 embedding a #include_next directive within macro arguments is not supported` with the existing note; `b.h` is not asked for |
| main `#include "g.h"` twice; `g.h` = guard `G` around `#include_next <b.h>` | `b $` | `g.h` is loaded once: `#include_next` inside the guard does not break the guard |

- [ ] **Step 2: Write the failing search tests** in `tests/unit/test_include_search.c`, on a `MemFileAccess`. The directories of the base fixture, in this order: quote `q1`, `q2`; angled `a1`, `a2`; system `s1`; after `d1`. Every one of them contains `n.h`; `q2`, `a2` and `s1` also contain `only.h`. The main file is `src/main.c`; `/abs/n.h` exists. **`src/n.h` exists only in the rows that say so**, because a quoted find from the main file would otherwise stop there.

How a row gets its including file: a record with a place is obtained by an ordinary find from handle 0 (`"n.h"` with includer 0 gives `q1/n.h` at the first quote place; `<n.h>` with includer 0 gives `a1/n.h`), and records further down by finds with `PP_INCLUDE_FLAG_NEXT` from the one before. A record without a place is obtained by a quoted find from the main file's handle (with `src/n.h` present) or by its absolute name. A row that changes the lists uses a fresh `IncludeSearch`, since directories cannot be added after the first find.

| Including file | Asked, with the flag | Found |
|---|---|---|
| `q1/n.h` | `"n.h"` | `q2/n.h` |
| `q1/n.h` | `<n.h>` | `q2/n.h` (the place counts, not the form) |
| `q2/n.h` | `"n.h"` | `a1/n.h` |
| `a1/n.h` | `<n.h>` | `a2/n.h` |
| `a2/n.h` | `"n.h"` | `s1/n.h`, a system header |
| `s1/n.h` | `<n.h>` | `d1/n.h`, a system header |
| `d1/n.h` | `<n.h>` | not found |
| `a1/n.h` | `<only.h>` | `a2/only.h` |
| `a2/only.h` | `<only.h>` | `s1/only.h` |
| `src/n.h` (present; found next to the main file) | `"n.h"` | `q1/n.h`: the lists from their start, not `src/n.h` again |
| `src/n.h` | `<n.h>` | `q1/n.h`: from the start of the whole order, also for the angled form |
| `/abs/n.h` (by its absolute name) | `"n.h"` | `q1/n.h` |
| fresh lists: angled `/abs`, `a1`; including file `/abs/n.h` found by its absolute name | `"n.h"` | `/abs/n.h` itself, with the place of the angled `/abs` (the same file can be reached through a list); and a second find with the flag from that result gives `a1/n.h` |
| `a1/n.h` | `"/abs/n.h"` | `/abs/n.h` (an absolute name ignores the flag) |
| handle 0 | `<n.h>` | `q1/n.h` |
| fresh lists: quote `q1`, `q1` (a duplicate, removed), `q2`; including file `q1/n.h` | `"n.h"` | `q2/n.h` |
| fresh lists: quote `x`, `q2`; angled `x`, `a2` (the same directory in the quote and the angled group, both kept); `x/n.h` exists; start from `"n.h"` with handle 0 = `x/n.h` at the quote place | the chain of finds with the flag | `q2/n.h`, then `x/n.h` again with another handle and the same identity (the angled place), then `a2/n.h` |

Also check for one row that the result's handle, identity, name and system mark are those of an ordinary find of the same path and place.

- [ ] **Step 3: Run both and see them fail.**
- [ ] **Step 4: Implement** the core, the fixture and the search library.
- [ ] **Step 5: FileCheck test** `tests/filecheck/include-next.check.c`. Tree `Inputs/include/next/{d1,d2,d3}/n.h`: `d1/n.h` = `#include_next <n.h>` / `int d1;`, `d2/n.h` = `#include_next "n.h"` / `int d2;`, `d3/n.h` = `int d3;`. The test file is `#include <n.h>` / `int m;`, run with `-E -I %S/Inputs/include/next/d1 -I .../d2 -I .../d3`. Expected, whole output: the three files entered in the order d1, d2, d3, the lines `int d3;`, `int d2;`, `int d1;`, `int m;` in this order, each return marker, status 0. Compare the sequence of markers and tokens with `clang -E` on the same tree and say in the report that they agree (the leading markers for `<built-in>` differ).
- [ ] **Step 6: Run everything, commit** — `PP, IncludeSearch: #include_next`.

### Task 5: Pragma runs for `#pragma`

**Files:**
- Modify: `src/TokenKinds.def` (`PRAGMA`, `PRAGMA_END`, after the block of preprocessor-only tokens, with doc-comments), `src/PP.h` (fields, the file comment: remove "Not implemented yet: #pragma", describe the run), `src/PP.c` (`PP_init()`, `PP_done()`, the reset in `PP_startFile()` and `PP_stop()`, `PP_next()`, `PP_readSource()`), `src/PPInclude.c` (`stopAtFatal()`: discard a run), `src/PPDirective.c` (`PP_processDirective()`), `src/PPInternal.h`
- Create: `src/PPPragma.c` (add it to `src/CMakeLists.txt`): the directive, and the delivery of runs
- Modify: `src/PrintPreprocessed.c` (the run in `-E` output and in `--debug`), `src/subc.c` (`compile()` skips runs)
- Modify: `tests/unit/PPFixture.c`, `tests/unit/PPFixture.h` (`PPFixture_run()` describes the two tokens)
- Modify the two existing tests that use `#pragma` as their example of an unknown directive: `tests/unit/test_pp_macros.c` (near line 268, `#pragma x` expected to be an error) and `tests/unit/test_pp_directives.c` (near line 371, `#pragma once`). Replace the directive in both by one that stays unknown (`#frobnicate x`), keeping what each test is about.
- Test: create `tests/unit/test_pp_pragma.c` (register it in `tests/unit/CMakeLists.txt` in both places and in `tests/unit/consolidated_tests.c`); `tests/filecheck/pp-pragma.check.c`, `tests/filecheck/pp-pragma-include.check.c`

**Interfaces:**
- Produces: the pragma run in the stream of `PP_next()`:

```
TOK_PRAGMA   token token ...   TOK_PRAGMA_END
```

  - `TOK_PRAGMA`: its range is the word `pragma` of the directive.
  - The tokens of the rest of the line, not macro-expanded, in the order written. Between two tokens that were separated by white space or comments there is exactly one `TOK_WHITESPACE`; there is none before the first token or after the last. Literals are lexed quietly, as for `#error`: a malformed one keeps its error flag and reports nothing.
  - `TOK_PRAGMA_END`: an empty range at the end of the line (the start of the new-line, or the end of the buffer).
  - The directive's line produces no `TOK_EOL`.
- In `PP`: `pragmaToks_` (vector of `Token`: the tokens of the run that is ready or being delivered), the two boundary tokens, and the delivery position.
- In `src/PPInternal.h`, implemented in `src/PPPragma.c`:

```c
/// Make the run whose tokens are in PP::pragmaToks_ ready for delivery.
/// \param pp The preprocessor.
/// \param start The range of the TOK_PRAGMA token.
/// \param end The location of the TOK_PRAGMA_END token.
/// \return the TOK_PRAGMA token, valid until the run has been delivered.
const Token *PP_beginPragmaRun(PP *pp, SMRange start, SMLoc end);

/// Process a #pragma directive. The current token is the directive name.
/// \return true if a run is ready for delivery (see PP_beginPragmaRun()), false if the
///   directive left nothing to deliver.
bool PP_processPragmaDirective(PP *pp);
```

How a run travels from the directive to the caller of `PP_next()` (this is the part that must be exactly so):

1. `PP_readSource()` processes a directive where it does today (`PP_processDirective(pp); continue;`). If the directive was a `#pragma` that made a run ready, `PP_readSource()` does not continue reading: it returns the `TOK_PRAGMA` token at once. The line has been consumed up to its new-line, and the preprocessor is at the start of the next line.
2. `PP_readToken()` and `PP_expandNext()` pass the token on unchanged: it is not an identifier.
3. `PP_next()`, when the token it got from `PP_expandNext()` is `TOK_PRAGMA`, returns it and switches to delivery: each following call returns the next token of `pragmaToks_` without reading the source, then one call returns `TOK_PRAGMA_END`, and the call after that reads the source again. Every returned token stays valid until the next call, like any other.
4. Nothing else can see a `TOK_PRAGMA`: a directive is processed only when `PP_readSource()` is called with `stopAtDirective` false; while a macro invocation collects its arguments (`PP::collecting_`) the directive is an error and makes no run; the reads of a directive's own operands (`PP::directiveTokens_`) never process a directive.
5. `PP_stop()`, `PP_startFile()` and `stopAtFatal()` (`src/PPInclude.c`) discard a run that is ready or half delivered.

Rules:

- In a skipped group `#pragma` is ignored, as today.
- Among the arguments of a macro invocation it is the error `embedding a #pragma directive within macro arguments is not supported`, located at the directive name like the `#include` error, with the same note (`expansion of macro 'M' requested here`), and the line is dropped.
- After a function-like macro name, a `#pragma` line ends the search for the `(` as any directive does today, and is then processed.
- A run counts as tokens for the detection of include guards: a `#pragma` before the `#ifndef` or after the `#endif` means the file is not guarded; one inside the conditional changes nothing.
- The per-token cost of `PP_next()` for ordinary tokens grows by one predictable branch at most.

The printer (`PrintPreprocessed_run()`), when it gets `TOK_PRAGMA`:

1. If the current output line has tokens, end it.
2. Bring the output to the file and line of the `TOK_PRAGMA` token with the code that does so for a token that starts a new output line (line markers, blank lines).
3. Print `#pragma`, then each token of the run: a space before the first one, a space for a `TOK_WHITESPACE`, the spelling otherwise. An empty run prints `#pragma` alone. End the line.
4. The output is now one line further. The next token starts a new output line by the ordinary rules. If it is on the same source line as the run (possible only for a run made by `_Pragma`, Task 6), that takes a line marker; the existing condition that a line number going backwards needs a marker covers it.
5. The tokens of a run are never looked up for their file or line.

`--debug` prints the tokens of a run like the others. `compile()` in `src/subc.c` skips from `TOK_PRAGMA` to `TOK_PRAGMA_END` without checking the tokens between.

- [ ] **Step 1: Write the failing unit tests** in `tests/unit/test_pp_pragma.c`.

| Source | Expected output | Diagnostics |
|---|---|---|
| `#pragma pack(push, 4)` / `int a;` | `#pragma[ pack ( push , 4 ) ] int a ; $` | none |
| `#define N 4` / `#pragma pack(N)` | `#pragma[ pack ( N ) ]` | none: not expanded |
| `#pragma` / `x` | `#pragma[ ] x $` | none |
| `# pragma   a   /* c */ b  // d` / `x` | `#pragma[ a b ] x $` | none |
| `#pragma STDC FP_CONTRACT ON` | `#pragma[ STDC FP_CONTRACT ON ]` | none |
| `#pragma a` / `#pragma b` / `x` | `#pragma[ a ] #pragma[ b ] x $` | none |
| `#pragma 'unterminated` | `#pragma[ 'unterminated ]` (one token with its error flag) | none |
| `#if 0` / `#pragma x` / `#endif` / `y` | `y $` | none |
| `#define ID(x) x` / `ID(1` / `#pragma inarg` / `2)` | `1 2 $` | `error 3:2 embedding a #pragma directive within macro arguments is not supported` / the note as for `#include` |
| `#define F(x) [x]` / `F` / `#pragma p` / `(1)` | `F $ #pragma[ p ] ( 1 ) $` | none |
| `#pragma last` with no new-line at the end of the buffer | `#pragma[ last ]` | none |
| main `#include "p.h"` / `m`; `p.h` = `#pragma in header` with no final new-line | `#pragma[ in header ] m $` | none |
| main `#pragma a` / `#include "nope.h"` / `x` | `#pragma[ a ]` | the fatal error for `nope.h`; the run is delivered whole before it |
| main `#include "g.h"` twice; `g.h` = `#pragma x` / `#ifndef G` / `#define G` / `g` / `#endif` | `#pragma[ x ] g $ #pragma[ x ]` | two loads: not guarded |
| main `#include "g.h"` twice; `g.h` = `#ifndef G` / `#define G` / `g` / `#endif` / `#pragma x` | `g $ #pragma[ x ] #pragma[ x ]` | two loads: not guarded |
| main `#include "g.h"` twice; `g.h` = `#ifndef G` / `#define G` / `#pragma x` / `g` / `#endif` | `#pragma[ x ] g $` | one load: guarded |

One more test walks the tokens with `PP_next()` directly for `#pragma  a  (b)\n`: kinds `TOK_PRAGMA`, `TOK_IDENT`, `TOK_WHITESPACE`, `TOK_LPAREN`, `TOK_IDENT`, `TOK_RPAREN`, `TOK_PRAGMA_END`, `TOK_EOF`; the range of `TOK_PRAGMA` is the word `pragma`; the range of `TOK_PRAGMA_END` is empty and at the new-line. And one checks that `PP_stop()` in the middle of a run, followed by a new buffer, delivers nothing of the old run.

- [ ] **Step 2: Run them and see them fail** (`invalid preprocessing directive`).
- [ ] **Step 3: Implement** the core and the fixture, and change the two existing tests named under Files.
- [ ] **Step 4: FileCheck test** `tests/filecheck/pp-pragma.check.c`, whole output, `-E`:

```c
#define N 4
#pragma   pack(push,   N)
int a;
#pragma STDC FP_CONTRACT ON
#pragma weird N things

int b;
#pragma
```

Expected: after the first line marker, the lines `#pragma pack(push, N)`, `int a;`, `#pragma STDC FP_CONTRACT ON`, `#pragma weird N things`, an empty line, `int b;`, `#pragma`, each anchored, with the blank lines or markers the printer's rules give (pin them from a run and check by hand that every token line and every pragma line is on its source line). Then a second RUN line with `-c` checks status 0 and no output, and a third with `-c --debug` checks that the pragma's tokens appear.

`tests/filecheck/pp-pragma-include.check.c` has a `#pragma` as the first and as the last line of an included header (tree under `Inputs/include/pragma/`): the run is printed after the enter marker and before the return marker.

For both, feed subc's output to `gcc -fpreprocessed -fsyntax-only -x c -` and to `clang -x cpp-output -fsyntax-only -` by hand and report that no error or warning about a line marker appears (unknown-pragma warnings are fine).

- [ ] **Step 5: Run everything, commit** — `PP, driver: #pragma is delivered as a run of tokens`.

### Task 6: `_Pragma`

**Files:**
- Modify: `src/pp-kw.def` (`PP_KW(pp_pragma_op, "_Pragma")`), `src/PP.c` (`PP_next()`), `src/PPPragma.c`, `src/PPInternal.h`, `src/PP.h` (file comment)
- Test: `tests/unit/test_pp_pragma.c`; `tests/filecheck/pp-pragma-op.check.c`

**Interfaces:**
- Consumes: `PP_beginPragmaRun()`, the scratch buffer and its lexer (`PP::scratch_`, `PP::scratchLex_`, used by the paste operator in `src/PPExpand.c`).
- Produces: the operator. No new public function.

Rules:

- `PP_next()` recognizes the identifier `_Pragma` on a token that `PP_expandNext()` returns, if the token does not have `TOKEN_FLAG_MACRO_PAINTED`. So it is recognized after macro expansion and never inside a directive's operand. A macro named `_Pragma` is expanded before that; a `_Pragma` that such a macro produces itself is painted and stays an identifier. Defining a macro named `_Pragma` gets no diagnostic.
- It then reads tokens with `PP_expandNext()` into the same token `PP_next()` returns from, skipping `TOK_WHITESPACE` and `TOK_EOL`: a `(`, one `TOK_STRING` without `TOKEN_FLAG_ERROR`, a `)`. A string token with the error flag (an unterminated literal, which the lexer has already reported) is not the expected token.
- **If a token read is not the expected one:** the error `_Pragma takes a parenthesized string literal`, at the `_Pragma` token (its range). The tokens read before the offending one are dropped. The offending token is not lost: it is now the current token of `PP_next()`, already expanded, and `PP_next()` treats it as it treats any token it just got: it may be `TOK_EOF`, a `TOK_PRAGMA` that starts the delivery of a directive's run, or another `_Pragma`, which is then processed in turn. No push-back into the source or the contexts is needed. Until the operator has succeeded it does not touch `pragmaToks_`, which may hold the run of the directive whose `TOK_PRAGMA` is the offending token.
- The string token is used as the lexer made it. Everything before its opening quote is dropped (today that can only be `L`; the lexer does not make `u8"..."`, `u"..."` or `U"..."` one token yet, so those are an identifier followed by a string and get the error above).
- The contents between the quotes are destringized: `\"` becomes `"`, `\\` becomes `\`, everything else is copied. The text is written as a line of a scratch buffer and lexed quietly with the scratch lexer into `pragmaToks_`, with white space as in Task 5 (one `TOK_WHITESPACE` between tokens that were separated, none at the ends).
- The run is made ready with `PP_beginPragmaRun()`: the range of `TOK_PRAGMA` is the range of the `_Pragma` token, and `TOK_PRAGMA_END` is located at the start of that range. For a `_Pragma` that came out of a macro expansion these are locations in the expansion buffer, which resolve to the invocation. `PP_next()` then delivers it as in Task 5.
- Nothing is reported at a token of the scratch line.

- [ ] **Step 1: Write the failing tests.** Shared definitions, given as a first buffer:

```c
#define S "pack(1)"
#define P(x) _Pragma(#x)
#define ID(x) x
#define PRAGMA _Pragma
```

| Source | Expected output | Diagnostics |
|---|---|---|
| `_Pragma("omp for") int a;` | `#pragma[ omp for ] int a ; $` | none |
| `_Pragma(S) int a;` | `#pragma[ pack ( 1 ) ] int a ; $` | none: the operand is macro-expanded |
| `P(omp for) int b;` | `#pragma[ omp for ] int b ; $` | none |
| `ID(1 _Pragma("in arg") 2) int c;` | `1 #pragma[ in arg ] 2 int c ; $` | none |
| `_Pragma("a" "b") int d;` | `"b" ) int d ; $` | `error 1:1 _Pragma takes a parenthesized string literal` |
| `_Pragma(L"wide") int e;` | `#pragma[ wide ] int e ; $` | none |
| `_Pragma(u8"u") int e;` | `u8 "u" ) int e ; $` | the error at 1:1 (until the lexer knows the prefix) |
| `_Pragma("say \"hi\" \\ there") int f;` | `#pragma[ say "hi" \ there ] int f ; $` | none |
| `_Pragma "noparen" int g;` | `"noparen" int g ; $` | the error at 1:1 |
| `PRAGMA("via macro") int h;` | `#pragma[ via macro ] int h ; $` | none |
| `_Pragma("") int i;` | `#pragma[ ] int i ; $` | none |
| `_Pragma` then the end of the buffer (no new-line) | (nothing) | the error at 1:1 |
| `_Pragma(` / `"split"` / `)` / `x` (on four lines) | `#pragma[ split ] $ x $` | none |
| `_Pragma _Pragma("x") y` | `#pragma[ x ] y $` | one error at 1:1: the second `_Pragma` is the offending token and is then processed itself |
| `_Pragma(` / `#pragma keep` / `"x") y` | `#pragma[ keep ] "x" ) y $` | the error at 1:1: the directive's run is the offending token, and it is delivered. subc differs from GCC and Clang here, which accept the directive inside the operand and deliver both pragmas. |
| `_Pragma("` / `) y` | `" $ ) y $` | `error 1:10 unterminated string literal / error 1:1 _Pragma takes a parenthesized string literal`; no run |
| `_Pragma("abc` / `) y` | `"abc $ ) y $` | `error 1:13 unterminated string literal / error 1:1 _Pragma takes a parenthesized string literal`; no run |
| `#if _Pragma("x") 1` / `#endif` | (nothing) | `error 1:5 function-like macro '_Pragma' is not defined`; no run |
| `#define _Pragma(x)` / `_Pragma("x") a` | `a $` | none |
| `#define _Pragma(x) _Pragma(x)` / `_Pragma("hello") y` | `_Pragma ( "hello" ) y $` | none: the result is painted (GCC and Clang print the same) |
| `#define STR(x) #x` / `#define XSTR(x) STR(x)` / `XSTR(_Pragma("p"))` | one string token; no run. Take the spelling from Clang. | none |
| main `#include "h.h"` / `("in main") m`; `h.h` = `_Pragma` with no final new-line | `#pragma[ in main ] m $` | none |
| `_Pragma("  spaced   out  ")` | walk the tokens: `TOK_PRAGMA`, `TOK_IDENT`, `TOK_WHITESPACE`, `TOK_IDENT`, `TOK_PRAGMA_END` | none |

For the first row, also check the locations: `SourceMgr` gives line 1, column 1 for `TOK_PRAGMA` and for `TOK_PRAGMA_END`; and for `P(omp for)`, the expansion location of `TOK_PRAGMA` is line 1, column 1 of the row's buffer.

- [ ] **Step 2: Run them and see them fail.**
- [ ] **Step 3: Implement.**
- [ ] **Step 4: FileCheck test** `tests/filecheck/pp-pragma-op.check.c`, `-E`, whole output, on:

```c
#define P(x) _Pragma(#x)
#define HASH #
int a; _Pragma("omp for") int b;
P(pack(1)) int c;
x _Pragma("p") HASH y
```

The expected output is subc's own, by the printer's rules of Task 5; pin it from a run and check each line by hand against those rules: `int a;`, then `#pragma omp for` on a line of its own, then a line marker for line 3 and `int b;`; `#pragma pack(1)`, a marker for line 4, `int c;`; `x`, `#pragma p`, a marker for line 5, and a line that starts with `#` followed by `y` (the one exception to the rule that a `#` made by a macro never starts an output line; GCC and Clang print the same there). Then compare with `clang -E` and `gcc -E` on the same file: the pragma lines and the tokens must come in the same order and each token line must be attributed to the same source line. The two compilers place additional or different line markers (GCC prints one before `#pragma pack(1)`, Clang does not) and other white space; report those differences, they are not defects.

- [ ] **Step 5: Run everything, commit** — `PP: The _Pragma operator`.

### Task 7: `#pragma once`

**Files:**
- Modify: `src/PPPragma.c`, `src/PPInclude.c` (`PP_enterInclude()`, `PP_leaveFile()`: the table of entered files), `src/PP.h` (the documentation of the table and of the file comment), `src/PPInternal.h`, `src/SourceMgr.h` (`WARN_PRAGMA_ONCE_OUTSIDE_HEADER`)
- Test: `tests/unit/test_pp_pragma.c`; `tests/filecheck/include-once.check.c` with a tree under `tests/filecheck/Inputs/include/once/`
- Modify: the tracker through `dz`: close 01a276a8-d276

**Interfaces:**
- Consumes: `PP::enteredFiles_` (keyed by the identity `find` reports; its value is the guard macro of the file, or NULL for a file that was entered and is not guarded; the mere presence of an entry matters to the rule about the nesting limit, `PP::includeLimitHit_`), `PP::fileIdentity_` (the identity of the file being lexed, 0 for a buffer without one), the include stack.
- Produces: a mark "read once" per identity in the same table, as a value that cannot be a macro name (for example the address of a static object). Three places must know it:
  - `PP_enterInclude()`: after `find`, it tests for the mark before it reads the value as a guard macro. A marked file is not entered and `load` is not called.
  - `PP_leaveFile()`: it stores the guard macro of the file it leaves into the entry today. It must not overwrite the mark.
  - The mark stays across top-level buffers and after a fatal error, like the guards.

Rules:

- A run, from `#pragma` or from `_Pragma`, whose first token is the identifier `once` is not delivered: `PP_processPragmaDirective()` returns false, and the operator continues with the next token of the stream.
- If the file being lexed has an identity (it is an included file), the identity is marked. This is decided when the run is complete: for `_Pragma`, where its `)` has been read.
- If it has none (the top-level buffer): the warning `#pragma once in main file` under `WARN_PRAGMA_ONCE_OUTSIDE_HEADER`, and nothing else.
- Tokens after `once` in the run get a warning under `WARN_EXTRA_TOKENS` with the text `extra tokens at end of #pragma once directive`, and `once` still counts. Report it directly from the run's tokens; `PP_checkEndOfDirective()` cannot be used, since it reads the source line, which is already consumed.
- Locations: for the directive, the warning about the main file is at the token `once` and the one about extra tokens at the first extra token. For `_Pragma`, both are at the `_Pragma` token.
- `#pragma once` in a skipped group is ignored.
- A file may have both `#pragma once` and an include guard; either is enough.

- [ ] **Step 1: Write the failing tests.** `o.h` = `#pragma once` / `o`.

| Files | Expected output | Log / diagnostics |
|---|---|---|
| main `#include "o.h"` three times | `o $` | log `F"o.h"@0 L1 F"o.h"@0 F"o.h"@0` |
| the same, where a second name `p.h` has the same identity as `o.h` (the fixture's `identity` field); main includes `o.h` then `p.h` | `o $` | `p.h` is found and not loaded |
| main `#pragma once` / `m` | `m $` | `warning 1:9 #pragma once in main file` |
| main `_Pragma("once") m` | `m $` | `warning 1:1 #pragma once in main file` |
| main `#include "q.h"` twice; `q.h` = `q1` / `_Pragma("once")` / `q2` | `q1 $ $ q2 $` | one load |
| main `#include "g.h"` twice; `g.h` = `#pragma once` / `#ifndef G` / `#define G` / `g` / `#endif` | `g $` | one load |
| main `#include "g.h"` / `#undef G` / `#include "g.h"`; `g.h` = `#ifndef G` / `#define G` / `#pragma once` / `g` / `#endif` | `g $` | one load: the mark survives the end of the guarded file, where the guard macro is stored |
| main `#include "x.h"` twice; `x.h` = `#pragma once extra` / `x` | `x $` | `warning x.h:1:14 extra tokens at end of #pragma once directive`, once; one load |
| main `#include "y.h"` twice; `y.h` = `_Pragma("once junk")` / `y` | `$ y $` | `warning y.h:1:1 extra tokens at end of #pragma once directive`, once; one load |
| the same with `y.h` = `#define ONCE _Pragma("once junk")` / `ONCE` / `y` | `$ y $` | `warning y.h:2:1 extra tokens at end of #pragma once directive / note y.h:1:14 expanded from macro 'ONCE'`, once; one load |
| main `#include "s.h"` twice; `s.h` = `#if 0` / `#pragma once` / `#endif` / `s` | `s $ s $` | two loads |
| main `#include "t.h"` / `("once") m` / `#include "t.h"` / `("x") n`; `t.h` = `_Pragma` with no final new-line | `m $ #pragma[ x ] n $` | `warning t.h:1:1 #pragma once in main file`: the pragma takes effect where its `)` is read, which is the main file, so `t.h` is not marked and is loaded twice |
| the same with `t.h` marked as a system header | the same output | none: the warning is located at `_Pragma`, in a system header |
| main `#pragma once` / `m` / `#include "main.c"`, where the fixture also has a file `main.c` with the same text | `m $ m $` | the main-file warning once; log `F"main.c"@0 L1 F"main.c"@1`: included from itself the file is entered that one time, and its `#pragma once` then counts |
| main `#include "o.h"`, then `PP_stop()` and a second top-level buffer `#include "o.h"` | first `o $`, then nothing | the mark stays across buffers |
| main `#include "o.h"` / `#include "nope.h"`, then a second top-level buffer `#include "o.h"` | first `o $` with the fatal error, then nothing | the mark stays after a fatal error |
| main `#include "sys.h"` twice; `sys.h` is a system header = `#pragma once junk` / `y` | `y $` | none: the warning is in a system header |
| `#pragma onceX` and `#pragma ONCE` in two headers included twice | delivered as runs each time | two loads each |
| a header that includes itself without a guard until the nesting limit is reported, and a header with `#pragma once`: after the limit error, include the `once` header (first time) and the recursive one again | the `once` header is entered that first time; the recursive one is not entered again | as today for the recursive one: the mark does not disturb the rule that a file entered before is not entered again after the limit error |

- [ ] **Step 2: Run them and see them fail** (the run is delivered, the header loaded again).
- [ ] **Step 3: Implement.**
- [ ] **Step 4: FileCheck test** `tests/filecheck/include-once.check.c`: a header with `#pragma once` under `Inputs/include/once/`, included twice directly, once through a second header, and once through a symbolic link to it. Check how the existing `include-*` tests handle symbolic links (a link kept in the repository, or made by the RUN line in a temporary directory) and do the same. Expected whole output: the header's tokens once, its markers once, status 0. A second RUN line: `-E` on a main file that has `#pragma once` itself prints the warning `{{.*}}:[[@LINE]]:9: warning: #pragma once in main file` and status 0.
- [ ] **Step 5: Close the tracker item** `01a276a8-d276` with `dz` (see `dz help agents`), one line on what was done.
- [ ] **Step 6: Run everything, commit** — `PP: #pragma once`.

### Task 8: The sweep script, the documentation and the measurements

**Files:**
- Create: `utils/sweep-system-headers.py`, `utils/sweep-promised.txt`, `utils/sweep-expected.txt`
- Modify: `CLAUDE.md` (the Commands block: one line for the sweep; the `utils/` line of Layout), `src/PP.h` (a last pass over the file comment so that it describes all of the above in one place), the tracker item of the C11 inventory (`dz` 01a25896-9379: add a log entry saying `#pragma`, `_Pragma`, `#pragma once`, `#warning`, `#include_next`, named variadic parameters and the comma rule are done)

**Interfaces:**
- Produces the script. This plan builds its **explicit mode**, in which the macros and the directories are given on the command line and handed to both sides. The two parts that follow add a native mode (subc's own macros and its default directories); keep the building of the two command lines in one function each, apart from the comparison, the lists and the report, so that a mode is an addition.

```
utils/sweep-system-headers.py --subc PATH --cc COMMAND
    --predef FILE | --predef-from-cc
    --dir DIR [--dir DIR ...]
    [--scan DIR ...] [--glob PATTERN ...]
    [--promised FILE] [--expected FILE] [--jobs N] [--keep DIR] [-v]
```

  - `--subc`: the subc binary. `--cc`: the reference compiler's command (`gcc`, `clang`, `aarch64-linux-gnu-gcc`).
  - `--predef FILE`: a file of `#define` lines given to both sides. `--predef-from-cc`: make that file from the reference's own macros (`COMMAND -dM -E -x c /dev/null`), leaving out `__GNUC__`, `__GNUC_MINOR__`, `__GNUC_PATCHLEVEL__`, `__GNUC_STDC_INLINE__`, `__VERSION__`, every name that starts with `__clang`, `__llvm__`, `__STDC`, `__GXX`, `__GNUC_`, the names `linux`, `unix`, `_STDC_PREDEF_H`, and `__SIZEOF_INT128__`.
  - `--dir`: the directories searched, in order, given to both sides as `-isystem`.
  - **The names swept** are the union, without duplicates, of: for each `--scan` directory, the files matching each `--glob` pattern relative to it; every promised name; and every name of the expected list. The default for `--scan` is every `--dir` except the first (the first is the compiler's own). The default patterns are `*.h sys/*.h net/*.h netinet/*.h arpa/*.h linux/*.h bits/*.h asm/*.h`, which is the domain measured in the design (1,062 names on the machine measured). A name is swept once even if it exists in two directories; the search path decides which file it is.
  - For each name the script writes a file with `#include "<the predef file>"` and `#include <name>`, and runs:
    - reference: `COMMAND -std=gnu11 -undef -nostdinc -E -isystem D1 ... file`
    - subc: `SUBC -E -isystem D1 ... file`
  - **The comparison is of preprocessing tokens.** The script has a small lexer for preprocessed C text: a line that starts with `#` followed by a number or by `line` is a line marker and is dropped; a line that starts with `#pragma` gives the token `#pragma`, the tokens of the rest of the line and an end-of-pragma token; everything else is lexed across lines into string literals and character constants (with an optional prefix, with escapes, as one token with their exact spelling), pp-numbers, identifiers, punctuators (longest match, the digraphs included) and single other characters. White space separates tokens and is otherwise dropped. Two outputs are equal if the two token lists are.
  - Results. **same**: both exit 0 and the token lists are equal. **different**: both exit 0 with different lists, or the reference exits 0 and subc does not. **skipped**: the reference does not exit 0. **absent**: neither side finds the header (the reference's error is "No such file" or "file not found" for that very name).
  - `--promised FILE`: header names, one per line, `#` comments. Every promised name is swept through the search path, whether or not a scanned directory holds it. A promised name that is not *same* fails the run, whatever else it is.
  - `--expected FILE`: lines `name<TAB>reason`. A *different* header that is not listed fails the run. A listed header must be *different*: *same* or *skipped* fails the run (the entry is stale); *absent* is reported and does not fail (the header belongs to a newer C library).
  - Output: one line per failing header with the first difference (the first 3 differing tokens of each side, or the first error line of subc), then the four counts and `SWEEP: OK` or `SWEEP: FAILED`; exit status 0 or 1. `-v` lists every header with its result. `--keep DIR` keeps the outputs of both sides for the failing headers.
  - `--jobs`: parallel processes, default the number of CPUs.

- [ ] **Step 1: Write the script** and the two lists. `utils/sweep-promised.txt`: the C11 headers `assert.h complex.h ctype.h errno.h fenv.h float.h inttypes.h iso646.h limits.h locale.h math.h setjmp.h signal.h stdalign.h stdarg.h stdbool.h stddef.h stdint.h stdio.h stdlib.h stdnoreturn.h string.h threads.h time.h uchar.h wchar.h wctype.h`, and the POSIX headers `unistd.h fcntl.h pthread.h dirent.h sched.h semaphore.h termios.h poll.h grp.h pwd.h glob.h regex.h dlfcn.h libgen.h strings.h syslog.h sys/types.h sys/stat.h sys/socket.h sys/mman.h sys/time.h sys/wait.h sys/select.h sys/ioctl.h sys/resource.h sys/uio.h sys/un.h sys/utsname.h netinet/in.h netinet/tcp.h arpa/inet.h netdb.h` (all of them exist on the machine measured, for both targets). `tgmath.h` and `stdatomic.h` are not promised. `utils/sweep-expected.txt`: `stdbit.h` with the reason "the reference answers __has_builtin under -undef".

- [ ] **Step 2: Test the script on constructed input** under `/tmp` (not in the repository):
  - the lexer: `int*x;` equals `int * x ;`; `"a b"` differs from `"a  b"`; `a+++b` gives `a ++ + b`; a `#pragma` line keeps its boundary (`#pragma a` newline `b` differs from `#pragma a b`); line markers in both forms are dropped; a string with an escaped quote and a character constant `'"'` are one token each;
  - the results: a directory with one header that is fine, one that `#error`s (skipped), one promised name that does not exist (fails), one expected name that does not exist (absent, does not fail), and a fake "subc" (a shell script wrapping `gcc -E`) that alters one header's output; check each result and the exit status, and that an unlisted difference, a listed header that is same, and a listed header that is skipped each fail the run.

- [ ] **Step 3: Run the sweep for this part,** twice: with a subc built from the commit before this plan's first commit (build it under `/tmp`), and with the tip. The reference is GCC with its own header directory:

```bash
python3 utils/sweep-system-headers.py --subc <binary> --cc gcc --predef-from-cc \
  --dir "$(gcc -print-file-name=include)" --dir /usr/local/include \
  --dir /usr/include/x86_64-linux-gnu --dir /usr/include \
  --promised utils/sweep-promised.txt --expected utils/sweep-expected.txt
```

Report the four counts of both runs; the first run is the baseline for this domain and is expected to fail on several hundred headers. Expected at the tip: no header is *different* except the listed ones, and every promised header is *same*. If a header differs for a reason that belongs to this plan's extensions, it is a defect of an earlier task: report it with the smallest input that shows it, do not list it. If it differs for a reason that needs GCC compatibility (`__has_include`, a construct reached only through GCC's own headers), add it to `utils/sweep-expected.txt` with the reason. `tgmath.h` is skipped (glibc's ends in `#error` without `__GNUC__`).

- [ ] **Step 4: Benchmarks.** With a Release build of the commit before this plan's first commit and one of the tip (build both under `/tmp`), run `/tmp/ppbench/measure.sh <binary>` from inside `/tmp/ppbench` (use a subshell) for both, and the include benchmark: `python3 /tmp/ppbench/gen-include.py` makes `/tmp/ppbench/inc/ifndef/` with 2,000 guarded headers; add to that script a third tree `once/` in which each header has `#pragma once` in place of its guard. Report every instruction count. Required: each existing count within 1% of the baseline, and the `once` tree costs no more instructions than the `ifndef` tree. If a count is over, find the cause with `perf` and fix it in the task's commit, or report it.

- [ ] **Step 5: Documentation** as listed under Files.

- [ ] **Step 6: Run everything, commit** — `utils: A sweep of the system headers against a reference compiler`.
