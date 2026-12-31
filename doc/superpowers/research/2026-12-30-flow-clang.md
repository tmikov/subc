# What Clang 18 does in the checks of a whole function

Measured with `clang` 18.1.3 (`-std=c11 -fsyntax-only`, x86-64 Linux) and read in its sources at `llvmorg-18.1.3`; line
numbers are of those files. A number before a text is the column of the diagnostic in the input as written (for an input
that is a statement, in that line). `E` error, `W` warning on by default, `N` note. "subc" is `cmake-build-debug/src/subc`
of the branch on 2026-12-30. Inputs and tools: `~/work/subc-scratch/bodies4/clang/tools/` (`probe.py`, `cmp.py`, `grp.py`, `count.py`; cases in
`tools/in/`). The design is `2026-12-26-parser-bodies-design.md`, "the research" `2026-12-27-bodies-clang.md`; what stands
there is not repeated, only corrected.

## 0. Corrections and answers that change something

| where | it says | measured |
|---|---|---|
| research 7.2 | `&&` and `\|\|` go by their right operand | **both** operands must be unused-worthy: `i && j;` 3 W, but `f0() && i;` and `i && f0();` silent |
| research 7.2 | a comma goes by its right operand | yes, but a right operand that is the literal `0` (also `(0)`, `0L`) is silent: `f0(), 0;` silent, `f0(), 1;` 7 W |
| research 7.4 | "on the line of the `)`" | the *presumed* line of the `)` (after `#line`) is compared with the *spelling* line of the `;`: after a `#line` that shifts the numbers `if (i) ;` is silent, also in preprocessed text |
| research 7.1 | `-Wsizeof-...` is given at once | `-Wsizeof-pointer-div`, `-Wsizeof-array-div` are; `-Wsizeof-pointer-memaccess` waits in the queue, and is never dropped for `sizeof(p)` (B.2) |
| research 7.1 | the queue has 14 warnings | more, table in B.2: `-Wvarargs` (promotable type), `-Wfortify-source`, `-Wbuiltin-memcpy-chk-size`, `-Wsizeof-pointer-memaccess`, `-Wnon-literal-null-conversion` |
| design, "smallest expression" | the smallest expression decides | not always: a fixed one per warning (the right operand of a shift, the whole comparison, the call), and for `-Wunsequenced` **two**, which must both be reached (B.2) |
| design, order | labels, jumps, queue, missing `return` | right; `fallthrough annotation does not directly precede switch label` (E) comes after the missing `return` and makes the rest of the file "with an error" |
| nowhere | | with every enumerator covered the `default:` is **dead** for the withheld warnings (B.3) |
| nowhere | | parentheses matter to the graph: `while (x \| 1)` never ends, `while ((x \| 1))` does (B.3) |
| nowhere | | `noreturn` is part of the function type: `void b(void); void (*r)(void) __attribute__((noreturn)) = b;` is an E in Clang; subc accepts it (E) |

## A. Jumps

`JumpDiagnostics.cpp`, 1,021 lines, about 500 of them for C without Objective-C, blocks, `asm goto` and exceptions.
Called from `Sema::ActOnFinishFunctionBody` (SemaDecl.cpp ~16338) if `FunctionScopeInfo::NeedsScopeChecking()`: an indirect
`goto`, or a protected scope together with a branch into one, or a dropped statement. It also runs when the file has errors.

### A.1 What makes a scope (`GetDiagForGotoScopeDecl`, `BuildScopeInformation`)

| form | note, at the declared name (a statement expression: at its `(`) |
|---|---|
| object of variably modified type: `int x[n]`, `int (*x)[n]`, `static int (*x)[n]`, `int (*(*g)(void))[n]`, `__typeof__(int[n]) *q`, `T a` of a `typedef int T[n]`, `for (int x[n]; ...)` | `jump bypasses initialization of variable length array` |
| `typedef int T[n]`, `typedef int (*T)[n]` | `jump bypasses initialization of VLA typedef` |
| `__attribute__((cleanup(c))) int x` (also if `x` is a VLA) | `jump bypasses initialization of variable with __attribute__((cleanup))` |
| `({ ... })`, for its inside | `jump enters a statement expression` |

No scope: parameters (`int a[n]`, `int (*a)[n]`), function declarations and pointers to functions whose *parameters* are
variably modified (`void g(int a[n])`, `void (*g)(int n, int (*a)[n])`), a VLA in a cast, a compound literal or a `sizeof`,
structures, `cleanup` on a `static` (`W 'cleanup' attribute only applies to local variables`), a declaration whose type is
invalid (`int x[nope]`). `if`, `switch`, `for` and `while` make no scope in C by themselves. The bounds in a type are not walked:
`goto L; int x[({ L: ; 3; })];` is silent. A VLA with a wrong initializer (`int x[n] = 1`) is still a scope.

A scope begins after its declaration and ends with the compound statement (or the `for`) the declaration is in; scopes nest in
the order of declaration. So `goto L; if (n) L: ; int x[n];` is silent; `while (n) int x[n]; L: ; goto L;` and
`if (n) int x[n]; goto L; L: ;` are silent.

### A.2 The errors

- `goto`: 17 `E cannot jump from this goto statement to its label` at the word `goto`, then one note for each scope entered,
  **the innermost first**. `void f(int n) { goto L; int x[n], y, z[n]; int w[n]; L: ; }`: one error, notes at `w`, `z`, `x`.
- `switch`: `E cannot jump from switch statement to this case label` at the word `case` or `default`, one error for **each**
  label that enters a scope, each with its notes.
- Computed `goto`: `goto *&&L;` and `goto *(&&L);` are ordinary `goto`s (`goto *(void *)&&L;` is not). Others: Clang takes one `goto` for
  each scope that has one and one label whose address is taken for each scope: `E cannot jump from this indirect goto statement to
  one of its possible targets`, `N possible target of indirect goto statement` at the label, then `N jump exits scope of
  variable with __attribute__((cleanup))` for the scopes left (only `cleanup`), then the notes of the scopes entered. A
  function that takes no label's address: `E indirect goto in function with no address-of-label expressions`, once, at the
  first one.

**Order: the jumps last to first**, `goto`s and `switch`es in one list (`Jumps.pop_back_val()`), an inner `switch` before the
outer, the labels of one `switch` last to first:

    void f(int n) { switch (n) { int x[n]; case 1: ; case 2: ; } goto L; int y[n]; L: ; goto L; }
        62 E goto   74 N y    50 E case 2   34 N x    40 E case 1   34 N x

    void c(int *); void f(int n) { goto L; goto M; int x[n]; { __attribute__((cleanup(c))) int y; L: ; } M: ; }
        40 E goto M   52 N x    32 E goto L   92 N y   52 N x

### A.3 What is fine

Out of a scope; backwards to before the declaration (`L: ; int x[n]; if (n) goto L;`); within the same scope, also in the body of
`for (int i = 0, x[n]; ...) { goto L; L: ; }`; past an inner block that is closed (`goto L; { int x[n]; } L: ;`); out of a statement
expression; past a `struct` with a pointer to an array.

### A.4 With errors in the body

Unchanged by an unrelated error before or after. A label defined twice counts at its first place. A `goto` to a label that is not
there is left out. A `switch` that Clang drops (a duplicate `case`) is not checked, but a later `goto` is; `if ()` and `do ... while (nope);` around the
label do not matter. A jump error is an error of the file: the queue is then given unfiltered and there is no missing `return`:

    int f(int n) { goto L; int x[n]; L: n << 40; if (n) return 1; }   16 E, 28 N, 39 W shift, 39 W unused

### A.5 Size and difficulty

About 500 lines of Clang. No control-flow graph is needed. What is hard: the order (last to first over two kinds of
statement), and the pairs of a computed `goto` (a representative of each scope, and reachability of scopes without an error).

## B. Reachability

### B.1 The missing `return` (`CheckFallThrough` 426, `CheckFallThroughForBody` 661, AnalysisBasedWarnings.cpp)

At the closing `}`, last of all but the errors of `fallthrough`:

| function | control reaches the end | text |
|---|---|---|
| not `void` | on every way that lives | `W non-void function does not return a value [-Wreturn-type]` |
| not `void` | on some | `W non-void function does not return a value in all control paths [-Wreturn-type]` |
| `noreturn`, of any type | either | `W function declared 'noreturn' should not return [-Winvalid-noreturn]` |

- Not for `main`, not for `naked`, nor in a file with an error before that point. `noreturn` from any declaration before the body counts, also through
  `typedef void NR(void) __attribute__((noreturn)); extern NR f; void f(void) { }` (29 W). A K&R definition is treated like others; one
  with an implicit `int` has had an error.
- "All" and "some": scan the graph from the entry. Look at the blocks before the exit that are reached: one that ends in a `return`,
  one that ends in a `noreturn` call, the rest are plain. No plain one: silent. Plain ones only: the first text. Both: the second.
  **So the text depends on whether a live `return` or a live `noreturn` call exists**, not on conditions: `if (a) ;` first text, `if (a) return 1;` and `if (a) die();` second,
  `while (0) return 1;`, `goto L; return 1; L: ;` first (the `return` is dead).
- `return` in a `noreturn` function is another warning, at once, reached or not: `_Noreturn int f(int a) { if (a) return 1; }`
  33 `W function 'f' declared 'noreturn' should not return`, 43 the one of the table.

| input, in `int f(void) { ... }` | |
|---|---|
| `while (1) if (i) break;`, `for (;1;) if (i) goto L; L: ;`, `__builtin_assume(i > 0);`, `(void)sizeof(dii(1));` | first text |
| `if (a) return 1;`, `goto M; L: return 1; M: if (i) goto L;`, `i = j \|\| dii(1);`, `i = i ? 1 : dii(1);`, `if (i) { __builtin_unreachable(); }`, `do { if (n) continue; return 1; } while (0);`, `switch (n) { case 1: break; default: return 2; }`, `switch (n) { case 1: return 1; }`, `({ if (n) return 1; });` | second text |
| `while (1) switch (i) { case 1: break; }`, `do { } while (1);`, `L: goto L;`, `while (exit(1), 1) ;`, `while (die(), i) ;`, `f1(dii(1)) + f1(2);`, `int a[dii(1)];`, `i ? dii(1) : dii(2);`, `1 && dii(2);`, `assert(0);`, `((0) ? (void)0 : die());`, `({ return 1; });`, `switch (1) { case 1: return 1; }`, `switch (i) { while (1) { default: ; } }`, `__builtin_assume(0 && i);` | silent |

**What ends control** (`CFGBuilder::VisitCallExpr` ~2850): a call whose callee's *type* is `noreturn` (declaration, `typedef`,
pointer, member, element of an array: `s.fp()`, `tab[0]()`, `(*nrp)()`, `((NR *)p)()`) or whose declaration has the attribute; builtins with the letter
`r` (`__builtin_unreachable`, `__builtin_trap`, `__builtin_abort`, and `abort`, `exit` once declared, as library builtins); `__builtin_assume(E)` if E
is a constant false. **Not:** `_exit` without an attribute, `__builtin_debugtrap`, `asm`, `(a ? die : die)()`,
`((void (*)(void))die)()`, and calls through a pointer that forgot it (`_Noreturn void a(void); void (*p)(void) = a; (*p)();`). A redeclaration that adds
`noreturn` later changes later calls only.

**`switch`:** falls through unless there is a `default:` or all enumerators have a `case` (the operand of enumeration type; ranges count).
`_Bool` with `0` and `1`, or `unsigned char` with `0 ... 255`, falls through: 69 W, 67 W.

### B.2 Warnings that wait (`Sema::DiagRuntimeBehavior`, `Sema::DiagIfReachable`, SemaExpr.cpp 20918-20985)

`DiagRuntimeBehavior(loc, statements, text)`: nothing in an unevaluated operand (`sizeof`, `_Alignof`, `typeof`) or a constant one (a
bound of an array, `case`, a bit-field, `_Static_assert`); at file scope, or with no statement, at once; in a function it goes to the queue with
the statements. `DiagIfReachable` is the second half alone.

| warning (flag) | caller | decided by |
|---|---|---|
| shift count negative, too big (`-Wshift-count-*`) | SemaExpr.cpp 12119, 12134 | the right operand |
| left operand negative (`-Wshift-negative-value`) | 12167 | the left operand |
| division, remainder by zero (`-Wdivision-by-zero`) | 11480 | the right operand |
| subtraction of a null pointer (`-Wnull-pointer-subtraction`, off by default) | 11607 | the pointer |
| null dereference, and its note (`-Wnull-dereference`) | 579, 582 | the `*` |
| `va_arg` of a promotable type (`-Wvarargs`) | 17441 | the type's expression |
| variadic argument of a wrong kind | 1000-1027 | none: at once |
| self-comparison, arrays, string literals (`-Wtautological-compare`, `-Wstring-compare`) | 12787, 12806, 12836 | none: at once, but silent in `sizeof` |
| unused results, comma (`-Wunused-value`: "expression result unused", "left operand of comma") | SemaStmt.cpp 386 | the statement as written |
| constant out of the range of a type (`-Wtautological-constant-out-of-range-compare`, `-Wtautological-constant-compare`) | SemaChecking.cpp 14847 | the comparison |
| `-Wsign-compare` (off) | 14990 | the comparison |
| constant changed by a conversion (`-Wconstant-conversion`, `-Wimplicit-const-int-float-conversion`) | 15306, 15938, 15996, 16042 | the converted expression |
| unsequenced (`-Wunsequenced`) | 16920 | **both** the modification and the other use |
| index out of bounds, and its note (`-Warray-bounds`) | 18059-18175 | the base expression |
| null argument for `nonnull` (`-Wnonnull`) | 7216 | the argument |
| `sizeof` of a pointer in `memset` ... (`-Wsizeof-pointer-memaccess`) | 13488, 13495 / 13510 | the operand of `sizeof` / the destination |
| buffer sizes (`-Wfortify-source`, `-Wbuiltin-memcpy-chk-size`) | 1270, 1403, 1424 | the call |
| argument of a builtin out of its range, as a warning (`-Wargument-outside-range`) | 9768 | the call |
| boolean constant to null pointer (`-Wnon-literal-null-conversion`) | SemaOverload.cpp 3270 | the expression |

Everything else in this file is given at once, reached or not (measured with `if (0) ...`): self-comparison, strings, `sa(0)` for `[static 3]`,
`abs`, `-Wmemset-transposed-args`, `-Wfree-nonheap-object`, `-Wsizeof-pointer-div`, `-Waddress-of-packed-member`, `-Wstrncat-size`, `-Wsentinel`,
`-Wunused-comparison`, `-Wuser-defined-warnings`, **all of `-Wformat`**, deprecated and unavailable.

**The decision** (`IssueWarnings`, 2486-2660): every statement in the queue is registered with the builder of the graph, which notes the block it
puts it in. Reached is: a way from the entry to that block (`CFGReverseBlockReachabilityAnalysis`, over edges that are not null). All statements
of an entry must be reached. **A statement that is in no block counts as reached.** That happens to:

- what is not evaluated and still warned of: `if (0) memset(p, 0, sizeof(p));` warns (43), as the operand of `sizeof` is in no block;
- the arm of `__builtin_choose_expr` or `_Generic` that is not chosen: `return; (void)_Generic(1, int: 1, long: n << 40);` 58 W, `return; (void)__builtin_choose_expr(1, n, n << 40);` 60 W;
- arguments of `__builtin_object_size`: `return; __builtin_object_size(&arr[n << 40], 0);` 53 W;
(Bounds in declarators and constants of `case` are constant contexts: their operators are not queued at all.)

The initializer of a `static` object, the bound of a VLA, `asm` operands, designated and nested initializers, `__builtin_offsetof` and compound literals are in it: `return; static int q = 1 << 40;` is silent.

**When nothing is analysed:**

| state at the closing brace | queue | missing `return`, `fallthrough` |
|---|---|---|
| an error anywhere before in the file | all given, unfiltered | not given |
| `-w`; a function that stands in a system header | dropped, also after an error | not given |
| the graph could not be built (no such input in valid C found) | all given | not given |

A macro of a system header used in the user's function is not the second row: `n = SM(n);` with `#define SM(n) (n << 40)` warns.

**Order at the closing brace:** K&R and prototype warnings about the definition itself; labels without definition; jumps; the
queue in the order in which it arose; missing `return`; `fallthrough` errors. `fallthrough annotation is outside switch statement` is given at once.
An error among the last makes the *next* functions unfiltered, not this one.

    int f(int m) { int a = (n = 1) + n; n << 40; int *p = 0; *(int *)0; if (m > 0) return (n = 1) + (n = 2); n / 0; }
       34 unsequenced  46 shift  46 unused  65 null, note  65 unused  97 unsequenced  115 division  115 unused  120 missing return

### B.3 The graph (`CFG.cpp`, 6,369 lines, about 2,200 for C)

It is built backwards from the end. An expression that comes after another in the order of evaluation is dead if that one does not
return. The order it takes:

- operands left to right; the callee, then the arguments; `E1[E2]`: E1, E2; a comma, a list of initializers: in order;
- **assignment, plain and compound: the right side first**: `arr[n << 40] = dii(1);` silent, `arr[dii(1)] = n << 40;` 32 W;
- `n = (n << 40) + dii(1);` 23 W, `n = dii(1) + (n << 40);` silent; `f2(n << 40, dii(1))` warns, the other way not;
- `&&`, `||`, `?:`, `?:` without a middle, `__builtin_choose_expr` branch; a block of its own for each operand.

**An edge is null** (`addSuccessor(B, S, IsReachable)`, `PruneTriviallyFalseEdges`):

| form | rule |
|---|---|
| `if`, `while`, `do`, `for`, `?:` | the condition is known (`tryEvaluateBool`): the other edge is null |
| `for (;;)` | no edge out |
| `a && b`, `a \|\| b` | the edges of `a` by `a`; those of `b` by `b`, and if that is unknown **and the operator is the condition of a statement or of `?:`** by the whole expression |
| `switch (c)`, c constant | only the `case` or range that has the value; if there is one, `default:` and the end get none |
| `switch` with every enumerator | `default:` and the end get none (`isAllEnumCasesCovered`, set in Sema: not if c is constant, or not of enumeration type, or without `case`) |
| `goto` | an edge to the label: a label behind dead code lives by any live `goto`; a dead `goto` gives none |
| computed `goto` | an edge to every label whose address is taken anywhere in the function, also in dead code |
| `asm goto` | to the next statement and every label |

So `void f(enum E e) { switch (e) { case EA: case EB: case EC: return; default: ; } n = n << 40; }` is silent, and so is
`enum Z { Z0 }; ... switch (e) { case Z0: break; default: n = n << 40; }`, though C allows other values.
`if (0) { L: n = n << 40; } goto L;` warns (34), without the `goto` it does not; `switch (n) { while (0) { case 1: n = n << 40; } }` warns (55); in
`switch (n) { n = n << 40; case 1: ; }` it is dead.

**When a condition is known** (`tryEvaluateBool` ~1163, `evaluateAsBooleanConditionNoCache`):

1. `x * 0`, `0 * x`, `x & 0`, `0 & x` as the whole condition: false. `x \| K`, K a literal or enumerator that is not 0: true. Neither
   if in parentheses or part of something else: `!(x * 0)`, `x * 0 == 0`, `(x \| 1)` are unknown.
2. `&&`, `||` (through parentheses): the left operand known and deciding; else the right one known and deciding (`x \|\| 1`, `x && 0`); else both known; else
   `checkIncorrectLogicOperator`: `x \|\| !x` and `x && !x` (the same operand: names, members, `p[1]`, `arr[x]`, `*`, not calls, `++` nor `*p \|\| !*p`),
   or two comparisons of **the same operand** with two literals, or with two enumerators of one enumeration, tried on five values around them
   (`x < 5 \|\| x > 3` true, `x == 1 && x == 2` false, `x != 1 \|\| x != 2` true).
3. `==`, `!=`: `(x & 8) == 4` and `(x \| 8) == 4` by the bits; a boolean-valued operand (`!x`, `a < b`, `a && b`) with a literal other than 0 and 1.
4. `<`, `>`, `<=`, `>=`: a boolean-valued operand with a literal other than 0 and 1.
5. else the constant evaluator (`EvaluateAsBooleanCondition`), with side effects dropped (`(g(x), 1)` is true).

## C. Statement warnings on by default

### C.1 Unused results

`DiagnoseUnusedExprResult` (SemaStmt.cpp 220-388) for every expression statement, the first and third clause of `for`, the left operand of a comma;
`Expr::isUnusedResultAWarning` (Expr.cpp 2560-2941, about 180 lines for C) decides and gives the place. The queue takes the plain text only (the statement as
written decides); all others of the table come at once.

| expression | text (`W`) and place |
|---|---|
| plain: names, constants, strings, `sizeof`, `_Alignof`, `&i`, `*p`, `f0;`, `__func__`, compound literal, `&&L`, `__real__ cd`, `__builtin_offsetof`, unary `-`, `!`, `~` | `expression result unused [-Wunused-value]` at the start |
| binary operators | the same, at the operator |
| `s.a`, `ps->a` / `p[0]` | the same, at the member's name / at the `]` |
| `(char)i`, `(int)f0()` | the same, at the `(`; to `void *`: `expression result unused; should this cast be to 'void'?`; to `void`: silent |
| `==`, `!=`, `<` ... without parentheses, also `i == f0()` | `equality` (`inequality`, `relational`) `comparison result unused [-Wunused-comparison]` at the operator; the first two with `N use '=' to turn this equality comparison into an assignment` (`use '\|=' to turn this inequality comparison into an or-assignment`) if the left side can be assigned. In parentheses: the plain text |
| a call of a `warn_unused_result` function, or whose result type has it on its tag or `typedef` | `ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]` at the start |
| a call of a `pure` or `const` function, builtins included | `ignoring return value of function declared with const attribute [-Wunused-value]` |
| other calls, `=`, `op=`, `++`, `--`, `__builtin_va_arg`, atomic builtins, an expression with an error, a read of a `volatile` lvalue (`vi;`, but not `vi + 1;`) , `__imag__` of a `volatile` | silent |
| `(E)`, `__extension__ E`, `_Generic`, `__builtin_choose_expr` | as the expression chosen, at its place |
| `a && b`, `a \|\| b` | if both warn, at the operator |
| `a ? b : c` / `a ?: c` | if both b and c warn, at c / if c warns |
| `a, b` | as b, but silent if b is a literal 0 |
| `({ ...; E; })` | as its last expression, at that; `void`: silent |

Macros: silent if the place found is in the *body* of a macro, or in a macro of a system header (`EXPR;`, `EQ(i, j);`, `VAR;`); an argument
still warns (`ID(i + 1);` 8, also as an argument of a system macro). `warn_unused_result` warns also in the body of a macro (`CALLW();` 3), `pure` and `const` not. A
comparison whose operator is in a macro's body is silent; `ID((i == j));` gives the plain text.
Attribute `warn_unused_result("why")`: the reason is not printed.

### C.2 Conditions (`Sema::CheckBooleanCondition` 21123: `if`, `while`, `do`, `for`; not `?:`, `!`, `&&`, `switch`)

- `DiagnoseAssignmentAsCondition` 21037: the condition itself (not in parentheses, not under a comma) is `=` or `|=`: `W using the result of an assignment as a condition
  without parentheses [-Wparentheses]` at the operator, `N place parentheses around the assignment to silence this warning`, `N use '==' to turn this assignment into an
  equality comparison` (`N use '!=' to turn this compound assignment into an inequality comparison`). `i += 1`: silent. Also from macros.
- `DiagnoseEqualityWithExtraParens` 21095: in parentheses, `==` only, its left side a modifiable lvalue: `W equality comparison with extraneous
  parentheses [-Wparentheses-equality]`, `N remove extraneous parentheses around the comparison to silence this warning`, `N use '=' to turn this equality comparison
  into an assignment`, all at the operator. Silent if the outer parenthesis comes from a macro (`EQ(i, 1)`), given for `(EQ(i, 1))` (with the macro's notes).
- `W add explicit braces to avoid dangling else [-Wdangling-else]` at the `else`, no note (the parser, `ParseStmt.cpp`,
  `InnerStatementTrailingElseLoc`): as in the research 7.5; not through a label or `do`.
- `W switch condition has boolean value [-Wswitch-bool]` at the word `switch`: `_Bool` or an expression `!`, a comparison, `&&`; not `(int)b`.

### C.3 Empty bodies: research 7.4 and the correction above (`DiagnoseEmptyStmtBody`, `DiagnoseEmptyLoopBody`, SemaChecking.cpp 18785-18905, 120 lines)

`if (i) SEMI`, `if (i) NOTHING;` (macros for `;` and for nothing): silent.

### C.4 `switch` (`ActOnFinishSwitchStmt`, SemaStmt.cpp 1222-1637, 416 lines; helpers 1163-1219)

Order: `overflow converting case value ...` and mixed enumerations, with each label from the **last to the first**; duplicates (E, then nothing more of the
list below); empty ranges; `no case matching constant switch condition`; values not of the enumeration (single `case`s sorted by value, then the ranges); missing values; empty body.

| input | text |
|---|---|
| operand of enumeration type through implicit conversions and parentheses: `e`, `(e)`, `(enum E)i`, `e = EA`, `0, e`, `*p`, `s->e`, a bit-field, `const`, `_Atomic`; not `+e`, `(int)e`, `i ? e : e`; not a constant | the two below |
| `case 7:` | `W case value not in enumerated type 'enum A' [-Wswitch]` at the constant (type as written); a range: each end |
| no `default:` | `W enumeration value 'A2' not handled in switch [-Wswitch]` at the operand; `values 'X1' and 'X3'`; `values 'X1', 'X2', and 'X3'`; from four on `5 enumeration values not handled in switch: 'A1', 'A2', 'A3'...`. **Names in the order of the values**, not of the declaration; of equal values the first declared |
| `switch (3) { }` | `W no case matching constant switch condition '3'` |
| `case (enum F)0:` for an `enum E` | `W comparison of different enumeration types in switch statement ('enum E' and 'enum F') [-Wenum-compare-switch]` at the constant (subc lacks it). An enumerator of another enumeration is an `int` in C: silent |
| `case 5 ... 3:` | `W empty case range specified` |

- Values left out that are `unavailable`, `deprecated` or `__attribute__((unused))` count as handled, also for B.3.
- "Not of the enumeration" is silent if the constant is a name of a `const` object of the enumeration type (`case ca:`), for an enumeration without
  enumerators, and with `enum_extensibility(open)` (missing values are still given). `flag_enum`: every combination of the bits of the enumerators is in it, and so is the complement of one
  (`0`, `7`, `~1` for 1, 2, 4; not `8`, `~8`).
- `enum { A = 1, B = 3 } __attribute__((flag_enum));`: 15 `W enumeration value 'B' is out of range of flags in enumeration type '...' [-Wflag-enum]` at the declaration; subc lacks it.

### C.5 The address of a local object returned (`checkInitializerLifetime`, SemaInit.cpp 7313-8420, ~1,000 lines, about 150 for C)

At once, for every `return` (also `if (0)`), on the operand **after** its conversion to the result type. Two mutually recursive walks:

- *value* E: strips parentheses, `__extension__`, casts and conversions of the kinds no-op, bit, integer to pointer, pointer to integer, integer to integer; array to pointer goes to *lvalue*; `&E` to *lvalue*; `p + i`, `i + p`, `p - i` to the pointer operand; `,` to the right;
  `?:` to **both** arms (also `0 ? &x : 0`); `&&L`: the label's text; a read of an object only if that is a `const` local with an initializer: goes on in the initializer;
  everything else (calls, a conversion to `double` or `_Bool`, `=`, statement expressions, `->` of a pointer) ends it. A list `{ ... }` or a compound literal of structure type: not looked into (`return (struct R){ &x };` silent).
- *lvalue* E: `.member` to its base, `E[i]` to the array or, for a pointer, *value*; `*E` to *value*; `?:`; a name of an automatic object: report.

`W address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]` (`parameter 'x'`), at the start of the *name* (`return &x[1]`: at the
`x`); `W returning address of label, which is local [-Wreturn-stack-address]` at the `&&`. `int *const q = &x; return q;`: at the name returned,
the text about `x`, and `N via initialization of variable 'q' here` at `q` (nested: a note for each step); compound literals of a block: silent in 18 (`return (int[]){1, 2};`).

### C.6 Others on by default for statements

`-Wself-assign` is off, `-Wself-assign-field` is for C++ (`s.a = s.a;` silent). `GccCompat` texts for `break` in the condition of a loop (`-Wgcc-compat`)
need statement expressions. `W the argument to '__builtin_assume' has side effects that will be discarded [-Wassume]` 18 (subc lacks it).
`W weak identifier 'nope' never declared` at `#pragma weak` (end of file). Fallthrough: E.

## D. Expression warnings on by default that subc does not have

### D.1 Comparisons (at once unless noted)

`diagnoseTautologicalComparison` (SemaExpr.cpp 12711-12841), then `AnalyzeComparison` / `CheckTautologicalComparison` (SemaChecking.cpp 14720-14994, `GetExprRange` 14247-14493).
A `*` marks what subc gives already.

- self-comparison always evaluates to true [-Wtautological-compare]: `i == i;` 7; `i <= i;` 7; `i >= i;` 7; `p == p;` 7; `s.a == s.a;` 9; `ps->a == ps->a;` 11; `arr[0] == arr[0];` 12; `arr[i] == arr[i];` 12; `arr[i] == arr[(i)];` 12; `vi == vi;` 8; `ai == ai;` 8; `(i) == i;` 9; `f0 == f0;` 8; `EA == EA;` 8; `arr == arr;` 9; `s.m == s.m;` 9
- self-comparison always evaluates to false [-Wtautological-compare]: `i != i;` 7; `i < i;` 7; `i > i;` 7
- **silent**: `d == d;`; `d < d;`; `arr[i+1] == arr[i+1];`; `*p == *p;`; `(char)i == i;`; `(int)i == (int)i;`; `f0() == f0();`; `1 == 1;`; `arr == p;`; `&arr == &arr2;`; `&i == &i;`; `&i == &j;`; `&arr[0] == &arr[0];`; `a2[0] == a2[1];`; `s.m == s2.m;`; `"a" == NULL;`; `"a" == 0;`; `"a" == (void *)0;`; `&"a"[0] == cp;`; `*"a" == 'a';`; `__func__ == cp;`; `EQ(i, i);`; `sizeof(i == i);`; `&i < 0;`; `&wk == 0;`; `wf == 0;`; `&f0 == 0;`; `&arr[1] == 0;`; `&p[1] == 0;`; `&*p == 0;`; `!p;`
- array comparison always evaluates to false [-Wtautological-compare]: `arr == arr2;` 9; `exa == arr;` 9; `arr == exa;` 9; `st == arr;` 8
- array comparison always evaluates to true [-Wtautological-compare]: `arr != arr2;` 9
- array comparison always evaluates to a constant [-Wtautological-compare]: `arr < arr2;` 9
- result of comparison against a string literal is unspecified (use an explicit string comparison function instead) [-Wstring-compare]: `"a" == "a";` 9; `"a" == cp;` 9; `cp == "a";` 8; `cp != "a";` 8; `cp < "a";` 8; `(char *)"a" == cp;` 17; `EQ(cp, "a");` 5

Out of the range of the other operand's type (waits; decided by the whole comparison; at the operator):

- `... is always false [-Wtautological-constant-out-of-range-compare]`: `c == 300;` 7; `(unsigned char)c == 300;` 22; `(char)i == 300;` 13; `c++ == 300;` 9; `c == 300 ? 1 : 2;` 7; `if (c == 300) ;` 7; `c == 299 + 1;` 7; `c == 200;` 7; `sh == 40000;` 8; `us == 65536;` 8; `us == -1;` 8; `b == -1;` 7; `uc == (char)-1;` 8; `u == 5000000000;` 7; `i == 5000000000;` 7; `i > 5000000000;` 7; `5000000000 == i;` 16; `e == 5000000000;` 7; `en == 5000000000;` 8; `ai == 5000000000;` 8; `vi == 5000000000;` 8; `b == 2;` 7; `s.bb == 2;` 10; `(_Bool)i == 2;` 14; `!i == 2;` 5*,8; `(i < j) == 5;` 13; `(i && j) == 2;` 14; `c == 0x80;` 7; `sc == 128;` 8; `*cp == 128;` 9; `c == 0xff;` 7; `!c == 300;` 5*,8; `c == 1000L;` 7; `c == 1000u;` 7; `(short)l == 70000;` 14; `cp[0] == 0xEF;` 11; `b == EC;` 7 (`constant 'EC' (5)`); `us == 5000000000;` 8
- `... is always true [-Wtautological-constant-out-of-range-compare]`: `c < 128;` 7; `i != 5000000000;` 7; `i < 2147483648;` 7; `b < 2;` 7; `i < j < 3;` 11
- `... is always false [-Wtautological-constant-compare]`: `b > 1;` 7; `b < 0;` 7; `(i < j) > 1;` 13
- `... is always true [-Wtautological-constant-compare]`: `b >= 0;` 7
- **silent**: `c > 127;`; `c >= -128;`; `uc > 255;`; `uc >= 0;`; `uc < 0;`; `us > 65535;`; `u < 0;`; `u >= 0;`; `0 > u;`; `u == -1;`; `i > 2147483647;`; `i <= IMAX;`; `l > 9223372036854775807;`; `ul < 0;`; `b == 1;`; `i < j < 1;`; `(i & 1) == 2;`; `(i & 3) == 8;`; `(i & 0xff) > 255;`; `(i % 4) == 5;`; `(u % 4) > 4;`; `(u >> 28) > 16;`; `(uc >> 4) > 15;`; `(uc + uc) > 600;`; `s.bf == 8;`; `s.bf > 7;`; `s.bf >= 0;`; `s.bf < 0;`; `s.sbf == 4;`; `s.sbf > 3;`; `e == 7;`; `e == -1;`; `e < 0;`; `e >= 0;`; `en < 0;`; `e == EA;`; `EA == 5;`; `i == EC;`; `c == EC;`; `c == 'a';`; `c == '\x80';`; `c == '\377';`; `(c & 0x80) == 0x80;`; `(i ? c : c) == 300;`; `(i ? c : i) == 300;`; `-c == 300;`; `-c == 200;`; `~uc == 5;`; `~uc < 0;`; `sizeof(int) < 0;`; `sizeof i == -1;`; `ul == -1;`; `d < 0;`; `c == 300.0;`; `300 == 300;`; `i1 == 5;`; `i < 0u;`; `(long)i == 5000000000;`; `l == 5000000000;`; `c != c + 300;`; `abs(i) < 0;`; `strlen(cp) < 0;`; `s.bf == 9 || s.bf == 10;`

Rules behind it:

- Self-comparison: both sides without parentheses and implicit conversions are the same declared object or function, a chain of members from one, or a
  subscript of the same base with the same literal or variable; not `float` types, not explicit casts, not if an operand begins in a macro. Arrays: two different names of arrays, neither weak.
- String: an operand is a literal under parentheses and casts, the other no null pointer constant; also in macros.
- Out of range: exactly one side is constant (`EvaluateAsInt`), both are integers, the comparison is done in the promoted type. The other side's own type, without implicit
  conversions, decides (an enumeration: its integer type; `_Bool` and boolean-valued expressions: 0 to 1). The constant is printed as a number, an enumerator as `'EC' (5)`. A type *all* of whose values satisfy the comparison without being out of range (`c > 127`, `u < 0`) belongs to `-Wtautological-type-limit-compare`, off; ranges of
  expressions (`(i & 1) == 2`, bit-fields but `_Bool`) to `-Wtautological-value-range-compare`, off.
- `W comparison of different enumeration types ('enum E' and 'enum F') [-Wenum-compare]` for `e == ef`, `e != ef`, `e < ef` at the operator, at once; not for `e + ef`, `b ? e : ef`, enumerators.

### D.2 Unsequenced modifications (`SequenceChecker`, SemaChecking.cpp 16672-17534, 863 lines, about 600 for C)

Run for each full expression (`CheckCompletedExpr`: after the warnings about conversions, before integer overflow), so also for an initializer, a condition, a clause of `for`, the operand of
`return`. Not in an unevaluated operand.

- multiple unsequenced modifications to 'i' [-Wunsequenced]: `i = i++;` 6; `i = ++i;` 5; `i = i--;` 6; `i++ + i++;` 2; `k = i++ + i++;` 6; `k = i++ * i++ * i++;` 6; `k = (i = 1) + (i = 2);` 8; `i = (i = 1);` 8; `i = i = 1;` 7; `i = i = i;` 7; `i = i = i++;` 10; `k = (i++, 1) + (i++, 2);` 7; `f1(i++) + f1(i++);` 5; `f2(i++, i++);` 5; `arr[i++] += i++;` 6; `*p++ = *p++;` 3; `p = p++;` 6; `k = *p++ + *p++;` 7; `ps = ps++;` 8; `vi = vi++;` 8; `ai = ai++;` 8; `int x[2] = { i++, i++ };` 15; `int x[2] = { i++ + i++ };` 15; `struct S x = { i++, i++ };` 17; `struct S x = { .a = i++ + i++, .b = i };` 22; `return i = i++, (void)0;` 13; `switch (i = i++) { }` 14; `i = (1, i++);` 10; `i = i++ + 1;` 6; `i = i ? i++ : 0;` 10; `i = j && i++;` 11; `i = !i++;` 7; `i = arr[i++];` 10; `b = b++;` 6; `k = f2((i++, 1), (i++, 2));` 10
- unsequenced modification and access to 'i' [-Wunsequenced]: `k = i++ + i;` 6; `k = i + i++;` 10; `k = i + ++i;` 9; `k = (i = 1) + i;` 8; `i += i++;` 7; `i += i += 1;` 8; `k = (i++ && j) + i;` 7; `k = (1 && i++) + i;` 12; `k = (j && i++) + (j && i);` 12; `k = (j ? i++ : 0) + i;` 11; `k = (j ? i++ : i--) + i;` 17; `k = (i++, i) + i;` 7; `f1(i++) + i;` 5; `f2(i, i++);` 8; `f2(i++, i);` 5; `f2(j, i) + i++;` 13; `fp2(i++, i);` 6; `(i++, fp2)(i, 1);` 3; `fpa[i++](i, 0);` 6; `arr[i] = i++;` 11; `arr[i++] = i;` 6; `arr[i++] = arr[i];` 6; `arr[i] = i = 1;` 12; `k = arr[i++] + i;` 10; `k = i[arr] + i++;` 15; `*p++ = *p;` 3; `*p = *p++;` 8; `ps->a = (ps = 0, 1);` 13; `ps++->a = ps->b;` 3; `k = *p++ + (*p)++;` 7; `k = _Generic(i++, int: i) + i++;` 30; `k = __builtin_choose_expr(1, i++, 0) + i;` 31; `k = __extension__ (i++) + i;` 21; `k = (int)i++ + (int)i;` 11; `k = -i++ + -i;` 7; `k = ~(i = 1) + i;` 9; `int x = i++ + i;` 10; `int x[2] = { i++, i };` 15; `s = (struct S){ i++, i };` 18; `if (i++ + i) ;` 6; `while (i++ < i) { }` 9; `k = i++ + i + i + i++;` 6; `k = i + i + i++ + i++;` 14; `k = i++ < i;` 6; `k = i++ == i;` 6; `k = i++ << i;` 6; `k = f0() + i++ + i;` 13; `i = f2(i++, 1) + i;` 9; `i ^= i = 1;` 8; `i ^= j ^= i ^= j;` 13; `k = (i++ + 1) + ((i) + 1);` 7; `k = !(i++) + !i;` 8; `cp = cp + (cp++, 1);` 14; `k = __builtin_expect(i++, 1) + i;` 23; `k = f2((i++, 1), i);` 10
- **silent** (for unused results also given, see C.1): `k = i++ && i++;`; `k = i++ || i;`; `k = i++ && i++ && i;`; `k = (0 && i++) + i;`; `k = (1 || i++) + i;`; `k = i++ ? i : i++;`; `k = (0 ? i++ : 0) + i;`; `k = (i++, i);`; `(void)(i++, i++);`; `f1(i++), f1(i);`; `arr[i] = i;`; `arr[i]++, i++;`; `k = arr[i++][&i];`; `s.a = s.a++;`; `s.a = s.b++;`; `s.a++ + s.a;`; `k = s.a++ + s.b++;`; `k = ps->a++ + ps->a;`; `k = arr[0]++ + arr[0];`; `k = (*p)++ + *p;`; `k = sizeof(i++) + i++;`; `k = sizeof(i++) + i;`; `int x = x++;`; `int x = i++, y = i++ + x;`; `k = i++ + ({ i; });`; `k = i++ + ({ i++; 1; });`; `k = i++, k = i++;`; `i = f1(i++);`; `i = f1(i = 1);`; `i = (i++, 1);`; `i = (i++, i);`; `i = arr[i]++;`; `i = *p++;`; `p = &p[i++], i;`; `k = va_arg(ap, int) + va_arg(ap, int);`; `k = i++ + sizeof(int[i++]);`; `k = i++ + sizeof(int[i]);`; `st[0] = st[0]++;`; `k = __builtin_object_size(p++, 0) + *p;`; `k = __builtin_constant_p(i++) + i;`
- incompatible pointer to integer conversion assigning to 'int' from 'int *'; dereference with * [-Wint-conversion] + unsequenced modification and access to 'p' [-Wunsequenced]: `p[0] = p++;` 6*,9
- multiple unsequenced modifications to 'i' [-Wunsequenced] + multiple unsequenced modifications to 'i' [-Wunsequenced] + multiple unsequenced modifications to 'i' [-Wunsequenced]: `for (i = i++; i = i++, 1; i = i++) { }` 11,20,32
- multiple unsequenced modifications to 'i' [-Wunsequenced] + multiple unsequenced modifications to 'j' [-Wunsequenced]: `k = i++ + i++ + j++ + j++;` 6,18
- unsequenced modification and access to 'j' [-Wunsequenced] + unsequenced modification and access to 'i' [-Wunsequenced]: `k = (i = j) + (j = i);` 18,8
- expression is not assignable: `k = (j ? i : j)++ + i;` 16*

Rules:

- Objects: only a variable named directly (under parentheses, casts, the right side of a comma, `++x`, an assignment). No members, elements, `*p`: `s.a = s.a++` is silent. `&i` is no use, `&i[arr]`'s
  `i` is. `sizeof`, `typeof`, `__builtin_constant_p`, `__builtin_object_size` are not entered; statement expressions neither.
- Each value computation is in a region of a tree. A comma, `&&`, `||` (left, right), `?:` (condition, then the arms, which are never unsequenced with each other) and a call (arguments before the call) make children
  that are sequenced; everything else puts its operands in the same one, in C also the elements of an initializer list and both sides of `=`.
- Three uses are kept for each object: read, modification as a value (none in C: only C++ has it), modification as a side effect (`=`, `op=`, `++`, `--`). A
  side effect is noted when the operator is left, and stays pending in the parent region unless a sequence point is passed: a comma's left, a `&&`'s left, the inside of a call are done with it.
- A constant left operand of `&&`, `||` or condition of `?:` (evaluated, `EvaluationTracker`): the arm not taken is not visited.
- The text: `multiple unsequenced modifications to 'i'` or `unsequenced modification and access to 'i'`, at the *modification's* operator (of two, the first visited).
  **One report for an object in each full expression**; the objects in the order in which the conflicts are found.
- Waits with two statements (B.2): `n = 0 ? n++ : n;` silent, `(n = 1) + (die(), n);` silent.

### D.3 The others

| what | input: column | text (`W`), notes | caller | |
|---|---|---|---|---|
| null dereference | `*(int *)0 = 1;` 1, `i = *(int *)0;` 5, `*(int *)(void *)0`, `*(int *)(1 - 1)`, `*(struct S *)0` | `indirection of non-volatile null pointer will be deleted, not trap [-Wnull-dereference]`, `N consider using __builtin_trap() or qualifying pointer with 'volatile'` | `CheckForNullPointerDereference`, SemaExpr.cpp 563 | waits |
| | silent: `*(volatile int *)0`, `&*(int *)0`, `((struct S *)0)->a`, `((int *)0)[1]`, `*((int *)0 + 1)`, `++*(int *)0`, in `sizeof` | reported on a read or as the left side of `=` or as a statement | | |
| `sizeof` divided | `i = sizeof(arr) / sizeof(short);` 17 (the `/`) | `expression does not compute the number of elements in this array; element type is 'int', not 'short' [-Wsizeof-array-div]`, `N array 'arr' declared here`, `N place parentheses around the 'sizeof(short)' expression to silence this warning` | 11424 | at once |
| | silent: elements of `char` type or arrays, a divisor of the same size *and* sign-blind type, in parentheses, or `sizeof(arr[0])` | | | |
| | `i = sizeof(p) / sizeof(*p);`, `/ sizeof(int)` 15 | `'sizeof (p)' will return the size of the pointer, not the array itself [-Wsizeof-pointer-div]`, `N pointer 'p' declared here` | 11424 | at once |
| `[static N]` | `sa(st)`, `sa((int[2]){1})`, `sa(s.m)` 1 | `array argument is too small; contains 2 elements, callee requires at least 3 [-Warray-bounds]`, `N callee declares array parameter as static here`; of another element type `is of size 10, callee requires at least 12` | 6792 | at once |
| | `sa(0)`, `sa(NULL)` 1 | `null passed to a callee that requires a non-null argument [-Wnonnull]`, the same note | 6792 | at once |
| packed member | `p = &pk.i;` 6, `(void)&pk.i`, `p = (int *)&pk.i` | `taking address of packed member 'i' of class or structure 'P' may result in an unaligned pointer value [-Waddress-of-packed-member]` | SemaChecking.cpp 19481-19596 | at once |
| | silent: converted to a pointer of smaller alignment (`void *`, `char *`), to an integer, arrays (`z.a`, `&z.a[1]`), `aligned` structures | | | |
| `memset`, `memcpy`, `memcmp`, `strncmp`, `bzero`, `strndup` ... | `memset(p, 0, sizeof(p));` 21 | `'memset' call operates on objects of type 'int' while the size is based on a different type 'int *' [-Wsizeof-pointer-memaccess]`, a note of three forms | 13394 | waits |
| | `memset(ps, 0, sizeof(struct S *));` 15 | `argument to 'sizeof' in 'memset' call is the same pointer type 'struct S *' as the destination; expected 'struct S' or an explicit length` | | waits |
| | `memset(p, 1, 0);` 14, `memset(p, sizeof(int), 5);` 11, `bzero(p, 0);` 10 | `'size' argument to memset is '0'; did you mean to transpose the last two arguments? [-Wmemset-transposed-args]`, `setting buffer to a 'sizeof' expression; ...`, `'size' argument to bzero is '0' [-Wsuspicious-bzero]` | 13338 | at once |
| | `memcpy(p, q, i == 4);` 16 | `size argument in 'memcpy' call is a comparison [-Wmemsize-comparison]`, 2 notes | 13127 | at once |
| `strncat` | `strncat(ch10, ccp, sizeof(ch10));` 20 | `the value of the size argument in 'strncat' is too large, might lead to a buffer overflow [-Wstrncat-size]`; `sizeof(ccp)`: `size argument in 'strncat' call appears to be size of the source`; a pointer: `the value of the size argument to 'strncat' is wrong` | 13710 | at once |
| `abs` family | `abs(u)`, `abs(l)`, `abs(d)`, `fabs(i)`, `abs(p)` at the call | `taking the absolute value of unsigned type 'unsigned int' has no effect [-Wabsolute-value]`, `absolute value function 'abs' given an argument of type 'long' but has parameter of type 'int' which may cause truncation of value`, `using integer absolute value function 'abs' when argument is of floating point type`, `taking the absolute value of pointer type 'int *' is suspicious`; notes `use function 'labs' instead`, `remove the call to 'abs' since unsigned values cannot be negative` | 12660-13056 | at once |
| `free` | `free(&i)`, `free(arr)`, `free(&s.a)`, `free(f0)` 6 | `attempt to call free on non-heap object 'i' [-Wfree-nonheap-object]` | 13793-13904 | at once |
| buffers | `memcpy(ch10, ccp, 11);`, `memset(&i, 0, 5);`, `strcpy(ch10, "0123456789");` 1 | `'memcpy' will always overflow; destination buffer has size 10, but size argument is 11 [-Wfortify-source]`, `'strcpy' will always overflow; destination buffer has size 10, but the source string has length 11 (including NUL byte)`, `strncpy`: `size argument is too large; ...`; `__builtin___memset_chk`: `[-Wbuiltin-memcpy-chk-size]` | 1109-1427; needs `__builtin_object_size` | waits |
| `__builtin_va_start` | second argument not the last parameter 72 / `register` / promoted type 66 | `second argument to 'va_start' is not the last named parameter [-Wvarargs]` / `passing a parameter declared with the 'register' keyword to 'va_start' has undefined behavior`, `N parameter of type 'int' is declared here` / `passing an object that undergoes default argument promotion to 'va_start' ...` | 9017 | at once |
| alignment | `typedef int A16 __attribute__((aligned(16))); void g(A16 *); g(&x)` at the argument | `passing 4-byte aligned argument to 16-byte aligned parameter 1 of 'g' may result in an unaligned pointer access [-Walign-mismatch]` | 7415 | at once |
| alloca | `__builtin_alloca_with_align(4, _Alignof(int))` | `second argument to __builtin_alloca_with_align is supposed to be in bits [-Walloca-with-align-alignof]` | | at once |

`strlcpy`, `strlcat` with the size of the source: builtins only in GNU modes, silent with `-std=c11`. subc already has: `-Wtautological-pointer-compare`, `-Wpointer-bool-conversion`, `-Wstring-plus-int`,
`-Wlogical-not-parentheses`, `-Warray-bounds`, casts of pointers to enumerations, `va_arg` types (but without withholding: `return; (void)__builtin_va_arg(a, char);` warns).

## E. Attributes

subc parses all of these, checks what they can be on and mostly the number of arguments, and then does nothing with them.

### E.1 `noreturn`, `_Noreturn` (type attribute; SemaType.cpp)

- Part of the function type. `void b(void); void (*r)(void) __attribute__((noreturn)) = b;` and passing `b` to such a parameter: `E incompatible function pointer types initializing 'void (*)(void)
  __attribute__((noreturn))' with an expression of type 'void (void)' [-Wincompatible-function-pointer-types]`; the other direction is silent. `_Noreturn` marks the declaration only: a pointer made from it does not end control.
- Redeclarations merge it; `c ? a : b` of a `noreturn` and an ordinary function has the ordinary type. On an object that is not a function: `W 'noreturn' only applies to function types; type here is 'int'` (subc has it).

### E.2 `deprecated`, `unavailable` (SemaAvailability.cpp 1,002 lines, about 350 for C; `DiagnoseUseOfDecl`)

| input | text |
|---|---|
| use of any declaration with `deprecated` | `W 'fd' is deprecated [-Wdeprecated-declarations]`, `W 'fd' is deprecated: msg`, at the name used; `N 'fd' has been explicitly marked deprecated here` at the attribute. The second string is a fix-it only |
| of `unavailable` | `E 'u' is unavailable`, `E 'u' is unavailable: why`, `N 'u' has been explicitly marked unavailable here` at the name of the declaration |

- A use is every mention, evaluated or not (`sizeof(u)`, `sizeof(TD)`, `if (0)`, `&v`), of a function, object, parameter, member (`p->a`, `.a =`, **and a member initialized without a designator**, at the initializer), `typedef` name, tag, enumerator (of a deprecated enumeration too: `N 'E2' has been explicitly marked ...`).
- Silent inside a declaration that is itself `deprecated` or `unavailable` (for each of the two its own; `unavailable` covers both), also its return type and parameters: diagnostics of the specifiers wait until the declarator is parsed (`DelayedDiagnostics`), so for `TD k(TD x);` the parameter's comes before the result's. Only the
  innermost declarations count, not the tag's own body.
- Inherited by redeclarations, both ways: uses before the declaration with the attribute are silent. Both on one: `unavailable`.
- Arguments: `E expected string literal as argument of 'deprecated' attribute`, `E 'deprecated' attribute takes no more than 2 arguments` (subc has both).

### E.3 `nonnull`, `returns_nonnull`

| input | text |
|---|---|
| `nonnull` with a null constant passed: `nn(0, p);` 8 | `W null passed to a callee that requires a non-null argument [-Wnonnull]` at the `)` of the call; waits; no note. A constant is what `isNullPointerConstant` or the evaluator finds: `(void *)0`, `1 - 1`, `(long)0`, a `static int *const cz = 0`; `1 ? 0 : p` yes, `i ? 0 : p` no |
| through pointers with the attribute; `transparent_union`; one report for each null argument | the same |
| `int *f(void) __attribute__((returns_nonnull)); ... return 0;` | `W null returned from function that requires a non-null return value [-Wnonnull]` at the `return`; at once, also `if (0)` |
| `if (f())`, `!f()`, `_Bool b = f()` | `W nonnull function call 'f()' will evaluate to 'true' on first encounter [-Wpointer-bool-conversion]`, `N declared 'returns_nonnull' here`; `f() == 0`: `W comparison of nonnull function call 'f()' equal to a null pointer is 'false' on first encounter [-Wtautological-pointer-compare]` |
| in the function itself, `if (p)`, `p == 0`, `!p`, `p && 1` | `W nonnull parameter 'p' will evaluate to 'true' on first encounter`, `W comparison of nonnull parameter 'p' equal to ...`, `N declared 'nonnull' here`. Not once `p` has been assigned to anywhere before in the text (`ModifiedNonNullParams`) |
| `nonnull(1)` on an `int` parameter; no pointers at all; on a parameter of `int` | `W 'nonnull' attribute only applies to pointer arguments [-Wignored-attributes]`; `W 'nonnull' attribute applied to function with no pointer arguments`; the first |
| `nonnull(3)`, `nonnull(0)` of two; `nonnull("a")`; `nonnull(1)` on a parameter | `E 'nonnull' attribute parameter 1 is out of bounds`; `E 'nonnull' attribute requires parameter 1 to be an integer constant`; `W 'nonnull' attribute when used on parameters takes no arguments` |

`strlen(0)`, `memcpy(0, p, 1)` are silent with a plain prototype; glibc's headers have the attribute.

### E.4 `sentinel` (SemaDeclAttr.cpp 3063-3150, `DiagnoseSentinelCalls` SemaExpr.cpp 417-510)

- `sen(1, 2);` 9 `W missing sentinel in function call [-Wsentinel]` after the last argument, `sen(1);` 4 `W not enough variable arguments in 'sen' declaration to fit a sentinel`, each with `N function has been
  explicitly marked sentinel here`. A sentinel is a pointer null constant: `NULL`, `(char *)0`; not `0`, `0L`, `(void *)1`, `p`. `sentinel(1)`: the last but one. Second argument 1: a null pointer among the named parameters is enough. At once.
- Declaration: `E 'sentinel' parameter 1 less than zero`, `E 'sentinel' parameter 2 not 0 or 1`, `E 'sentinel' attribute requires parameter 1 to be an integer constant`, `W 'sentinel' attribute only supported for variadic functions`, `W
  'sentinel' attribute requires named arguments` (`f()`), `W 'sentinel' attribute only applies to functions, methods and blocks`. subc has none of the six.

### E.5 The others

| attribute | what happens |
|---|---|
| `warn_unused_result` | C.1. `W attribute 'warn_unused_result' cannot be applied to functions without return value` (subc has it). On the tag: every function that returns it; on a `typedef`; on a pointer to function; a later redeclaration counts from there; a call through an ordinary pointer does not |
| `enable_if(c, "m")` | the call is checked with the constant values of its arguments: `E no matching function for call to 'f'`, `N candidate disabled: m` (the first condition that fails, or is not constant). Taking the address: `E cannot take address of function 'f' because it has one or more non-tautological enable_if conditions`. Declaration: `E 'enable_if' attribute expression never produces a constant expression`, `N subexpression not valid in a constant expression`. `CheckEnableIf` SemaOverload.cpp 7147, needs the evaluator with parameters bound to arguments |
| `diagnose_if(c, "m", "warning")` | `W m [-Wuser-defined-warnings]` or, for `"error"`, `E m`, at the call; `N from 'diagnose_if' attribute on 'f':`. The first error alone, else all warnings. Conditions that do not use a parameter are given at every mention. At once, also in `if (0)` and `sizeof`. `E invalid diagnostic type for 'diagnose_if'; use "error" or "warning" instead` |
| `fallthrough` | outside a `switch`: `E fallthrough annotation is outside switch statement` at once. Else at the end, from the graph (`DiagnoseSwitchLabelsFallthrough`, only if the function has one): `E fallthrough annotation does not directly precede switch label` for every one from which no way leads straight to a `case`: `{ }`, an `else return;`, `;` and unreachable code may stand between; a statement, a declaration, a label with a name, the back edge of a loop, or the end of the `switch` may not. Several: in the order of the source (a set that keeps it only up to 8). `-Wimplicit-fallthrough` is off |

## F. Format strings, for a decision apart

`-Wformat` is on by default (`-Wformat-nonliteral`, `-Wformat-pedantic`, `-Wformat-type-confusion`, `-Wformat-non-iso` are not). It applies to 36 library functions and builtins of C (`printf`, `fprintf`, `sprintf`, `snprintf` and
their `v` and `__builtin___*_chk` forms, the six of `scanf`; format letters `p`, `P`, `s`, `S` in Builtins.def), and to every function with `__attribute__((format(printf|scanf|strftime|..., m, n)))`. Clang 18 has 40 warnings in its
groups, 34 of them on; for C without Objective-C I estimate 24 of these (samples: `tools/in/f1.txt`). Source: FormatString.cpp 1,106, PrintfFormatString.cpp 1,135, ScanfFormatString.cpp 569, two headers
881, and SemaChecking.cpp 10392-12654, about 2,260: some 5,900 lines, half of it for other languages, fix-its or systems; the part of a C11 compiler, about 2,000-2,500. It is given at once, also in `if (0)`; the place is
*inside* the string literal (needs the map from a character of the value to its spelling, through escapes and joined literals), and it needs the names of `typedef`s (`'size_t' (aka 'unsigned long')`). `-Wfortify-source` has a further
part (202 lines) that estimates the length `sprintf` writes.

## G. How often in real code

Default options, distinct places, per file `clang -fsyntax-only` (`tools/count.py`):

| code | files | default warnings | with `-Wall -Wextra` (less unused parameters and sign) |
|---|---|---|---|
| subc `src/*.c` | 154 | 0 | 0 (`-Wall`) |
| subc `tests/unit/*.c` | 118 | 0 | 0 (`-Wall`) |
| zlib | 19 | 0 | 1 (`-Wunused-function`) |
| brotli | 32 | 0 | 0 |
| zstd | 40 | 0 | 0 |
| libuv (Linux part) | 36 | 0 | 0 |
| libuv's tests | 201 | 0 | 0 |
| c-ares | 91 | 0 | not run |
| 25 generated C files of a sandbox (wasm2c) | 25 | 0 | not run |
| dtoa, two regex files | 7 | 4 `-Wparentheses` (assignment as condition), 1 `-Wunused-value` | not run |

So clean code gives no counts to rank by: what matters there is **not to warn** where Clang is silent. subc today gives, over the same 91 files of zlib, brotli and zstd and 223 of libuv, no warning of the queue
(only `asm` and statement expressions not supported, and `magnitude of floating-point constant too large` on the C library's `HUGE_VAL` and `INFINITY`). The code uses the forms that need care: `do { } while (0)`, `assert(0)`, `for (;;)`, `switch` over all
enumerators without a `return` after it, `if (sizeof(x) == 4)`, `while ((c = *p++))`, `if ((x = f()))`.

## H. Sizes and what is hard

| section | Clang's lines that matter for C | rough |
|---|---|---|
| A | JumpDiagnostics.cpp | 500 |
| B.1, B.2 | AnalysisBasedWarnings.cpp (missing `return` 320, `IssueWarnings` 180, `fallthrough` 250), DiagRuntimeBehavior 70, reachability 80 | 900 |
| B.3 | CFG.cpp | 2,200 |
| C | unused 330, `switch` 470, empty 120, conditions 90, address 150 | 1,150 |
| D.1, D.2 | 130 + 460 (`GetExprRange` with it), 600 | 1,200 |
| D.3 | null 25, `sizeof` 50, `static` 50, packed 120, `mem*` 330, `strncat` 100, `abs` 330, `free` 110, buffers 320, `va_start` 75, alignment 35 | 1,550 |
| E | availability 350, `nonnull` 330, `sentinel` 180, `enable_if` and `diagnose_if` 170, others 50 | 1,100 |

What a walk over the tree finds hard without a graph, each with an input:

| difficulty | input | Clang |
|---|---|---|
| order of evaluation, not of the text: an operand is dead because of one written *after* it | `arr[n << 40] = dii(1);` | silent |
| the same, the other way | `arr[dii(1)] = n << 40;` | 32 W |
| reachability by a later `goto`, needs a fixpoint | `if (0) { L: n = n << 40; } goto L;` | 34 W |
| a `goto` that is itself dead does not count | `goto L; { M: n = n << 40; } L: ; if (0) goto M;` | silent |
| a `case` inside a loop or a dead arm | `switch (n) { while (0) { case 1: n = n << 40; } }` | 55 W |
| `x \|\| !x` is known only as a condition | `if (i \|\| !i) return 1;` / `k = i \|\| !i; if (k) return 1;` | silent / second text |
| and not under `!`, `&&` with an unknown, `?:` | `if (!(i \|\| !i)) ; else return 1;` | second text |
| parentheses that matter in one rule and not in the next | `while (x \| 1) ;` / `while ((x \| 1)) ;` | silent / first text |
| `default:` dead because of the enumeration | `switch (e) { case Z0: break; default: n = n << 40; }` | silent |
| expressions the graph does not have count as reached | `if (0) memset(p, 0, sizeof(p));` | 43 W |
| two expressions for one warning | `(n = 1) + (0 && n);` | no `-Wunsequenced` |
| "some ways" depends on live `return`s anywhere | `goto M; L: return 1; M: if (i) goto L;` | second text |
| an indirect `goto` reaches labels named only in dead code | `goto *vp; return; { void *q = &&M; } M: n = n << 40;` | 47 W |

Not hard to do on the tree, though it looks so: loops without an end, `&&`/`||`/`?:`, `switch`, calls in conditions; all of A but the computed `goto`.

Surprises: the queue *flushes everything* after any error; the `fallthrough` errors come after everything and turn the rest of the file into "a file with an error"; `-Wempty-body` disappears after `#line`; enumerations
printed in the order of values; a statement in no block is live; the graph evaluates the right side of `=` first though C leaves it open.
