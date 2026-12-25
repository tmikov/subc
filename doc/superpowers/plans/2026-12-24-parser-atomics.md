# Atomic types — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** subc has C11's atomic types, with their layouts, their expressions, the `__c11_atomic_*` builtins and `<stdatomic.h>`, and parses all of its own sources (function bodies skipped).

**Architecture:** `_Atomic(T)` is a new kind of the type table, `TY_ATOMIC`, that wraps a type like a pointer does and computes its size and alignment when asked. Expressions read an atomic lvalue by a conversion node to the wrapped type and update it by one node whose left operand keeps the atomic type. The header is built on the builtins.

**Tech Stack:** C11 as the project builds it; Python 3.8 or later; GCC 13 (`gcc`, `aarch64-linux-gnu-gcc`) and Clang 18 on Linux; Apple clang 21 on the Mac.

**Spec:** `doc/superpowers/specs/2026-12-24-parser-atomics-design.md` ("the design"). **Facts:** `doc/superpowers/research/2026-12-24-atomics.md`, sections 1 to 10 ("facts 5"): the diagnostics' texts, positions, nodes and layouts are there, measured, and are not repeated here. Where they and this plan differ, the design decides, then the facts.

**Decided before planning** (rulings):
- The names: `TY_ATOMIC`, `TypeTable_atomic()`, `AtomicType_value()`, `QualType_valueType()`, `CAST_ATOMIC_TO_NON_ATOMIC`, `CAST_NON_ATOMIC_TO_ATOMIC`.
- `QualType_unqualified()` keeps its meaning, `const`, `volatile` and `restrict` off and the atomic type kept. The callers that want the type of a *value* change to `QualType_valueType()`.
- The nodes are Clang's (facts 5, "Nodes"): a read is `CAST_LVALUE_TO_RVALUE` that keeps the atomic type, then `CAST_ATOMIC_TO_NON_ATOMIC`; a store converts to the wrapped type, then `CAST_NON_ATOMIC_TO_ATOMIC`, but for the cases facts 5 lists where one node goes to the atomic type. A cast to an atomic type has the wrapped type as its result, and no node to the atomic type.
- **The initializer of an atomic object:** one written as an expression is an `INIT_EXPR` whose expression ends in the conversion to the atomic type (`CAST_NON_ATOMIC_TO_ATOMIC`, or the single node of facts 5). One that is a list, an update of a list, or a string cannot have a cast, so `Init` gets a node of its own, `INIT_ATOMIC`: the type is the atomic type, its one child the initializer of the wrapped type, made and checked exactly as for an object of that type. No list or update node ever has an atomic type. Sharing (`Init.c`), lookups by designators, updates, the constant evaluation and the dump go through the node to its child; an update of a member of an atomic structure replaces the child, not the node.
- `sizeof` and the other unevaluated operands are where these trees are tested at file scope, with initializers and `__typeof__`: function bodies are not parsed yet.
- Faults of stage 1 that the facts found and that are not about atomics or the atomic builtins are not fixed here; each gets a `dz` issue (Task 6).

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, the `xmalloc` family or the compilation's arena, no host `__int128`, host floating arithmetic only in `ConstFloatHost.c`.
- `c99core`: no mutable global state, no process-wide state.
- `-Wall -Wextra -Werror`: zero warnings with gcc and clang. Every `switch` over `TypeKind` that lists its kinds gets `TY_ATOMIC` on purpose; no `default:` is added to silence the compiler.
- Diagnostics are Clang 18's texts, kinds, positions and notes, from the facts; where the design deviates from Clang, the design's table.
- No work over all members or all types per use: the size of an atomic type costs what the size of the wrapped type costs; nothing becomes quadratic in the depth of a type.
- `external/` is not modified; generated files (`builtins.def`, `tests/layout/expected.txt`, `tests/consteval/expected.txt`, template outputs) are never edited by hand.
- Prefer files under about 1000 lines; `Type.c`, `SemaType.c`, `Sema.c`, `SemaConstAddress.c` are at it: put new code of size in a new file (`src/TypeAtomic.c`), added to `src/CMakeLists.txt`.
- **Memory and time:** a run by hand on generated or large input is `timeout 60 prlimit --as=4000000000 ...`.
- **FileCheck tests pin `--target=`** whenever their output depends on it, and check the exit status where they expect no diagnostic.
- Run `./utils/format.sh` before each commit. No line over 100 columns, except RUN and CHECK lines.
- Comments and the names of tests describe the code; they do not refer to a plan, task, review, part, stage or ruling.
- Prove that each new test can fail: break the code, see it fail, restore. Say what you broke in the report.
- After every commit: the gcc and the clang build have no warning and all tests pass with both; an ASan+UBSan build of your own under `/tmp` (`-DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all"`) is clean before each task's last commit. Run independent suites side by side.
- Commit only your task's files with `git add <paths>`. Messages: `Area: Summary`, ending with `Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>`. Never push.

Commands:

```bash
cmake --build cmake-build-debug
ctest --test-dir cmake-build-debug --output-on-failure -j 8
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
./cmake-build-debug/tests/unit/all_tests <substring>
```

## Review Focus

- **An atomic type treated as its wrapped type by accident, or the reverse:** a pointer to atomic passed as a pointer to plain without the warning; an atomic structure's members reached without the error; a value that keeps the atomic type (then most uses of it are errors, as in Clang 18).
- **A type wrapped before it was complete:** `struct S; extern _Atomic struct S x; struct S { int a; }; int n = sizeof x;`, a structure with a member that points to an atomic version of itself, an enumeration, an array of unknown bound of such elements; a size cached as 0 before completion must not survive it.
- **Alignment lost between the typedef and the object:** `aligned` typedefs under and over the size, inside and outside `_Atomic( )`, in members, arrays, `packed` and `#pragma pack`, on Linux and on macOS, where the rules differ.
- **An update seen as a load and a store:** `a += 1`, `a++` on every kind of operand must have no conversion node that reads `a`.
- **Diagnostics after an invalid atomic type:** one error for `_Atomic(int[3]) x;`, and none for the later uses of `x`.

---

### Task 1: The type

**Files:**
- Create: `src/TypeAtomic.c`, `tests/unit/test_type_atomic.c` (registered in the three places `CLAUDE.md` names)
- Modify: `src/Type.h`, `src/TypeInternal.h`, `src/Type.c`, `src/TypeCompat.c`, `src/TypeArith.c`, `src/TypePrint.c`, `src/SemaConstType.c`, `src/CMakeLists.txt`, and every file whose `switch` over `TypeKind` the compiler points at

**Interfaces — produces:**

```c
  /// An atomic type, `_Atomic(T)`.
  TY_ATOMIC,                          // in TypeKind, among the canonical kinds

/// \param value A type that is not an array, a function or an atomic type; its qualifiers are the
///   caller's to have moved out: it has none. It may be incomplete.
/// \return the atomic type of it, the sugar of \p value kept.
QualType TypeTable_atomic(TypeTable *tt, QualType value);
/// \return the type an atomic type wraps, canonical. / as written, with its sugar.
QualType AtomicType_value(QualType t);
QualType AtomicType_valueAsWritten(QualType t);
/// \return the type of a value read from an lvalue of type \p t: the wrapped type of an atomic
///   type, sugar kept, else \p t; without qualifiers.
QualType QualType_valueType(QualType t);
```

- `QualType_sizeOf()`, `QualType_alignOf()`, `QualType_isComplete()`, `QualType_hasConstantSize()`, `QualType_isTooLarge()`, `QualType_isVariablyModified()` answer for an atomic type from the wrapped type **as named**, by the table of the design's "Layout", each time they are asked. Whether the target's rule is GCC's is `followsGcc()` of `RecordLayout.c`; share it through `TypeInternal.h`.
- `QualType_isIntegerType()`, `isRealFloatingType()`, `isArithmeticType()`, `TypeTable_isSignedInteger()`: false or an assertion for an atomic type, as for a pointer: a caller asks for the value type first.
- An atomic type has `Type::variablyModified` of its wrapped type. Everything that rebuilds types layer by layer keeps the atomic layer: `TypeCompat.c`'s composites, `SemaConstType.c`'s walk (which knows only pointers and arrays today, and asserts that it found a variable array). It folds a bound under an atomic layer no more than Clang does: `const int n = 3; _Atomic(int (*)[n]) p;` stays the error `variably modified type declaration not allowed at file scope`, while `_Atomic int a[n];` is folded.
- Compatibility, compatibility hashes, composite, `isSame`, `isSameIgnoringAlignment`: by "What removes what" of the design. Array types keep the alignment of an atomic element (the design's exception).
- Printing by facts 4 ("Spelling"), qualifiers outside, the wrapped type as written inside.

- [ ] **Step 1: Write the failing tests** in `test_type_atomic.c`:
  - uniqueness: `TypeTable_atomic(int)` twice is one canonical type; of a typedef of `int` it is the same canonical type, and prints with the typedef's name and an `aka`;
  - layout on the four targets, as literal numbers from facts 3: every scalar and complex type; structures of sizes 0, 1, 2, 3, 5, 8, 12, 16, 17, 24; `typedef int T aligned(16)` and `aligned(2)`; over-aligned and packed structures; an array of two atomic structures of 8 bytes aligned to 4 (aligned to 8 on every target);
  - completion: made of an incomplete structure and of an incomplete enumeration, incomplete; completed, the right size, also for an array type and a pointer made before;
  - `QualType_unqualified(const _Atomic int)` is `_Atomic int`; `QualType_valueType()` of it is `int`; of `const int`, `int`; of an atomic typedef'd type, with the sugar;
  - compatibility: `_Atomic int` with `int` no, with `_Atomic int` yes, pointers to them alike; functions `void(_Atomic int)` and `void(int)` no, `void(_Atomic int)` and `void(const _Atomic int)` yes; the composite of `_Atomic(int (*)[])` and `_Atomic(int (*)[3])`; equal hashes for what is compatible;
  - variably modified: `_Atomic(int (*)[n])` is, and has a constant size; a pointer to it and an array of it are;
  - every row of facts 4's spelling table that needs no parser.
- [ ] **Step 2: Run; they fail to compile, then fail.**
- [ ] **Step 3: Implement,** and visit each `switch` and each chain of `QualType_kind()` comparisons in `src/` for what an atomic type does there; list in the report those left to Tasks 2 to 4, by function.
- [ ] **Step 4: All tests pass; commit** (`Type: Atomic types`).

### Task 2: Parsing and declarations

**Files:**
- Modify: `src/ParseDecl.c`, `src/SemaType.c`, `src/Sema.h`, `src/SemaDecl.c`, `src/SemaTag.c`, `src/SemaAttr.c`, `src/Sema.c`, `src/DeclDump.c`, `src/LayoutAssert.c`, `utils/measure-layout.py`, `tests/layout/fixtures.txt`, `tests/layout/expected.txt` (regenerated), `tests/layout/check_parser_layouts.py`, `tests/layout/check_layout_assertions.py`, `tests/unit/LayoutFixture.c`, with the tests of those scripts
- Modify: `tests/unit/test_parse_decl.c` (it pins `_Atomic is not supported` and the recovered non-atomic types: the same inputs now give atomic types; the declaration without a declarator stays covered)
- Test: `tests/filecheck/atomic-declarations.check.c`, `atomic-specifiers.check.c`, `layout-asserts-atomic.check.c`; rows in `tests/unit/test_sema_types.c`

**Interfaces — consumes** Task 1. **Produces:** declarations of atomic type everywhere C11 allows them, `_Atomic` no longer reported as not supported.

- [ ] **Step 1: Write the failing tests:** facts 1 and 2 as FileCheck expectations: each position of the qualifier and of the specifier, each constraint text with its notes, duplicates, the recoveries, `-pedantic`; the deviations: incomplete types accepted in both forms, with the plain type's error where completeness is needed; `int p[_Atomic]` an `_Atomic(int *)` (by a conflict with `int *p` and agreement with `int *_Atomic p`), `[_Atomic const 3]`, `[static _Atomic 3]`; `void f(); void f(_Atomic char);` an error; redeclarations (facts 4, "Compatibility and redeclaration"); bit-fields; `restrict`; variably modified atomic types (in a prototype, at file scope, `const int n = 3; _Atomic(int (*)[n]) p;`, in a `_Generic` association; a bound above the atomic layer folded, one below it not, in objects and in members); block pointers on macOS; facts 10's attributes and `_Alignas`.
- [ ] **Step 2: Layout fixtures.** The TYPE of a fixture gets a spelling for an atomic type (document it in the header of `measure-layout.py`), for a member, an object and a typedef. Add fixtures for every class of facts 3: sizes and alignments, typedefs with `aligned` in and out, members, `packed`, `#pragma pack`, `_Alignas` or `aligned` on members, enumerations, arrays. A fixture whose array follows Clang on Linux says so in the fixture file by a line of its own that `expected.txt` keeps; without that line the rule stays "GCC on Linux", and the line on a fixture where the two agree is an error. Regenerate with `python3 -B utils/measure-layout.py tests/layout/fixtures.txt --expect tests/layout/expected.txt`; no expectation of an existing fixture may change.
- [ ] **Step 3: Run; they fail.**
- [ ] **Step 4: Implement.** The qualifier is collected with the others and made the type when the specifiers are finished, or at its pointer; `_Atomic` directly followed by `(` is the specifier (6.7.2.4p4). The dump and the layout assertions write atomic types, and `LayoutAssert.c`'s two walks (to unnamed records, and over members) go through them: `layout-asserts-atomic.check.c` checks the lines written for `typedef _Atomic(struct { char c; int i; }) A;`, for such a structure as a member, as an array's element and behind a pointer, and that a member that cannot be named without a reference's error (`-Watomic-access` in Clang) is asserted another way (`__typeof__` of a value of it is the wrapped structure) or counted. In `check_layout_assertions.py` an array that follows Clang on Linux is a recorded difference on GCC's side, only where the input says so.
- [ ] **Step 5: `layout_fixtures_parsed` and `layout_assertions_compiled` pass** with the new inputs, given to the real GCC and Clang. All tests pass; commit (`Parser, Sema: Atomic types in declarations`; the fixtures in a commit of their own).

### Task 3: Expressions

**Files:**
- Modify: `src/Expr.h`, `src/Expr.c`, `src/ExprPrint.c`, `src/SemaConvert.c`, `src/SemaExpr.c`, `src/SemaExprAssign.c`, `src/SemaExprBinary.c`, `src/SemaExprCall.c`, `src/SemaExprConv.c`, `src/SemaExprLvalue.c`, `src/SemaExprRef.c`, `src/SemaExprWarn.c`, `src/SemaBuiltin.c`
- Test: `tests/unit/test_sema_atomic.c` (trees), `tests/filecheck/atomic-expressions.check.c`, `atomic-pointers.check.c`, `atomic-values.check.c`

**Interfaces — consumes** Tasks 1 and 2. **Produces** the two cast kinds and the trees of the rulings.

- [ ] **Step 1: Write the failing tests.** Trees: for an operand of each category of facts 5 (integer, `char`, `_Bool`, enumeration, floating, complex, pointers to object, `void`, function and incomplete type, structure, union) the whole tree, kinds and types of every node, of: a read, `=`, each compound assignment the type allows, prefix and postfix `++` and `--`, a unary and a binary operator, `?:`, the comma, a cast from and to the atomic type, a call with an atomic argument and with an atomic parameter, a call that returns one. For each update: exactly one node whose left operand has the atomic type, and no `CAST_LVALUE_TO_RVALUE` over that operand. Diagnostics: facts 5's tables, with what Clang does *not* warn about; pointer conversions; the member access error and where it is not given; `_Generic` (facts 4). Deviations: facts 7, rows 3 to 6, with every operator of its two lists.
- [ ] **Step 2: Run; they fail.**
- [ ] **Step 3: Implement,** assigning each caller of `QualType_unqualified()` in these files one of the design's three questions; the report has the list, with the reason for each that stays.
- [ ] **Step 4: All tests pass; commit** (`Sema: Expressions on atomic objects`).

### Task 4: Initializers and constants

**Files:**
- Modify: `src/Init.h`, `src/Init.c`, `src/SemaInitInternal.h`, `src/SemaInit.c`, `src/SemaInitList.c`, `src/SemaInitDesig.c`, `src/SemaConst.c`, `src/SemaConstAddress.c`, `src/SemaConstCheck.c`, `src/ConstAddress.c`, `src/DeclDump.c`
- Test: `tests/unit/test_sema_init.c`, `tests/filecheck/atomic-initializers.check.c`, `atomic-constants.check.c`

**Interfaces — consumes** Tasks 1 to 3.

- [ ] **Step 1: Write the failing tests:** facts 6 in full (scalars, address constants, strings, structures from an expression, elements, members, unions, GNU ranges, compound literals, the warnings and their absence), with the values and the trees; the deviations of facts 7, rows 1 and 2: braces, `{}`, designators into and brace elision through an atomic structure, on objects, elements, members and compound literals, with the errors inside them as those of the wrapped type (`{{1}}`, `{1, 2}` for a scalar, `.nosuch`); constant expressions: a `const _Atomic int` read where Clang folds one, atomic casts in an integer constant expression (constant: the result has the wrapped type), an array bound, an enumerator, a bit-field's width; what is not constant and its error.
- [ ] **Step 2: Run; they fail.**
  Trees of `INIT_ATOMIC`: over a list, over a list changed in place (`_Atomic struct S s[2] = {[0] = {1, 2}, [0].y = 3}`), over an `INIT_UPDATE` (`{[0] = (struct S){1, 2}, [0].y = 3}`: the update node, its base kept, its partial updater), shared by the elements of a range, nested (an atomic structure with an atomic member).
- [ ] **Step 3: Implement** `INIT_ATOMIC` as the rulings have it; its doc-comment in `Init.h` states what may be under it. Every function that switches over or tests the kind of an `Init` is visited, in `src/` and in the tests' helpers.
- [ ] **Step 4: All tests pass; commit** (`Sema: Initializers of atomic objects`).

### Task 5: The builtins

**Files:**
- Modify: `src/SemaBuiltinAtomic.c` (split it if it passes 1000 lines), `src/SemaConstBuiltin.c`, `src/SemaExprWarn.c`, `src/warnings.def`
- Test: `tests/filecheck/expr-builtin-atomic.check.c` (existing), `atomic-builtins.check.c`, rows in `tests/unit/test_sema_atomic.c`

**Interfaces — consumes** Tasks 1 to 3.

- [ ] **Step 1: Write the failing tests** from facts 8: per builtin the operand types taken and refused, `const` and `volatile`, the conversion of each argument, the result's type, the expected pointer of the compare-exchanges, `init`; `-Watomic-memory-ordering` for `__c11_atomic_*` and `__atomic_*`; the order of the `const` and the kind checks in `__atomic_*`; no side-effect warning for the fence, lock-free and flag builtins; the three lock-free builtins folded as Clang folds them on each target; `__atomic_*` and `__sync_*` on atomic operands.
- [ ] **Step 2: Run; they fail.**
- [ ] **Step 3: Implement,** the argument conversions through the one assignment conversion of `SemaExprAssign.c`.
- [ ] **Step 4: All tests pass; commit** (`Sema: The C11 atomic builtins`).

### Task 6: The header, the macros and subc's own sources

**Files:**
- Create: `lib/include/stdatomic.h`, `tests/headers/probe_atomic.c`, `tests/own_sources.py` or a CMake loop, whichever is smaller
- Modify: `src/pp-builtin.def` (without `__STDC_NO_ATOMICS__`), `src/PP.h` (its doc-comment), `src/Target.c`, `src/Target.h`, `src/CMakeLists.txt` (`SUBC_OWN_HEADERS`), `tests/CMakeLists.txt`, `utils/sweep-promised.txt`, `utils/sweep-promised-macos.txt`, `utils/sweep-rejected.txt` if totals change, `CLAUDE.md`, tests that pin the predefined macros
- Test: `tests/filecheck/own-stdatomic.check.c`, `tests/unit/test_target.c`

**Interfaces — consumes** everything before.

- [ ] **Step 1: Write the failing tests:**
  - the macros' values on the four targets (`target-macros.check.c` and the unit test), and `__STDC_NO_ATOMICS__` not defined;
  - `own-stdatomic.check.c`: each macro, type and generic function of facts 9's list of 7.17, on the four targets, by `_Static_assert`, `_Generic` and `sizeof`; wrong uses with their diagnostics; with `-nostdlibinc`; the types equal to those of `<stdint.h>` included before and after (Linux natively; the macOS SDK on the Mac, `REQUIRES: macos`);
  - `own_sources_parse`: `subc -fsyntax-only` on every `.c` of `src/` that is not a template, with the include directories the build gives them, on the host's own headers: exit status 0, and no output but the warning on `INFINITY` in `ConstFloatHost.c` that the design names. The list of files comes from the directory, so that a new file is in it; a run that finds fewer than 100 files fails;
  - `own_stdatomic_compiled`, a ctest where the host has a Clang (`clang` on Linux, `cc` on a Mac, both architectures there): the text `subc -E` makes of `probe_atomic.c` compiled by that Clang (`-x cpp-output -std=c11 -fsyntax-only`), so that the types are those of subc's macros and not of Clang's, which on Linux gives `__INT_FAST16_TYPE__` another type than glibc. `probe_atomic.c` includes `<stdint.h>` and asserts that every atomic typedef is the atomic version of the C library's type, and uses every macro and function of 7.17, in function bodies too, which this Clang checks and subc does not yet. The test fails if the text lacks a marker declaration at the end of the probe.
- [ ] **Step 2: Run; they fail.**
- [ ] **Step 3: Implement.** The header includes nothing. The functions that are not generic, `atomic_thread_fence`, `atomic_signal_fence`, `atomic_flag_*` are declared and also macros, as 7.17.1p6 and Clang's header have them. `ATOMIC_VAR_INIT`, `ATOMIC_FLAG_INIT`, `kill_dependency` as facts 9.
- [ ] **Before the sweeps:** `utils/sweep_inventory.py` knows atomic types in Clang's AST (an unnamed record under `_Atomic` is reached as through a pointer), with a test in `tests/sweep/test_sweep_inventory.py`.
- [ ] **Step 4: The sweeps** on Linux, native and AArch64, with and without `--parse` (the commands are in `CLAUDE.md`): `stdatomic.h` is promised if it is subc's own on that target; any other change of the totals is explained in the report.
  The macOS sweeps are Task 7's.
- [ ] **Step 5: `CLAUDE.md`:** the introduction, the type kinds, the header and its exception in "`lib/include/`", the fixture format, the new tests. `dz` issues for the faults the facts found that are not fixed (consequence 18: a qualified and `aligned` typedef's array on Linux; `cannot redeclare builtin function` is known).
- [ ] **Step 6: All tests pass; commit** (`lib, Target: <stdatomic.h>`; the test of subc's own sources in a commit of its own).

### Task 7: The Mac

Done by the coordinator through the Mac's channel, after the reviews of the whole branch, on the commit they approved; nothing is finished before it passes.

- [ ] **Step 1: Request** the Debug, Release, sanitizer and Rosetta builds with their ctest and FileCheck runs (`own_stdatomic_compiled` with Apple clang 21 for both architectures, `layout_assertions_compiled` with the new fixtures), and the four macOS sweeps of `CLAUDE.md` (arm64 and x86-64, each without `--parse` and with it), with the real SDK, `--promised`, `--expected` and `--rejected` as recorded.
- [ ] **Step 2: Judge.** A header that is no longer `same`, a new rejection or a changed total is explained by its cause (a header that takes another path without `__STDC_NO_ATOMICS__`); subc is fixed if the cause is in subc. `utils/sweep-promised-macos.txt`, `sweep-expected-macos.txt` and `sweep-rejected-macos.txt` are then updated from the Mac's output (`--write-rejected`), and the sweeps pass against the updated files in the next round.
- [ ] **Step 3: Repeat** until a round is green on the final commit.
