# The warnings of statements and expressions — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** subc gives the warnings that Clang 18 gives by default for statements, conditions and expressions and that the design names, and acts on the attributes `deprecated`, `unavailable`, `nonnull`, `returns_nonnull` and `sentinel`.

**Architecture:** Each warning is made where Clang makes it: at the end of a full expression, of a statement, of a `switch`, at a use, at a call. Those that Clang withholds from code that cannot run go into the queue of the function (`Sema_warnWhenRun()`), which the walk over the finished body filters (`SemaFlow.h`). The places of `else`, `while` and `)` that some of them need become part of the statements. The check for unsequenced modifications is one walk over each full expression, without recursion.

**Tech Stack:** C11 as the project builds it; Python 3.8 or later for the generators; Clang 18 as the reference.

**Spec:** `doc/superpowers/specs/2026-12-26-parser-bodies-design.md` ("the design"), sections "Statement warnings", "Checks of the whole function", and the attributes named under "Declarations in blocks and functions". **Facts:** `doc/superpowers/research/2026-12-30-flow-clang.md` ("Clang facts": 0, B.2, C, D, E, G), `doc/superpowers/research/2026-12-30-flow-code.md` ("code facts": 2, 3, 5, 7, 8, 9, "Traps"; they describe the code before the walk was made), `doc/superpowers/research/2026-12-27-bodies-clang.md` ("research": 7.1 to 7.6, 1.6, Appendix B tables `7-*`, `1-ret-stack`). They are not repeated here. Where they and this plan differ, the design decides, then this plan; where a fact and Clang differ, Clang.

**Decided before planning** (rulings):
- **False warnings first.** Task 1 takes away what subc says and Clang does not: values that a warning may not take for known. Every later task adds warnings, and a false one on clean code is worse than a missing one.
- **In:** what the design names. **Out, each in the issue of Task 9:** format strings, the checks of `mem*`, `strncat`, `abs`, `free`, buffer sizes, `__builtin_va_start`, packed members, alignment of arguments, `enable_if`, `diagnose_if`, `-Wflag-enum`, `-Wassume`. The design does not name them, and clean code does not meet them.
- **`-Wswitch-bool` and `-Wenum-compare`, `-Wenum-compare-switch`** are in: they are on by default, and a few lines in functions that these tasks write.
- **A warning is silent wherever Clang is,** its oddities of macros and lines included, where they silence it.
- **Statement expressions** come with GNU C: the rules for them are left out, each walk having the one place for the new kind.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, the `xmalloc` family or an arena, no host `__int128`, host floating arithmetic only in `ConstFloatHost.c`.
- `c99core`: no mutable global state, no process-wide state.
- `-Wall -Wextra -Werror`: zero warnings with gcc and clang, in Debug and Release.
- **Diagnostics change only as this plan says:** no error is added or lost but those of the attributes (Tasks 8 and 9), no value of a constant and no layout changes, no program that Clang accepts is refused. Each expectation of an existing test that changes is in the report with Clang's output beside it; a test whose subject is something else gets a form of its code that Clang is silent about (`(void)`, a use) only if its output becomes unreadable, never to hide a difference.
- **subc's own sources stay without a diagnostic** (`own_sources_parse`) and with Clang's trees (`trees_own_sources`, `trees_inputs`).
- **Clean code stays clean:** the real files of `~/work/subc-scratch/bodies4/flow` (OpenSSL, zlib, brotli, zstd, libuv, nghttp2, c-ares, sqlite; the script is named in Task 1) have, after each task, exactly Clang's warnings of the kinds that subc has.
- **No recursion** in C over a tree or a type: 200,000 nested operators or statements take no more machine stack. **Time and memory** are bounded over the whole function, not for each expression alone:

| walk | total work in a function | extra memory |
|---|---|---|
| folding for warnings | linear: each node that a warning asked about is evaluated once for each permission; its value or its failure is kept, and an evaluation of a node above it takes that (Task 1) | an entry for each such node that folded, given back with the arena of expressions |
| unused results | linear: each comma walks down the right side of its left operand, which no other comma walks | none |
| the same operand twice (Task 6) | `n log n`: a comparison costs the smaller of its operands at most, which over nested comparisons is `n log n`: the permitted exception | a stack, given back |
| ranges of a comparison with a constant (Task 6) | linear: the walk ends at a comparison, so no operand is under two | a stack |
| sequence (Task 7) | linear, but for the union of regions (ranks and halved paths, practically linear) and the look-up of an object (a hash table) | linear in the full expression, given back after it |
| `switch` (Task 5) | `n log n` in its labels and enumerators, as today | linear |
| availability (Task 8) | each use once; each waiting use reported or dropped once | the uses in one declarator |
| addresses returned (Task 9) | linear plus the length of what is printed: a local that leads to no address is remembered as such in its declaration until the end of the body | a stack |

Each has an adversarial test with 100,000 nodes or more under `TEST_MAX_SECONDS()`: chains that fold, `1 << 0 << 0 << ...` (24 s for 8,000 today), `1 + (1 << 0) + ...` and the same with a comma or a conversion at each level, and that do not; nested comparisons `((x == x) == (x == x)) == ...`, balanced and to one side; `1 && 1 && ...`; `return p1000;` 1,000 times through 1,000 `const` locals, leading to an address and to none; a GNU range over an initializer that modifies; regions to the left, to the right and balanced.
- Python: 3.8 or later, nothing but the standard library.
- `external/` is not modified; generated files are never edited by hand. `CLAUDE.md` is not edited: the patch for it goes in the report.
- Prefer files under about 1000 lines.
- **Every shell command starts with `ulimit -v 6000000;`** (not for sanitizer builds nor for `layout_assertions_script`); every probe, script, loop and pipeline runs under `timeout`; the output of a program is never collected without a bound (`| head -c 1000000`); at most 8 processes; nothing is left running.
- **FileCheck tests pin `--target=`** whenever their output depends on it. A test of a warning that waits is without an error in its file, but where the test is about that.
- Run `./utils/format.sh` before each commit. No line over 100 columns, except RUN and CHECK lines.
- Comments, names of tests and issues describe the code; they do not refer to a plan, task, review, part, stage or ruling.
- Prove that each new test can fail: break the code, see it fail, restore. Say what you broke in the report.
- After every commit: the gcc and the clang build have no warning and all tests pass with both; an ASan+UBSan build with gcc under `/tmp` (`-DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all"`) and Release builds with **both** compilers are clean before each task's last commit. Run independent suites side by side.
- Commit only your task's files with `git add <paths>`. Messages: `Area: Summary`, ending with `Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>`. Never push.

Commands:

```bash
cmake --build cmake-build-debug
ctest --test-dir cmake-build-debug --output-on-failure -j 8
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
./cmake-build-debug/tests/unit/all_tests <substring>
```

**No regression of the diagnostics:** `python3 -B ~/work/subc-scratch/bodies2/compare.py cmake-build-debug/src/subc --all --save FILE` before and `--all --base FILE` after a change; the number of the same rows only grows, and each task names the tables it must bring to Clang. `python3 /tmp/bodies-cmp/compare.py SUBC` has 0 crashes and 0 REGRESSED.

## Review Focus

- **A false warning on clean code** is the worst fault: `(void)f();`, `x = y == z;`, `while ((c = *p++))`, `if ((x = f()))`, `do { } while (0);`, `assert(x);` with and without `NDEBUG`, `for (; *p; p++) ;` with the `;` on its own line, macros that expand to an expression statement or to nothing, `switch (e)` with a `default:`, `i++, a[i] = 0`, `i = (i++, 0)` and other forms with a sequence point (`a[i] = i++, 0` is not one: Clang warns, and that is a test of the warning), `offsetof` written by hand (`&((struct S *)0)->m`), `sizeof(a) / sizeof(a[0])`, `sizeof(a) / sizeof(*a)`, `c == EOF` with an `int`.
- **The headers of the system:** nothing is reported for what stands in them, and macros of theirs used in user code (`FD_SET`, `isdigit`, `assert`, `errno`, `va_arg`, `NULL`) give what they give in Clang.
- **The order** of several warnings of one expression, one statement, one `switch`, and of those at once against those that wait.
- **After an error:** nodes of the recovery, a statement lost, a `case` without a value: no crash, nothing more than Clang gives.
- **Repetition:** an operand that is built twice (`sizeof`, `typeof`), an initializer shared by several elements, GNU ranges, an expression in a macro argument used twice.

---

### Task 1: What a warning may take for a value

**Files:**
- Modify: `src/SemaConst.c`, `src/SemaConstCheck.c`, `src/SemaConstInternal.h`, `src/SemaConstBuiltin.c` (or a new `src/SemaConstObjectSize.c`), `src/SemaExprConv.c`, `src/SemaExprBinary.c`, `src/SemaExprInternal.h`
- Test: `tests/unit/test_sema_const_*.c` (where these functions are tested), `tests/filecheck/{warning-values,object-size}.check.c`

**Interfaces — produces:**

```c
/// What an evaluation for a warning passes over, as Clang's SideEffectsKind (its third kind, only
/// undefined behaviour, is used by no check of Sema).
typedef enum FoldAllow {
  /// SE_NoSideEffects: a side effect or undefined behaviour leaves no value.
  FOLD_STRICT,
  /// SE_AllowSideEffects: both are passed over: `(f(), 3)` is 3, `1 << 40` what it wraps to.
  FOLD_SIDE_EFFECTS,
} FoldAllow;

/// Clang's EvaluateAsInt() outside of a constant expression, for a warning.
bool Sema_foldForWarning(Sema *s, const Expr *e, FoldAllow allow, ConstValue *out);

/// Clang's EvaluateAsRValue() and EvaluateAsFloat() there: any arithmetic value.
bool Sema_evaluateForWarning(Sema *s, const Expr *e, FoldAllow allow, ConstValue *out);
```

**The purposes of an evaluation** stay apart; only the third changes here:

| purpose | functions | callers | here |
|---|---|---|---|
| a constant is required (ICE, folding of GNU C, static initializers) | `Sema_foldConstant()`, `Sema_evaluateConstant()`, `Sema_foldWrapped()` and the checks of `SemaConstCheck.c` | `SemaConstType.c:71`, `SemaConstStatic.c:234`, `SemaAttrStmt.c:70`, `SemaBuiltinAtomic.c:753`, `SemaInitUnion.c:79`, `SemaStaticAssert.c:80,202`, `SemaSwitch.c:94`, `TreeDumpDecl.c:46` | not changed, but that object sizes are known |
| what control does | `Sema_foldTruth()`, `Sema_foldsToFalse()`, `Sema_foldIgnoringEffects()`, `Sema_conditionTruth()` | `SemaFlow.c`, `SemaFlowCond.c`, `SemaBuiltinAtomic.c:538` | not changed, but that object sizes are known: their unit tests hold, and get rows for these |
| a warning | the two new ones | the table below | new |

| warning, function of subc | Clang (LLVM 18.1.3) | evaluation |
|---|---|---|
| division by zero, `SemaExprBinary.c:339` | SemaExpr.cpp 11478 | integer, strict |
| shift counts and `<<` that loses bits, `SemaExprBinary.c:365,386`, `SemaExprWarn.c:436` | SemaExpr.cpp 12114, 12153 | integer, strict |
| logical operand that is a constant, `SemaExprWarn.c:170` | SemaExpr.cpp 14063 | integer, strict |
| `<<` as a condition, `SemaExprWarn.c:347` | to be measured (step 1) | integer |
| array bounds, `SemaExprConv.c:134` | SemaChecking.cpp 18007 | integer, side effects |
| constant conversions and their ranges, `SemaExprConv.c:496,566` | SemaChecking.cpp 15603, 15674, 15985, 16035; 14253 for a range | integer, side effects |
| bit-fields, `SemaExprConv.c:649` | SemaChecking.cpp 15035 | integer, side effects |
| floating values, `SemaExprConv.c:439` | SemaChecking.cpp 15219, 15780 | arithmetic, side effects |
| `no case matching constant switch condition`, `SemaSwitch.c:273` | SemaStmt.cpp 1346 | integer, side effects |

**`__builtin_constant_p`** in an evaluation for a warning, with either permission: 1 if the operand is a constant; 0 if it is not and may have side effects; else no value (Clang: `Info.InConstantContext || Arg->HasSideEffects()`). `evaluatedConstantP()` has this rule and is told by the purpose, no longer by `ignoreSideEffects` alone.

**`__builtin_object_size`, `__builtin_dynamic_object_size`** give the same in every purpose, measured with Clang 18:

| operand | value |
|---|---|
| leads to a named object, a member, an element or a compound literal, at a constant offset, also behind an operand with side effects (`(n++, arr)`) | what is left of the object from there (types 0 and 2) or of the subobject (1 and 3); 0 past its end |
| else, with possible side effects (`p++`) | -1 for types 0 and 1, 0 for 2 and 3 |
| else (`p`, `arr + n`, a string literal) | no value: not a constant where one is required |

So `_Static_assert(__builtin_object_size(arr, 0) == 16, "");`, which subc refuses today, is right, and `if (__builtin_object_size(arr, 0) != 16) n = n << 40;` is silent, as control does not come there. What Clang does with an array at the end of a structure, a union, a cast to another pointer type and an incomplete object is read in `tryEvaluateBuiltinObjectSize()` and `determineEndOffset()` (ExprConstant.cpp) and has a row of the test for each.

**The memo of a failure** (`EXPR_FLAG_FOLD_FAILED`) belongs to one purpose: the evaluations for warnings neither read nor write it, and have one flag each for strict and for side effects (after none was passed over) (`Expr::flags` is full with 8 bits: it becomes 16 bits wide if `sizeof(Expr)` stays, else the report says what it costs). 

**The memo of a value:** the evaluations for warnings keep the results of the rvalues they were asked about in a table.

- The key is the node, the permission, and whether a side effect was passed over before the node (`Evaluation::sideEffects` as it comes in, on which `__builtin_constant_p` depends, also deep in the node: `signed char b = (g(), (__builtin_constant_p(1) << 9));` is silent in Clang, without the `g(),` it is not). A failure under side effects has the same key: the flag of the node is for no side effect before it, one after a side effect is an entry of the table. Under the strict permission nothing is evaluated after one.
- An entry has the whole `NodeResult` (with `undecidedCause`) and what the node alone adds to its evaluation: undefined behaviour, a failure, a side effect passed over; not what came in. An evaluation that takes an entry merges that as if it had walked the node.
- A node is taken from the table only where it is evaluated; a failure found where it is not evaluated is not kept.
- The table is emptied where `Sema::cur` is reset (`ParseExternal.c`; and wherever else that arena is given back): the address of a node may be used again.
- A purpose that is no warning neither reads nor fills it.

Tests: the same node alone and after an operand with a side effect, asked in both orders, for `__builtin_constant_p(1) << 9`, `__builtin_constant_p(n) << 9`, an enclosing node of each, and one that fails; two declarations of the same shape with other values, one after the other. dz 01a2c523-e5af is closed with it.

A sub-expression in an evaluation is skipped only by the flag of that evaluation, or by `EXPR_FLAG_NEVER_CONSTANT` where side effects are not passed over.

| input | Clang |
|---|---|
| the seven functions of dz 01a2c8de-98c4 | nothing |
| the same with an operand that has side effects (`__builtin_constant_p(n++)`) | taken for 0: the warning |
| `static int b[__builtin_constant_p(x) ? 1 : 2];`, `case`, `_Static_assert`, initializers, bounds to be folded | as today |
| `signed char c = (n, 300);`, `arr[(g(), 7)]` | the warning (dz 01a2b851-90be) |
| `n << (g(), 40)`, `n / (g(), 0)` | nothing: strict |
| `#define SEVENTH(x) (x)[7]` of a system header, `SEVENTH(a)` in the main file (dz 01a2c98f-889e) | nothing: an index past the end is silent if the `]` was written in a system header and the index in the same file; a negative one is not |

- [ ] **Step 1:** For each warning that asks for a value (shift, division, array bounds, constant conversions, literal conversions, logical operand, `x ^ y`, string plus integer), check the table above by a measured pair (a side effect inside; undefined behaviour inside); what differs is in the report.
- [ ] **Step 2:** Failing tests from it: each warning with `__builtin_constant_p(n)`, `__builtin_constant_p(n++)`, `(g(), K)`, `1 << 40` inside, `__builtin_object_size`.
- [ ] **Step 3:** A unit test that evaluates one node for each purpose and permission, in every order of two, over the operands `__builtin_constant_p(n)`, `(g(), 3)`, `1 << 40`, `n`, `1 / 0`: each answer is the one it gives alone, also as an operand of a node asked about later. Then implement.
- [ ] **Step 4:** Put the script that compares real files with Clang (`~/work/subc-scratch/bodies4/flow/t4/real.py`) at `~/work/subc-scratch/bodies4/warn/real.py`, with an option for the kinds of warnings to compare; the next tasks use it. Files that use `__builtin_constant_p` and `__builtin_object_size`: glibc's `_FORTIFY_SOURCE=2` headers with `-O2` semantics are not reached by subc's macros, so write six of them out by hand from the kernel's `BUILD_BUG_ON`, `swab`, `ilog2` forms.
- [ ] **Step 5:** dz 01a2c8de-98c4 is closed, 01a2c523-e5af and 01a2c98f-889e too; 01a2b851-90be and 01a29be4-9a30 get a comment on what is left or are closed.
- [ ] **Step 6: Commits:** `Sema: __builtin_object_size of known objects`, `Sema: The values that warnings use are those Clang knows`

### Task 2: The arguments of attributes, and `unavailable`

No diagnostic changes in this task.

**Files:**
- Modify: `src/Attr.{h,c}`, `src/attrs.def`, `src/ParseAttr.c`, `src/SemaAttr.c`, `src/SemaAttrEntity.c`, `src/SemaAttrStmt.c`, `src/SemaAttrTag.c`, `src/SemaDeclSpec.c`, `src/SemaEnum.c`, `src/Decl.h`, `src/TreeDumpDecl.c`, `utils/tree_rules.py`
- Test: `tests/unit/test_parse_attr.c` or where attributes are tested, `tests/unit/test_sema_arena.c`, `tests/filecheck/decl-arena.check.c`, `tests/trees/inputs/`

**Interfaces — produces:** `Attr` with `const AttrArg *args; unsigned argCount;` in the place of `arg`, and `const AttrArg *Attr_firstArg(const Attr *a)` (never NULL: an empty argument if there is none), for the readers of today. `ATTR_UNAVAILABLE`, kept with its message and place on each kind of declaration that Clang keeps it on, merged over redeclarations as there (`Decl::unavailable` and its message, as `deprecated` has them).

- **Who owns what:** the array of arguments and the strings are in the compilation's arena, as the attribute is. An expression stays where it is today: that of `aligned` in the compilation's arena, that of `cleanup` as today, every other in `Sema::cur`, not to be read after its external declaration. So that nothing can read it, the arguments of the attributes that Task 9 adds are turned into numbers when the declaration is made (`AttrArg::value`), and `AttrArg::expr` is cleared then.
- **All readers and writers move:** `SemaAttr.c:191,195,370,397,399,433`, `SemaAttrEntity.c:50,110,128,177,207,257,304,309,534`, `SemaAttrStmt.c:68,70`, `TreeDumpDecl.c:43,46,65-72`, and the writers `ParseAttr.c:132-156` and `SemaDeclSpec.c:403` (the argument it makes for `_Alignas`).
- `Decl::u.enumConst.mayBeMissing` is there already and stays; its comparison of the name `unavailable` gives way to the kind. Task 5 needs nothing more of Task 8.
- [ ] **Step 1:** Failing tests: `unavailable` with and without a message on a function, an object, a parameter, a member, a `typedef`, a tag, an enumerator and over redeclarations, in the dump; two and more arguments kept (`nonnull(1, 2)`), read in the external declaration; under ASan, `aligned`, `cleanup`, `section` and `alias` read after the arena was reset, by a redeclaration and by the dump.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** The rules of the tree comparison that count the dropped `unavailable` go; `trees_inputs` has an input for it. Both `compare.py`: no row changes.
- [ ] **Step 4: Commit:** `Attr: All arguments are kept, and unavailable`

### Task 3: Unused results

**Files:**
- Create: `src/SemaUnused.c`, `tests/unit/test_sema_unused.c`, `tests/filecheck/unused-results.check.c`
- Modify: `src/SemaExprWarn.c` (`Sema_warnUnusedLeft()` and its walk move to `SemaUnused.c`), `src/SemaStmt.{h,c}`, `src/ParseStmt.c` (the clauses of `for`), `src/SemaExprInternal.h`, `src/warnings.def`

**Interfaces — produces:**

```c
/// Clang's DiagnoseUnusedExprResult(): warn if the value of an expression that is a statement, or
/// the first or third clause of a `for`, is not used and has no effect.
/// \param e The expression, complete (after Sema_finishFullExpr()); NULL for none.
void Sema_warnUnusedStmt(Sema *s, const Expr *e);
```

- The table of Clang facts C.1 is the rule, with its places and texts, and the correction in 0 (both operands of `&&` and `||`; `f0(), 0`); one function finds the expression that decides, its place and which text, and serves the left operand of a comma too.
- `warn_unused_result` on a function, on the tag or the `typedef` of its result (`Decl::warnUnusedResult`, `TAG_ATTR_*`), and on a function type behind a pointer; `pure`, `const` with builtins.
- What waits and what is given at once: Clang facts B.2 (only the plain text waits, with the whole statement).
- Macros: Clang facts C.1; `Sema_isInMacro()` and `inMacroBody()` are there twice: one of them goes.
- [ ] **Step 1:** Failing tests: each row of C.1, each macro form, `for`, commas in commas, volatile and atomic objects, after an error (a RecoveryExpr is silent), the order against the other warnings of the expression.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Existing tests: 54 or so get new warnings (code facts 8). For each decide by its RUN line; the report lists the files, and for changed expectations Clang's output.
- [ ] **Step 4:** Tables `7-unused`, `7-unused-place`, `7-reach*`, `7-order*` of `compare.py --all` (their rows that have only warnings subc then has) are Clang's. The real files.
- [ ] **Step 5: Commit:** `Sema: Unused results of expressions and calls`

### Task 4: Conditions, `else` and empty bodies

**Files:**
- Modify: `src/Stmt.h`, `src/ParseStmt.c`, `src/ParseBody.c`, `src/ParseLabel.c`, `src/SemaStmt.{h,c}`, `src/SemaSwitch.c`, `src/StmtDump.c` if it shows them, `src/warnings.def`
- Create: `src/SemaStmtWarn.c`, `tests/filecheck/{condition-warnings,dangling-else,empty-body}.check.c`, `tests/unit/test_sema_stmt_warn.c`

**Interfaces — produces:** in `Stmt`: `SMLoc rParenLoc` (the `)` of the condition or head of `if`, `switch`, `while`, `do`, `for`), `SMLoc elseLoc` (`if`), `SMLoc whileLoc` (`do`), invalid if not there; `bool isAfterEmptyMacro` of STMT_NULL (the token before the `;` was the end of a macro that expanded to nothing: Clang's hasLeadingEmptyMacro).

```c
/// Clang's DiagnoseAssignmentAsCondition() and DiagnoseEqualityWithExtraParens(), for the condition
/// of `if`, `while`, `do` and `for`.
void Sema_warnConditionForm(Sema *s, const Expr *cond);

/// Clang's DiagnoseEmptyStmtBody(), for `if` without `else` and `switch`.
void Sema_warnEmptyBody(Sema *s, const Stmt *stmt);

/// Clang's DiagnoseEmptyLoopBody(), for `while` and `for`.
/// \param next The statement after the loop in the same block.
void Sema_warnEmptyLoopBody(Sema *s, const Stmt *loop, const Stmt *next);
```

- Rules: research 7.3 to 7.5, Clang facts 0 (the presumed line of the `)` against the spelling line of the `;`), C.2, C.3. The place in the token stream where Clang has "an empty macro before the `;`": `Token` has the flag or gets it (`TokenStream`, `PP`); measure `-E` text, where it is lost in Clang too.
- The dangling `else`: Clang's parser hands the place of an `else` outwards (`InnerStatementTrailingElseLoc`): with the stack of waiting statements of `ParseBody.c` it is a field of each frame.
- `W switch condition has boolean value` at the word `switch`.
- [ ] **Step 1:** Failing tests: the rows of tables `7-paren`, `7-dangling`, `7-empty` and their macro and `#line` forms.
- [ ] **Step 2:** Implement; dz 01a2bc3b-6249 is closed.
- [ ] **Step 3:** The three tables are Clang's. The real files.
- [ ] **Step 4: Commit:** `Sema: Assignments as conditions, dangling else, empty bodies`

### Task 5: `switch`

**Files:**
- Modify: `src/SemaSwitch.c`, `src/warnings.def`; create `src/SemaSwitchEnum.c` if `SemaSwitch.c` would pass about 600 lines
- Test: `tests/filecheck/switch-enum.check.c`, `tests/unit/test_sema_switch.c`

- Clang facts C.4 in its order: `overflow converting case value` and different enumerations from the last label to the first; duplicates, after which nothing more; `no case matching constant switch condition`; values not of the enumeration, sorted by value; values left out, by value, of equal ones the first declared; then the empty body (Task 4).
- The operand is what is under implicit conversions and parentheses; `coversEnum()` is there and uses the same walk over enumerators: one function gives the sorted enumerators to both.
- `flag_enum`, `enum_extensibility(open)`, `unavailable`, `deprecated`, `unused` enumerators, names of `const` objects of the enumeration, an enumeration without enumerators.
- `unavailable` enumerators are known by `Decl::u.enumConst.mayBeMissing`: a test with one left out of a `switch` without a `default:`, silent.
- 10,000 enumerators and 10,000 `case`s: sorted once, no square.
- [ ] **Step 1:** Failing tests: each row of C.4 and table `7-switch-enum`.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** The table is Clang's; a generator (`warn/switch.py`: random enumerations with equal and negative and wide values, packed ones, attributes, random `case`s, constant operands; 10,000 functions on x86-64, 2,000 on arm64 macOS). The real files.
- [ ] **Step 4: Commit:** `Sema: Enumerators that a switch leaves out, and values it cannot have`

### Task 6: Comparisons

**Files:**
- Create: `src/SemaCompareWarn.c`, `tests/unit/test_sema_compare_warn.c`, `tests/filecheck/tautological-compare.check.c`
- Modify: `src/SemaExprBinary.c`, `src/SemaExprConv.c` (`typeRange()`, `valueRange()` become shared), `src/SemaExprInternal.h`, `src/warnings.def`

- Clang facts D.1: self-comparisons, arrays, string literals (at once), constants out of range (waits, decided by the comparison), different enumerations (at once). The lists of silent forms there are tests, all of them.
- The place among the other warnings of a comparison (pointer to null, sign, `!x == y`): measured, one test each.
- "The same operand" is a walk over two trees in step; it is asked once for a comparison, and ends with the smaller one.
- [ ] **Step 1:** Failing tests: every form of D.1, silent ones too; on the four targets those with `char`.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Table `7-self`; a generator (`warn/compare.py`: two operands from types of all widths, bit-fields, enumerators, constants near the limits, casts, macros; 20,000 comparisons, several in one file as separate functions; on x86-64, AArch64 Linux and arm64 macOS). dz 01a29be4-9743 is closed or says what is left. The real files.
- [ ] **Step 4: Commit:** `Sema: Comparisons that are always true or false`

### Task 7: Unsequenced modifications

**Files:**
- Create: `src/SemaSequence.c`, `tests/unit/test_sema_sequence.c`, `tests/filecheck/unsequenced.check.c`
- Modify: `src/SemaStmt.c` (`Sema_finishFullExpr()`), `src/SemaInit.c` (initializers are full expressions), `src/SemaWaiting.c`, `src/SemaExprInternal.h`, `src/warnings.def`

**Interfaces — produces:**

```c
/// Clang's SequenceChecker: warn of objects that a full expression modifies and uses, or modifies
/// twice, without a sequence point between. Does nothing without EXPR_FLAG_MODIFIES.
void Sema_checkSequence(Sema *s, TreeRef full);

/// Sema_warnWhenRun() for a warning that is given only if both expressions are reached.
void Sema_warnWhenBothRun(Sema *s, const Expr *e, const Expr *other, SMLoc loc, WarningID id,
    const char *format, ...);
```

- The rules are those of Clang facts D.2 and the source (`SequenceChecker`, SemaChecking.cpp of LLVM 18.1.3; `~/work/subc-scratch/bodies4/clang` has it): regions as a tree of numbers with "merged into its parent", for each object the read, the modification as a value and as a side effect.
- **Which expressions, and when:** those of Clang's `CheckCompletedExpr()`, which subc has as `Sema_checkCompletedExpr()` and `Sema_checkCompletedInit()`: the check stands in both after the conversions, before `Sema_checkIntOverflow()`. The tree is the one these get: for an initializer the typed tree, in which an element that a GNU range shares is one node and is walked once; a compound literal is walked as a part of the expression it is in, and is no full expression of its own. An expression with `EXPR_FLAG_VALUE_UNKNOWN` is not checked; one with another error is, and a RecoveryExpr in it as Clang walks it.
- **Cheap where nothing can happen:** no counter, which would need a start and an end, but a flag of the node: `EXPR_FLAG_MODIFIES`, set by `Sema_finishExpr()` for `=`, `op=`, `++`, `--` of an EXPR_DECL_REF under parentheses, and for a node with such a child; for a list of initializers it is gathered as `errorMarks` is. It may be set where the modification is never evaluated (`sizeof(i++)`): the walk then finds nothing. An operand that is built again has it as the first one. The walk is made only for a full expression with the flag.
- **The two nodes of a waiting warning:** `WaitingWarning` gets `other` beside `e`. `decidingNode()` is applied to each (parentheses, `isReplaced`), `enterMark()` enters both, and `isGiven()` is false if either is `FLOW_DEAD`; a node that the walk has not met counts as reached, as today. All of this is in the three callbacks, which the records of GNU ranges go through too; after an error everything is given, as today.
- Clang's checker is not linear in one place (regions are merged by a union without ranks): subc's is linear or `n log n`: 100,000 terms of `i++ + i++ + ...` and of `a = b = c = ...`.
- The values of the operands of `&&`, `||` and `?:` that the checker asks for: each is folded once, not again for each operator above it (`1 && 1 && ...`, 100,000 times).
- [ ] **Step 1:** The queue, with a unit test over `Sema_warnWhenBothRun()`: both reached, either dead, neither, one absent from the walk, the same node twice; in a record that is replayed for a GNU range; with an operand built twice (`sizeof`, `typeof`); flushed after an error. **Commit:** `Sema: Warnings that wait for two expressions`
- [ ] **Step 2:** Failing tests: all rows of D.2, those that are silent too; `a[i] = i++, 0;`; a compound literal and a list of initializers that modify; a GNU range over such an element (once); an unevaluated modification beside an evaluated one; an expression after one with an error.
- [ ] **Step 2b:** The flag, then the walk, with a stack of frames of its own.
- [ ] **Step 2c:** The cost: `perf stat -e instructions:u` over `subc -fsyntax-only` on each `src/*.c`, five runs, the least of each, Release with gcc, this task's base against its head; under 1% in the sum, else the report says where it goes.
- [ ] **Step 3:** A generator (`warn/sequence.py`: expressions of depth up to 6 over three variables with all operators of C11, calls, initializer lists, constant conditions, `sizeof`, dead arms; 30,000): line, column, text and order as Clang's.
- [ ] **Step 4:** The real files; `7-more`, `7-order*`.
- [ ] **Step 5: Commit:** `Sema: Unsequenced modifications`

### Task 8: Uses of declarations: `deprecated`, `unavailable`

**Files:**
- Create: `src/SemaAvailability.c`, `tests/unit/test_sema_availability.c`, `tests/filecheck/{deprecated,unavailable}.check.c`
- Modify: `src/SemaUse.c`, `src/SemaExprRef.c`, `src/SemaDeclSpec.c`, `src/SemaTag.c`, `src/SemaField.c`, `src/SemaEnum.c`, `src/SemaInitDesig.c`, `src/SemaInitList.c`, `src/SemaRedecl*.c`, `src/ParseDeclaration.c`

**Interfaces — produces:**

```c
/// Report the use of a declaration that is `deprecated` (a warning; not where the declaration it is
/// used in is `deprecated` or `unavailable`) or `unavailable` (an error; not where that is
/// `unavailable`); inside the specifiers and the declarator of a declaration it waits until
/// that is known.
/// \param d A function, object, parameter, member, typedef name, tag or enumeration constant.
/// \param loc The name used.
void Sema_checkAvailability(Sema *s, const Decl *d, SMLoc loc);
```

- Clang facts E.2. The attributes, their messages and places are there (Task 2).
- **An error is added:** the use of an `unavailable` declaration. Only where Clang has it; the headers of the four sweeps must stay as clean as they are.
- What waits for the declarator: a list in the state of the declaration being parsed, reported or dropped when the declaration is made; nested ones (parameters) as Clang orders them.
- **In system headers,** by the place of the use: the warning is not given, but with `-Wsystem-headers`; the error is, with its note, as Clang gives it (measured). So the SDK's own headers may get errors: the sweeps decide, and what Clang refuses there is refused.
- [ ] **Step 1:** Failing tests: each row and each kind of use of E.2; uses inside deprecated functions, structures, typedefs; the parameter before the result; a member without a designator; an enumerator of a deprecated enumeration; a redeclaration between two uses; for both attributes in each of the three kinds of declaration around it (plain, deprecated, unavailable); each in a system header with and without `-Wsystem-headers`.
- [ ] **Step 2:** Implement; dz 01a2bab0-bf9b is closed.
- [ ] **Step 3:** Both parse sweeps on Linux are as before.
- [ ] **Step 4: Commit:** `Sema: Uses of deprecated and unavailable declarations`

### Task 9: Null pointers, small arrays, sizes, addresses of locals

**Files:**
- Create: `src/SemaCallWarn.c`, `src/SemaReturnAddress.c`, `tests/filecheck/{nonnull,sentinel,static-array-argument,null-dereference,sizeof-division,return-stack-address}.check.c`, `tests/unit/test_sema_call_warn.c`
- Modify: `src/Attr.h`, `src/attrs.def`, `src/SemaAttrEntity.c`, `src/SemaExprCall.c`, `src/SemaExprRef.c`, `src/SemaExprBinary.c`, `src/SemaStmt.c`, `src/SemaExprConv.c`, `utils/tree_rules.py`

**Interfaces — consumes:** `Attr::args` (Task 2). **Produces:** the values of the integer arguments of `nonnull` and `sentinel`, evaluated when the declaration is made and kept as numbers with the function (`DeclExtra`); of these two attributes no expression is kept past its external declaration.

- `nonnull`, `returns_nonnull` (Clang facts E.3) with the errors and warnings of their declaration, calls (waits, decided by the argument), the function itself (`if (p)`, `p == 0`; not once `p` was assigned to before in the text), the `return` of a null pointer.
- `sentinel` (E.4) with its six diagnostics of the declaration.
- `[static N]` (D.3), the null dereference (D.3; waits, decided by the `*`), `sizeof` divided (D.3), the address of a local object returned (C.5; at once, without recursion: a stack of its own; a `const` local is followed once for each `return` that names it, unless it is known to lead to no address: the notes that Clang gives on the way are as long).
- [ ] **Step 1:** Failing tests: each row of those sections, silent ones too, and tables `1-ret-stack`, `4p-part4`, `7-more`.
- [ ] **Step 2:** Implement, one commit for each of: attributes; calls; returned addresses.
- [ ] **Step 3:** A generator (`warn/address.py`) for returned addresses: 10,000 operands of `return` from the grammar of C.5.
- [ ] **Step 4:** All tables with `--all`: what is left is listed by kind, and is only what "Out" above, GNU C and issues name. The real files with all kinds. dz 01a2b97e-4cc2, 01a29be4-983c, 01a2914c-8bfa closed or with what is left; an issue has the "Out" list, with Clang facts D.3 and F.
- [ ] **Step 5: Commits:** `Sema: The attributes nonnull, returns_nonnull and sentinel`, `Sema: Null pointers and small arrays as arguments`, `Sema: Addresses of local objects returned, and other single warnings`

## After the tasks

- The final review of the whole range, then Codex's, then the Mac (the builds, ctest, both sweeps with `--parse`: the uses of `unavailable` declarations in the SDK's headers above all).
- `CLAUDE.md`: the modules, and in its first section that these warnings are there.
