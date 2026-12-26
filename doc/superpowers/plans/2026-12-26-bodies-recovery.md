# Recovery from errors in expressions — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** After an error in an expression subc goes on as Clang does: an error leaves a node or nothing, by the construct that reports it, and what follows is checked and reported accordingly.

**Architecture:** A new kind of expression, `EXPR_RECOVERY`, holds the operands of what failed and has a type of its own, `TY_UNKNOWN`. Three marks in `Expr::flags` say what of an expression with an error is still checked. NULL keeps one meaning, "nothing is left", so the parser decides by the expression alone whether it goes on or skips, and the counting of errors (`Parser_mark()`, `Parser_failed()`) goes.

**Tech Stack:** C11 as the project builds it; Python 3.8 or later; GCC 13 and Clang 18 on Linux; Apple clang 21 on the Mac.

**Spec:** `doc/superpowers/specs/2026-12-26-parser-bodies-design.md`, "Recovery" and the last paragraph of "The build order" ("the design"). **Facts:** `doc/superpowers/research/2026-12-26-recovery.md` ("facts 1.2"): what Clang does is there, measured, by construct, with 802 rows in its appendix; part 2 lists every place of subc's code that is concerned. It is not repeated here. Where the two and this plan differ, the design decides, then the facts. This plan covers part 1 of the design; there are no function bodies yet, so "file scope" holds for every row.

**Decided before planning** (rulings):
- The names: `EXPR_RECOVERY`, `TY_UNKNOWN`, `EXPR_FLAG_UNCHECKED`, `EXPR_FLAG_VALUE_UNKNOWN`, `EXPR_FLAG_HAS_ERROR`, `Sema_recoveryExpr()`, `ARRAY_BOUND_ERROR`, `Decl::initHasError`.
- The marks are Clang's three properties (facts 1.2): `UNCHECKED` is type-dependent, `VALUE_UNKNOWN` value-dependent, `HAS_ERROR` contains-errors; each implies the next. A node over operands takes them as the table of facts 1.2 says, by construct, when it is made; no walk looks for them.
- `HAS_ERROR` alone is a state of its own (`G` of facts 1.2, an error in a branch not chosen): such an
  expression has a type and a value, and is checked, converted and evaluated like one without an error.
  Only enumerators, bit-field widths, alignments and `typeof` ask for `HAS_ERROR`; everything else asks
  for `UNCHECKED` or `VALUE_UNKNOWN`.
- An unchecked node shows the type the table gives it (`int` for `X && 1`, the left operand's for `X = 1`), and `TY_UNKNOWN` where Clang has `<dependent type>`. Whether an operand is checked is asked of the mark, never of the type.
- `TY_UNKNOWN` is one canonical type of the type table without size, compatible with itself alone; no diagnostic ever prints it (facts 2.4). It never becomes the type of a declaration.
- A bad number (`09`, `0x`, `1.5x`) is NULL from `Sema_actOnLiteral()`. A block literal is a recovery node without children. `cutOff_` stays as it is.
- An undeclared identifier is reported where it stands (a deviation of the design) and leaves a node without children. What is left at the end of the places of facts 1.1's last row (brackets, the operand of a cast, a subscript, an element of a list, a constant expression, ...) is Clang's: nothing, if an undeclared identifier stands anywhere in it that no inner place has taken. `Sema` counts the open ones; no walk looks for them.
- The marks have one source: `Sema_finishExpr()` computes them from the kind, the operands, the type and the declaration of the node, as it does the other flags, by one `switch` over all kinds without a `default:`. Nobody else sets them, so nothing can lose them.
- `Type::hasBoundError`, beside `variablyModified`: an array bound at any depth of the type has an error. An expression of such a type is unchecked and shows its type; what the unary operators and the subscript make of an array first is in facts 1.5.
- Two array types made with a bound with an error are different types with their own expressions (as variable length arrays are, by an origin), compatible with each other and with no other bound. (So subc compares a third declaration of a function where Clang no longer does, facts 1.5: a difference that stays.) The declaration of an object with such a type is neither compared nor merged with another; the latest type counts.
- `(X)[s]`, a subscript of an unchecked operand by a value that cannot be an index, is reported and leaves nothing (facts 1.2).
- What facts 3.2 lists as neither filed nor fixed here gets a `dz` issue (Task 6), but for: `s->a` and `ps.a`, bad numbers, the note `previous definition`, invalid typedef names in expressions, corrections to invalid declarations. Those are fixed (Tasks 2 and 4).

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, the `xmalloc` family or the compilation's arena, no host `__int128`, host floating arithmetic only in `ConstFloatHost.c`.
- `c99core`: no mutable global state, no process-wide state.
- `-Wall -Wextra -Werror`: zero warnings with gcc and clang. Every `switch` over `ExprKind` or `TypeKind` that lists its kinds gets the new one on purpose. Every `switch` over `TypeKind` with a `default:` in the list of facts 2.4 is looked at, and the report says of each whether `TY_UNKNOWN` can reach it.
- Diagnostics are Clang 18's texts, kinds, positions, notes and order, from the facts or measured; where the design deviates, the design.
- **Valid code is untouched:** no diagnostic, tree, value or layout of a program without an error changes, but for the initializers with elided braces that Task 5 names. The parse of the finished work costs no more than 1 percent of instructions (Task 6).
- No walk over a tree to find out whether it contains an error. No recursion over a tree that is not there today.
- `external/` is not modified; generated files are never edited by hand.
- Prefer files under about 1000 lines; `SemaType.c`, `SemaTag.c`, `SemaConstAddress.c`, `SemaExprCall.c`, `SemaExprBinary.c` are at it: new code of size goes in a new file (`src/SemaRecovery.c`).
- **Memory and time:** a run by hand on generated or invalid input is `timeout 60 prlimit --as=4000000000 ...` (no `--as` with a sanitizer build).
- **FileCheck tests pin `--target=`** whenever their output depends on it, and check the exit status where they expect no diagnostic.
- Existing tests: an expectation changes only where the new output is Clang's; the report lists each with Clang's output beside it.
- Run `./utils/format.sh` before each commit. No line over 100 columns, except RUN and CHECK lines.
- Comments and the names of tests describe the code; they do not refer to a plan, task, review, part, stage or ruling.
- Prove that each new test can fail: break the code, see it fail, restore. Say what you broke in the report.
- After every commit: the gcc and the clang build have no warning and all tests pass with both; an ASan+UBSan build of your own under `/tmp` (`-DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all"`) and a Release build are clean before each task's last commit. Run independent suites side by side.
- Commit only your task's files with `git add <paths>`. Messages: `Area: Summary`, ending with `Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>`. Never push.

Commands:

```bash
cmake --build cmake-build-debug
ctest --test-dir cmake-build-debug --output-on-failure -j 8
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
./cmake-build-debug/tests/unit/all_tests <substring>
```

The comparison with Clang that every task runs before its last commit: the generated inputs of facts 3 (`/tmp/recov` has the generators and Clang's outputs; if it is gone, facts 3 says how they are made). Sets 1 and 2, 9614 inputs: no crash, and no input that was `same` becomes different.

## Review Focus

- **An error after an error that Clang does not give** (a "false" error): a consumer that forgets the mark and checks a node by the type it shows. `(undecl + 1) * s`, `f1(-s) + s`, `int a[] = {-s}; int n = sizeof a;`.
- **The rest of a file swallowed, or an endless loop,** when the parser goes on where it used to skip, or the reverse: every bracket kind left open after an error, at the end of the file too.
- **A constant with an error used as a value:** an enumerator, a bound, a width, an alignment, a `_Static_assert`, a designator's index, an `offsetof` index: neither a crash nor a layout computed from it. The reverse too: `int b[_Generic(1, int: 7, default: (1 = 2))]` is an `int[7]`.
- **An abort in the walks that meet the new kind or type for the first time:** the conversion warnings, the evaluator, the dump (`-Xsubc-dump-decls` writes after errors), `ExprPrint.c` through the type of an array with an error in its bound.
- **Something kept for valid code lost:** implicit conversions, `EXPR_FLAG_*` that warnings rely on, the memo `EXPR_FLAG_FOLD_FAILED`.

---

### Task 1: The node, its marks, and everyone who meets it

After this task a use of an invalid declaration is a node instead of NULL, and every operator, initializer, constant and output takes such an operand. The parser's marks and all other errors are as before.

**Files:**
- Create: `src/SemaRecovery.c`, `tests/unit/test_sema_recovery.c` (registered in the three places `CLAUDE.md` names), `tests/filecheck/recovery-invalid-operands.check.c`
- Modify: `src/Expr.{h,c}`, `src/ExprPrint.c`, `src/Type.{h,c}` and the switches of facts 2.4, `src/SemaExpr.h`, `src/SemaExprInternal.h`, `src/SemaExpr.c`, `src/SemaExprBinary.c`, `src/SemaExprRef.c`, `src/SemaExprCall.c`, `src/SemaExprAssign.c`, `src/SemaConvert.c`, `src/SemaExprConv.c`, `src/SemaExprWarn.c`, `src/SemaBuiltin*.c`, `src/SemaConst*.c`, `src/SemaInit*.c`, `src/DeclDump.c`, `src/CMakeLists.txt`

**Interfaces — produces:**

```c
  /// What is left of an expression with an error: its operands (Clang's RecoveryExpr).
  EXPR_RECOVERY,                      // in ExprKind; Expr::u.recovery { Expr **subs; size_t count; }
  /// The type of an expression whose error leaves none (Clang's `<dependent type>`).
  TY_UNKNOWN,                         // in TypeKind, among the canonical kinds

enum {
  EXPR_FLAG_UNCHECKED = 32,           // no operator over it is checked
  EXPR_FLAG_VALUE_UNKNOWN = 64,       // no value; nothing that needs one is said
  EXPR_FLAG_HAS_ERROR = 128,          // it or a part of it has an error
};

/// \return the type table's TY_UNKNOWN.
QualType TypeTable_unknown(TypeTable *tt);

/// What an expression with an error leaves, a node over the operands as they were parsed. An
/// lvalue of the type TY_UNKNOWN with the three marks.
/// \param subs The operands, none NULL; copied into the arena.
Expr *Sema_recoveryExpr(Sema *s, SMRange range, SMLoc loc, Expr *const *subs, size_t count);

/// Set the flags of a node whose children are complete, the three marks too: the one place that
/// does. Every node goes through it, implicit conversions and nodes made anywhere too.
Expr *Sema_finishExpr(Expr *e);

/// \return whether operators over \p e are not checked. \p e is not NULL.
static inline bool Expr_isUnchecked(const Expr *e);
```

- [ ] **Step 1: Write the failing unit test** `test_sema_recovery.c`: after `int bad[nope];` the initializer of `int x = E;` for each E of the table has the kind, the type (`TY_UNKNOWN` or as spelled) and the marks of facts 1.2: `bad` (recovery, all three), `bad + 1`, `-bad`, `bad ? 1 : 2` (unknown), `bad && 1`, `!bad`, `bad < 1` (`int`, unchecked), `x2 = bad` (`int`), `(1, bad)`, `(bad, 1)`, `f1(bad)`, `f1(bad, 1)`, `bad.a`, `bad->a`, `bad[1]`, `i[bad]`, `(int)bad` (`int`, checked, value unknown), `sizeof bad` (`unsigned long`, checked), `_Generic(bad, int: 1)`, `_Generic(1, int: bad)`, `_Generic(1, int: 7, default: bad)` and `__builtin_choose_expr(1, 7, bad)` (`int`, has an error, value 7), `__builtin_choose_expr(bad, 1, 2)`, `(struct S){bad}`, `__builtin_offsetof(struct S, b[bad])`. Then the marks after implicit conversions: `long l = (int)bad;`, `long l = _Generic(1, int: 7, default: bad);`, `_Bool b = bad && 1;`, an array decayed.
- [ ] **Step 2: Write the failing FileCheck test** `recovery-invalid-operands.check.c`, with Clang's outputs for: the forms of step 1 (silent), `(int)bad + s`, `(int)bad = 1`, `f1((int)bad, 2)`, `((struct S *)bad)->zz`, `sizeof(bad) / "a"`, `int *q = (int)bad;`, `int x = (struct S)bad;`, `int x = (void)bad;` (reported), `bad[s]` (reported), `(1 << 100) + bad` (the warning stays), `f1(bad, s, fv())` (silent), `_Generic(bad, int: 1, int: 2)` (the associations are compared), `_Generic(1, int: 7, default: bad) + s`, `1 / (_Generic(1, int: 7, default: bad) - 7)` and `_Static_assert(_Generic(1, int: 7, default: bad) == 0, "")` (all reported), `enum { A = bad, B }` and `_Static_assert((int)bad, "")` (silent).
- [ ] **Step 3: Run both, see them fail.**
- [ ] **Step 4: Implement** the type, the node, `Sema_recoveryExpr()`, the marks in `Sema_finishExpr()` (its call sites and every place that makes a node without it are listed in the report), every function of facts 2.2, the printing `<recovery-expr>(a, b)`. `Sema_actOnIdentifier()` returns a node for an invalid declaration. The constant evaluator gives a tree with `VALUE_UNKNOWN` no value and reports nothing for it, in every context; an initializer that is a node is an `INIT_EXPR` over it; a list with an unchecked element is not checked (facts 1.6). An enumerator, a bound, a width, an alignment with such a value behaves as today after a silent NULL (Task 3 changes it).
- [ ] **Step 5: Run all tests and the comparison,** then commit: `Expr, Sema: A node for expressions with an error`.

### Task 2: What an error leaves, and the parser that goes by it

**Files:**
- Create: `tests/filecheck/recovery-node-or-nothing.check.c`, `tests/filecheck/recovery-closing-brackets.check.c`
- Modify: the files of facts 2.1 (`src/Parse*.c`, `src/Parser.{h,c}`, `src/ParserInternal.h`) and 2.2

**Interfaces — consumes:** Task 1's. **Produces:** the contract at the head of `SemaExpr.h`, rewritten: *NULL is "nothing is left" of an expression, after an error or over an operand that is NULL; an error for which Clang keeps a node returns one.* `Parser_mark()`, `Parser_failed()`, `Parser_recover()`, `Parser_fail()`, `markOffset_`, `badNumbers_`, `unsupported_` no longer exist.

- [ ] **Step 1: Write the failing tests.** `recovery-node-or-nothing.check.c`: for every construct in the three tables of facts 1.1 each example E in its own place, never in brackets of the test's: `int x = E; int x = 3;` (a node or a corrected expression is a definition, nothing is not) and `int y = E + s;` (an error for `+ s` with a type, none without), with `-Xsubc-dump-decls` showing what `x` has. Four outcomes: a node, a node with a type (`overloadable`), a corrected expression, nothing. Undeclared identifiers: every example of facts 1.1's last row and of 1.4, bare, in brackets, inside operators and calls, in each constant expression. `test_sema_recovery.c` gets the kinds and marks of the nodes for one example of each row. `recovery-closing-brackets.check.c`: every row of facts 1.7, each followed by the probe `int bad = 1.0 + "";` on the next line, and those of facts 3.1 with a bracket; the rows where Clang swallows the file have subc's own outcome, the probe's error, with a comment that says so.
- [ ] **Step 2: Run them, see them fail.**
- [ ] **Step 3: Sema:** each error in the functions of facts 2.2 returns the node over the operands, or NULL where the table says **NULL**. The conversion of an initializer that fails gives a node over the initializer, the check of a list that fails one over its elements. A malformed constant returns NULL. Undeclared identifiers: `size_t Sema_openUndeclared(const Sema *s)` gives the number of those reported and not taken yet; the parser asks for it at the start of each place of facts 1.1's last row, and `Expr *Sema_closeUndeclared(Sema *s, size_t open, Expr *e)` at its end gives NULL if there are more, else `e`, and sets the number back to `open`. The end of an initializer and of an external declaration sets it back and keeps the expression.
- [ ] **Step 4: The parser:** the table of facts 2.1, last column, row by row; then remove the marks. An expression in brackets whose inside is a node goes on to the bracket (`expected ')'`, the note); after NULL it skips as today.
- [ ] **Step 5: Run all tests and the comparison;** the 595 + 334 inputs of facts 3.1 that a node fixes are `same` now but for those that Task 3 names. Commit: `Parser, Sema: An error leaves a node or nothing, as in Clang`.

### Task 3: What declarations become

**Files:**
- Create: `tests/filecheck/recovery-declarations.check.c`, `tests/filecheck/recovery-constants.check.c`
- Modify: `src/Decl.h`, `src/Type.{h,c}`, `src/TypeCompat.c`, `src/TypePrint.c`, `src/TypeSize.c`, `src/SemaDecl.c`, `src/SemaType.c`, `src/SemaInit.c`, `src/SemaInitList.c`, `src/SemaEnum.c`, `src/SemaTag.c`, `src/SemaAttr.c`, `src/SemaStaticAssert.c`, `src/SemaBuiltin.c`, `src/SemaConstAddress.c`, `src/SemaConstCheck.c`, `src/DeclDump.{h,c}`

**Interfaces — produces:** `ARRAY_BOUND_ERROR` in `ArrayBound`: a bound whose value is not known for an error (one that has a value is an ordinary bound); `sizeExpr` is that expression, the type is complete for its declaration, has no constant size, prints its own expression (`int[(<recovery-expr>(1, 2))]`), and sets `Type::hasBoundError` of every type that contains it. Its identity goes by the origin, as that of a variable length array (`src/Type.c:80`, `:152`, `:196`; the field is renamed `boundOrigin`), its qualified and canonical forms keep origin and expression, `compositeArray()` takes the preferred side of two. `bool Decl::initHasError`: the initializer of an object contains an error.

- [ ] **Step 1: Write the failing tests** from facts 1.3, 1.5 and 1.6, every row of their tables, those for `G` too: `recovery-declarations.check.c` (definition or not with the redefinition after it, `extern`, `int a[] = {...}` with `sizeof a` and a later declaration, `typeof` of an error and a typedef of one, an array with an error in its bound: every example of facts 1.5, among them two such arrays with different expressions printed in one file, qualified, as a typedef, a parameter, a result, a member, redeclared with a constant bound, an unknown bound and another such bound before and after; a structure with an invalid member) and `recovery-constants.check.c` (enumerators with the values of the following ones shown by `_Static_assert`, widths, `_Alignas` and `aligned`, `_Static_assert`, designator indexes; the same reading an object whose initializer has an error).
- [ ] **Step 2: Run them, see them fail.**
- [ ] **Step 3: Implement.** An enumerator with an error has the value 0, and a reference to it inside its enumeration is `VALUE_UNKNOWN`. A constant that reads an object with `initHasError`: its value if the initializer has one, else the note `read of variable ...` where facts 1.3 has it; silence for an enumerator and a width in both cases. An alignment with an error is checked if it has a value, and never applied. A structure with an invalid member stays complete, initializers of its objects are not checked, and `LayoutAssert` never sees it. The dump: an object whose initializer has an error shows `init <recovery-expr>(...)`, `invalid` where Clang's declaration is invalid; it says so in `DeclDump.h`, and `dump-tentative.check.c` follows Clang's `twice`.
- [ ] **Step 4: Run all tests and the comparison;** all inputs of facts 3.1 are `same`. Close dz 01a29ce1-c164 (`dz close ID --as fixed -m ...`), after its examples and those of its comments give Clang's output. Commit: `Sema: Declarations with an error in an initializer, a bound or a constant`.

### Task 4: The other errors after which Clang goes on

**Files:**
- Create: `tests/filecheck/recovery-corrected.check.c`
- Modify: `src/SemaExprRef.c`, `src/SemaTypo.c`, `src/SemaDecl.c`, `src/ParsePostfix.c`, `src/ParseExpr.c`

- [ ] **Step 1: Write the failing test,** with Clang's outputs: `int k = s->a;`, `int k = ps.a;`, `int x[s->a];`, `sizeof(ps.a) * "a"`, `&s->a` (the corrected member of `s->a` is an rvalue), `s->nope`, `ps.nope` (facts 1.1); `int x = undecl_ar;` near an invalid `undecl_arr` (no suggestion), and near an invalid and a valid name (the valid one); `int *v = 1 +; int v;` and `= i[1]` (`previous definition is here`); `typedef int v[s]; int y[v];`, `v + 1`, `sizeof v`, `(v)1` (silent).
- [ ] **Step 2: Run it, see it fail.**
- [ ] **Step 3: Implement:** `Sema_actOnMember()` goes on with the other operator after its error; typo correction passes over invalid declarations (dz 01a2ab54-2891, closed); an object whose initializer left nothing is no definition, but the note of a later conflict calls it one (`Decl::initFailed`, a bit beside `initHasError`); an invalid typedef name in an expression leaves nothing, silently.
- [ ] **Step 4: Run all tests and the comparison;** the rows of facts 3.2 with these causes are `same`. Close dz 01a29be4-99ea after its examples and those of its comments give Clang's output or the design's deviation. Commit: `Sema: Go on after a wrong '.' or '->', no corrections to invalid names`.

### Task 5: Elided braces over a value that an expression gave

Independent of Tasks 1 to 4 in what it does, but in files they change.

**Files:**
- Create: `tests/filecheck/init-elided-updates.check.c`
- Modify: `src/SemaInitList.c`, `src/SemaInitDesig.c`, `src/SemaInitUnion.c`, `src/SemaInitInternal.h`, `doc/superpowers/specs/2026-12-19-parser-declarations-design.md` (one sentence, beside the one on unions), `tests/unit/test_sema_init.c`

**The rule:** an item that enters a subobject by elided braces updates what is there and initializes nothing else of it, whatever gave the value: an expression, a string, an update, a list. Written braces and a whole expression replace all of it, as today. Where the subobject is a union, `SemaInitUnion.c` decides as for a designator.

- [ ] **Step 1: Write the failing test:** every row of facts 4.2, 4.3 and 4.4 in its GCC static column, the values read from constant objects by `_Static_assert` where subc folds them and from the dump elsewhere; the same rows once as compound literals; the diagnostics of facts 4.5 for each. A comment names what differs from Clang and from GCC's automatic objects.
- [ ] **Step 2: Run it, see it fail.**
- [ ] **Step 3: Implement** in `InitChecker_getStructuredSubobject()` as facts 4.6 says: over an `INIT_EXPR`, `INIT_STRING` or `INIT_UPDATE` an update instead of a new list. Its three warnings hold: the base of an update that a union already lost must not come back; elements of a range that share a node stay apart once one of them changes; a string is read by elements.
- [ ] **Step 4: Compare with GCC** on 50,000 generated initializers of static objects (structures, arrays, unions, strings, elided and written braces, designators, ranges), bytes from an object file against values folded or dumped by subc: nothing that agreed before differs, and what differs is explained in the report.
- [ ] **Step 5: Run all tests,** close dz 01a2af38-8445, commit: `Sema: Elided braces update the value an expression gave`.

### Task 6: The whole, measured

**Files:**
- Modify: `CLAUDE.md` (the new module, the parser's contract), `doc/superpowers/research/2026-12-26-recovery.md` (part 3: the numbers after), `dz/`

- [ ] **Step 1: The comparison again,** with new seeds of the same size and with every bracket kind left open at the end of the file, on the four targets for a tenth of the inputs, with `-pedantic-errors` and `-ferror-limit=3` for another tenth: no crash, no timeout, also in the sanitizer build. Every cause of a difference that is left is a deviation of the design, a filed issue, or filed now. The table of facts 3 gets a column "after".
- [ ] **Step 2: Cost:** instructions (`perf stat -e instructions:u`, or `valgrind --tool=callgrind` if `perf` is not allowed) of `-fsyntax-only` in Release over all `src/*.c` and over a file that includes twenty system headers, before (commit ace4cf8) and after: at most 1 percent more. If it is more, find out why before anything else.
- [ ] **Step 3: The header sweeps** with `--parse` for x86-64 and AArch64 (commands in `CLAUDE.md`): the recorded totals, `SWEEP: OK`.
- [ ] **Step 4: `CLAUDE.md`** names `SemaRecovery.c`; the head comments of `SemaExpr.h`, `ParserInternal.h` and `Expr.h` say the contract. Commit: `doc, dz: Recovery from errors, measured`.
