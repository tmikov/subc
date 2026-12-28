# Function bodies — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** subc parses and checks the body of every function: all statements of C11, declarations in blocks, `__func__`, K&R definitions, with Clang's diagnostics; it parses its own sources.

**Architecture:** A statement is a `Stmt`, a node like `Expr`. The parser builds statements with a stack of its own for those that nest without brackets; sema checks each as its parts are complete. Expressions and statements live in an arena that is given back after each external declaration; what outlives it goes to the compilation's arena, chosen by the grammar. A finished body is shown to an observer (the dump) before its memory goes.

**Tech Stack:** C11 as the project builds it; Python 3.8 or later; GCC 13 and Clang 18 on Linux; Apple clang 21 on the Mac.

**Spec:** `doc/superpowers/specs/2026-12-26-parser-bodies-design.md` ("the design"). **Facts:** `doc/superpowers/research/2026-12-27-bodies-clang.md` ("Clang facts 1.2": what Clang 18 says and builds, 3,255 rows) and `doc/superpowers/research/2026-12-27-bodies-code.md` ("code facts 6.2": every place of subc's code that is concerned). They are not repeated here. Where they and this plan differ, the design decides, then the facts. This plan covers part 2 of the design.

**Decided before planning** (rulings):
- **One arena for what is short-lived.** `Sema::cur` is where expressions, statements and initializers are made. The parser owns it and resets it after **each external declaration**, function or not. So the rule about memory is exercised by every input there is, and from Task 2 on, before any body exists.
- **What goes to the compilation's arena** (`Sema::alloc`): declarations, types, texts, the bound of an array and the conversion sema makes of it when the declarator becomes a type (`SemaType.c`, `arrayType()`), the operand of `typeof`, the operands of `_Alignas`, of attributes and of `_Static_assert`, and the initializer of every object with static or thread storage duration **or of a `const`-qualified type** (`QualType_hasElementQual(type, QUAL_CONST)`): constant values are copied out of the latter into what stays (code facts 2.4).
- **Labels are kept by the function** (`FunctionState`), not by a scope: a label found in a nested block belongs to the function, which `Scopes` cannot say. `SCOPE_FUNCTION` goes.
- **Recovery** goes by the tables 2.1 and 2.3 of the Clang facts.
- **`if (i) int x;`** and its like (Clang facts 1.5) are the error `expected expression` at the declaration, as in Clang 23 and GCC 13 (`~/opt/LLVM-23.1.4-Linux-X64/bin/clang-23`: what it does with the tokens after it is the model). C11's syntax requires a diagnostic; Clang 18 is silent.
- **`for (int x, g(void);;)`, `for (struct Q { int a; } q;;)`** and the like (a function, a tag, an enumerator or a typedef name declared beside an object, against C11 6.8.5p3): Clang says nothing in any mode, GCC gives an error. subc gives `non-variable declaration in 'for' loop`, at the name, once for each such name, **as an extension:** nothing by default, a warning with `-pedantic`, an error with `-pedantic-errors`. A structure without a tag declares no name and is allowed. The rows of the facts with such declarations, compared with `-pedantic`, differ for this reason.
- **The operand of `typeof`** stays reachable from the type when the type it gives is variably modified, as C11's `sizeof` it is evaluated then: Task 6.
- **Warnings that wait** (Clang facts 7.1, left column) wait in a queue of the function and are given at its closing brace, in the order they arose. In this part everything counts as reached.
- **K&R as in Clang:** the declaration of the definition has the prototype made of the promoted parameter types and `hasPrototype` false; a reference to it has the type `int ()`.
- **Statements Clang drops after an error** (a bad `do` condition, a duplicate `case`) may stay, with an error mark; no diagnostic depends on it.
- **The "zero size" warning** for the difference of two pointers to arrays of variable length is Clang's mistake and is not given.
- **Bodies are behind `-Xsubc-parse-bodies`,** a hidden option of the driver, until Task 10 makes them the default and removes it: until then a body is incomplete and `own_sources_parse` and the sweeps must stay green.
- **Left to part 4:** the diagnostics the Clang facts' appendix A gives to part 4 and those of its section "No part" (statement warnings, unused results, jumps, reachability, missing `return`, the expression warnings of Clang facts 7.6 that subc lacks at file scope too), but for the four about functions used and not defined (Task 9). **To part 5:** GNU C. A GNU form is one error, `'...' is not supported yet`, and is skipped.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, the `xmalloc` family or an arena, no host `__int128`, host floating arithmetic only in `ConstFloatHost.c`.
- `c99core`: no mutable global state, no process-wide state.
- `-Wall -Wextra -Werror`: zero warnings with gcc and clang, in Debug and Release. Every `switch` over an enumeration that gets a new value (`DeclaratorContext`, `ScopeKind`, `AssignmentAction`) gets it on purpose.
- Diagnostics are Clang 18's texts, kinds, positions, notes and order, from the facts or measured; where the design or this plan deviates, they decide, and the code says so where it does it.
- **File scope is untouched:** no diagnostic, tree, value or layout of a program without function bodies changes. Without `-Xsubc-parse-bodies` nothing changes at all before Task 9.
- **The machine stack** is used per bracket, never per statement: 3,000 levels of each statement that nests without brackets, 200,000 `case` labels on one statement, 100,000 statements in a block. No walk over a tree recurses. A level of a compound statement costs less than the budget `tests/unit/ParserFixture.c` checks, in GCC's and Clang's Release builds.
- No quadratic check: 100,000 `case` labels, 10,000 labels, 10,000 declarations in one block each take less than a second in a Debug build.
- **Memory:** nothing that is read after an external declaration is in `Sema::cur`. Whoever keeps a pointer to an expression says in its doc-comment which arena it is in.
- `external/` is not modified; generated files are never edited by hand. `CLAUDE.md` is not edited: what it should say about the new modules goes in the report.
- Prefer files under about 1000 lines.
- **Memory and time of runs by hand:** `timeout 60 prlimit --core=0 --as=4000000000 ...` (no `--as` with a sanitizer build), for mutants and FileCheck runs too. Nothing is left running.
- **FileCheck tests pin `--target=`** whenever their output depends on it, and check the exit status where they expect no diagnostic. A new test with a body gives `-Xsubc-parse-bodies` until Task 10.
- Existing tests: an expectation changes only where the new output is Clang's; the report lists each with Clang's output beside it.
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

**The comparison with Clang.** The inputs of the Clang facts, 2,997 different ones, with Clang's output, are in `~/work/subc-scratch/bodies2/`:

```bash
R=~/work/subc-scratch/bodies2
python3 -B $R/compare.py cmake-build-debug/src/subc --flag=-Xsubc-parse-bodies --table 1- --show 20
```

It leaves out the diagnostics of the parts to come; `--table` takes the name of a table of the facts' appendix B (`1-for`, `4-bounds`); `--save FILE` and `--base FILE` find what was the same and is not any more. **Each task from 3 on names its tables: at its end every input in them is `same`, or the report names it with the reason** (a form of a later task, a deviation decided above). No input that an earlier task had `same` is lost, and no input crashes.

The 9,614 inputs of expressions with errors (`python3 /tmp/bodies-cmp/compare.py SUBC`) stay as they are: 0 crashes, 0 REGRESSED.

## Review Focus

- **Memory read after it was given back,** which only a sanitizer shows: a value copied from a `const` object of a block into a `static` one, the bound of a type a local `extern` declaration gave the file scope's entity, the text of a string in an address constant, a diagnostic that waits.
- **State of one function left for the next,** after an error above all: the function, its labels, the depth of scopes, `evaluated`, `switch` and loop around, the queue, undeclared identifiers that wait. The end of the file inside a body is such a case.
- **The parser that stops or loops:** each statement cut off after each of its tokens, by `}`, by `;`, by the end of the file, by a new function.
- **A local declaration that changes the file scope's:** its type, its attributes, what lookup finds after the block; or a conflict with a closed block's not found.
- **Valid code refused or warned about:** everything generated programs do: thousands of cases, `case` inside a nested loop (Duff's device), labels before `}`, `sizeof` of an array of variable length, a `for` declaration hidden in the body, a typedef name hidden by a parameter.

---

### Task 1: Room in the files

Pure moves: no function changes but its `static`, no text of a comment but where it names a file.

**Files:** as code facts 8.1, these rows: `SemaType.c` → `SemaDeclSpec.c`; `SemaExprCall.c` → `SemaOverload.c`; `SemaConstCheck.c` → `SemaConstStatic.c`; `SemaAttr.c` → `SemaAttrTag.c`; `ParseDecl.c` → `ParseDeclarator.c`; `SemaRedecl.c` → `SemaRedeclFunction.c`; `DeclDump.c` → `InitDump.c`; `SemaDecl.c` → `SemaFunction.c`; `ParseExternal.c` → `ParseDeclaration.c`; `Sema.h` → `SemaDeclSpec.h`; and `SemaTag.c` → `SemaField.c`, `SemaExpr.c` → `SemaExprTrait.c`, `SemaExprBinary.c` → `SemaExprCond.c`, which are at the limit. New: `src/SemaRedeclInternal.h`, what the two files of redeclarations share. Each new `.c` in `src/CMakeLists.txt`.

- [ ] **Step 1:** Move, one commit for each group (parser, declarations, expressions and constants, dump); the lines in the table are those of commit 65bda4b, go by the functions' names.
- [ ] **Step 2: Show that nothing else changed:** for each commit `git diff --color-moved=dimmed-zebra` has only moved lines, `static`, includes and declarations in headers left (say how you checked it). All tests pass; the `.text` size of the Release `subc` changes by less than 1 percent.
- [ ] **Step 3: Commit:** `Sema: Files split by what they do`, and so on.

### Task 2: Two arenas

**Files:**
- Modify: `src/BumpAlloc.{h,c}`, `src/Sema.{h,c}`, `src/Parser.{h,c}`, the allocations of code facts 2.3, the grammar places of code facts 2.6, `src/SemaType.c` (`arrayType()`)
- Test: `tests/unit/test_bumpallocator.c`, `tests/unit/test_sema_arena.c`, `tests/filecheck/decl-arena.check.c`

**Interfaces — produces:**

```c
/// Give back everything allocated since BumpAlloc_init(), keeping the first segment for what comes
/// next. In a build with assertions the memory kept is overwritten; under AddressSanitizer it is
/// freed and allocated anew, so that a use of it is found.
void BumpAlloc_reset(BumpAlloc *alloc);

  // in struct Sema
  /// The arena of expressions, statements and initializers that nothing reads after the external
  /// declaration they are in; \c alloc when nobody set another (see Sema_setArena()).
  BumpAlloc *cur;

/// Make \p arena the one new expressions, statements and initializers go to.
/// \return the one until now, to be set again.
BumpAlloc *Sema_setArena(Sema *s, BumpAlloc *arena);
```

`Parser::declArena_`: the arena of the external declaration being parsed; `Parser_parseTranslationUnit()` makes it sema's and resets it after each one. The parser switches to `s->alloc` in the places of the ruling: `BumpAlloc *saved = Sema_setArena(...)`, an automatic variable, set again on every way out.

- [ ] **Step 1: Write the failing tests.** `BumpAlloc_reset()`: small and large allocations, twice, what is allocated after it is usable and aligned, the first segment is the same memory again (without a sanitizer). `test_sema_arena.c`: after `Sema_setArena()` an expression's node is in the new arena and a `Decl`, a `Type`, a bound and an `_Alignas` operand made meanwhile are not (compare the arenas' sizes, or a test-only `BumpAlloc_owns()`). `decl-arena.check.c`: `_Atomic int n; extern int (*q)[n];` and a later message that prints the type of `q`; a file-scope `const` structure read by a later `_Static_assert`; `struct S { int a[sizeof(struct T { int x; })]; };` with a later use of `T`; each preceded and followed by enough declarations to reuse the memory.
- [ ] **Step 2: Run them, see them fail** (the FileCheck test by turning the reset on before the switches: say in the report which inputs then fail under AddressSanitizer).
- [ ] **Step 3: Implement.** Every site of code facts 2.3 is looked at, those added since too; the report has the list with the arena of each. Scratch (`ConvSeen`, `RangeMemo`, `DiagRecorder`) takes the current arena, but no record may outlive it.
- [ ] **Step 4:** All tests pass in the sanitizer build; the 9,614 inputs are unchanged; instructions over `src/*.c` rise by less than 0.5 percent (`perf stat -e instructions:u`); report the peak memory over `src/*.c` before and after. Commit: `Sema, Parser: Expressions are given back after each external declaration`.

### Task 3: Statements

After this task, with `-Xsubc-parse-bodies`, a body of statements without declarations, `switch` and labels is parsed, checked and dumped.

**Files:**
- Create: `src/Stmt.{h,c}`, `src/ParseStmt.c`, `src/SemaStmt.{h,c}`, `src/StmtDump.{h,c}`, `src/SemaFunction.h`; `tests/unit/test_stmt.c`, `tests/unit/test_parse_stmt.c`; `tests/filecheck/stmt-*.check.c`
- Modify: `src/Decl.h`, `src/Sema.h`, `src/Scope.{h,c}`, `src/SemaFunction.c`, `src/ParseExternal.c`, `src/ParseDeclarator.c`, `src/Parser.{h,c}`, `src/ParserInternal.h`, `src/SemaExprInternal.h`, `src/SemaExprAssign.c`, `src/SemaExprRef.c`, `src/DeclDump.{h,c}`, `src/DriverOptions.c`, `src/subc.c`

**Interfaces — produces:**

```c
typedef enum StmtKind {
  STMT_NULL, STMT_COMPOUND, STMT_DECL, STMT_EXPR, STMT_IF, STMT_SWITCH, STMT_CASE, STMT_DEFAULT,
  STMT_WHILE, STMT_DO, STMT_FOR, STMT_LABEL, STMT_GOTO, STMT_BREAK, STMT_CONTINUE, STMT_RETURN,
  STMT_ATTRIBUTED,
} StmtKind;

/// Make a statement with the room its kind needs, everything but kind and range zero.
Stmt *Stmt_create(BumpAlloc *alloc, StmtKind kind, SMRange range);

/// A walk over a statement and those in it, in the order of the source, without recursion.
void StmtWalk_init(StmtWalk *w, Stmt *root);
/// \return false at the end. \p entering: true before what is in the statement, false after it.
bool StmtWalk_next(StmtWalk *w, Stmt **stmt, bool *entering);
/// After an entering event: do not visit what is in the statement (its leaving event comes).
void StmtWalk_skip(StmtWalk *w);
void StmtWalk_done(StmtWalk *w);

/// The function whose body is being parsed; on the parser's machine stack.
typedef struct FunctionState { Decl *fn; QualType resultType; bool hasError; /* labels: Task 7 */ } FunctionState;
  // in struct Sema: FunctionState *function;   NULL outside of a body
void Sema_startFunctionBody(Sema *s, FunctionState *f, Decl *fn);
void Sema_finishFunctionBody(Sema *s, Stmt *body);

/// What every full expression of a statement ends with: the undeclared identifiers taken, the
/// conversion of an lvalue, the warnings about the completed expression.
Expr *Sema_finishFullExpr(Sema *s, UndeclaredMark mark, Expr *e);

typedef void (*ParserBodyObserver)(void *context, const Decl *fn);
/// Call \p observer with each function whose body was parsed; the body (Decl::u.function.body) is
/// valid until it returns.
void Parser_setBodyObserver(Parser *p, ParserBodyObserver observer, void *context);
```

In the tree: `STMT_BREAK` and `STMT_CONTINUE` have the statement they leave or continue (`target`), `STMT_FOR` its first clause as a `Stmt`, every statement `hasError`. The conditions are what Clang facts 1.1 says, not converted to a truth value. `Decl::u.function.body`, NULL after the observer.

- [ ] **Step 1: Write the failing tests.** `test_stmt.c`: the walk over each kind, over 200,000 nested statements, `StmtWalk_skip()`. FileCheck, texts and trees from the Clang facts: `stmt-conditions` (1.1), `stmt-loops` (1.3, first clauses that are expressions), `stmt-return` (1.6, but the address of a local object and `noreturn`), `stmt-semicolons` (2.1), `stmt-brackets` (2.2), `stmt-parts` (2.3), `stmt-end-of-file` (2.5, but nested definitions), `stmt-dump` (the trees of section 9 that need nothing later), `stmt-pragma-pack` (7.7: before a statement, between `if (i)` and its body, inside an expression; the value stays in force after the body). `test_parse_stmt.c`: 3,000 levels of `if`, `else if`, `while`, `for`, `do` parsed, dumped and walked on a thread's stack of 256 KB; 100,000 statements; brackets at 255, 256 and 257 levels with the two kinds counted apart (section 8); the entries that get nothing, in each other (`if (i) while (i) ) else x;`, `do if (i) i[1]; else ) while (i);`: every pair of the table), the identity of `target` with the stack grown between (`for (;;) if (i) break; else` 200 more levels `continue;`); each statement of a list cut off after each of its tokens by nothing, `}` and `; }`, with a function that has an error after it: Clang's output recorded for each says whether that error is reached (a missing `}` makes the next function a nested one, whose body is skipped; `f1(1,;` swallows the file); in every case the parse ends, no scope is open and no function is current. At least half of the list reaches the error, and the test says how many.
- [ ] **Step 2: Run them, see them fail.**
- [ ] **Step 3: The definition.** `parseFunctionDefinition()` keeps its `Decl`; the prototype's scope closes, the body's `SCOPE_BLOCK` opens and the parameters, tags and enumerators declared among them are declared in it again (code facts 6.7), so that the outermost block of the body is that scope (C11 6.2.1p4). An invalid definition and a second one have a body like any other.
- [ ] **Step 4: The parser,** as code facts 4 describes: a loop per compound statement over `pendingStmts_`. A prefix (`if (c)`, `else`, `while (c)`, `for (...)`, `switch (c)`, `do`, later `case`, `default` and a label) **makes its node at once,** in the arena, and pushes an entry with a pointer to it; what completes it fills it in. So a node has its final address while its parts are parsed, and `break`, `continue` and `case` point to nodes, never to entries, which move when the stack grows. The walk follows the parts of a statement, never these references.
  What an entry gets from the statement in it is one of two things: a statement (`;` is one, `STMT_NULL`), or **nothing,** an error having left none. Both complete it (it does not go on looking for a body):

  | entry | gets nothing |
  |---|---|
  | `while`, `for`, `switch` | is itself nothing |
  | `do` | is itself nothing; `while` is neither wanted nor reported, nothing is skipped |
  | `if`, first part | looks for `else` all the same; without one it is itself nothing |
  | `if` with `else` | both parts nothing: itself nothing; one of them: `STMT_NULL` in its place |
  | label, `case`, `default` | `STMT_NULL` in its place |

  At a `}` or the end of the file where a statement is wanted (`expected statement`), the entry gets nothing and the token stays for the enclosing block. An entry closes the scopes it opened when it is popped, on every way.
  Each `if`, `switch` and loop and each of its bodies is a scope (6.8.4p3, 6.8.5p5). `break` and `continue` find their target in the pending stack kept by `ParserStmtContext`, saved at a function's start.
- [ ] **Step 5: Sema:** conditions, `return` (a new `ASSIGN_RETURNING` with Clang's texts in `diagnoseAssignment()`), expression statements. Marks of errors follow Clang facts 2.3.
- [ ] **Step 6: The dump:** the body under its function's line, in the style of `DeclDump`, printed into a buffer by the observer; `DeclDump.h` describes it. Uses of what a later task brings are `not supported yet`.
- [ ] **Step 7:** Tables `1-cond`, `1-for`, `1-outside`, `1-ret-int`, `1-ret-types`, `1-ret-void`, `2-*` (but the rows with declarations, nested definitions, labels, `switch`), `9-exprstmt`. Commit: `Parser, Sema: Statements`.

### Task 4: Expressions in a body

**Files:**
- Create: `src/SemaWaiting.c` (the queue), `tests/filecheck/body-expressions.check.c`, `body-waiting-warnings.check.c`, `body-func-name.check.c`, `body-compound-literals.check.c`
- Modify: `src/SemaExprConv.c`, `src/SemaExprBinary.c`, `src/SemaExprWarn.c`, `src/SemaExprRef.c`, `src/SemaBuiltin.c`, `src/SemaBuiltinAtomic.c`, `src/SemaInit.c`, `src/ConstAddress.c`, `src/ParseDeclarator.c`, `src/SemaConstCheck.c`

**Interfaces — produces:**

```c
/// Give a warning about what \p e does when it runs. Outside of a function body it is reported at
/// once; in one it waits for Sema_flushWaiting(), with the notes given to it by Sema_noteWaiting().
void Sema_warnWhenRun(Sema *s, const Expr *e, ...);   // the rest as SourceMgr's function for a warning
void Sema_noteWaiting(Sema *s, ...);
/// Report what waits, in the order it arose. Called at the closing brace of the function.
void Sema_flushWaiting(Sema *s);
```

- [ ] **Step 1: Write the failing tests** from Clang facts 6 (`__func__`, `__FUNCTION__`, `__PRETTY_FUNCTION__`, in a parameter list), 7.1 (each of the left column that subc has, two of them with an error between, after an error in the file, in `sizeof(int[i / 0])`), 7.6 (array bounds: read in a body, silent at file scope; compound literals: automatic, any initializer; reads of `const` objects of the file scope). Nothing here needs a declaration in a block; what does is Task 5's (the queue in the initializer of a `static` object, in a GNU range with an error after it, and in the bound of a declarator, `static int *q = &(int){1};`, `static` pointers to `__func__`, `__func__` in a local structure).
- [ ] **Step 2: Run them, see them fail.**
- [ ] **Step 3: Implement.** Two questions are kept apart. *Are the warnings about what an operator does given here* (`Sema_isEvaluatedContext()`, from `evaluated` and `unevaluated`): true in statements; a declarator's bound saves, clears and restores `evaluated`, a type name in `sizeof` does not (code facts 5.1). *Does a reference here use its declaration* (`Sema_isUse()`, new, for Task 9): it follows Clang's evaluation contexts, and is true in the bound of an array of variable length, whose `g` in `int a[g()];` is used, false in an operand of `sizeof` that is not evaluated and in a `_Generic` association that is not chosen. Every site of the left column of 7.1 goes through `Sema_warnWhenRun()`, with the expression Clang gives its own function (`DiagRuntimeBehavior()`; `~/work/subc-scratch/bodies2/clang/td/`), as its graph looks for that one:

  | warning | expression | at |
  |---|---|---|
  | division or remainder by zero; shift count negative or too large | the right operand | `SemaExpr.cpp:11480, 12119, 12134` |
  | negative value shifted | the left operand | `12167` |
  | conversions | the expression converted | `SemaChecking.cpp`, `DiagnoseImpCast()` |
  | index out of bounds | the array | `CheckArrayAccess()` |
  | null for a parameter that must not be | the argument | `SemaChecking.cpp:7216` |
  | `va_arg` of a promoted type | the `va_list` | `SemaExpr.cpp:17441` |
  | unused left operand of a comma | as `DiagnoseUnusedExprResult()` | `SemaStmt.cpp` |

  Each site has it when it warns, before the operator's node exists; the function that writes the conversion warnings (`SemaExprConv.c:352`) gets it as a parameter. It is not where the warning points: that is a place of its own. A warning Clang gives there without an expression (self comparisons and others of part 4) does not wait. What waits takes part in the repetitions of a GNU range: `Sema_replayRepeats()` also repeats, with their notes and in the order Clang has them, the entries the queue got while the element was recorded (`char q[4] = {[0 ... 3] = 300};` in a body gives the warning four times at the closing brace). What `SourceMgr` decides (`-w`, `-pedantic-errors`, the error limit, silence after a fatal error, system headers, the notes of macro expansions and of `#include`) is decided when the warning is reported, by its place. A compound literal is static only outside of a function; its initializer is then checked as a constant, and only then (`SemaInit.c`). The address of an automatic object is no constant.
- [ ] **Step 4:** Tables `6-*`, `7-complit*`, `7-const`, `7-more`, `7-order*`, `7-reach*`, `7-self`, `7-unused*` (but rows with declarations). Commit: `Sema: Expressions in function bodies`.

### Task 5: Declarations in blocks

**Files:**
- Create: `src/SemaBlockDecl.c`, `tests/unit/test_sema_block_decl.c`, `tests/filecheck/block-storage.check.c`, `block-linkage.check.c`, `block-scopes.check.c`, `block-implicit-functions.check.c`, `block-initializers.check.c`
- Modify: `src/Decl.h`, `src/IdentTable.h`, `src/Scope.h`, `src/SemaDecl.c`, `src/SemaRedecl.c`, `src/SemaRedeclFunction.c`, `src/SemaRedeclInternal.h`, `src/SemaInit.c`, `src/SemaConstStatic.c`, `src/SemaConstRead.c`, `src/ConstAddress.c`, `src/SemaExprRef.c`, `src/SemaBuiltinTable.c`, `src/SemaStaticAssert.c`, `src/ParseDeclaration.c`, `src/ParseStmt.c`, `src/StmtDump.c`

**Interfaces — produces:**

```c
typedef enum StorageDuration { STORAGE_NONE, STORAGE_AUTOMATIC, STORAGE_STATIC, STORAGE_THREAD } StorageDuration;
  // in struct Decl: unsigned duration : 2;    a StorageDuration, of objects and parameters
  // in struct Ident: Decl *linked;            the declaration with linkage, of any scope, closed
  //                                           ones included, that Clang finds for a new one when
  //                                           none is visible (see step 3); NULL for none
  // in DeclDefs: struct Decl *lastSized;      the latest declaration, of any scope, whose type is an
  //                                           array of known size; NULL for none
  DECLARATOR_BLOCK, DECLARATOR_FOR,            // in DeclaratorContext

/// A declaration of a block or of `for`: its declarations in order, a new tag first.
typedef struct DeclGroup { Decl **decls; size_t count; } DeclGroup;
bool Parser_parseDeclaration(Parser *p, DeclaratorContext context, DeclGroup *out);

/// Declare \p d in the current block (Sema_declare() for a scope that is not the file's).
Decl *Sema_declareInBlock(Sema *s, Decl *d);
/// Forget what declarations keep of the arena of the body: the initializers of automatic objects.
void Sema_releaseBody(Sema *s);
```

- [ ] **Step 1: Write the failing tests.** A nested definition: `function definition is not allowed here`, body skipped, name not declared, and the missing `}` that makes the next functions nested ones (2.5). Clang facts 3.1 (every cell of its table, and its list), 3.2, 3.3, 3.4, the rows of 1.3 with declarations and the extension of the ruling in the three modes, what Task 4 left for want of declarations, 1.5 (the error of the ruling), 2.1's row for declarations, 2.4, and the trees of section 9. The memory tests of code facts 2.4, all four, each followed by other functions, under the sanitizers; `static struct S s2 = s;` and `static int x = s.a[1];` with their values shown by `_Static_assert` or a bound. `test_sema_block_decl.c`: chains (`first`, `prev`, `linked`), `DeclDefs::latest` untouched by a block, the composite type not leaking, two functions one after the other, the examples of step 3 and each with a declaration at file scope before, between and after the blocks; builtins first used in a block (the two examples of step 3, a use in another function, the same with `strlen`, whose text about the missing header Clang gives as measured); overloads repeated in a block, hidden by an inner block's, by an object, declared again in another function, with and without the attribute, and at file scope after the block, calls included.
- [ ] **Step 2: Run them, see them fail.**
- [ ] **Step 3: Implement.** The parser's rule for what begins a declaration: a keyword of a specifier, `_Static_assert`, a visible typedef name not followed by `:`. Linkage as code facts 6.2 says, and which earlier declaration a new one is compared with and names in its note as Clang's `SemaDecl.cpp` has it (18.1.3, lines 4483-4520, 4655-4683, 6735-6750, 8540-8560, 8630-8645; a copy is in `~/work/subc-scratch/bodies2/clang/td/`):
  - an object is compared with the latest declaration, visible or not; and if that is an array of unknown size, with the latest of known size, whatever scope it was in: `void f(void) { extern int a[3]; } void g(void) { extern int a[]; } void h(void) { extern int a[4]; }` is an error against `f`'s;
  - a function is compared with the declaration found and no other: `int m(); void f(void) { int m(int); } void g(void) { int m(char *); }` is silent, and of two equal ones in closed blocks the note names the first;
  - the type a new declaration takes over comes from a visible declaration only: `sizeof a` in `g` after its `extern int a[];` is an error.
  
  - no walk over all earlier declarations: 10,000 redeclarations are linear;
  - an overload set is what one scope declares: in a block, `int g(double) __attribute__((overloadable));` hides the file scope's `g(int)`, and `previousDecl()`, `declareOverload()` and `Sema_updateOverloadSet()` stop where the depth changes. Which declaration stands for its entity in the set is no longer `DeclDefs::latest`, which only the file scope sets, but a mark on the declarations a later one of the same entity in the same scope replaced (`Decl::replaced`). The initializer's arena is chosen after `Sema_actOnDeclarator()`, by storage and type. The value of a `const` automatic aggregate, which the check of static initializers gives today with diagnostics, is evaluated without any (code facts 5.2). A function declared implicitly is a declaration of the innermost block. **A builtin is the translation unit's** wherever its name is first used, library functions Clang knows (`strlen`) included: `Scope_declareAtFile()`, new, makes it visible at the depth of the file scope while blocks are open (allowed only while no declaration of the name is visible, which is when a builtin is looked up), so that `void f(void) { (void)__builtin_abs(1); int __builtin_abs; }` is valid and `int __builtin_abs;` at file scope after such a use is `redefinition of '__builtin_abs' as different kind of symbol`; a second function finds it there.
- [ ] **Step 4:** Tables `1-decl-as-body` (as Clang 23), `1-for`, `2-decl-semi`, `2-stray`, `2-next*`, `2-eof`, `3-*`, `7-const`, `7-self`, `9-errors*`. 1,000 seeded random programs of local and file-scope declarations of three names (objects, functions, typedefs; `extern`, `static`, none; three types; nested blocks) give Clang's diagnostics; the generator goes to the report's directory. Commit: `Parser, Sema: Declarations in blocks`.

### Task 6: Arrays of variable length

**Files:** Modify: `src/SemaDecl.c` (`foldFileScopeType()` and what it becomes), `src/SemaType.c`, `src/SemaConstType.c`, `src/SemaExprTrait.c`, `src/SemaInit.c`, `src/SemaField.c`, `src/SemaFunction.c`, `src/SemaRedecl.c`; Test: `tests/filecheck/block-variable-arrays.check.c`, `block-variable-array-uses.check.c`, `params-variable-arrays.check.c`

**Interfaces — consumes:** `StorageDuration`, `DECLARATOR_BLOCK`. **Produces**, for a code generator: the bound of a parameter's array stays reachable from the definition (`Decl::u.param.bound`; its doc-comment says that it is evaluated at entry); `Expr *Type_typeofOperand(const Type *)`, the operand of a `typeof` whose type is variably modified, which is evaluated where the declaration is reached, in the compilation's arena, else NULL.

- [ ] **Step 1: Write the failing tests:** Clang facts 4.1, every row of its table with `n` and with `cn`, and its list; 4.2; 4.3. The tree of `sizeof(int[i])` and of a typedef. The operand of `typeof(*(i++, q)) x;` with `int (*q)[n]` reachable from the type of `x`, shown by the dump and still there after the function (a unit test); none for `typeof(i++)`.
- [ ] **Step 2: Run them, see them fail.**
- [ ] **Step 3: Implement.** One function decides, from storage duration, linkage, initializer and what the declarator is, whether the array stays variable, is folded, or is an error; the file scope's texts are one of its cases. `sizeof` of an array of variable length evaluates its operand.
- [ ] **Step 4:** Tables `4-*`. Commit: `Sema: Arrays of variable length`.

### Task 7: `switch`, labels and `goto`

**Files:**
- Create: `src/SemaSwitch.c`, `src/SemaLabel.c`, `tests/unit/test_sema_switch.c`, `tests/filecheck/stmt-switch.check.c`, `stmt-labels.check.c`
- Modify: `src/ParseStmt.c`, `src/SemaStmt.h`, `src/SemaFunction.{h,c}`, `src/SemaConstCheck.c`, `src/IdentTable.h`, `src/Scope.h` (`SCOPE_FUNCTION` goes), `src/StmtDump.c`

**Interfaces — produces:** `STMT_CASE` has its `STMT_SWITCH`, its constant expression converted to the promoted type of the condition and the value of it; `STMT_SWITCH` its cases in the order of the source and its `default`; `STMT_GOTO` and `STMT_LABEL` the label's `Decl` (`DECL_LABEL`, in the compilation's arena), which has its statement until the body is given back.

- [ ] **Step 1: Write the failing tests:** Clang facts 1.2 but what appendix A gives to part 4; 1.4; `case` in nested statements, in a `switch` in a `switch`, across a loop (Duff's device); duplicates of three, by name and by number, after a conversion; the order with two `default`. `test_sema_switch.c`: 100,000 `case` with different constants and 200,000 on one statement in the time of the constraints; 10,000 labels, and `goto` to each; two functions with the same labels.
- [ ] **Step 2: Run them, see them fail.**
- [ ] **Step 3: Implement.** Duplicates by a sorted copy, reported in Clang's order. A label is found through `Ident::label`, restored when the function ends, on every way out. `use of undeclared label` at the closing brace, before the queue.
- [ ] **Step 4:** Tables `1-case`, `1-switch`, `1-nested-switch`, `1-labels`, `7-switch-enum`. Commit: `Parser, Sema: switch, labels and goto`.

### Task 8: K&R definitions

**Files:** Modify: `src/Sema.h`/`src/SemaDeclSpec.h` (`DeclChunk` keeps the names and their places), `src/ParseDeclarator.c`, `src/ParseExternal.c`, `src/ParseDeclaration.c` (`DECLARATOR_KNR_PARAM`), `src/SemaFunction.c`, `src/SemaRedeclFunction.c`, `src/SemaExprRef.c`, `src/SemaExprCall.c`; Test: `tests/filecheck/knr-definitions.check.c`, `knr-calls.check.c`, `knr-prototypes.check.c`

- [ ] **Step 1: Write the failing tests:** Clang facts 5.2, all of it, 5.1's calls of a function defined with `()`, and the trees of section 9 (`int f(a) float a;` with a call in its body and after it; `char a`).
- [ ] **Step 2: Run them, see them fail.**
- [ ] **Step 3: Implement** as the ruling says: `Sema_makeDeclRef()` gives a reference to such a function the type without a prototype, and `checkedCall()` takes the parameters of the definition's type. The assertion that `hasPrototype` and the type agree is replaced by what is true now. An enumerator declared in the list is not visible in the body.
- [ ] **Step 4:** Tables `5-kr`, `5-def`, `5-main`, `2-next*`. Calls and redeclarations of K&R functions before and after a prototype, generated in all orders for the parameter types `char`, `float`, `int`, `double`, `int *`, give Clang's diagnostics. Commit: `Parser, Sema: K&R function definitions`.

### Task 9: Attributes, and functions used but not defined

This task changes file scope too: attributes that are dropped today.

**Files:** Modify: `src/Attr.{h,c}`, `src/SemaAttr.c`, `src/ParseAttr.c`, `src/ParseStmt.c`, `src/Decl.h`, `src/SemaStmt.c`, `src/SemaExprRef.c`, `src/SemaDecl.c`, `src/StmtDump.c`, `src/DeclDump.c`; Test: `tests/filecheck/attr-in-bodies.check.c`, `attr-statements.check.c`, `functions-used-undefined.check.c`

**Interfaces — produces:** on a `Decl`: `cleanup` (the function's `Decl`, in `DeclExtra`), `isPure`, `isConst`, `warnUnusedResult` (a function's, or its result type's: on the tag), `used` and the place of the first evaluated use (`DeclExtra::usedLoc`). `STMT_ATTRIBUTED` holds the attributes of a statement and the statement.

- [ ] **Step 1: Write the failing tests.** The verdicts of code facts 6.6 for this part: `cleanup` with all its errors (undeclared, not a function, wrong parameter, `static`, at file scope), `musttail` an error wherever it stands, `naked` with a body an error, `fallthrough` kept on its statement, attributes on a label, attributes that cannot be on a statement, `unused` before a declaration, `section`, `weak`, `alias`, `tls_model` on local objects, `pure` and `const` on a function that returns `void`. Clang facts 3.5 and the paragraph on `inline` of 5.1: the four warnings with their order at the end of the file, uses that are not evaluated, uses in the bound of an array (`int a[g()];`, a parameter's of a definition, `sizeof(int[g()])`), uses at file scope, a definition that comes later.
- [ ] **Step 2: Run them, see them fail.**
- [ ] **Step 3: Implement.** Builtins with the letters `c` and `U` in `builtins.def` have the marks `isConst` and `isPure`. The report lists every attribute of `src/Attr.c`'s table with what becomes of it in a body.
- [ ] **Step 4:** Tables `3-storage`, `3-tu-end`, `5-def`. File issues with `dz` for `enable_if` and `diagnose_if`; for `#pragma STDC FP_CONTRACT` and `#pragma unroll` in a wrong place. Commit: `Sema: Attributes in function bodies`, `Sema: Functions used but not defined`.

### Task 10: Bodies for everyone

**Files:**
- Modify: `src/subc.c`, `src/DriverOptions.c`, `src/Parser.c` (`Parser_skipFunctionBody()` only for what Clang skips), `utils/sweep_parse.py`, `utils/sweep-system-headers.py`, `tests/sweep/*`, `tests/own_sources.py`, tests that show new diagnostics
- Create: `utils/sweep-refused.txt`, `utils/sweep-refused-macos.txt`, `tests/unit/test_parse_body_errors.c`

- [ ] **Step 1: The option goes,** bodies are the default. Every test that changes is settled: the new output is Clang's and becomes the expectation, or it is a mistake and is fixed; the report lists them. `tests/own_sources.py` parses bodies, and still wants no output but Clang's warning on `INFINITY`.
- [ ] **Step 2: The sweep.** `--parse` runs subc with `-w`, as it does the references. A header subc refuses for a form in `utils/sweep-refused*.txt` (`--refused FILE`: the header, the target, subc's first error) is known; one that is not in the list, or that is and is not refused any more, fails; `--write-refused` as `--write-rejected`. Tests in `tests/sweep/test_sweep_parse.py`, with the fake compiler. Run the two Linux sweeps; the lists hold only GNU forms, the clean headers fall by those alone (expected on x86-64: the headers with the `asm` of two bodies; on AArch64: none).
- [ ] **Step 3: The whole of the comparison:** all 2,997 inputs; the report gives the ones that differ, each with its reason. `test_parse_body_errors.c`: from a list of 60 valid functions, each token deleted, doubled, and replaced by each of `;`, `}`, `)`, `{`: no crash under the sanitizers, the parse ends, and nothing is left open. The same inputs, 5,000 of them chosen by a seed and each followed by a function with an error, compared with Clang's diagnostics: the error is reported where Clang reports it; what differs is fixed or named.
- [ ] **Step 4: Real sizes.** `src/*.c` parsed: time, instructions and peak memory beside `clang -fsyntax-only -w`'s, in the report. The stack per level, all rows, both compilers. Generated functions of the constraints' sizes.
- [ ] **Step 5: What was found and is not fixed** gets an issue. The report has the text `CLAUDE.md` should get for the new modules, the options and the lists. Commit: `subc: Function bodies are parsed`.

## After the tasks

The final review of the branch, Codex on the code, the Mac: ctest, FileCheck, the two sweeps with `--write-refused` for macOS (its list is committed from the Mac's reply), `own_sources_parse` there with the bodies of the macros of its headers (`assert`), which have not been measured.
