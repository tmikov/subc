# Predefined Macros and `#line` Expansion Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The preprocessor defines `__LINE__`, `__FILE__`, `__DATE__`, `__TIME__`, `__STDC__`, `__STDC_HOSTED__`, `__STDC_VERSION__`, `__STDC_UTF_16__` and `__STDC_UTF_32__`, and expands macros in the operands of `#line` and of line markers.

**Architecture:** The expansion buffers record where each macro invocation ends, so that `__LINE__` can follow the ends out of nested expansions. A predefined macro is a marked record of the macro table; its expansion spells one token in scratch space and wraps it in an expansion line, so that the existing location and note machinery applies. `#line` reads its operands through the directive mode of the token source that `#if` uses. The driver supplies the date and time.

**Tech Stack:** C11, CMake + Ninja, the unit-test harness in `tests/unit` and the FileCheck tests.

**Spec:** `doc/superpowers/specs/2026-12-13-pp-predefined-macros-design.md`. The spec wins over this plan; report any disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function and field, private fields end in `_`, allocate with the `xmalloc` family.
- `c99core` (everything in `src/` except `subc.c`) never reads the clock, the environment, the time zone or the locale. Only the driver `src/subc.c` does.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang.
- Run `./utils/format.sh` before each commit. No line over 100 columns and no trailing white space, also inside `clang-format off` regions.
- Comments describe the code. They do not refer to a plan, a task, a review or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- Message texts are exact; they are in the spec and in the tables below.
- No new work on the path of an ordinary token or an ordinary macro expansion beyond what a task names (Task 1: one append per expansion line; Task 2: one test of a field of the macro record that was just looked up). In particular no identifier is compared with the predefined names when tokens are read.
- Every existing test passes without being edited, except the tests a task names.

Measuring (the tasks that say so): build the Release binary (`cmake --build /tmp/dz-audit/build-gcc-Release --target subc`) and run, from inside `/tmp/ppbench` (a subshell with `cd` is right for this one command), `./measure.sh /tmp/dz-audit/build-gcc-Release/src/subc`: for `macro.c`, `plain.c` and `cond.c`, `-E` and `-c`, it prints the best wall time of 7 runs, the maximum resident set in MiB (KB/1024) and the user-mode instruction count (`perf stat`). The baseline, measured on this machine before this work (also in `/tmp/ppbench/baseline-run4.txt`):

| Input | Mode | Time | Memory | Instructions |
|---|---|---|---|---|
| macro.c | `-E` | 1.51 s | 177.8 MiB | 16,622,612,517 |
| macro.c | `-c` | 1.18 s | 177.6 MiB | 13,369,413,597 |
| plain.c | `-E` | 0.67 s | 38.8 MiB | 7,778,673,270 |
| plain.c | `-c` | 0.17 s | 38.5 MiB | 1,615,295,695 |
| cond.c | `-E` | 0.17 s | 27.7 MiB | 1,722,124,280 |
| cond.c | `-c` | 0.09 s | 27.5 MiB | 850,091,899 |

Instruction counts repeat to within about 0.1%; wall times to about 3%. "Beyond noise" means more than 0.5% more instructions on `plain.c` (it expands no macros), or more than the task's stated allowance on `macro.c` and `cond.c` (1.32 million and about 130,000 expansion lines; where a task states an allowance only for `macro.c`, the same percentage applies to `cond.c`). From inside `/tmp/ppbench`, `-E` of `macro.c` and `plain.c` must stay byte-identical to `macro.old` and `plain.old`.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
/tmp/dz-audit/verify.sh                                      # gcc+clang, Debug+Release, ctest, FileCheck (about 15 min)
cmake --build /tmp/dz-audit/build-san && /tmp/dz-audit/build-san/tests/unit/all_tests <pattern>   # ASan+UBSan
```

## About the expected values

Tables P and L were produced by running Clang 18 (`-std=c11 -E -P`) on every row, then adjusted where the spec differs from Clang on purpose; each adjustment is named under its table. They have not been run against subc. If a real result differs from a table, do not change the expectation to match: work out from the spec which is right, and report the difference.

- Source column: the lines of the source, separated by ` / `; every source ends with a new-line. The test buffer is named `test.c` (`tests/unit/PPFixture.h`).
- Output column: the output lines that are not empty, separated by `$`. `PPFixture_run()` gives a `$` for every `TOK_EOL` that `PP_next()` returns (the end of a line of text; a line that is a directive gives none) and nothing after a last line without one: derive the exact string for the test from that; the tokens and their lines are what the table fixes.
- Diagnostics: `KIND L:C message`, as `PPFixture` describes them, without ranges. Check the ranges of a few by hand: an error at a token has the token as its range where the existing code already gives one.

## Review Focus

1. `__LINE__` through nested expansions: the end of the outermost invocation, with the `)` coming from a file, from another expansion, or from an argument. Rows P5 to P9, P26, P28, P29, P32 to P34.
2. The 32-bit encoding of the invocation end: no pointer subtraction across buffers, the value 0xFFFFFFFF reserved, the side table. Task 1.
3. Nothing added to the hot paths beyond what the constraints allow; the measurements of Task 1 and Task 4.
4. A predefined macro that was undefined or redefined stays so, in every buffer, and is never compared by name during expansion. Rows P20 to P24, P30, P31.
5. `#line`: an error of expansion or a malformed token anywhere on the line cancels the directive without a second diagnostic, and the line after the directive is lexed normally. Rows L13, L17, L18, L19.
6. The library reads no process-wide state: the clock and `SOURCE_DATE_EPOCH` are touched only in `src/subc.c`.

---

### Task 0: A `#line` with only a number in a buffer without a name

This is an existing defect, fixed first and committed on its own.

**Files:**
- Modify: `src/SourceBuffer.c`, `src/SourceBuffer.h` (the contract of `SourceBuffer_appendLogicalLineMapping()`), `src/PPLex.c` if needed, `tests/unit/test_pp_directives.c`, the unit test of `SourceBuffer`

`PPLex_appendLogicalLineMapping()` passes the buffer's own file name when the directive has none, and `SourceBuffer_appendLogicalLineMapping()` asserts that the name is not NULL: a buffer without a name (`filename == NULL`) with `#line 5` aborts in a Debug build.

- [ ] **Step 1: Write the failing tests.** A preprocessor test on a buffer without a name (the fixture always names its buffer: build the test with `SourceMgr`, a `SourceBuffer` with a NULL name and `PP` directly, as `PPFixture.c` does): `#line 5` / `a b`: no diagnostic, and the token `a` has presumed line 5 and no presumed file name (`SourceMgr_getLineInfo()`). The same buffer with `#line 5 "n.c"` / `a`: the name `n.c`, then `#line 9` / `b`: line 9, the name still `n.c`. A `SourceBuffer` unit test: a mapping with a NULL name in a buffer without a name gives a NULL logical file name; in a buffer with a name a NULL mapping name stays an assertion (death test) if that is what the contract keeps.
- [ ] **Step 2: Run** `all_tests`: the first test aborts on the assertion.
- [ ] **Step 3: Fix.** `SourceBuffer_appendLogicalLineMapping()` accepts a NULL name when the buffer has none: the mapping then has no file name, and `SourceBuffer_getLineInfo()` reports a NULL logical file name for it, as it does for such a buffer without mappings. Check every reader of `LogicalLineDescriptor`'s name (the diagnostic renderer, the `-E` printer in `src/subc.c`) for a NULL it did not expect.
- [ ] **Step 4: Run** `all_tests` in the debug and sanitizer builds, and the FileCheck tests.
- [ ] **Step 5: Commit** `SourceBuffer: #line with only a number in a buffer without a name`.

---

### Task 1: Where an invocation ends, and scratch lines of predefined macros

**Files:**
- Modify: `src/SourceBuffer.h`, `src/SourceBuffer.c`, `src/SourceMgr.h`, `src/SourceMgrExpansion.c`, `src/PPInternal.h`, `src/PPBuffers.c`, `src/PPExpand.c`, `tests/unit/ExpansionWriter.{h,c}` and every caller of it (`tests/unit/test_diagnostic_render.c` among them), `tests/unit/test_expansion_data.c`, `tests/unit/test_expansion_loc.c`, `tests/unit/test_pp_locations.c`

**Interfaces** (produced):

```c
// src/SourceBuffer.h
/// Start the record of the next expansion line... \p invocationEnd is the start of the last
/// token of the invocation: the ')' of a function-like macro, \p invocationLoc itself otherwise.
void SourceBuffer_addExpansion(
    SourceBuffer *sb, UniqString *macroName, SMLoc invocationLoc, SMLoc invocationEnd);

/// \return the invocation end recorded for the expansion line of \p sb that contains \p loc, or
///   NULL if \p loc is not in an expansion of this buffer.
SMLoc SourceBuffer_getExpansionEnd(const SourceBuffer *sb, SMLoc loc);

// src/SourceMgr.h
/// Follow the invocation ends from \p loc until the location is not in an expansion: the end of
/// the outermost macro invocation that \p loc came out of, or \p loc itself.
SMLoc SourceMgr_getExpansionEndLoc(const SourceMgr *sm, SMLoc loc);

// src/PPInternal.h
/// ... \p invocationEnd: the start of the last token of the invocation.
bool PP_writeExpansionLine(
    PP *pp, const PPMacro *macro, const Token *name, SMLoc invocationEnd, VarSizeVector *toks);

/// Like PP_addScratchText() for a text that no operator made and that stands for nothing written
/// anywhere (the token of a predefined macro): the line is recorded as its own operator location.
SMLoc PP_addBuiltinText(PP *pp, const char *text, size_t len);
```

Decisions:
- Storage: a `VarSizeVector` of `uint32_t` in `SourceExpansionData`, parallel to `lines`, holding `(uintptr_t)invocationEnd - (uintptr_t)invocationLoc` computed on `uintptr_t` (never a pointer subtraction). 0 to 0xFFFFFFFE is the difference. 0xFFFFFFFF means the difference is larger (or the end is before the start): then a second vector of `{uint32_t line; SMLoc end}` entries, appended in line order, holds the location; lookup is a binary search by line. Both vectors are moved by `SourceBuffer_moveInit()`, freed by `SourceBuffer_done()` and shrunk by `SourceBuffer_shrinkToFit()` like the existing ones. `SourceExpansionLine` and `SourceBuffer_getExpansionInfo()` do not change.
- `SourceMgr_getExpansionEndLoc()` is a loop like `resolveFrom()` in `src/SourceMgrExpansion.c`: no recursion.
- `collectArgs()` already has the location of the `)` in a local (`rparenLoc`): `PPArgs` gets it as a field, `substitute()` passes it to `PP_writeExpansionLine()`; for an object-like macro the end is `name->range.start`. The location is stored as the token has it (it may be in an expansion buffer); nothing is resolved at that point.
- A scratch line "made by a predefined macro": `PP_addBuiltinText()` registers, while it allocates the line, the start of the line itself as its operator location (`SourceBuffer_addOperatorLoc()`). `collectNotes()` in `src/SourceMgrExpansion.c` gets a third case: if the operator location of the spelling's line equals the start of that line (the spelling may be inside the line), one note without a macro name (`expanded from here`) at the spelling, with the range when it is the first note; no note for the macro. Getting the start of the line needs a small accessor on `SourceBuffer` if none exists.
- `ExpansionWriter` (the test helper that writes expansion lines by hand) takes the invocation end too; its existing callers pass the invocation location.

- [ ] **Step 1: Write the failing tests.**
  - `tests/unit/test_expansion_data.c`: for expansion lines written with `SourceBuffer_addExpansion()`: an end equal to the start; 5 bytes after it; exactly 0xFFFFFFFE after it; exactly 0xFFFFFFFF after it (side table); 1 byte before it (side table); a location in another buffer, after and before; ten lines of which the third, fourth and ninth use the side table, each looked up from a location in the middle of its line, in the orders 9, 3, 4, 1, 10; a location outside the buffer and one on a line without an expansion give NULL; after `SourceBuffer_shrinkToFit()` and after `SourceBuffer_moveInit()` the same answers; `SourceBuffer_getExpansionInfo()` gives what it gave before for the same lines. Locations 4 GiB apart cannot be real pointers into one test buffer: use integer-made `SMLoc` values for the start and end of those lines (they are only stored and returned, never dereferenced), and say so in a comment.
  - `tests/unit/test_expansion_loc.c`: `SourceMgr_getExpansionEndLoc()`: a file location (itself); one expansion (its end); three nested expansions where each end is in the next line out; an end that is an argument token's location; a location that is not in any buffer (itself).
  - `tests/unit/test_expansion_loc.c` or the notes test file: a scratch line added with its own start as operator location, used as the origin of a body token of an expansion line: a diagnostic at the token and one inside it deliver the first line at the invocation with the macro name's range, then exactly one note `expanded from here` at the scratch text with the token's range; the same inside another macro's expansion gives that macro's note first; next to a line made with a real operator location (two notes, as before); with `macroBacktraceLimit` 1 and 2.
  - `tests/unit/test_pp_locations.c`: through the real preprocessor, the end recorded for: an object-like macro (the name); `F(a)` on one line (the `)`); `F(` / `a` / `)` (the `)` on line 3); `#define G F(` with `G 1` / `)` (the `)` in the file); `#define G(y) F y` with `G((1))` (the `)` is an argument token, located in the expansion of `G`); `F(ID(x))` (the end of `ID`'s expansion is its own `)`, read while the argument of `F` is collected); and the name and the `)` coming from different expansion lines: `#define F(x) __LINE__` / `#define OPEN F(` / `#define CALL(x,y) x##y 1)` / `CALL(OPEN,` / `)` (as built, the body of `F` in this test is `z`: once `__LINE__` is a macro it would hide what the test looks at; the `__LINE__` form is row P34): the name `F` is in the expansion of `OPEN`, its `)` in the expansion of `CALL`, which was written before it (the stored end is that `)`, unresolved, and `SourceMgr_getExpansionEndLoc()` from the expansion of `F` reaches the `)` on line 5).
- [ ] **Step 2: Run** the build: it fails to compile (new signatures); after stubbing, the tests fail.
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run** `all_tests` in the debug and sanitizer builds; the FileCheck tests; then measure as the Global Constraints say. Expected: `macro.c` grows by about 5 MiB and by at most 1% in instructions, `cond.c` by about 0.5 MiB and at most 1%; `plain.c` does not change. More than 7 MiB, or instructions beyond those allowances, is a finding: report it and stop. Then `/tmp/dz-audit/verify.sh` to `VERIFY: ALL OK`.
- [ ] **Step 5: Commit** `SourceMgr, PP: Record where a macro invocation ends`.

---

### Task 2: The predefined macros

**Files:**
- Create: `tests/unit/test_pp_predefined.c` (register as `pp_predefined`: the source list and an `add_test` line in `tests/unit/CMakeLists.txt`, and the table in `tests/unit/consolidated_tests.c`)
- Modify: `src/pp-builtin.def`, `src/PP.h`, `src/PPInternal.h`, `src/PP.c`, `src/PPExpand.c`, `src/PPDirective.c`, `tests/unit/test_pp_expr.c` (add rows for `__LINE__` in `#if`); as built also `tests/unit/PPFixture.{h,c}` (a fixture that is not started, and starting a buffer with or without a name) and `tests/unit/test_pp_locations.c` (the case above)

**Interfaces:**
- Consumes: `PP_addBuiltinText()`, `PP_writeExpansionLine()` with the end, `SourceMgr_getExpansionEndLoc()` (Task 1); `SourceMgr_getExpansionLoc()`, `SourceMgr_getLineInfo()`.
- Produces, in `src/PP.h`:

```c
/// Set the date and time of translation: what __DATE__ and __TIME__ expand to. May be called only
/// before the first PP_start(). Without a call they are "Jan  1 1970" and "00:00:00".
void PP_setDateTime(PP *pp, int year, int month, int day, int hour, int minute, int second);
```

Decisions:
- `src/pp-builtin.def` says, for each of the 19 names, whether the preprocessor defines it and how: not defined; a constant with its text (`"1"`, `"201112L"`); or one of the four computed ones. `PP_init()` makes a `PPMacro` record for each of the nine, with a new field that says which predefined macro it is (zero for an ordinary macro), an empty replacement list and a NULL `nameLoc`. `PP_init()`'s doc-comment no longer says "with no macros".
- `PP_expandNext()`: after the lookup and the painted and disabled checks it has today, a record with the mark is expanded by a function of its own (not inlined into the loop), which returns the token; no context is pushed and the macro is not disabled.
- The token is made as `stringify()` makes its token (as built: both use one function that fills a token from a scratch range, `initScratchToken()`; the text comes from `PP_expandPredefinedText()` in `src/PP.c`), with `PP_addBuiltinText()` for the text (renamed `PP_addPredefinedText()` after the final review), then written as an expansion line of one token (`PP_writeExpansionLine()` with the name token as invocation and as end). If that fails (the line limit), nothing is returned for the name and the loop reads the next token; `PP_writeExpansionLine()` has reported the error and counted it.
- Texts are reused: `PP` keeps the scratch range of each constant, of the date and of the time once made, and of the last file name (keyed by the `UniqString *` of the name, NULL included) and the last line number made. A reused text still gets a new expansion line for each use.
- `__LINE__`: `SourceMgr_getLineInfo()` at `SourceMgr_getExpansionEndLoc(tokenStart)`, the logical line, formatted as a `size_t` in decimal. `__FILE__`: the logical file name at `SourceMgr_getExpansionLoc(tokenStart)`, spelled as the spec says (a counted string; the string-with-escape token flag when the text has a backslash). Guard the length arithmetic of the spelling (four bytes per byte of the name, plus two) against overflow of `size_t`.
- `PP_setDateTime()` asserts that no buffer was ever started (a flag set by `PP_start()`) and that the values are a real calendar date and time (month lengths, Gregorian leap years, second up to 60). The month names are a table in the source.
- `#define` of a name whose current record is predefined replaces the record without the `macro redefined` comparison (the builtin warning has been given by the existing name check). `#undef` removes it like any macro. No code path uses the NULL `nameLoc` of a predefined record: check the redefinition note and the "macro 'F' defined here" note.
- `defined`, `#ifdef` and `#ifndef` need no change: they look the name up.
- (As built.) The macro table starts with 256 slots: with nine more records in the 32-slot table, the lookups of identifiers that are not macros measurably lengthened.

- [ ] **Step 1: Write the failing tests** in `tests/unit/test_pp_predefined.c`.

Table P:

| # | Source | Diagnostics | Output |
|---|---|---|---|
| P1 | `__LINE__` | none | `1` |
| P2 | `a` / `__LINE__ __LINE__` | none | `a $ 2 2` |
| P3 | `#line 10` / `__LINE__` / `__LINE__` | none | `10 $ 11` |
| P4 | `#define L __LINE__` / `L` / `L L` | none | `2 $ 3 3` |
| P5 | `#define F(x) x __LINE__` / `F(a)` / `F(` / `b` / `)` | none | `a 2 $ b 5` |
| P6 | `#define F(x) x __LINE__` / `#define G(y) F y` / `a G((` / `1` / `)` / `)` | none | `a 1 6` |
| P7 | `#define F(x) x __LINE__` / `#define CHECK(x) F(x)` / `c CHECK(` / `4` / `)` | none | `c 4 5` |
| P8 | `#define S(x) #x` / `#define XS(x) S(x)` / `#define CAT(a,b) a##b` / `S(__LINE__) XS(__LINE__) CAT(__LI,NE__) __LINE__(1)` | none | `"__LINE__" "4" 4 4(1)` |
| P9 | `#define F(x) x __LINE__` / `#define ID(x) x` / `e ID(` / `ID(` / `__LINE__ F(5)` / `)` / `)` | none | `e 5 5 5` |
| P10 | `f __LI\` / `NE__ __LINE__` | none | `f 1 2` |
| P11 | `#if __LINE__ == 1` / `T` / `#else` / `F` / `#endif` | none | `T` |
| P12 | `#if \` / `__LINE__ == 2` / `T` / `#else` / `F` / `#endif` | none | `T` |
| P13 | `#line 2147483647` / `__LINE__` / `__LINE__` / `#if __LINE__ == 2147483649` / `T` / `#endif` | none | `2147483647 $ 2147483648 $ T` |
| P14 | `#line 5 "x.c"` / `__FILE__ __LINE__` | none | `"x.c" 5` |
| P15 | `#line 5 "a\"b\\c"` / `__FILE__` | none | `"a\"b\\c"` |
| P16 | `#define M __FILE__` / `#line 7 "m.c"` / `M` | none | `"m.c"` |
| P17 | `#define S(x) #x` / `#define XS(x) S(x)` / `#line 3 "q.c"` / `S(__FILE__) XS(__FILE__)` | none | `"__FILE__" "\"q.c\""` |
| P18 | `__STDC__ __STDC_VERSION__ __STDC_HOSTED__ __STDC_UTF_16__ __STDC_UTF_32__` | none | `1 201112L 1 1 1` |
| P19 | `#ifdef __LINE__` / `a` / `#endif` / `#if defined __FILE__ && defined(__DATE__) && defined __TIME__ && defined __STDC__ && defined __STDC_VERSION__ && defined __STDC_HOSTED__ && defined __STDC_UTF_16__ && defined __STDC_UTF_32__` / `b` / `#endif` / `#ifdef __STDC_NO_VLA__` / `c` / `#endif` | none | `a $ b` |
| P20 | `#undef __LINE__` / `__LINE__` / `#ifdef __LINE__` / `d` / `#endif` | warning 1:8 undefining builtin macro | `__LINE__` |
| P21 | `#define __LINE__ 5` / `__LINE__` | warning 1:9 redefining builtin macro | `5` |
| P22 | `#define __FILE__ "x"` / `#define __FILE__ "y"` / `__FILE__` | warning 1:9 redefining builtin macro / warning 2:9 redefining builtin macro / warning 2:9 '__FILE__' macro redefined / note 1:9 previous definition is here | `"y"` |
| P23 | `#define __LINE__ __LINE__ + 1` / `__LINE__` | warning 1:9 redefining builtin macro | `__LINE__ + 1` |
| P24 | `#define __DATE__(x) x` / `__DATE__(3) __DATE__` | warning 1:9 redefining builtin macro | `3 __DATE__` |
| P25 | `#define ID(x) x` / `ID(__LINE__` / `)` / `ID(` / `__LINE__` / `)` | none | `2 $ 5` |
| P26 | `#define F(x) x __LINE__` / `#define G F(` / `G 1` / `)` | none | `1 4` |
| P27 | `#if 0` / `__LINE__ __FILE__ __DATE__` / `#endif` / `x` | none | `x` |
| P28 | `#define F(x) x __LINE__ __FILE__` / `#line 10 "a.c"` / `F(` / `#line 20 "b.c"` / `1` / `)` | none | `1 21 "a.c"` |
| P29 | `#define E(x)` / `#define F(x) x __LINE__` / `F(E(` / `1` / `) 2` / `)` | none | `2 6` |
| P30 | `#undef __STDC__` / `__STDC__` / `#undef __STDC__` / `#define __STDC__ 7` / `__STDC__` | warning 1:8 undefining builtin macro / warning 3:8 undefining builtin macro / warning 4:9 redefining builtin macro | `__STDC__ $ 7` |
| P31 | `#define __STDC_VERSION__ 1` / `#define __STDC_VERSION__ 1` / `__STDC_VERSION__` | warning 1:9 redefining builtin macro / warning 2:9 redefining builtin macro | `1` |
| P32 | `#define A __LINE__` / `#define B A` / `#define C(x) B x` / `C(` / `y` / `)` | none | `6 y` |
| P33 | `#define CAT(a,b) a##b` / `CAT(__LINE__,` / `)` / `CAT(,` / `__LINE__` / `)` | none | `3 $ 6` |
| P34 | `#define F(x) __LINE__` / `#define OPEN F(` / `#define CALL(x,y) x##y 1)` / `CALL(OPEN,` / `)` | none | `5` |

Adjusted from Clang: P22, P30 and P31 have the builtin warning for every `#define` and `#undef` of a reserved name (Clang warns only while the name is still its builtin); the order of the two warnings of P22's second line is the order subc gives today for `#define __LINE__ 5` / `#define __LINE__ 6`.

Also, as separate tests:
- `test_file_name`: the spelling of `__FILE__` for names set with `#line`: `a"b`, `a\b` (as `"a\\b"` in the directive), a name with a new-line, a carriage return, a NUL (`"a\000b"`: the six characters of the token text between the quotes are `a\000b`, and the decoded name has three bytes), 0x7F, the byte 0xC3 0xA9 (copied), and `\0011` (a control character followed by the digit 1: spelled `\0011`, decoding to two bytes). Check the token text, and that decoding it with `ParseString_parseLiteral()` gives back the bytes of the name. A buffer without a name: `__FILE__` is `""`, before and after `#line 5`.
- `test_date_time`: the default; `PP_setDateTime(2026, 12, 13, 9, 5, 7)` gives `"Dec 13 2026"` and `"09:05:07"`; day 3 gives `"Mar  3 2024"` style padding; each month's abbreviation; February 29, 2024; year 0 (`0000`) and 9999; second 60; a second buffer of the same preprocessor gives the same texts at the same scratch locations. Death tests: a call after `PP_start()`; February 30; February 29, 2023; month 13; hour 24.
- `test_reuse`: two uses of `__STDC__` are spelled at the same scratch location (`SourceMgr_getSpellingLoc()` of the two tokens); so are two uses of `__DATE__`, two of `__FILE__` in one file, and `__LINE__` twice on one line; `__LINE__` on another line and `__FILE__` after `#line 1 "o.c"` are spelled elsewhere; each use has its own expansion line (the tokens' own locations differ).
- `test_predefined_diags`: a diagnostic reported by the test at the token of `__FILE__` written in the file (first line at 1:C with range 8, one note `expanded from here` in `<scratch space>` with the text of the literal as its range); in the body of `#define M __FILE__` used on line 2 (first line at the use of `M`, note `expanded from macro 'M'` at the `__FILE__` of the definition without a range, then `expanded from here`); as an argument `F(__FILE__)` with `#define F(x) x` (first line at the `__FILE__` in the file, then `expanded from here`; no note for `F`).
- `test_too_long`: with `PP_setExpansionLineLimit()` set below the length of the spelled file name: `a __FILE__ b` gives `a b` and the error `macro expansion is too large` at the name; the same inside `ID(__FILE__)`.
- `test_two_buffers`: `#undef __LINE__` and `#define __FILE__ "z"` in a first buffer; in a second buffer of the same preprocessor `__LINE__` stays an identifier and `__FILE__` is `"z"`.
- `test_painted`: `#define __LINE__ __LINE__ + 1` then `__LINE__` twice: the inner name is painted and stays (row P23), also when it is passed on as an argument to another macro and rescanned.
- `test_all_nine`: for each of the nine names NAME, in a loop: `#define ID(x) x` / `ID(NAME)` gives the same token as `NAME` alone on that line; `#if 0` / `NAME` / `#endif` gives nothing and no diagnostic; `#ifdef NAME` is true; `#undef NAME` / `NAME` gives the identifier and the warning, and `#ifdef NAME` is then false; `#define NAME 42` / `NAME` gives `42` and the builtin warning alone.
- `tests/unit/test_pp_expr.c`: rows in the macro table, each with exactly one line before the expression so that the expression is on line 2: `__LINE__ == 2` (true), `defined __LINE__` (true) and `__FILE__` (a string literal: the existing error for a string in an expression).

- [ ] **Step 2: Run** the build and `all_tests pp_predefined`. Expected: the names come out unexpanded.
- [ ] **Step 3: Implement.** Update the file comment of `src/PP.h` (what is implemented) and the doc-comment of `PP_init()`.
- [ ] **Step 4: Run** `all_tests` in the debug and sanitizer builds, the FileCheck tests (a test that prints one of the nine names unexpanded must be updated: name it in the report), measure as the Global Constraints say (this task adds one test of a field of the macro record on every macro expansion: at most 0.5% more instructions on `macro.c` and `cond.c` than after Task 1, none on `plain.c`; more is a finding: report it and stop), and `/tmp/dz-audit/verify.sh` to `VERIFY: ALL OK`.
- [ ] **Step 5: Commit** `PP: Predefined macros`.

---

### Task 3: Macro expansion in `#line` and in line markers

**Files:**
- Create: `tests/unit/test_pp_line.c` (register as `pp_line`: the source list and an `add_test` line in `tests/unit/CMakeLists.txt`, and the table in `tests/unit/consolidated_tests.c`)
- Modify: `src/PPDirective.c`, `src/PPInternal.h` if needed, `tests/unit/test_pp_directives.c` and FileCheck tests that pin `extra tokens at end of line directive` (as built: only `tests/filecheck/linedir-2.check.c` pinned the text)

**Interfaces:**
- Consumes: `PP_beginDirectiveTokens()`, `PP_endDirectiveTokens()`, `PP_expandNext()`, the counters `PP::expandErrors_` and `PP::directiveBadTokens_`, `PPLex_appendLogicalLineMapping()`.

Decisions:
- The sequence of the spec, exactly: (1) read every token of the directive through `PP_expandNext()` in directive mode until its `TOK_EOF`, dropping white space, into a small vector of tokens (inline storage for four); (2) `PP_endDirectiveTokens()`: the lexer's current token is now the `TOK_EOL` or `TOK_EOF` of the line, which is what `PPLex_appendLogicalLineMapping()` requires; (3) if either counter moved, stop: no effect, nothing more reported; (4) parse the kept tokens with the existing functions, changed to take a token instead of reading the lexer: number, optional file name, then for `#line` the extra-tokens warning at the first remaining token, for a line marker the flags; (5) install the mapping if nothing failed.
- For `#line` the dispatcher leaves `line` as the current token (it must not advance past it), as `PP_evalCondition()` requires of `if`. For a line marker the number is the lexer's current token: copy it as the first kept token, then read the rest in directive mode.
- A missing number is reported at the end of the directive: the location of the `TOK_EOF` that directive mode returns (the end of the line).
- The warning becomes `extra tokens at end of #line directive`. The messages of the errors do not change.
- The tokens kept are copies; their text is read through `tok->range` as today (a token from an expansion is spelled in its expansion line).

- [ ] **Step 1: Write the failing tests** in `tests/unit/test_pp_line.c`.

Table L (each source ends with a line that shows the effect):

| # | Source | Diagnostics | Output |
|---|---|---|---|
| L1 | `#define N 100` / `#line N` / `__LINE__` | none | `100` |
| L2 | `#define NAME "foo.c"` / `#line 200 NAME` / `__LINE__ __FILE__` | none | `200 "foo.c"` |
| L3 | `#define BOTH 300 "bar.c"` / `#line BOTH` / `__LINE__ __FILE__` | none | `300 "bar.c"` |
| L4 | `#define F(x) x` / `#line F(9) F("r.c")` / `__LINE__ __FILE__` | none | `9 "r.c"` |
| L5 | `#define STR(x) #x` / `#line 8 STR(q.c)` / `__LINE__ __FILE__` | none | `8 "q.c"` |
| L6 | `a` / `#line __LINE__` / `__LINE__` | none | `a $ 2` |
| L7 | `#line 1 "z\\y.c"` / `#line 10 __FILE__` / `__LINE__ __FILE__` | none | `10 "z\\y.c"` |
| L8 | `#define BAD x` / `#line BAD` / `__LINE__` | error 2:7 invalid line directive: expected integer / note 1:13 expanded from macro 'BAD' | `3` |
| L9 | `#define BAD x` / `#line 5 BAD` / `__LINE__` | error 2:9 invalid filename in line directive / note 1:13 expanded from macro 'BAD' | `3` |
| L10 | `#define TWO 5 "a" junk` / `#line TWO` / `__LINE__ __FILE__` | warning 2:7 extra tokens at end of #line directive / note 1:19 expanded from macro 'TWO' | `5 "a"` |
| L11 | `#define NEG -1` / `#line NEG` / `__LINE__` | error 2:7 invalid line directive: expected integer / note 1:13 expanded from macro 'NEG' | `3` |
| L12 | `#define E` / `#line E` / `__LINE__` | error 2:8 invalid line directive: expected integer | `3` |
| L13 | `#define F(x) x` / `#line F(` / `__LINE__` | error 2:7 unterminated function-like macro invocation / note 1:9 macro 'F' defined here | `3` |
| L14 | `#define HEX 0x10` / `#line HEX` / `__LINE__` | error 2:7 invalid line directive: the line number must be a simple digit sequence / note 1:13 expanded from macro 'HEX' | `3` |
| L15 | `#define BIG 2147483648` / `#line BIG` / `__LINE__` | error 2:7 invalid line directive: the line number must be between 1 and 2147483647 / note 1:13 expanded from macro 'BIG' | `3` |
| L16 | `#define WIDE L"w.c"` / `#line 7 WIDE` / `__LINE__` | error 2:9 invalid filename in line directive / note 1:14 expanded from macro 'WIDE' | `3` |
| L17 | `#define F(x) x` / `#line 10 "f" F(1,2)` / `__LINE__` | error 2:18 too many arguments provided to function-like macro invocation / note 1:9 macro 'F' defined here | `3` |
| L18 | `#line 5 "a" 'x` / `__LINE__` | error 1:15 unterminated character constant | `2` |
| L19 | `#define D(x) 5` / `#line D('')` / `__LINE__` | error 2:9 empty character constant | `3` |
| L20 | `#line \` / `__LINE__` / `__LINE__` | none | `2` |
| L21 | `#line \` / `7` / `__LINE__` | none | `7` |
| L22 | `#define NAME "f.c"` / `# 10 NAME` / `__LINE__ __FILE__` | none | `10 "f.c"` |
| L23 | `#define FLAG 1` / `# 20 "h.c" FLAG` / `__LINE__ __FILE__` | none | `20 "h.c"` |
| L24 | `#define N 33` / `# N "g.c"` / `__LINE__` | error 2:3 invalid preprocessing directive | `3` |
| L25 | `#define X x` / `# 5 "a" X` / `__LINE__` | error 2:9 invalid flag in line marker directive / note 1:11 expanded from macro 'X' | `3` |
| L26 | `#line 5 extra` / `__LINE__` | error 1:9 invalid filename in line directive | `2` |
| L27 | `#line 6 "a" extra` / `__LINE__ __FILE__` | warning 1:13 extra tokens at end of #line directive | `6 "a"` |
| L28 | `#line defined` / `__LINE__` | error 1:7 invalid line directive: expected integer | `2` |
| L29 | `#define CAT(a,b) a##b` / `#line CAT(1,2) CAT(L,"x")` / `__LINE__` | error 2:16 invalid filename in line directive / note 1:19 expanded from macro 'CAT' / a note `expanded from here` in `<scratch space>` at the text `L"x"` | `3` |
| L30 | `#define CAT(a,b) a##b` / `#line CAT(4,5)` / `__LINE__` | none | `45` |
| L31 | `#define EMPTY` / `#line EMPTY 12 EMPTY "e.c" EMPTY` / `__LINE__ __FILE__` | none | `12 "e.c"` |
| L32 | `#define N 7` / `#line N \` / `"s.c"` / `__LINE__ __FILE__` | none | `7 "s.c"` |
| L33 | `#line \` / `\` / `7` / `__LINE__` | none | `7` |

Adjusted from Clang: every message of an error is subc's existing one (Clang's wording differs); L13, L17, L18 and L19 have no second diagnostic and no effect (Clang goes on with the remaining tokens: a second error in L13, the directive taking effect in L17 to L19); L15 is an error (Clang accepts 2147483648); L20, L21, L32 and L33 number the line after the last line of a spliced directive (Clang gives 3, 8, 8 and 9); the notes of L8 to L16 and L25 are those subc's rules give (a token from a macro body: the note at its spelling in the definition).

Also:
- `test_line_after_error`: after each of L13, L17, L18 and L19, a following line with an unterminated character constant is reported (the lexer is not left quiet), and a following `#if 1` / `x` / `#endif` works.
- `test_file_round_trip`: for each name of `test_file_name` in `tests/unit/test_pp_predefined.c` (a quote, a backslash, a new-line, a carriage return, a NUL, 0x7F, bytes above 0x7F, a control character followed by a digit), set with `#line 1 "..."`: `#line 10 __FILE__` on the next line sets the same name again (`SourceMgr_getLineInfo()` gives the same `UniqString *` before and after).
- `test_line_too_long`: with `PP_setExpansionLineLimit()` below the length of the spelled file name, `#line 5 __FILE__` reports `macro expansion is too large` at the name and has no effect.
- `test_line_ranges`: the range of the error of L8 (as the existing code gives for a token that is not a number), L14 and L15 (the number token).
- The existing tests of `#line` and of line markers in `tests/unit/test_pp_directives.c` pass with one edit: the reworded warning.

- [ ] **Step 2: Run** the build and `all_tests pp_line`. Expected: failures (the operands are not expanded).
- [ ] **Step 3: Implement.** Update the file comment of `src/PPDirective.c`.
- [ ] **Step 4: Run** `all_tests` in the debug and sanitizer builds, the FileCheck tests, measure as the Global Constraints say (the three inputs have no `#line` with macros: the figures must equal those after Task 2 within noise) and record the figures in the report, then `/tmp/dz-audit/verify.sh` to `VERIFY: ALL OK`.
- [ ] **Step 5: Commit** `PP: Expand macros in #line and line markers`.

---

### Task 4: The driver, FileCheck tests, tracker, measurement

**Files:**
- Modify: `src/subc.c`
- Create: `tests/filecheck/pp-predefined.check.c`, `tests/filecheck/pp-predefined-diag.check.c`, `tests/filecheck/pp-line-macros.check.c`, `tests/filecheck/driver-date-epoch-N.check.c` (five), `tests/filecheck/driver-date-epoch-bad-N.check.c` (five), `tests/filecheck/driver-date-now.check.c`
- Tracker: a comment on `dz` issue `01a25896-9379`

Decisions:
- The driver sets the date right after `PP_init()`, before the buffers of the `-D` options.
- `SOURCE_DATE_EPOCH`: read with `getenv()`; valid if it is one or more decimal digits and its value is at most 253402300799 (parse by hand with an overflow check; no `strtol`, no locale). Converted to a calendar date in UTC by the driver's own arithmetic (days since 1970-01-01 to year, month, day with Gregorian leap years; no `gmtime()`). Invalid (empty, not digits, a sign, too large): print `Error: environment variable 'SOURCE_DATE_EPOCH' ('VALUE') must be a non-negative decimal integer <= 253402300799` on the standard error stream, in the form of the driver's other errors (`Error: source file not specified`), and exit with status 1 before compiling.
- Otherwise `time()` and `localtime()`; if either fails, or the year is outside 0 to 9999, no call (the default date stays). A leap second from `localtime()` (60) is passed on.

- [ ] **Step 1: Write the FileCheck tests**, anchored with `{{^}}...{{$}}` as `tests/filecheck/pp-cond-output.check.c` does, each `RUN` line setting the environment it needs (`SOURCE_DATE_EPOCH=0 %subc -E %s 2>&1`; the lines run under Bash). The tool has no check prefixes: one `RUN` configuration per file. A `CHECK-NOT` only covers the output up to the next positive match (`python3 utils/file-check.py --man`), and a `CHECK` finds its first match anywhere after the previous one, so "no diagnostic" and "nothing else printed" are shown by capturing both streams and pinning every output line in order, with the two ends closed: `// CHECK-NOT: {{^}}` before the first `CHECK` (nothing before it), `CHECK` for the first line, `CHECK-NEXT` for each following one, and `// CHECK-NOT: {{^}}` after the last (nothing after it). Prove once, by feeding `utils/file-check.py` a copy of the real output with a line added before, between and after, that this shape rejects all three. An exit status is shown by printing it (`%subc ... 2>&1; echo "status=$?"`) and matching `{{^}}status=1{{$}}`.
  - `pp-predefined.check.c` (`-E`, `SOURCE_DATE_EPOCH=0`): the five constants, `__DATE__` (`"Jan  1 1970"`), `__TIME__` (`"00:00:00"`), `__LINE__` plain and in a function-like macro invoked over three lines, `__FILE__` (match the directory part with a regex); every output line pinned, so that a diagnostic anywhere fails the test.
  - `driver-date-epoch-1.check.c` to `driver-date-epoch-5.check.c` (one value each): `86399` (`"Jan  1 1970"`, `"23:59:59"`), `951782400` (`"Feb 29 2000"`), `253402300799` (`"Dec 31 9999"`, `"23:59:59"`), `1709251199` (`"Feb 29 2024"`, `"23:59:59"`), `1709251200` (`"Mar  1 2024"`, `"00:00:00"`).
  - `driver-date-epoch-bad-1.check.c` to `driver-date-epoch-bad-5.check.c` (one value each): `xyz`, `-1`, `253402300800`, the empty string, `12 ` (a trailing space): the whole captured output is the error message with the value and then `status=1`; nothing of the source is printed.
  - `driver-date-now.check.c`: without the variable (`env -u SOURCE_DATE_EPOCH %subc -E %s`), `__DATE__` matches `"{{[A-Z][a-z][a-z] [ 0-9][0-9] [0-9][0-9][0-9][0-9]}}"` and `__TIME__` matches `"{{[0-9][0-9]:[0-9][0-9]:[0-9][0-9]}}"`.
  - `pp-predefined-diag.check.c` (`-E`): the rendered form of a diagnostic at a predefined token, with `#line __FILE__` (the error `invalid line directive: expected integer` is at the token of `__FILE__`): the message line at the name in the file, the source line, the marker under the eight characters of the name, then the note `expanded from here` at `<scratch space>` with the text of the literal and its marker. A second case with `#define M __FILE__` / `#line M`: the first line at `M`, the note `expanded from macro 'M'` at the definition, then `expanded from here`.
  - `pp-line-macros.check.c` (`-E`): `#line` with the number and the name from macros, and the line markers that `-E` prints afterwards; the rendered error of row L8 with its note.
- [ ] **Step 2: Run** the FileCheck tests with the debug and the Release build. Prove that each file detects a broken implementation: break the code it covers (the conversion of the epoch to a date, the validation of the variable, the exit status, the note of a predefined token, the expansion of a `#line` operand), see the file fail, restore the code. Say in the report what you broke for each.
- [ ] **Step 3: Measure** as the Global Constraints say (this task changes only the driver: the figures must equal those after Task 3 within noise). Then generate under `/tmp/ppbench` (a deterministic Python script kept there) `assert.c`: 200,000 uses of `#define ASSERT(c) ((c) ? (void)0 : fail(#c, __FILE__, __LINE__))`, a quarter of them spread over three lines, a few `#line` directives with a file name; compare `-E` time and memory with `clang -E` and `gcc -E` (best of 7), all three run from inside `/tmp/ppbench` on the same relative file name, and the output with `clang -std=c11 -E -P`: subc has no `-P`, so drop the lines of its output that are line markers (they start with `#`; check that no line of text does) and the empty lines of both, and collapse runs of white space outside string literals; the two must then be identical (the line numbers follow Clang). Run it through the sanitizer build too. Report the tables. A slowdown beyond noise on the existing inputs is a finding: report it and stop.
- [ ] **Step 4: Tracker.** `dz help agents`, `dz show 01a25896-9379`, then `dz comment 01a25896-9379 -m "..."`: the predefined macros and macro expansion in `#line` are done; what remains of the preprocessor items (`#include`, `#pragma` and `_Pragma`, the conditional feature macros). The issue stays open.
- [ ] **Step 5: Run** `all_tests` (debug), both FileCheck runs, then `/tmp/dz-audit/verify.sh` to `VERIFY: ALL OK`.
- [ ] **Step 6: Commit** `driver, tests: Date and time of translation; predefined macros and #line rendered`.
