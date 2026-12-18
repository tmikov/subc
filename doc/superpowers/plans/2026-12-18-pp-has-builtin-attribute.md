# `__has_builtin` and `__has_attribute` — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The preprocessor has `__has_builtin` and `__has_attribute` built in, on every target, next to `__has_feature` and `__has_extension` and with their rules. Both answer "no" in the driver.

**Architecture:** Two more entries of `pp-builtin.def` with kinds of their own, handled by the code that expands `__has_feature` in `src/PPFeatureTest.c`. The operand of `__has_attribute` is read through macro expansion, as Clang and GCC read it, and so takes part in the nesting limit that `__has_include` already has. The embedder's setter takes the lists as one structure, now four of them. The driver still gives none.

**Tech Stack:** C11 as the project builds it, CMake + Ninja, the unit-test harness in `tests/unit`, the FileCheck tests, GCC 13 and Clang 18 as oracles.

**Spec:** `doc/superpowers/specs/2026-12-17-pp-macos-headers-design.md`: "Part 1: the feature tests" (the subsection on the four tests and "What the five share"), "What was measured" (its last paragraph, "subc with its own macros", is why this exists), "Decisions". The spec wins over this plan; report any disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, allocate with the `xmalloc` family.
- `c99core` never touches the file system or process-wide state.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang. The code is also built with Apple clang 21: initialize every local whose address is passed to a function taking a pointer to const, and name nothing `TARGET_OS_*`.
- After every commit the tree builds without warnings with gcc and with clang (`CC=clang cmake -S . -B /tmp/sdd-clang-build -G Ninja -DCMAKE_BUILD_TYPE=Debug`), and all tests pass with both.
- Run `./utils/format.sh` before each commit. No line over 100 columns and no trailing white space, except RUN and CHECK lines of FileCheck tests.
- Comments and the names of tests describe the code. They do not refer to a plan, a task, a table row, a review, a stage or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- Commit only your task's files with `git add <paths>`. Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- Message texts are exact: they are the ones `__has_feature` has, with the macro's own name where a message names it.
- Every existing test passes without being edited, except the tests a task names.
- **Clang is the oracle** for how a valid input is read and expanded (`clang -std=c11 -E -P`, Clang 18), not for which names answer 1: that comes from the lists a test sets. Clang knows the built-in function `__builtin_expect` and the attribute `noreturn`, so the rows that use them can be compared with it directly.
- No measurable slowdown: Task 2 checks that the existing benchmarks stay within 1% of their instruction counts.

Test conventions: as in `tests/unit/test_pp_feature_tests.c`, whose tables, helper for a configured fixture and style the new rows follow. `PPFixture_run()` prints tokens separated by spaces and `$` for every `TOK_EOL`; diagnostics are `KIND L:C message` with 1-based columns.

## Review Focus

- **The two lines of the SDK that made this necessary,** as written there: `#if __has_attribute(swift_name)` in a file that includes nothing before it (no diagnostic, the group not taken), and `#ifndef M` / `#if defined(__has_builtin)` / `#if __has_builtin(__is_target_os)` / ... / `#elif ENV` / `#define M ENV` (M ends up defined). Task 1 has both rows.
- **The fallback of `sys/cdefs.h` and glibc** (`#ifndef __has_builtin` / `#define __has_builtin(x) 0` / `#endif`, and glibc's `#ifdef __has_builtin` / `#define __glibc_has_builtin(n) __has_builtin(n)`): no diagnostic; the built-in stays; the wrapper gives `0`. Task 1.
- **A program that defines one of the names itself** (`#define __has_attribute(x) 0`): one warning, then the user's macro. Task 1.
- **The embedder's lists are four independent ones:** a name in the features is not a built-in function or an attribute, and the reverse. Task 1.
- **Linux is unchanged in what it prints:** glibc's wrappers gave `0` before, because the names were not defined, and give `0` now. Task 2 measures it.

---

### Task 1: The two macros

**Files:**
- Modify: `src/pp-builtin.def`, `src/PPInternal.h` (`PPPredefinedKind`), `src/PP.h` (the setter, the fields, the file comment), `src/PP.c`, `src/PPFeatureTest.c`
- Test: `tests/unit/test_pp_feature_tests.c`; `tests/unit/test_pp_locations.c` (the stack measurements of nesting); and the two tests that spell out every predefined name gain the two new ones: `tests/unit/test_pp_dump.c` (its lists of names) and `tests/unit/test_pp_directives.c` (the `#undef` of every built-in in `test_second_live_preprocessor`)

**Interfaces:**
- Changes, in `src/PP.h`: the setter takes one structure. Its callers are `tests/unit/test_pp_feature_tests.c` and nothing else (the driver does not call it).

```c
/// The names for which the feature tests answer 1. A list that is empty may be NULL.
typedef struct PPFeatureLists {
  /// The language features: __has_feature(), and __has_extension() too.
  const StringRef *features;
  /// The number of \c features.
  size_t featureCount;
  /// The extensions offered beyond the features: __has_extension().
  const StringRef *extensions;
  /// The number of \c extensions.
  size_t extensionCount;
  /// The built-in functions: __has_builtin().
  const StringRef *builtins;
  /// The number of \c builtins.
  size_t builtinCount;
  /// The attributes of __attribute__: __has_attribute().
  const StringRef *attributes;
  /// The number of \c attributes.
  size_t attributeCount;
} PPFeatureLists;

/// Set the names for which __has_feature(), __has_extension(), __has_builtin() and
/// __has_attribute() answer 1. May be called only before the first PP_start() or
/// PP_startFile(). Without a call every list is empty. The structure is copied; the arrays and
/// the characters of the names must stay valid until PP_done().
void PP_setFeatures(PP *pp, const PPFeatureLists *lists);
```

- Produces: the entries `HAS_BUILTIN` (`"__has_builtin"`) and `HAS_ATTRIBUTE` (`"__has_attribute"`) of `pp-builtin.def`, with the kinds `PP_PREDEF_HAS_BUILTIN` and `PP_PREDEF_HAS_ATTRIBUTE`.

**The rules** (spec, "`__has_feature`, `__has_extension`, `__has_builtin` and `__has_attribute`"). The two new macros give the same errors as `__has_feature`, with their own name where a message names it, the same result token, and are expanded anywhere a macro is. They differ in two things:

- **The lookup.** `__has_builtin(name)` is 1 if `name`, as written, is in the built-in functions. No underscores are removed: `__builtin_expect` is looked up as `__builtin_expect`, and `__x__` as `__x__`. `__has_attribute(name)` is 1 if `name` is in the attributes, looked up without two underscores in front and behind when it has both (`__noreturn__` is `noreturn`), like a feature. The four lists are independent: each test looks only in its own (and `__has_extension` in the features too, as today).
- **The operand of `__has_attribute` is macro-expanded**, as in Clang and GCC (measured: with `#define noreturn nope`, Clang 18 and GCC 13 answer 0 for `__has_attribute(noreturn)`, and 1 for `__has_builtin(__builtin_expect)` with that name defined as a macro). Its tokens are read with `PP_expandNext()` up to the `)` that closes the invocation, white space and new-lines skipped, and what expansion gives must be one identifier; the errors are judged on the expanded tokens and located as the expanded path of `__has_include` locates its own. The operand of `__has_builtin` is read as `__has_feature`'s is, without expansion.
- **Nesting.** Because the operand of `__has_attribute` is expanded, it can contain another feature test (`#define N1 __has_attribute(N0)`, ...). Its reading takes part in the shared nesting count exactly as the operand of `__has_include` does (`PP::argDepth_`, `PP_MAX_ARG_DEPTH`): past the limit, one error `operands of '__has_attribute' nested too deeply (the limit is 1024)` in the form the existing message of `__has_include` has, the invocation is skipped without expansion and gives `0`. The deepest nesting allowed fits the stack budget that `tests/unit/test_pp_locations.c` measures for nested arguments and for nested `__has_include`: add the same measurements for nested `__has_attribute` (alone, and mixed with arguments and with `__has_include` at the two extremes, in the style of the cases that are there). If its frames are larger than those of `__has_include`, do what was done there: keep the diagnostics out of line and the per-level data out of the frames.

- [ ] **Step 1: Write the tests** as rows of `tests/unit/test_pp_feature_tests.c` and change its helper to the new setter. Lists for the rows unless said otherwise: features `alpha`, `c_alignas`; extensions `beta`; built-in functions `__builtin_expect`, `__is_target_os`, `__odd__`; attributes `noreturn`, `swift_name`.

| Text | Output | Diagnostics |
|---|---|---|
| `__has_builtin(__builtin_expect) __has_builtin(__builtin_trap) __has_builtin(alpha) __has_builtin(noreturn)` | `1 0 0 0 $` | none |
| `__has_builtin(__odd__) __has_builtin(odd) __has_builtin(____builtin_expect__)` | `1 0 0 $` | none |
| `__has_attribute(noreturn) __has_attribute(__noreturn__) __has_attribute(__noreturn) __has_attribute(packed) __has_attribute(alpha) __has_attribute(__builtin_expect)` | `1 1 0 0 0 0 $` | none |
| `__has_feature(noreturn) __has_feature(__builtin_expect) __has_extension(swift_name)` | `0 0 0 $` | none |
| no lists: `__has_builtin(__builtin_expect) __has_attribute(noreturn)` | `0 0 $` | none |
| definitions `#define noreturn nope` and `#define __builtin_expect nope`; text `__has_attribute(noreturn) __has_attribute(__noreturn__) __has_builtin(__builtin_expect)` (Clang: `0 1 1`) | `0 1 1 $` | none |
| definitions `#define A noreturn`, `#define F(x) x` and `#define E`; text `__has_attribute(A) __has_attribute(F(noreturn)) __has_attribute(E noreturn E) __has_builtin(A)` (Clang: `1 1 1 0`) | `1 1 1 0 $` | none |
| `__has_builtin(beta) __has_attribute(beta) __has_extension(__builtin_expect) __has_extension(noreturn)` | `0 0 0 0 $` | none |
| `#define E` / `__has_attribute(E) + 1` | `0 + 1 $` | `error 2:18 too few arguments provided to function-like macro invocation` |
| `#define TWO noreturn x` / `__has_attribute(TWO) + 1` | `0 + 1 $` | `error 2:17 missing ')' after 'noreturn'` / `note 1:22 expanded from macro 'TWO'` / `note 2:16 to match this '('` |
| `__has_attribute(__has_attribute(noreturn)) + 1` (the inner one gives `1`, which is no identifier) | `0 + 1 $` | `error 1:17 builtin feature check macro requires a parenthesized identifier` / `note <scratch space>1 expanded from here` |
| no lists: `#if __has_attribute(swift_name)` / `yes` / `#else` / `no` / `#endif` | `no $` | none |
| `#define ENV 270200` / `#ifndef M` / `#if defined(__has_builtin)` / `#if __has_builtin(nosuch)` / `#define M 1` / `#elif ENV` / `#define M ENV` / `#endif` / `#endif` / `#endif` / `M` | `270200 $` | none |
| `#ifndef __has_builtin` / `#define __has_builtin(x) 0` / `#endif` / `#ifndef __has_attribute` / `#define __has_attribute(x) 0` / `#endif` / `__has_builtin(__builtin_expect) __has_attribute(noreturn)` | `1 1 $` | none |
| `#ifdef __has_builtin` / `#define G(n) __has_builtin(n)` / `#else` / `#define G(n) 0` / `#endif` / `G(__builtin_expect) G(zz)` | `1 0 $` | none |
| `#if defined(__has_builtin) && defined __has_attribute` / `a` / `#endif` | `a $` | none |
| definitions `#define S(x) #x` and `#define T(x) S(x)`; text `S(__has_attribute(noreturn)) T(__has_attribute(noreturn))` | `"__has_attribute(noreturn)" "1" $` | none |
| `int b = __has_builtin;` | `int b = 0 ; $` | `error 1:22 missing '(' after '__has_builtin'` |
| `__has_attribute(1) + 1` | `0 + 1 $` | `error 1:17 builtin feature check macro requires a parenthesized identifier` |
| `__has_builtin((x)) + 1` | `0 + 1 $` | `error 1:15 nested parentheses not permitted in '__has_builtin'` |
| `__has_attribute(noreturn x) + 1` | `0 + 1 $` | `error 1:26 missing ')' after 'noreturn'` / `note 1:16 to match this '('` |
| `#if !__has_builtin()` / `yes` / `#else` / `no` / `#endif` | `no $` | `error 1:20 too few arguments provided to function-like macro invocation` only |
| `#define __has_attribute(x) 7` / `__has_attribute(noreturn)` | `7 $` | `warning 1:9 redefining builtin macro` |
| `#undef __has_builtin` / `#ifdef __has_builtin` / `a` / `#endif` / `#if __has_builtin(x)` / `#endif` | empty | `warning 1:8 undefining builtin macro` / `error 5:5 function-like macro '__has_builtin' is not defined` |

Also:
  - `PP_formatMacroDefinition()` returns false for the two names while they are the built-in ones (next to the checks for the other three); the existing rows for `__has_feature` and `__has_extension` pass with the new setter, unedited in what they expect.
  - The setter copies the structure: a test fills a local `PPFeatureLists` that points to arrays which stay valid, calls `PP_setFeatures()`, overwrites the local structure with zeros, and only then starts the buffer; all four lists still answer.
  - The nesting limit of `__has_attribute`, next to the existing test of the limit for `__has_include` and in its style: a chain of macros `N0` (an attribute's name), `Nk` defined as `__has_attribute(Nk-1)`. Each invocation whose operand has become a number reports its own error, as in Clang: `N1` gives `1` without a diagnostic, and `N3` gives `0` with exactly two errors (`N2` rejects the `1` of `N1`, `N3` the `0` of `N2`); pin that. A chain deeper than the limit, and a mix with nested arguments that adds up to more than the limit, report the nesting error and do not crash; the test looks for that error among the diagnostics and does not pin the errors of the enclosing invocations that follow it.
  - The stack measurements in `tests/unit/test_pp_locations.c`, as said under "Nesting". They must fail before the nesting is bounded (or measure over the budget) and pass after; report the bytes each measures with gcc and with clang at `-O3`.

- [ ] **Step 2: Run them and see them fail.**
- [ ] **Step 3: Implement.** One place decides, from the macro's kind, which list is searched and whether the underscores are removed; nothing else in `PPFeatureTest.c` learns the new kinds one by one.
- [ ] **Step 4: Run** `./cmake-build-debug/tests/unit/all_tests pp_feature_tests`, then `ctest`, the FileCheck tests, and the clang build with its unit tests.
- [ ] **Step 5: Update the file comment of `src/PP.h`** (the paragraph on the feature tests: four macros, four lists, which name is looked up how).
- [ ] **Step 6: Commit** — `PP: __has_builtin and __has_attribute`.

### Task 2: The driver, the sweep and the measurements

**Files:**
- Modify: `tests/filecheck/feature-tests.check.c`

- [ ] **Step 1: Extend `tests/filecheck/feature-tests.check.c`:** the `-E` run also prints `0` for `__has_builtin(__builtin_expect)` and `__has_attribute(noreturn)`; the `-dM` run's `CHECK-NOT` already covers every name that starts with `__has_` (check that it does, or extend it); under `-undef`, `#ifdef` of each of the five is true; a file whose only line is `#if __has_attribute(swift_name)` with its `#endif`, and nothing before it, gives no diagnostic and status 0. See the new checks fail on a binary built from the commit before Task 1 (a worktree under `/tmp`, removed afterwards), and pass on the tip.
- [ ] **Step 2: The sweep.** Build a Release subc under `/tmp` and run the four native sweeps of `CLAUDE.md`, each with `--promised utils/sweep-promised.txt --expected utils/sweep-expected.txt`. Expected: unchanged, 1211 same / 1 different / 173 skipped for x86-64 and 1180 / 1 / 168 for AArch64, `SWEEP: OK` four times (`stdbit.h` still differs: the references answer `__has_builtin` truthfully and subc answers "no"). Report the four lines. If a header changes its verdict, do not list it: report it with the line of the header that asks the test.
- [ ] **Step 3: Benchmarks.** As in the earlier plans: Release builds of the commit before this plan's first commit and of the tip under `/tmp`; `/tmp/ppbench/measure.sh <binary>` for both from inside `/tmp/ppbench` (in a subshell), and the include benchmark trees. Report every instruction count. Required: each within 1% of the baseline.
- [ ] **Step 4: Run everything** and **commit** — `tests: __has_builtin and __has_attribute in the driver`.
