# Expressions and initializers — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The whole C11 expression grammar with full type checking wherever a declaration takes an expression, constant expressions in every category (integer, arithmetic, address) with GNU folding, initializers of every form, compound literals, `_Generic`, expression `__typeof__`, prototype bounds that name parameters, and the two constructs the macOS SDK still lacks: Apple Blocks in declarators and `_Float16`. Part 5's "not yet supported" seam disappears.

**Architecture:** Part 5's `Expr` nodes gain the remaining kinds (references to declarations, postfix and assignment operators, compound literals, `_Generic`, string literals, the builtins the headers use) with their value categories; `EXPR_IMPLICIT_CAST` nodes carry every conversion (lvalue conversion, array and function decay, assignment conversions). One assignment-conversion routine serves initializers, assignments and arguments, as in Clang. Constant evaluation (part 4's `ConstValue`) gains an address kind (a base declaration or string literal plus a byte offset) and Clang's `isConstantInitializer` rules for static storage. Initializers are checked against the object's type into a typed initializer tree (designators resolved, braces elided), the form part 7's dump and a code generator will read.

**Tech Stack:** C11 as the project builds it, CMake + Ninja, the unit tests in `tests/unit`, the FileCheck tests in `tests/filecheck`, Clang 18 (`--target=` for the four targets) as the oracle.

**Spec:** `doc/superpowers/specs/2026-12-19-parser-declarations-design.md`: goals 5 and 6 (GNU folding), "Declarations and expressions", "Constant evaluation", "The build order" part 6. **The measured facts:** `doc/superpowers/research/2026-12-21-expressions-clang-diagnostics.md` (Clang 18's rules and 83 measured cases in 16 sections: operators, calls, casts, `_Generic`, compound literals, strings, builtins, scalar/array/record/static initializers, GNU folding, conversion warnings, prototype bounds, `__typeof__`, implicit casts in the AST; inputs and the runner in `/tmp/p6research`) and `doc/superpowers/research/2026-12-21-blocks-float16.md` (Blocks and `_Float16` in Clang 18 and in the macOS SDK), committed with this plan; part 4's and part 5's facts for what they cover. The spec wins over this plan and the facts; report any disagreement.

**Decided before planning** (rulings, recorded in the ledger): Blocks — `^` declarators accepted on the two Darwin targets only, `__BLOCKS__` and `__block` not defined (defining them changes 196 SDK headers' preprocessing and implies a Blocks runtime ABI; the fallbacks have the same layout), a `^` in an expression reported as not supported, on Linux Clang's `blocks support disabled - compile with -fblocks or pick a deployment target that supports them`. `_Float16` — a real type on all four targets (2/2, binary16), folded through binary32 with one rounding to binary16 for `+ - * /` (exact, 24 ≥ 2·11+2), conversions into it rounded once from the source value. Typo correction — Clang's "did you mean" is emulated (measured rules in the facts: identifiers, members, designators), since the diagnostics follow Clang's texts.

**Staging** (so every task can be tested on its own): Task 1 makes a scalar initializer (`= assignment-expression`) and expression `__typeof__` real, so Tasks 2-3 source-test conversions and static initializers through scalar initializers (`char c = 300;`, `int *p = &g;`); brace-enclosed initializers stay "not yet supported" (the part 5 seam's initializer path) until Task 4, and compound literals (whose type an initializer can complete: `(int[]){1,2}`) come with Task 4. Every task's source-level fixtures use only syntax that exists by then; anything else is tested through the API or moved to the task that brings the syntax.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, the `xmalloc` family or the compilation's arena, `Type_init`/`Type_done`. New modules as `CLAUDE.md` ("Adding a module") says. All new code is in `c99core`, except the driver's.
- `c99core` rules: no mutable global state, no process-wide state, no host `__int128`, host floating arithmetic only in `ConstFloatHost.c`, the floating-point environment and `errno` only through `FloatEnv`.
- The build uses `-Wall -Wextra -Werror`: zero warnings with gcc, clang and Apple clang 21 (initialize locals passed by const pointer; name nothing an SDK header defines as a macro; prefix test macros).
- **Diagnostics follow Clang 18 exactly** (text, severity, caret column, notes and their locations, kind under `-pedantic`/`-pedantic-errors`/`-w`, what the declaration becomes): the facts are the reference; a case they lack is measured with Clang 18 and added to the FileCheck tests. Default-error warnings (`-Wint-conversion`, incompatible function pointers, calls to undeclared functions) are Task 1 of part 5's kind `DEFAULT_ERROR`. Every warning is dropped in a system header, default-error ones included (measured).
- **FileCheck tests pin `--target=`** whenever their output depends on the target (part 5 found two that did not), and a value the host cannot compute is avoided or pinned to a target every host folds.
- Run `./utils/format.sh` before each commit. No line over 100 columns, except RUN and CHECK lines.
- Comments and the names of tests describe the code; they do not refer to a plan, task, review, part, stage or section.
- Prove that each new test can fail: break the code, see it fail, restore. Say what you broke in the report.
- After every commit: the gcc build and the clang build have no warning and all tests pass with both; **the ASan+UBSan suite (`cmake --build /tmp/dz-audit/build-san && ctest --test-dir /tmp/dz-audit/build-san`) is clean** before each task's last commit.
- Commit only your task's files with `git add <paths>`. Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- Every existing test passes without being edited, except the tests a task names (part 5's "not yet supported" rows change as each form becomes supported: name them).
- Recursion stays bounded as part 5 established (brackets per kind, 256; unbracketed chains iterative or under a documented internal limit; stack per level measured in a Release build, budget 1400 B per parenthesis).
- **No quadratic paths**: initializers of thousands of elements, long designator chains, deep compound literals: measure and report linear timings for the large cases.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
ctest --test-dir cmake-build-debug --output-on-failure
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
```

## Review Focus

- **Conversions that are errors by default in Clang 18 C mode** (int↔pointer, incompatible function pointers, a call to an undeclared function, even inside `sizeof` at file scope) against those that are warnings `-pedantic-errors` promotes (incompatible object pointers, discarded qualifiers, pointer sign): one assignment-conversion routine, three callers (initializer: caret at the declarator name; assignment: at `=`; argument: at the argument, with a note at the parameter). Tasks 2 and 4.
- **Static initializers as Clang accepts them** (`Expr::isConstantInitializer`, quoted in the facts): `&g`, `&a[3]`, `&s.m`, `(char *)&g + 4`, `(long)&g + 1`, `&g - &g`, `"abc"[1]`, const objects, scalar and record compound literals, `0 && g` accepted; `(long)&g * 2`, a narrowing address cast and `1/0` rejected, with the caret on the culprit. Task 3.
- **Initializers' structure**: brace elision across nested aggregates, designators that move the cursor backwards and override (`-Winitializer-overrides`, unions too), GNU ranges, a string literal into a char array (exact fit without the NUL, too long), arrays sized by their initializer, a flexible array member initialized (GNU extension), excess elements. Task 4.
- **Unevaluated operands and unselected branches**: `sizeof`, `__typeof__`, `_Alignof`, unselected `_Generic` associations, the unchosen operand of `__builtin_choose_expr` and prototype bounds check every type constraint; which value-based warnings they emit is per diagnostic and per context (measured: `sizeof` suppresses division and shift warnings, an unselected `_Generic` association does not; the constant-conversion warning is not emitted in either); side effects give `-Wunevaluated-expression`. Tasks 2 and 5.
- **The headers' remaining forms**: glibc's `regex.h` prototype bound `__pmatch[restrict __nmatch]`, the kernel's `static const` tables of structs and strings (`asm/amd_hsmp.h`, `linux/cxl_mem.h`), the SDK's `UUID_DEFINE` tables, `NDR_record`, `kcdata.h`'s designated initializer, `AppleEXR.h`'s `-1UL`, the SDK's block typedefs and `_Float16` declarations in `math.h`/`tgmath.h`. Task 7.

---

### Task 1: The whole expression grammar and its nodes

**Files:**
- Modify: `src/Expr.h`, `src/Expr.c`, `src/ParseExpr.c`, `src/SemaExpr.c`, `src/SemaExpr.h`, `src/ParserInternal.h`, `src/Parser.c`, `src/ParseExternal.c` (scalar initializers), `src/ParseDecl.c` (expression `__typeof__`), `src/SemaDecl.c`, `src/Decl.h`; the scalar-initializer rows of `tests/filecheck/decl-initializers.check.c` and any other part 5 row that expected "not yet supported" for a scalar initializer or expression `__typeof__` (migrated here; the braced-initializer ones stay for Task 4); create files beside them to stay under the size guideline (e.g. `src/ParsePostfix.c`, `src/SemaExprRef.c`); `tests/unit/test_parse_expr*.c`; FileCheck tests `tests/filecheck/expr-*.check.c`

**Interfaces:**
- New `Expr` kinds, each with its type, value category (lvalue, rvalue; function designator), location (range and operator location): a reference to a declaration (object, function, enumeration constant, parameter in a prototype scope), string literals (their array type per target: `char`, `wchar_t`, `char16_t`, `char32_t`, `u8`), subscript (both orders), call (callee, arguments), member access `.`/`->` (the member's `Decl`/`RecordMember`, through anonymous members), postfix and prefix `++`/`--`, unary `&` and `*`, casts to any type, assignment and compound assignment, `_Generic` (controlling expression, associations, the selected one), the GNU statement expression (parsed and reported as Clang does at file scope: `statement expression not allowed at file scope`), the builtins the headers and the facts' section 8 use (`__builtin_offsetof` in all its forms, its index expressions kept on the node; `__builtin_types_compatible_p`, `__builtin_choose_expr`, `__builtin_constant_p`, `__builtin_expect`, `__builtin_classify_type`, `__builtin_strlen` of a literal, `__builtin_va_arg` parsed with its type; the floating-constant families of the facts' 8.07 — `__builtin_huge_val`/`f`/`l`, `__builtin_inf`/`f`/`l`, `__builtin_nan`/`f`/`l` with their string payloads, `__builtin_nans` — with their signatures and folding through part 4; only a genuinely unknown `__builtin_*` name gets Clang's diagnostic for an unknown builtin or an implicit declaration — measure), and the GNU `?:` already there. Implicit conversion nodes: lvalue-to-rvalue, array-to-pointer and function-to-pointer decay, null pointer to pointer, integral/floating/pointer conversions, to `_Bool`, the cast kinds of the facts' section 16 (names may differ from Clang's; the set must cover each conversion the facts list).
- **Identifiers:** an identifier naming an object or a function is a reference; an undeclared identifier followed by `(` in C11 is Clang's default-error `call to undeclared function 'f'; ISO C99 and later do not support implicit function declarations` (measure what the call becomes); otherwise `use of undeclared identifier 'x'`, with Clang's typo correction (Task 2 adds the "did you mean" part).
- **Scalar initializers** (`= assignment-expression`) are parsed and kept on the declaration (checked by Task 2's assignment conversion as soon as it exists; until then typed and stored); **expression `__typeof__`/`__typeof`** (an unevaluated operand) replaces its seam path (`src/ParseDecl.c:203,207`), printed as Clang prints it (`typeof (x)`), `__typeof__` of a bit-field an error (Clang's text). The "not yet supported" seam then remains only for brace-enclosed initializers and compound literals (until Task 4) and a block literal `^{...}` (its own text, Task 6).
- **References to overloaded functions** (part 5's overload sets): an identifier naming an overload set is an expression of its own kind until a call or a target type selects a member (Task 2).

**Rows:** parse and type shapes for every new kind (unit rows on the tree: kinds, value categories, implicit casts as the facts' section 16 lists them), precedence and associativity of the assignment family and postfix chains, `_Generic` with type-name associations (an extension) and `default`, the builtins' forms, string literal types per target (pinned `--target=`); FileCheck rows of the facts' sections 3-8 that are about parsing and typing (the constraint diagnostics are Task 2's).

- [ ] **Step 1:** Write the rows; see them fail.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Run `ctest`, the FileCheck tests, the clang build, the stack rows in Release.
- [ ] **Step 4:** Commit — `Parser, Sema: The whole expression grammar`.

### Task 2: The constraints of every operator, conversions and typo correction

**Files:**
- Modify/create: `src/SemaExpr*.c`, `src/SemaConvert.c` (the assignment conversion and the usual conversions of operands), `src/SemaTypo.c` (typo correction), `src/warnings.def`; FileCheck tests `tests/filecheck/expr-constraints*.check.c`, `expr-conversions*.check.c`, `expr-typo.check.c`

**Interfaces:**
- **Every operator's constraints and result type** with Clang's texts, carets and notes (the facts' sections 1-8): pointer arithmetic (`void *` and function-pointer arithmetic as extensions), pointer subtraction and comparison (incompatible, null pointer constants, ordered pointer–integer), `&` of a register object, a bit-field or an rvalue, `*` of `void *` and of a non-pointer, `.`/`->` on non-records and unknown members, subscripts of non-pointers, calls (non-functions, argument count against the prototype, unprototyped calls, argument conversions with the note at the parameter, variadic default promotions), assignment and compound assignment (non-lvalue, `const`, incompatible types), `++`/`--`, casts (to and from records, pointer↔integer of another size, `cast to smaller integer type`), the conditional operator's composite pointer types, `_Generic` (no match, several matches, the controlling expression's lvalue conversion).
- **Overload resolution for `overloadable` functions** (Clang's rules for C: measure): candidate selection by the arguments' implicit conversion sequences and their ranking (exact match, promotion, conversion), the ambiguity and no-match diagnostics with their candidate notes, and selection by the target type when an overloaded function's address is taken or converted (`int (*p)(int) = f;`); rows: `int f(int) overloadable; double f(double) overloadable;` with `sizeof(f(1))`, `sizeof(f(1.0))` and `int (*p)(int) = f;` on the four targets.
- **Transparent-union arguments** (Clang's `CheckTransparentUnionArgumentConstraints`, `/tmp/p4research/llvm/SemaExpr.cpp:10499`): only in argument passing, the union's members are tried in declaration order and the first that accepts the argument wins: for each member, a pointer member accepts a null pointer constant or a `void *` (the pointer exceptions), and any member accepts what converts to it by the assignment constraints (not C compatibility of types) — so an earlier arithmetic member can take a `0` (`typedef union { long n; int *p; } U __attribute__((transparent_union)); int f(U);` then `f(0)` selects `n` with an integral conversion, Clang 18's AST: a row); the result is a typed construction node; `f(0)` and `f(p)` with `void *p` are valid; the same operand in an initializer is `initializing 'U' with an expression of incompatible type 'int *'`, in an assignment `assigning to 'U' from incompatible type 'int *'` (rows: null pointer, `void *`, an arithmetic conversion, and the three contexts with their texts).
- **The alignment of an expression** (`__alignof__ expr`, `_Alignof(expr)`): the declaration's or member's own alignment where Clang uses it (`int x __attribute__((aligned(32)));` gives 32; a member of a packed record gives 1), distinct from the alignment of its type; rows for a raised object, a raised member, a packed member, on the four targets.
- **One assignment-conversion routine** (`Sema_checkAssignment(Sema *, QualType to, Expr *from, AssignContext ctx, ...)`) for initializers, assignments and arguments, with the three carets and the argument's note; the errors (struct, floating, pointer mismatches), the default errors (int↔pointer, incompatible function pointers), the warnings `-pedantic-errors` promotes (incompatible object pointers, discarded qualifiers incl. nested, pointer sign).
- **Default-on conversion warnings** (the facts' section 14: literal, constant, const-int-to-float, bit-field incl. single-bit, enum, pointer-to-bool conversion, `-Winitializer-overrides` comes with Task 4): emitted at evaluated operands only; the `-Wconversion` family that is off stays off.
- **Unevaluated operands and unselected branches**: every type constraint checked; which value-based warnings are emitted is measured per diagnostic and per context, not a blanket rule — `sizeof`/`__typeof__`/`_Alignof` suppress the conversion, array-bounds, shift and division warnings, but an unselected `_Generic` association and the unchosen operand of `__builtin_choose_expr` still get `division by zero is undefined` and `shift count >= width of type` while the constant-conversion warning (`(c = 300)`) is not emitted there (measured with Clang 18 on all four targets); side effects `-Wunevaluated-expression` (measure the text). Correct the facts' summary of unevaluated operands accordingly, and keep apart whether a diagnostic is emitted and whether constant evaluation visits the branch.
- **Typo correction** with Clang's measured rules (the facts' "Typo correction"): identifiers (a typo of at least 3 characters, edit distance at most (len+2)/3, the candidate length filter `abs(typo_length - candidate_length) * 3 <= typo_length` (`int abc; int a[sizeof(abcde)];` suggests nothing: a row), a unique best match, keywords as candidates, the second error when the correction is `int`), members and designators (the stricter rule), the `did you mean` text and its note; none for `__builtin_offsetof`.

**Rows:** the facts' sections 1-8 and 14 that need no brace-enclosed initializer or compound literal (those in Task 4) as FileCheck tests with Clang's texts, in the three modes where they differ, pinned `--target=` where targets differ (AArch64's unsigned `char`, `wchar_t`); a system header row (every warning, default-error ones included, dropped).

- [ ] **Step 1:** Write the rows; see them fail.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `Sema: Operator constraints, assignment conversions and typo correction`.

### Task 3: Constant expressions in every category: addresses, arithmetic constants, GNU folding

**Files:**
- Modify: `src/ConstValue.h`, `src/ConstValue.c` (or a new `src/ConstAddress.c`), `src/SemaConst.c` (split if it passes ~1000 lines); `tests/unit/test_const_address.c`; FileCheck tests `tests/filecheck/const-address*.check.c`, `const-gnu-fold*.check.c`

**Interfaces:**
- `CONST_VALUE_ADDRESS`: a base (a `Decl` with static storage, a function, a string literal, a compound-literal object — an explicit base kind with a stable identity per occurrence, its storage duration and owner defined here, used by Task 4 — or none for a null or integer-valued pointer) plus a byte offset and the pointer type; operations: `&` of an lvalue (member and subscript paths add their offsets through part 3's layout), pointer ± integer, pointer − pointer of the same base, comparisons where Clang folds them, casts between pointers and to integers of pointer size (`(long)&g + 1` stays an address plus offset), and the failures Clang reports (a narrowing address cast, `(long)&g * 2`, an address in an integer constant expression).
- **Static initializers** (`Sema_checkStaticInitializer`): Clang's `isConstantInitializer` rules as the facts quote them, `initializer element is not a compile-time constant` with the caret on the culprit (the operator of a binary expression, the member name of `s.a`, the start of a cast), and what Clang accepts beyond C11 6.6 (const objects, scalar and record compound literals, `"abc"[1]`, `&g - &g`, `0 && g`).
- **Arithmetic constant expressions** (floating values in static initializers, part 4's folding), **GNU folding with pointers** (`(unsigned long)&((T *)0)->m` in array bounds: the default-on folded-VLA warning at file scope, `-pedantic` elsewhere, the "conversion not allowed" note only when the culprit is a pointer-to-integer cast), **`__builtin_offsetof`** of type `size_t`, an integer constant expression when its index expressions are (any constant index, negative or past the end, as Clang), otherwise not: `int f(int i, int a[__builtin_offsetof(struct S, a[i])]);` is valid, `int i; enum { E = __builtin_offsetof(struct S, a[i]) };` is `expression is not an integer constant expression` on all four targets (rows: constant, non-constant, negative, out-of-range indices), `sizeof(f())`, `__builtin_constant_p`, `__builtin_types_compatible_p`, `__builtin_strlen("x")` as constants.

**Rows:** the facts' sections 12 and 13 that use scalar initializers (the braced ones and compound literals in Task 4) with Clang's texts and carets; unit rows on the address operations (offsets through members of anonymous members, bit-fields refused, arrays of records); the offsetof idiom on the four targets with `_Static_assert` against `__builtin_offsetof`.

- [ ] **Step 1:** Write the rows; see them fail.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `ConstValue, Sema: Address constants, static initializers and GNU folding`.

### Task 4: Initializers

**Files:**
- Create: `src/SemaInit.c` (and `src/ParseInit.c` if the parser part is large), `src/Init.h` (the typed initializer tree); `tests/unit/test_sema_init.c`; FileCheck tests `tests/filecheck/init-*.check.c`
- Modify: `src/ParseExternal.c` (the initializer skip goes), `src/SemaDecl.c` (definitions with initializers), `src/Decl.h` (the initializer), the part 5 rows that expected "not yet supported" for initializers (name them)

**Interfaces:**
- **The typed initializer tree** (`Init`): for each object, its initialized subobjects in layout order (designators resolved, braces elided), each leaf an `Expr` converted by Task 2's assignment conversion, holes zero-initialized implicitly; for a string literal into a character array, the literal and the copied length; **a whole-aggregate expression** initializing a subobject (`.s = t`) as its own node, with **partial overrides** after it kept as updates (`struct R { struct S s; } r = {.s = t, .s.a = 3};` is valid with Clang's `initializer partially overrides prior initialization of this subobject`); **a GNU range** shares one expression evaluated once across its elements (`{[0 ... 2] = f()}` calls `f` once in GCC and Clang: the tree must say so, not copy three independent leaves). The form part 7's dump and a code generator read; structural unit rows prove these survive normalization.
- **Scalar** (`int x = 1.5;` with the conversion warnings), **brace-enclosed scalar** (and too many braces: Clang's warning), **`{}`** (C23 extension warning), **arrays** (size from the initializer; excess elements warning; a string literal into `char`, `signed char`, `unsigned char`, wide and UTF arrays per target, exact fit without the NUL silent, too long warned; braces around a string), **structures and unions** (positional, designated `.m`/`[i]`, nested designators, GNU ranges `[a ... b]`, the old-style `m:` designator warning, overriding initializers `-Winitializer-overrides` incl. unions, brace elision with `-Wmissing-braces` if Clang has it on by default (measure), a flexible array member initialized (GNU extension), a union's first member), **static storage** (Task 3's check), `extern int x = 1;` (Clang's warning), an initializer on a typedef or a function (errors), a tentative definition then a definition with an initializer, and the part 5 recovery rows deferred to here (catalog 7.16 `int a = 1 int b = 2;`, 7.21 the designator, and any other listed in `decl-recovery.check.c`).
- **Compound literals** (their node, parsed here): the type name and the initializer through the same code (an incomplete array type completed by it: `(int[]){1,2}` has two elements); each occurrence an object with Task 3's compound-literal identity; at file scope static storage, a non-constant initializer as Clang reports it; their address as an address constant (`int *p = &(int){3}; int *q = (int[]){1, 2};`, rows with subobject offsets).
- **The remaining rows of the facts** that need braced initializers or compound literals (sections 2-8, 12-14), moved here from Tasks 1-3.

**Rows:** the facts' sections 9-11 with Clang's texts; unit rows on the tree (brace elision across nested aggregates, designators moving back, overrides, ranges, strings), a large initializer (10000 elements, a long designator chain) with a linear timing in the report.

- [ ] **Step 1:** Write the rows; see them fail.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `Parser, Sema: Initializers`.

### Task 5: Prototype bounds that name parameters

**Files:**
- Modify: `src/ParseDecl.c`, `src/SemaType.c`, `src/SemaDecl.c`, `src/Scope.c` (if needed); FileCheck tests `tests/filecheck/decl-prototype-bounds.check.c`, `expr-typeof.check.c`

**Interfaces:**
- **Prototype bounds** (C11 6.7.6.2, 6.7.6.3): `int g(int n, int a[n])` — the bound refers to the parameter in the prototype scope (a VLA of unspecified size in the function type, `[*]`-equivalent for compatibility; the parameter adjusted to a pointer), `__pmatch[restrict __nmatch]` (glibc's `regex.h`), the constraint diagnostics (a bound naming a later parameter, a non-integer bound) with Clang's texts; the written bound kept on the parameter's declaration (part 5's Task 2 left room).
- Expression `__typeof__` came with Task 1; here only its interaction with prototype bounds (`__typeof__` of a parameter in a later bound) and of a VLA expression.

**Rows:** the facts' section 15 with Clang's texts; `regex.h`'s declaration as a row.

- [ ] **Step 1:** Write the rows; see them fail.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `Parser, Sema: Prototype bounds naming parameters`.

### Task 6: Apple Blocks in declarators, `_Float16`

**Files:**
- Modify: `src/Type.h`, `src/Type.c`, `src/TypePrint.c`, `src/TypeCompat.c`, `src/RecordLayout.c` (if layout needs it), `src/Target.h`/`Target.c` (binary16 format, which targets enable Blocks), `src/ConstValue*.c`, `src/ConstFloat.c`, `src/ConstFloatHost.c`, `src/ParseHostFloat.c` (`f16` literals), `src/TokenStream.h`/`TokenStream.c` (the floating-type tables and the literal suffix: `f16`/`F16`), `src/SemaExpr.c` (a literal's type from its suffix), `src/TypeArith.c`, `src/ParseDecl.c`, `src/SemaType.c`, `src/c-kw.def` (`_Float16`); unit tests beside the modules; FileCheck tests `tests/filecheck/decl-blocks.check.c`, `decl-float16.check.c`; `utils/measure-consteval.py` (a `_Float16` case type and its format), `tests/unit/ConstCases.c` (the reader), `tests/measure/test_measure_consteval.py` and its fake compiler; `tests/consteval/cases.txt` (measured `_Float16` cases, additions only, regenerated with the script); the design `doc/superpowers/specs/2026-12-19-parser-declarations-design.md` (record both rulings: its non-goals excluded Blocks on the disproved assumption that the SDK guards them, and its "Constant evaluation" allowed floating computation only where the host has the exact format — binary16 through binary32 with one rounding is exact and is the accepted exception)

**Interfaces:**
- **Block pointers** (the facts' A): a type kind for a block pointer to a function type (pointer-sized and pointer-aligned on every target), printed `void (^)(int)`, declarators `R (^name)(params)` with `const`/`volatile` after `^` (`restrict` an error: Clang's text), in typedefs, parameters, members and abstract declarators; compatibility and conversions as the facts' table says (to and from any `void *` silent; two block pointers compatible when their function types are; to or from a function pointer, another pointer, or a non-null integer an error with Clang's text); accepted on `arm64-apple-macos` and `x86_64-apple-macos` only, on Linux Clang's `blocks support disabled ...` error; `__BLOCKS__` and `__block` not defined (the ruling); a block literal `^{...}` in an expression reported once as not supported.
- **`_Float16`** (the facts' B): a type (2/2, binary16 `TargetFloatFormat`) on all four targets, `_Complex _Float16` (4/2); ranked below `float` in the usual arithmetic conversions (with an integer the result is `_Float16`; default argument promotions leave it alone); constant folding through binary32 with one rounding to binary16 for `+ - * /` (exact; part 4's measured cases gain `_Float16` cases), conversions into `_Float16` rounded once from the source value (never through binary32: `(_Float16)(1.0 + 0x1p-11 + 0x1p-40)` is `0x3C01`), literals with the `f16`/`F16` suffix (hexadecimal exact; decimal exact by checking against the binary16 midpoint in `Int128`, or unknown if not computable — the SDK has none), printing `_Float16`; no `-pedantic` warning (Clang has none); `__FLT16_*` macros not added (nothing in the SDK or glibc tests them).

**Rows:** a token-to-expression type assertion (`_Static_assert(_Generic(1.0f16, _Float16: 1, default: 0), "");` on the four targets, not merely an initialized object, which a conversion could hide); the facts' block conversion table and diagnostics on the four targets; the SDK's block typedefs (`ESClient.h`, `AppleEXR.h` shapes) as rows; `_Float16` layout, conversions, folding (halfway cases), literals, `math.h`'s declarations as rows; measured `_Float16` constant cases in `tests/consteval` passing on every target the host folds.

- [ ] **Step 1:** Write the rows; see them fail.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `Type, Parser, Sema: Block pointers and _Float16` (two commits if cleaner).

### Task 7: The corpus, the benchmarks, the documentation

**Files:**
- Modify: `CLAUDE.md` (the new modules and the facts), tests as needed for what the corpus finds

**Interfaces:**
- **The Linux corpus** measured as part 5's Task 8 did (buckets (a)-(e) per target, x86-64 and AArch64): every header Clang 18 accepts must now be in (c) (no diagnostic); anything else is a bug to fix here with a row, or a reasoned deviation in the report. The promised headers all in (c) (`regex.h` was the last in (d)).
- **The macOS SDK** through the Mac channel (the controller runs the round): the expected result is that every header Apple clang accepts is in (c).
- **Benchmarks**: `-fsyntax-only` on `/tmp/ppbench` as part 5 measured (the script copy that times failing runs: `/tmp/t8/scripts/measure-modes.sh`), instructions and RSS against part 5's numbers and Clang's.
- `CLAUDE.md`: the opening paragraph (initializers are supported now), the Layout's `src/` paragraph for the new files, in the file's dense style.

**Rows:** whatever the corpus finds (each with a minimal reproduction and Clang's output).

- [ ] **Step 1:** Run the corpus; fix what it finds with rows.
- [ ] **Step 2:** Run `ctest`, the FileCheck tests, the native sweeps (unchanged counts), the clang build; the benchmarks.
- [ ] **Step 3:** Commit — `doc, tests: The corpus parses; benchmarks` (or the fixes' own messages).
