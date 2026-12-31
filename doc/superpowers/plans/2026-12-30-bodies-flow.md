# The flow of a function — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** At the closing brace of a function subc finds the jumps into the scope of a variably modified object, withholds the warnings about code that cannot run, and warns of a missing `return` and of a `noreturn` function that returns, all as Clang 18 does.

**Architecture:** `noreturn` becomes part of a function type, so that a call through a pointer is known not to return. One walk over the body (`SemaJump.c`) finds the scopes that jumps enter. Another (`SemaFlow.c`), in the order in which Clang's graph evaluates, carries whether control is there, for a condition whether it leaves as true and whether as false, and repeats until no label changes its answer; it marks the expressions that the waiting warnings keep. No control-flow graph is built.

**Tech Stack:** C11 as the project builds it; Python 3.8 or later for the generator of functions; Clang 18 as the reference.

**Spec:** `doc/superpowers/specs/2026-12-26-parser-bodies-design.md` ("the design"), section "Checks of the whole function". **Facts:** `doc/superpowers/research/2026-12-30-flow-clang.md` ("Clang facts": A jumps, B reachability, E.1 `noreturn`, E.5 `fallthrough`, H what is hard) and `doc/superpowers/research/2026-12-30-flow-code.md` ("code facts": 1 the closing brace, 2 the warnings that wait, 3 the tree, 4 truth values, 5 attributes, 9 silencing, "Traps"). They are not repeated here. Where they and this plan differ, the design decides, then this plan.

**Decided before planning** (rulings):
- **Part 4 of the build order is two pieces of work.** This one is what needs the whole function. What the design asks for besides comes after it, over the walk that is made here: the statement warnings (unused results of expressions and calls, assignment as a condition, superfluous parentheses, dangling `else`, empty bodies, `switch` over an enumeration, overflowing `case` values, the address of a local object returned), the expression warnings (comparisons always true or false or with a string literal, unsequenced modifications, dereference of a null pointer, `sizeof` of an array divided by that of something else, arrays too small for a `static` parameter) and the attributes `deprecated`, `unavailable`, `nonnull`, `sentinel`. Of those, unused results, comparisons with a constant out of range, unsequenced modifications, null dereference and `nonnull` wait for the closing brace; the others come at once (Clang facts B.2).
- **The walk repeats instead of building a graph,** as the design says. A pass is linear; there is another one only if a label, a loop or a `case` in code that was dead became live by something after it. A chain of n labels, each made live by a `goto` behind the next, takes n passes: 1,000 of them must stay under a second in a Release build.
- **Clang's answers, its oddities too,** where they decide whether a warning is given: the right side of `=` runs before the left; `x || !x` is known only as a condition; `while (x | 1)` never ends and `while ((x | 1))` may; `default:` is dead once every enumerator has a `case`; an expression that Clang's graph does not contain counts as reached (Clang facts B.2, B.3).
- **After an error nothing is analysed,** for the rest of the file: all that waits is given, no missing `return`. Errors that only `-pedantic-errors` makes do not count (code facts 9).
- **`_Noreturn` marks the declaration, `noreturn` the type** (Clang facts E.1). The conversion of an ordinary function to a pointer to a `noreturn` one is the error it is in Clang.
- What GNU C brings (computed `goto`, statement expressions, `asm goto`) comes with those forms. The walks have one place each where a new kind of statement or expression is added.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, the `xmalloc` family or an arena, no host `__int128`, host floating arithmetic only in `ConstFloatHost.c`.
- `c99core`: no mutable global state, no process-wide state.
- `-Wall -Wextra -Werror`: zero warnings with gcc and clang, in Debug and Release.
- **Diagnostics change only as this plan says:** no value of a constant and no layout changes, no program that was accepted and that Clang accepts is refused, nothing that was Clang's is lost. Each expectation of an existing test that changes is in the report with Clang's output beside it.
- **subc's own sources stay without a diagnostic** (`own_sources_parse`) and with Clang's trees (`trees_own_sources`, `trees_inputs`).
- **No recursion** in C over a tree or a type: 200,000 nested statements or operators take no more machine stack, and time stays linear in the size of a function but where this plan says otherwise.
- Python: 3.8 or later, nothing but the standard library.
- `external/` is not modified; generated files are never edited by hand. `CLAUDE.md` is not edited: the patch for it goes in the report.
- Prefer files under about 1000 lines.
- **Every shell command starts with `ulimit -v 6000000;`** (not for sanitizer builds nor for `layout_assertions_script`); every probe, script, loop and pipeline runs under `timeout`; the output of a program is never collected without a bound (`| head -c 1000000`); at most 8 processes; nothing is left running. This machine ran out of memory three times by commands without a limit.
- **FileCheck tests pin `--target=`** whenever their output depends on it.
- Run `./utils/format.sh` before each commit. No line over 100 columns, except RUN and CHECK lines.
- Comments, names of tests and issues describe the code; they do not refer to a plan, task, review, part, stage or ruling.
- Prove that each new test can fail: break the code, see it fail, restore. Say what you broke in the report.
- After every commit: the gcc and the clang build have no warning and all tests pass with both; an ASan+UBSan build of your own under `/tmp` (`-DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all"`) and Release builds with **both** compilers are clean before each task's last commit. Run independent suites side by side.
- Commit only your task's files with `git add <paths>`. Messages: `Area: Summary`, ending with `Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>`. Never push.

Commands:

```bash
cmake --build cmake-build-debug
ctest --test-dir cmake-build-debug --output-on-failure -j 8
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
./cmake-build-debug/tests/unit/all_tests <substring>
```

**No regression of the diagnostics:** `python3 -B ~/work/subc-scratch/bodies2/compare.py cmake-build-debug/src/subc --save FILE` before and `--base FILE` after a change in sema; `python3 /tmp/bodies-cmp/compare.py SUBC` has 0 crashes and 0 REGRESSED. The second has an error in each input, so Clang analyses no flow there: it shows that after an error everything is given.

## Review Focus

- **A false warning on clean code** is the worst fault here: `do { } while (0)`, `assert(0);` at the end, `for (;;)` with a `return` in it, `switch` over all enumerators with a `return` in each `case` and none after it, `while ((c = *p++))`, `if (sizeof(x) == 4) return 1; else return 2;`, a function that ends in `exit(1)` or `abort()`: silent wherever Clang is.
- **A warning lost** because a node was not met: an expression in the bound of an array of variable length, in the operand of a `typeof`, in a type name, in an initializer that several elements share, in a list of a GNU range.
- **Dead code that lives:** a label in dead code with a `goto` later, a `case` in a loop in a `switch`, a loop entered in the middle.
- **A function with errors,** of any kind that the recovery leaves: `body` NULL, a `case` without a value, a jump to a label that is not there, an EXPR_RECOVERY as a condition.
- **Size:** 10,000 `case`s, 10,000 nested `if`s without braces, 100,000 terms of `&&`, 1,000 waiting warnings in one function, 100,000 small functions in one file.

---

### Task 1: `noreturn` in function types

**Files:**
- Modify: `src/Type.{h,c}`, `src/TypeInternal.h`, `src/TypeCompat.c`, `src/TypePrint.c`, `src/SemaAttr.c` (`actOnFunctionTypeAttr()`), `src/SemaDecl.c`, `src/SemaRedecl.c`, `src/SemaRedeclFunction.c`, `src/SemaConvert.c`, `src/SemaBuiltinTable.c`, each other caller of `TypeTable_function()` (code facts 5), `src/DeclDump.c`, `src/TreeDump*.c`, `src/LayoutAssert.c`, `utils/tree_rules.py`, `utils/tree_clang.py`
- Test: `tests/unit/test_type_compat.c`, `tests/unit/test_type_print.c` (or those that hold these functions' tests), `tests/filecheck/noreturn-types.check.c`, `tests/trees/inputs/attributes.c`

**Interfaces — produces:**

```c
/// \return the function type \p t with or without `__attribute__((noreturn))`: the same type if it
///   is so already.
QualType TypeTable_withNoReturn(TypeTable *t, QualType function, bool noReturn);

/// \return whether a call through the function type \p t does not return: the attribute
///   `noreturn`, which is part of the type (`_Noreturn` is not).
bool Type_isNoReturn(const Type *t);
```

| input | result, as Clang |
|---|---|
| `void die(void) __attribute__((noreturn));`, on a pointer, a typedef, a member, a parameter, a cast's type name, the result of a function that returns a pointer | the function type has it, at the place Clang attaches it |
| `void die(void); void (*fp)(void) __attribute__((noreturn)) = die;`, the same as an argument, by `=`, by `return` | the error `incompatible function pointer types ...` with its text; the other direction silent, with the conversion Clang's tree has |
| `_Noreturn void a(void);` `__typeof__(a)`, `&a` | the type does not have it; `Decl::noreturn` says so as today |
| redeclarations with and without it; `c ? die : b`; composite types | merged as in Clang (`ASTContext::mergeFunctionTypes()`: either for a redeclaration, both for `?:`) |
| `void (void) __attribute__((noreturn))` | the spelling, in diagnostics and dumps; the text that `SemaBuiltinTable.c` appends by hand goes |
| `_Generic`, `__builtin_types_compatible_p` on the two types | as Clang: measure |

- **`LayoutAssert.c` writes types as C** (`QualType_printTypeName()` in `__typeof__(...)`, about :525), and Clang refuses its own spelling there: `__typeof__(void (void) __attribute__((noreturn)))` is a syntax error. A type that has the attribute anywhere outside of a typedef name (the function itself, under pointers, in parameters and results) is asserted without being spelled, by the way the module has for what it cannot spell; if a declaration cannot be, it is left out as the others of that kind are, and counted. Tests: the inputs of `layout-asserts*`, compiled by GCC and Clang (`layout_assertions_compiled`).

- [ ] **Step 1:** Failing tests for each row, their texts measured.
- [ ] **Step 2:** The flag is part of the key of a function type and of `TypeTable_function()`'s result by `TypeTable_withNoReturn()`, not a new parameter of it.
- [ ] **Step 3:** The rules of the comparison about `noreturn` (`noreturn-conversion` and the text of a function type) go where the trees are Clang's now; `trees_inputs` and `trees_own_sources` hold, `expected.txt` is written anew.
- [ ] **Step 4:** Both comparisons of diagnostics; the headers of the sweep still parse: `ctest -R sweep` and the parse sweep of CLAUDE.md on x86-64 (the types it asserts are those of functions too).
- [ ] **Step 5:** dz 01a29be4-96d1 is closed.
- [ ] **Step 6: Commit:** `Type: The attribute noreturn is part of a function type`

### Task 2: Jumps into scopes

**Files:**
- Create: `src/SemaJump.c`, `tests/unit/test_sema_jump.c`, `tests/filecheck/jump-into-scope.check.c`
- Modify: `src/SemaFunction.c` (`Sema_finishFunctionBody()`), `src/SemaStmt.h`, `src/CMakeLists.txt`, `tests/unit/CMakeLists.txt`, `tests/unit/consolidated_tests.c`; `FunctionState` (a mark: the body declares something that makes a scope)

**Interfaces — produces:**

```c
/// Report the jumps of a function body that enter the scope of an object or a typedef of variably
/// modified type, or of an object with `cleanup`: of `goto`, and of `switch` to its labels. Each
/// with a note for every scope it enters, in the order Clang has.
/// \param body The statements of the function, complete.
void Sema_checkJumps(Sema *s, const Stmt *body);
```

- What makes a scope and what does not: Clang facts A.1, each row a test. The errors, their places and notes: A.2. What is fine: A.3. With errors in the body: A.4.
- It is called after the labels (`Sema_finishLabels()`) and before the waiting warnings, and only if the body has such a declaration and a `goto` or a `switch`.
- **Method:** one walk gives every scope a number, its parent and the declaration that makes it; each label, `case`, `goto` and `switch` its innermost scope. A jump is right if the label's scope is the jump's or one around it, told by the interval in which the walk is inside each scope (equal depths say nothing: `{ int a[n]; goto L; } { int b[n]; L: ; }` is an error with a note for `b`). The notes are the scopes from the label's outwards to the first that is around the jump. A scope begins after its declaration, so each one that makes a scope is inside of the one before it in the same block, and all of a block's end with it; those of the first clause of a `for` end with the `for`. The jumps are reported last to first, `goto`s and `switch`es in one order, the labels of a `switch` last to first, the notes innermost first.
- Time: a jump costs the scopes between, so 10,000 arrays in one block and 10,000 `goto`s over them make 10^8 notes in Clang too: the *check* is one comparison of intervals, the notes are as many as Clang's.

- [ ] **Step 1:** Failing tests: the rows of A.1 to A.4, with all lines and columns; two functions after each other; a `switch` in a `switch`; a label defined twice; from one block into the block beside it, and out of it (fine); `case` in a loop's body after a declaration; `for (int x[n]; ...)`.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** A generator (`~/work/subc-scratch/bodies4/flow/jumps.py`): random nests of blocks, `for`, `if`, `switch`, declarations with and without a scope, labels and `goto`s; 3,000 functions, one per file, on x86-64: every line, column and text of the errors and notes as Clang's. Give the number.
- [ ] **Step 4: Commit:** `Sema: Jumps into the scope of a variably modified object`

### Task 3: What control reaches

**Files:**
- Create: `src/SemaFlow.{h,c}`, `src/SemaFlowCond.c` (the truth of conditions), `tests/unit/test_sema_flow.c`, `tests/unit/test_sema_flow_cond.c`, `tests/filecheck/flow-withheld.check.c`
- Modify: `src/SemaWaiting.c`, `src/SemaFunction.c`, `src/SourceMgr.{h,c}`, `src/SemaConstCheck.c`, build files and `consolidated_tests.c`

**Interfaces — produces:**

```c
/// What a condition is known to be before it runs.
typedef enum FlowTruth { FLOW_UNKNOWN, FLOW_FALSE, FLOW_TRUE } FlowTruth;

/// What \p cond is as the condition of a statement or of `?:`, or as an operand of `&&` or `||`,
/// by the rules of Clang's graph (CFGBuilder::tryEvaluateBool()): those of single operators, then
/// the value the constant evaluator finds with side effects ignored.
FlowTruth Sema_conditionTruth(Sema *s, const Expr *cond);

/// What a walk knows of an expression, as the value of its entry in a table of marks
/// (`(void *)(uintptr_t)mark`). It only grows, over the passes and over the places of a shared node.
typedef enum FlowMark {
  /// The walk never came to it, as Clang's graph does not contain it: it counts as reached.
  FLOW_NOT_MET,
  /// Only where control does not come.
  FLOW_DEAD,
  FLOW_REACHED,
} FlowMark;

/// What a walk over a function body found.
typedef struct FlowResult {
  /// Control reaches the closing brace of the function.
  bool reachesEnd;
  /// A `return` or a call that does not return is reached.
  bool leavesElsewhere;
} FlowResult;

/// Walk over a function body as control goes.
/// \param casesLive Control comes to every `case` and `default`, wherever its `switch` stands (for
///   the annotations `fallthrough`).
/// \param marks The nodes of interest, expressions or statements, each FLOW_NOT_MET; the walk sets
///   their marks. The caller owns the table; it may be empty.
void Sema_analyzeFlow(Sema *s, const Stmt *body, bool casesLive, UintptrVoidTable *marks,
    FlowResult *result);

/// What happens to the warnings that wait at the closing brace of a function.
typedef enum WaitingVerdict { WAITING_GIVE, WAITING_DROP, WAITING_BY_MARKS } WaitingVerdict;

/// Enter each expression that a waiting warning keeps into \p marks, those of the items of a record
/// each by itself, as FLOW_NOT_MET.
/// \return whether there is any.
bool Sema_collectWaiting(Sema *s, UintptrVoidTable *marks);

/// Report the warnings that wait, or drop them; WAITING_BY_MARKS drops those of which an expression
/// is FLOW_DEAD. The queue is empty after it.
/// \param marks For WAITING_BY_MARKS, else NULL. It is only read (UintptrVoidTable_find() has no
///   form for a constant table).
void Sema_flushWaiting(Sema *s, WaitingVerdict verdict, UintptrVoidTable *marks);

/// \return whether an error was reported that keeps the program from being compiled: any but those
///   that only `-pedantic-errors` makes of a warning. After it Clang analyses no function.
bool SourceMgr_hasUncompilableError(const SourceMgr *sm);
```

- **Two ways out of `&&`, `||` and conditions.** The state of the walk is whether control is there. Where an expression is *routed* it is two: whether control leaves it as true, whether as false.
  - Routed are: the condition of `if`, a loop and `?:`; **both operands of every `&&` and `||`**, wherever the operator stands; and through parentheses what is in them. The operand of `switch` is not.
  - A routed `a && b`: `b` begins where `a` leaves as true; it leaves as false if `a` or `b` does, as true if `b` does. `||` the other way. Any other routed expression is evaluated as a value and then leaves by both ways, less the one that its truth excludes.
  - A `&&` or `||` that is not routed itself has its operands routed all the same, and is live after it if either way out is.
  - Values, which merge the ways again: the arms of `?:`, both operands of a comma, the operand of `!`, a cast, a comparison, an argument, an initializer.

  Measured in Clang 18, each a test (`S` holds a shift that is too big):

| reached | not reached |
|---|---|
| `if (!(x && die())) S` | `if (x && die()) S` |
| `if ((_Bool)(x && die())) S`, `if ((x && die()) == 0) S` | `while (x \|\| die()) { } S` |
| `if ((x && die()) ? 1 : 0) S`, `if (x ? (y && die()) : 0) S` | `x = (x && die()) ? S : 0;` |
| `k = x && die(); if (k) S`, `int a[] = {x && die(), S};` | `int a[] = {(x && die()) && S};`, `int a[] = {(x \|\| die()) \|\| S};` |
| `if ((1, x && die())) S`, `if (x ?: die()) S` | `for (; x && die();) S` |
| `switch (x && die()) { case 1: S }`, `do { } while (x && die()); S` | |

- **The states of a statement** are kept apart on its frame: of a loop, at the condition, the body, the step, and at what `break` and `continue` lead to; of a `switch`, at its labels, at `break`, and at the end of its body.
- **The order and the edges** are those of Clang facts B.3: operands left to right, the right side of an assignment first, the callee then the arguments; `&&`, `||`, `?:` with the truth of their operands; `if`, loops, `for (;;)`; `switch` with a constant condition, with every enumerator covered (`Sema_finishSwitch()` keeps that as a bit of the statement), `default`; `goto`; `return`; calls that do not return (the type, `Decl::noreturn`, the builtins, `abort` and `exit` as library builtins, `__builtin_assume` of a constant false).
- **An expression is marked when the walk leaves it,** as Clang puts it into the block after its operands. One that the walk never meets stays *not met*, and counts as reached; what the walk meets and Clang's graph does not contain (the operand of `sizeof`, the arm that a `_Generic` does not choose, the arguments of `__builtin_object_size`) must stay *not met*: Clang facts B.2 has the list. The bounds of variably modified types are met where their declaration is (`Tree_nextBound()`).
- **Repeating:** the walk keeps for each label, and for the head of each loop, whether control came to it by a jump or from the end of the body; if one changed from no to yes behind the walk, it walks once more. Marks and answers only grow, so it ends. The state of a frame is on a stack of its own; no recursion.
- **The verdict** is found in `Sema_finishFunctionBody()`, where the function is known: DROP with `-w` or if the *name* of the function is in a system header (without `-Wsystem-headers`), also after an error; else GIVE after `SourceMgr_hasUncompilableError()` or without a body; else BY_MARKS. The walk is made only for BY_MARKS, if `Sema_collectWaiting()` found something or the end of the function is asked for.
- **The sequence of `Sema_finishFunctionBody()`,** in full (today the labels come before the warnings about the definition, and `s->function` is cleared before the flush):
  1. the warnings about the definition itself (`warnNoPrototype()` and what else is about it);
  2. `Sema_finishLabels()`; `hasError`, `body`, `bodyParsed` are set; `checkNakedBody()` stays where Clang has it (measure);
  3. `Sema_checkJumps()`, also in a body with errors, not without a body;
  4. the verdict: an undeclared label and a jump into a scope are errors for *this* function;
  5. `Sema_analyzeFlow()`; it may ask `s->function`;
  6. the context is left, `s->function` is NULL, `Sema_flushWaiting()`;
  7. the end of the function: the missing `return`, then the errors of `fallthrough`, which count for the *next* functions only. Neither with GIVE or DROP.
- **The truth of conditions:** rules 1 to 5 of Clang facts B.3 in their order. Asked at each level of `a && b && ...` the cost must stay linear: the answer for an operator is made from those of its operands once.

- [ ] **Step 1:** The generator, `~/work/subc-scratch/bodies4/flow/flow.py`: functions **without errors**, one per file: nests of all statements of C11, conditions from a grammar with constants, enumerators, `sizeof`, comparisons, `!`, `&&`, `||`, `?:`, commas and calls, `noreturn` calls of each form, labels and `goto`s in both directions, `switch` over `int` and over enumerations; in random places a marker that waits (`n << 40`, `n / 0`, `arr[7]` of `int arr[4]`), each at a line of its own. It compares the lines that Clang warns of with subc's, by kind of warning, with 8 processes; `--reduce` makes a difference small. A record of Clang's answers is kept, so that a run costs subc alone.
- [ ] **Step 2:** Failing unit tests: a table for `Sema_conditionTruth()` (each rule and its nearest exception); a table for the walk (the rows of Clang facts B.3 and H as bodies, with which marker is reached). FileCheck tests, **each a run of its own**, as an error turns the analysis off for the rest of a file: `flow-withheld` without any error (a line that warns beside each line that must not, `CHECK-NOT` for these); `flow-after-error`; `flow-pedantic-errors`; `flow-system-header`, with `-w` and `-Wsystem-headers` too; `flow-order`: the definition's warnings, an undeclared label, a jump, the queue.
- [ ] **Step 3:** `Sema_conditionTruth()`; then the walk; then the queue.
- [ ] **Step 4:** 20,000 generated functions: the same lines as Clang, or a difference that is understood and is either repaired or an oddity brought to the controller with its input.
- [ ] **Step 5:** Mutations, each of which a test must find: the queue is given without asking; the two ways out of `&&` exchanged, of `||`, merged; the right side of `=` after the left; no second pass; a met and dead expression taken for one not met.
- [ ] **Step 6:** In the tables `7-reach*` of `bodies2/compare.py --all` the diagnostics of the kinds that wait today (shifts, division, array bounds, constant conversions, unused left operand of a comma, `va_arg`) are Clang's in each row; what is left there are kinds that subc does not have, listed by name; dz 01a2ba1d-8734 is closed; time of `-fsyntax-only` over `src/*.c` before and after (Release, `perf stat -e instructions`).
- [ ] **Step 7: Commits:** `Sema: The truth of a condition, as Clang's graph has it`, `Sema: Warnings about code that cannot run are withheld`

### Task 4: The end of a function

**Files:**
- Modify: `src/SemaFunction.c`, `src/SemaFlow.c`, `src/SemaStmt.c` (`Sema_actOnReturn()`), `src/SemaAttrStmt.c`, `src/warnings.def` (`WARN_MISSING_RETURN` is there)
- Test: `tests/unit/test_sema_flow.c`, `tests/filecheck/missing-return.check.c`, `tests/filecheck/attr-fallthrough-flow.check.c`

| when | text |
|---|---|
| a function that is not `void`, the closing brace reached, no `return` or `noreturn` call reached | `non-void function does not return a value`, at the `}` |
| the same, one of them reached | `non-void function does not return a value in all control paths` |
| a `noreturn` function (either form), the closing brace reached | `function declared 'noreturn' should not return` |
| `return` in a `noreturn` function, at once | `function 'f' declared 'noreturn' should not return` |
| `__attribute__((fallthrough));` outside a `switch`, at once | the error of Clang facts E.5 |
| the same, from which no way leads straight to a `case` | the error `fallthrough annotation does not directly precede switch label`, after the missing `return`; the next functions then have an error before them |

- Not for `main`, not for `naked` (Clang facts B.1). In C11 terms a missing `return` is undefined only if the value is used, so it stays a warning.
- A body whose last statement is a `return` needs no walk for this, if nothing waits: most functions.
- [ ] **Step 1:** Failing tests: the tables of Clang facts B.1, each row; K&R definitions, `noreturn` by a typedef and by an earlier declaration; the rows of `fallthrough`: `{ }`, `else return;`, `;` between, a declaration, a label, the back edge of a loop, the end of the `switch`.
- [ ] **Step 2:** Implement the end of the function.
- [ ] **Step 3:** `fallthrough`, a walk of its own over a body that has such an annotation, as it goes by the structure and not by what runs. Clang (`FallthroughMapper`, AnalysisBasedWarnings.cpp) goes backwards from each `case` and `default` through blocks that hold nothing; an annotation it never finds is an error. Forward: a list of the annotations that are *open* on the way that comes here. An annotation closes those that are open and is then the open one. Each arm of an `if` begins with none (its condition has closed them) and has its own list. A `case` or `default` accepts all that are open. They stay open over `;`, `{ }`, the end of a block, a label with a name before the `case`, and the end of an `if`, where the lists of both arms join. All are closed by an expression, a declaration, a condition (also `if (0)`), `goto`, `break`, `continue`, `return`, the head or the end of a loop, an inner `switch`. What is then left, closed or never accepted, is reported if control comes to it when every label of a `switch` counts as reached (`Sema_analyzeFlow()` with `casesLive`, made only if something is left), in the order of the source.

**One difference from Clang is meant:** an annotation that nothing reaches is never reported. Clang accepts most of them (`return; F; x++; case 1:`) and refuses some, by where its graph happens to end a block (`return; F; while (x) { } case 1:`, `return; F; goto L; L: case 1:`). The generator leaves these out, by the same mark; an issue has the examples.

Measured in Clang 18, each a test:

| body of `switch (x)`, `F` the annotation | |
|---|---|
| `case 0: F; if (0) x++; case 1:` | error |
| `case 0: return; F; case 1:`, `case 0: return; F; x++; case 1:` | fine |
| `case 0: if (x) F; else x++; case 1:`, `case 0: { F; } ; {} case 1:`, `case 0: F; L: ; case 1:`, `case 0: if (x) F; else F; case 1:` | fine |
| `case 0: F; F; case 1:`, `case 0: if (x) { F; } F; case 1:` | error at the first |
| `case 0: F; goto L; L: case 1:`, `case 0: do { F; } while (0); case 1:`, `case 0: F; break; case 1:`, `case 0: F; int y; case 1:`, `case 0: F; switch (x) { case 7: ; } case 1:` | error |
| `case 0: while (x) { case 5: F; case 1: return; }` | fine |
| after a `return;` before the whole `switch`, or in `while (0)`: `case 0: F; x++; case 1:` | error |

- [ ] **Step 4:** The generator with functions that return a value (20,000), and with annotations, each function in a file of its own (5,000): all diagnostics as Clang's.
- [ ] **Step 5:** `own_sources_parse`, the C library's headers and the 91 files of zlib, brotli and zstd that the facts name: no warning that Clang does not give.
- [ ] **Step 6:** dz 01a2bb49-43f1 is closed.
- [ ] **Step 7: Commits:** `Sema: A missing return, and noreturn functions that return`, `Sema: fallthrough annotations that lead to no label`

## After the tasks

- The final review of the whole range, then Codex's, then the Mac (the builds, ctest, both sweeps with `--parse`: headers with `noreturn` in function types).
- `CLAUDE.md`: the modules `SemaJump`, `SemaFlow`, `SemaFlowCond`, and that statements and expressions of a new kind need a line in each walk.
- For what comes next: the warnings about unused results, unsequenced modifications, null dereference and `nonnull` wait in the same queue; an entry must then hold two expressions (`-Wunsequenced`).
