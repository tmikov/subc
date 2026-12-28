# The comparison of the trees with Clang's — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A script compares, node by node, subc's tree of every function body and every declaration at file scope with Clang's; subc's own sources and a set of inputs with every kind of node are equal to Clang's, but for differences that are meant, each a rule with its reason.

**Architecture:** subc writes its trees with a hidden option, one line per node, with Clang's names for the kinds (`TreeDump`, over one enumeration of the children of a node, `Tree`). A Python script reads those lines and Clang's `-ast-dump=json` of the same preprocessed text, one declaration at a time, brings both to one form and walks them together. Where subc's tree differs from Clang's for no reason, subc changes first.

**Tech Stack:** C11 as the project builds it; Python 3.8 or later; Clang 18 (the reference on Linux), LLVM 23 (stands for a newer Clang there), Apple clang 21 on the Mac.

**Spec:** `doc/superpowers/specs/2026-12-26-parser-bodies-design.md` ("the design"), section "The comparison with Clang" and part 3 of its build order. **Facts:** `doc/superpowers/research/2026-12-28-trees-clang.md` ("Clang facts 5": what the dumps show, and what they do not) and `doc/superpowers/research/2026-12-28-trees-code.md` ("code facts 1": subc's nodes beside Clang's, the trial comparison and its results). They are not repeated here. Where they and this plan differ, the design decides, then this plan.

**Decided before planning** (rulings):
- **Clang's JSON is read,** from a pipe, a top-level declaration at a time (Clang facts 1, "Streaming"). The text dump writes `0.1f` and `0.1` alike.
- **Every declaration of file scope is compared,** not only bodies: typedef names, functions with their parameters, objects, structures, unions and enumerations with their members. So each declaration is met before what refers to it is judged (a reference is right if it leads to the *same* declaration, not to one that looks the same), and types are the same all the way down: Clang's JSON has no canonical type under a pointer (Clang facts 3, "typedefs"), but if two types are written alike and every typedef name in them is declared alike, their canonical types are equal. A written type with a typedef name that has several declarations in the file (one hides another) is counted and named in the report; `typeAliasDeclId` settles the outermost name.
- **Clang's status must be 0,** and subc's too: after an error Clang drops statements without a word (Clang facts 4). An input that either refuses is a failure, unless its line in the list of the inputs says so.
- **subc changes** for: redundant implicit casts, `*` of a `void *`, the type of nested initializer lists, the second argument of `__builtin_va_start`, the arguments of the classification builtins, the conversions of the control of `_Generic` and of the condition of `_Static_assert`, and the conversion of the first operand of `a ?: b`, which no node has today. No diagnostic changes by any of them.
- **Rules of the script,** meant differences: `AtomicExpr` (a call in subc); the type and the category of a string that initializes an array (they are the initializer's in subc); the declared type of a library function that Clang merges with its builtin; `noreturn` in the text of a function type; the spelling of unnamed tags; `*const [`; `ConstantExpr`, `OpaqueValueExpr` and `PredefinedExpr` as wrappers; an enumeration constant of an enumeration with a value over `INT_MAX` (`SemaEnum.c`); the elided braces over an initialized whole (C11 6.7.9p19, the design's build order); `(_Atomic(T))x`; a K&R function whose result is a typedef (dz 01a2ba72-584a). Nothing else is a rule unless this plan or a ruling in the ledger names it.
- **What Clang's dump does not show** (Clang facts 5, "Never covered") is counted by the script in each run and named in its report: the operands of `typeof` and the bounds that are only text (in the types of objects, casts, pointers), the members of `offsetof`, the types of `__builtin_types_compatible_p`, the values of `case` constants (their expressions are compared).
- **The totals** are recorded, per target and compiler version. For the inputs, which include no header of the host, exactly: how many inputs, functions, declarations and nodes, and the uses of each rule. For subc's own sources the functions and nodes that are in files under `src/` (told by Clang's places and by subc's lines, which must agree), those of the host's headers apart and not judged: they fail if they are more than 5 percent under the recorded numbers, so that ordinary work on the sources does not touch the list. On top of it every body and declaration Clang has must be in subc's output, whatever the numbers.
- **The system headers** come with the finish line (part 6), generated functions with the parts that need them. The script's parts are made to be used by both.
- `-Xsubc-dump-decls` stays as it is: 22 tests and people read it.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, the `xmalloc` family or an arena, no host `__int128`, host floating arithmetic only in `ConstFloatHost.c`.
- `c99core`: no mutable global state, no process-wide state.
- `-Wall -Wextra -Werror`: zero warnings with gcc and clang, in Debug and Release. A `switch` over the kinds of nodes in the new enumeration has no `default:`.
- **No diagnostic changes,** no value of a constant, no layout. Existing tests: an expectation changes only where a tree or its dump becomes Clang's; the report lists each with Clang's output beside it.
- **No recursion** in C over a tree: 200,000 nested nodes of each kind that can nest without brackets take no more machine stack. The scripts take the nesting of Clang's JSON up to 4,900 levels and report what is deeper as a failure, by name.
- Python: 3.8 or later, nothing but the standard library; processes run through `Runner` of `utils/reference_compilers.py` (time and memory limits); no whole dump of Clang in memory or in a file.
- `external/` is not modified; generated files are never edited by hand. `CLAUDE.md` is not edited: the patch for it goes in the report.
- Prefer files under about 1000 lines.
- **Memory and time of runs by hand:** `timeout 60 prlimit --core=0 --as=4000000000 ...` (no `--as` with a sanitizer build), for mutants and FileCheck runs too. Nothing is left running.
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

**The trial.** `~/work/subc-scratch/bodies3/subc/dumper/` has a throwaway dumper (`TreeDump.c`) and comparer (`compare_trees.py`; code facts 7 has their use and results). They show what works; their code is not the model: the dumper recurses, the comparer reads whole dumps and hides `a ?: b`. Until Task 5 is done they measure what Tasks 1 and 2 change.

**No regression of the diagnostics:** `python3 -B ~/work/subc-scratch/bodies2/compare.py cmake-build-debug/src/subc --save FILE` before and `--base FILE` after a change in sema; `python3 /tmp/bodies-cmp/compare.py SUBC` has 0 crashes and 0 REGRESSED.

## Review Focus

- **A rule that hides a real difference:** each rule applies to one kind of node in one kind of place, and the nearest difference it is not about still fails.
- **A comparison that did not happen:** a body missing, a file without output, Clang's output cut off, a declaration over a limit, two functions of one name: a failure, never a silent pass.
- **A host without the reference,** with another version of Clang, or with a Clang that says it is another: the tests are skipped with a reason, not failed and not passed.
- **Text that the line format must carry:** NUL, tab, newline and bytes over 0x7f in strings and in the text of a type (a statement in a `typeof`), names with `$` or universal characters.
- **Input that is large:** `int a[1000000] = {[999999] = 1}`, a sum of 2,000 terms, `?:` nested: a limit that is named, in bounded memory and time.

---

### Task 1: Conversions and types as in Clang

**Files:**
- Modify: `src/SemaConvert.c` (`Sema_implicitCast()`, `keepsSameType()`), `src/SemaExprRef.c` (unary `*`), `src/SemaInitList.c` (the lists made for subobjects), `src/SemaBuiltin.c` (the classification builtins; `__builtin_va_start`), the code of `_Generic` (control) and `src/SemaStaticAssert.c`
- Test: `tests/unit/test_sema_expr_convert.c` or the unit test that has the function's neighbours, FileCheck tests with `-Xsubc-dump-decls` where the dump shows it

**What changes** (code facts 1, "Casts", and 2):

| input | tree now | tree after, as Clang's |
|---|---|---|
| `k ? v() : (void)0` | each arm under ToVoid | no conversion |
| `p = (void *)0` with `void *p` | NullToPointer over the cast | the cast alone |
| `unsigned + unsigned char` | IntegralCast over IntegralCast | one, to `unsigned` |
| `*vp`, `void *vp` | lvalue | prvalue; `&*vp` still has the type `void *` and is accepted as today |
| `const struct S a[2] = {{1}, {2}}` | inner lists `const struct S` | inner lists `struct S` |
| `__builtin_va_start(l, n)` | `n` under LValueToRValue | `n`, an lvalue |
| `__builtin_isnan(f)`, `float f` | FloatingCast to `double` | `f` as `float`; its value as a constant does not change |
| `_Generic(a, int *: 1)`, `int a[2]` | control not converted | converted (decay, lvalue to value), and not evaluated |
| `_Static_assert(1, "")` | condition `int` | under IntegralToBoolean, to `_Bool` |

- [ ] **Step 1:** Failing tests: for each row a unit test on the tree itself (kinds of nodes, conversion, type, category), beside the tests of the function that makes the node.
- [ ] **Step 2:** The changes. Two conversions of one kind become one as in Clang's `ImpCastExprToType()`: `sub->kind == EXPR_IMPLICIT_CAST` of the same `castKind`; of the exceptions in `keepsSameType()` that make a conversion between equal types, only `CAST_NULL_TO_POINTER` and `CAST_TO_VOID` go; `CAST_LVALUE_TO_RVALUE`, the decays, `BuiltinFnToFnPtr` and the one to a union stay (`void f(int x) { x; }` has LValueToRValue from `int` to `int` in Clang, and a test for it).
- [ ] **Step 3:** The evaluator and the warnings see one conversion where there were two: the tests of `-Wconversion`-like warnings, `tests/consteval`, and the two comparisons of diagnostics are unchanged.
- [ ] **Step 4:** The trial comparison over `src/*.c`: no line `cast only in subc` is left, and none of `type of InitListExpr`; `*` of `void *` and the builtins on small inputs of your own.
- [ ] **Step 5:** `dz` 01a29be4-9a5d and 01a29be4-9a46 are closed with what was found; 01a2bb49-43d5 stays open (its diagnostics) with a line that the argument is no longer converted.
- [ ] **Step 6: Commit:** `Sema: Implicit conversions are those of Clang's tree`

### Task 2: The value of `a ?: b`

**Files:** `src/Expr.{h,c}`, `src/SemaExprCond.c`, each file with a `switch` over the kinds or a test of `conditional.lhs` for NULL (`grep -n "conditional" src/*.c`); tests beside them.

**Interfaces — produces:**

```c
  /// The value of another expression, computed once and used here again: the second operand of GNU
  /// `a ?: b` (Clang's OpaqueValueExpr). Its type is that of the value.
  EXPR_OPAQUE_VALUE,

    /// EXPR_OPAQUE_VALUE.
    struct {
      /// The expression whose value it is: the condition of the EXPR_CONDITIONAL it is in. It is
      /// not a child: who walks the tree has met it already.
      struct Expr *source;
    } opaque;
```

`conditional.lhs` is never NULL any more; `conditional.omitted` (`bool`) says that the second operand is not written. For `d = i ?: 2.0` it is ImplicitCast(IntegralToFloating) over EXPR_OPAQUE_VALUE whose source is `cond`.

**What it means to each client:**

| client | what it does at the node |
|---|---|
| the evaluator (`SemaConst.c`: values, CheckICE(), static initializers, lvalues) | takes the result that the frame of its EXPR_CONDITIONAL has for `cond`; that frame is on the stack, as nothing but the conditional leads to the node. When the arm is evaluated **by itself** (a check made while the conditional is built, a conversion warning that asks for the value), there is no such frame: then the source is evaluated in its place, once. Never both, so that `((a ?: b) ?: c) ?: ...` of 10,000 levels stays linear |
| the conversion warnings (`SemaExprConv.c:877`) | as today: the source is visited once as the condition and, as today, with the conversion of the arm as its context; what is given is unchanged |
| side effects, uses, `Sema_checkIntOverflow()`, array bounds, the walk of Task 3, the memory given back | a leaf: the source is met under `cond` |
| the printer, the dump of declarations | the conditional writes `a ?: b`; a node printed by itself is its source's text |
| the flags of errors and constancy | those of the source |

- [ ] **Step 1:** Failing unit tests: the tree of `i ?: 2.0`, `p ?: 0`, a structure as both operands, an atomic condition, `a ?: b ?: c`, `(a ?: b) ?: c`; the value of each as a constant and whether it is an integer constant expression; `f() ?: g()` and `i++ ?: 1` (one use, one side effect, each warning once, as before); an overflow in the condition reported once; 10,000 levels on each side in linear time; the text in a diagnostic and in the dump of declarations (`i ?: 2.0`, unchanged).
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Both comparisons of diagnostics unchanged.
- [ ] **Step 4: Commit:** `Sema: The second operand of a ?: b has its conversions in the tree`

### Task 3: One enumeration of the children

**Files:**
- Create: `src/Tree.h`, `src/Tree.c`, `tests/unit/test_tree.c` (registered in the three places of CLAUDE.md)
- Modify: the walks that move to it (below), `src/CMakeLists.txt`

**Interfaces — produces:**

```c
/// What sort of node a TreeRef refers to.
typedef enum TreeSort { TREE_STMT, TREE_EXPR, TREE_INIT, TREE_DECL } TreeSort;

/// What a child is to its parent, for those who leave some out.
typedef enum TreeRole {
  TREE_PART,          ///< Any child with no role of its own below.
  TREE_UNEVALUATED,   ///< Never evaluated: the operand of `sizeof` that is not of variable length,
                      ///< of `_Alignof`, the control of `_Generic`.
  TREE_NOT_CHOSEN,    ///< The parts of `_Generic` and `__builtin_choose_expr` that are not chosen.
} TreeRole;

/// A child of a node, or a node to start from. A child that is not there (`for (;;)`, a hole of an
/// initializer) is there with a NULL node, so that the index of a child says which one it is.
typedef struct TreeRef {
  TreeSort sort;
  TreeRole role;
  const void *node;
  /// The elements an entry of an initializer list is for, the first and the last one.
  uint64_t first, last;
} TreeRef;

/// \return how many children the node has.
size_t Tree_childCount(TreeRef parent);
/// \return child \p i. The order is that of the source, but for the entries of an initializer
///   list, which come in the order of the elements and members they initialize.
TreeRef Tree_childAt(TreeRef parent, size_t i);

/// Where a TreeWalk is.
typedef struct TreeStep {
  TreeRef ref;
  /// The level, 0 for the root, and which child of its parent it is.
  unsigned depth;
  size_t index;
  /// Whether the walk is about to go into the node or has just left its last child. A node without
  /// children is entered and left; a child that is not there is only entered.
  bool entering;
} TreeStep;

void TreeWalk_init(TreeWalk *w, TreeRef root);
bool TreeWalk_next(TreeWalk *w, TreeStep *step);
/// Leave out the children of the node entered last; it is still left.
void TreeWalk_skip(TreeWalk *w);
/// \return the node \p up levels above that of the last step (1 is its parent).
TreeRef TreeWalk_ancestor(const TreeWalk *w, unsigned up);
void TreeWalk_done(TreeWalk *w);

/// The bounds of the arrays of variable length in a type as it is written, from the outermost,
/// through arrays, pointers and the results of functions. A typedef name or a `typeof` ends it:
/// what is in it is evaluated where that is written.
/// \param type The type; receives what is left of it after the bound found.
/// \return the next one, NULL if there is none.
const Expr *Tree_nextBound(QualType *type);
```

Children of a declaration: of a function its parameters, then its body; of an object its initializer; of `_Static_assert` its condition; of a structure or union its members, in the order of the source (unnamed bit-fields too); of an enumeration its enumerators. Bounds are no children: who wants them asks `Tree_nextBound()` with the type that is written there.

- [ ] **Step 1:** Failing tests: for each kind of Expr, Stmt and Init a small source and the list of its children as `(role, text)`; that `ExprPrint` writes the children of an expression in the order of the enumeration, for every kind; a walk of depth 200,000 for unary, binary, member, `else if`, nested initializers, in a thread or process with a small stack (as the present tests of depth do it).
- [ ] **Step 2:** Implement; a whole walk is linear: `Tree_childAt()` takes constant time, also for the arguments of a call and the statements of a block, but for the first access to a sparse initializer list, which prepares its entries (`Init_entry()`, `Init.h`). A list of statements or members that is linked is walked with a cursor in the frame.
- [ ] **Step 3:** Move to it: the two searches for side effects (`SemaExprWarn.c`, `SemaInit.c`: one function is left), `Sema_checkIntOverflow()`, `hasBadExpr()`, and any other walk of code facts 3 whose own list of children can go **without** a change of order or of what it leaves out. `SemaConst.c`, `SemaExprConv.c` and `ExprPrint.c` keep their own; a comment there names the enumeration.
- [ ] **Step 4:** Diagnostics unchanged (both comparisons), no slower: `-fsyntax-only` over `src/*.c` preprocessed, before and after, in the report.
- [ ] **Step 5:** dz 01a2bc3b-5ee1 closed. **Commit:** `Tree: One enumeration of the children of a node`

### Task 4: The dump of the trees

**Files:**
- Create: `src/TreeDump.h`, `src/TreeDump.c`, `tests/unit/test_tree_dump.c`, `tests/filecheck/tree-dump.check.c`, `tree-dump-init.check.c`, `tree-dump-escapes.check.c`
- Modify: `src/Type.h`, `src/TypePrint.c` (`QualType_printDesugared()`), `src/DriverOptions.{h,c}`, `src/subc.c`, `src/CMakeLists.txt`

**Interfaces — produces:**

```c
/// Append the spelling of a type without its outermost typedefs and `typeof`s, down to a type that
/// is none; what is inside keeps its own (`T *` stays `T *`), as Clang's `desugaredQualType`.
/// Qualifiers of a typedef of an array go to its elements.
void QualType_printDesugared(QualType type, StringBuffer *out);
```

`-Xsubc-dump-trees` (hidden, as `-Xsubc-layout-asserts`): with `-c` and `-fsyntax-only`, to stdout after the parse, nothing after an error. With `-Xsubc-dump-decls` too, both come: the driver's body observer calls each.

**The format,** in the doc-comment of `TreeDump.h`: a line per node, `DEPTH<TAB>KIND<TAB>KEY=VALUE...<TAB>...`; in a value `\`, tab, newline, NUL and any byte that is not printable ASCII are `\xHH`, `\` itself `\\`. KIND is Clang's name of the node; an absent child is `null`. The first line is `trees`, the last one `end<TAB>functions=N<TAB>declarations=N<TAB>nodes=N`, so that a cut-off output is seen. Depth 0 are all declarations of file scope in the order of the source (`Scope_fileDecl()`), each redeclaration too, with the key `file`, the presumed name of the file they are in.

**When it is written:** as the dump of declarations does it (`BodyDump`, `src/subc.c`): the observer turns each body into its lines while it is there and keeps the text by function; after the parse, and only if there was no error, all declarations are written in their order, a function definition with the text kept for it. With both options the dump of the declarations comes first, whole, then `trees`...`end`. The keys:

| node | keys |
|---|---|
| every expression | `type`, `desugared` if it differs, `category` (`lvalue`, `prvalue`; a function designator `prvalue`) |
| casts | `cast` (Clang's name) |
| operators | `op`; `postfix=1`; compound assignment: `compute`, the one type subc computes in: the script holds **both** `computeLHSType` and `computeResultType` of Clang to it |
| integer, character | `value`, decimal; `prefix` of a character |
| floating | `bits`, the encoding in the target's format, hexadecimal |
| string | `units`, the code units in hexadecimal, separated by spaces, without the NUL that ends it |
| DeclRefExpr | `decl` (a number, one for each entity, whatever its redeclarations), `declkind`, `name`, `decltype` |
| MemberExpr | `name`, `arrow`, `index` (that of the member in its record) |
| PredefinedExpr | `name`; the string is its child |
| UnaryExprOrTypeTraitExpr | `name`, `argtype` if a type is written; its children are then the bounds Clang shows there: of the outermost dimensions, as long as the type is an array written there: one for `sizeof(int[n])`, two for `int[n][m]`, none for `int (*)[n]`, a typedef name or `typeof(int[n])` |
| TypedefDecl | the bounds of its type as children (`Tree_nextBound()`), with Clang's the expressions of the VariableArrayType nodes in its tree of type nodes, but for those under a `typeof` |
| GotoStmt, LabelStmt | `label` (a number), `name` |
| CaseStmt | `constant` |
| `_Generic` associations | KIND `Association`; `type` (none for `default`), `selected` |
| OffsetOfExpr, TypeTraitExpr | `of` / `types`: what is written, the members too |
| ChooseExpr | `chosen` |
| InitListExpr | `type`; a union: `field`; an array: a run of equal elements once, `first`, `last` on the entry |
| declarations | Clang's kind, `name`, `type`, `desugared`, `storage`, `tls`, `decl` (the number references have), `previous=1` for a redeclaration; parameters are children of the function; a tag: a child for each member (`name`, `type`, `width`) or enumerator (`name`, `value`) |
| attributes | KIND `Attr`, `name` as in `attrs.def`; `cleanup`: the function; `aligned`: the value; not those merged from an earlier declaration |

- [ ] **Step 1:** Failing tests: `tree-dump.check.c` has every kind of statement and expression once, with the whole line checked for one of each; `tree-dump-init.check.c` initializers (holes, runs, unions, an update, strings); `tree-dump-escapes.check.c` the characters of the Review Focus; unit tests of `QualType_printDesugared()` (`typedef int I[2]; volatile I`, `T *`, `typeof (x)`, atomic, function) and of a body of 200,000 nested nodes (time linear, small stack).
- [ ] **Step 2:** Implement over `TreeWalk`. Tests for the order: an object before, between and after functions, an error after a function (no output), both options together.
- [ ] **Step 3:** The time over `src/*.c` with and without the option in the report.
- [ ] **Step 4: Commit:** `TreeDump: The trees of bodies and objects, a line for each node`

### Task 5: The script

**Files:**
- Create: `utils/compare-trees.py` (options, files, totals, report), `utils/tree_clang.py` (reads Clang's JSON, brings it to nodes), `utils/tree_compare.py` (reads subc's lines; the walk over both; the rules), `tests/trees/test_compare_trees.py`, `tests/trees/fake_tree_tools.py`
- Modify: `utils/reference_compilers.py` (`Runner.stream()`, below; the version of a Clang and whether it is Apple's), `tests/CMakeLists.txt` (`compare_trees_script`)

**`Runner.stream(cmd, consume, limits)`** runs a process whose output is read as it comes: `run()` puts it in a file and then in memory, which the JSON is too large for. `consume(lines)` gets an iterator of lines of bytes; stderr is drained by a thread and kept up to 1 MB; the deadline, the address space limit and the end of the whole process group are those of `run()`, also when `consume` raises. The limits are applied while reading, before `json.loads`: 2 GB for the whole output, 64 MB for what is kept of one declaration, 4,900 levels, 1 GB raw for one declaration; each one reached is a failure with its name and that of the declaration.

**The reader** keeps of a declaration what is compared, and the presumed file of each declaration of file scope: Clang writes a file only when it is not that of the last place written, so the reader follows the file through **every** place of the output, those it drops too. It counts what is in `--own` by Clang's file, and subc's `file` must be the same. By the indentation, line by line: `loc` and `range` objects and the `inner` of an OpaqueValueExpr are dropped before anything is parsed, so that what nested `?:` repeats is never held. It fails unless the output begins with the translation unit, each declaration is closed where it must be, the translation unit is closed, and nothing comes after it.

**Interfaces — produces:**

```
compare-trees.py --subc SUBC --cc CLANG [--target NAME]... [-I DIR]... [-j N] [--any-version]
                 [--list FILE [--expected FILE | --write-expected FILE]] [-v] [--keep DIR] [FILE...]
```

- Each file is preprocessed by `subc -E` for the target; the same text goes to `subc -fsyntax-only -w -Xsubc-dump-trees` and to Clang with `REFERENCE_OPTIONS` and `-fsyntax-only -Xclang -ast-dump=json`. Without `--target` the target is the one of `CLANG`.
- Status 0 if all are equal, 1 for a difference, 2 for a setup that cannot work, **77** (skipped, with the reason on stdout) if there is no such compiler, it is no Clang or its version is not one of `KNOWN_CLANGS`: 18 and 23 of LLVM. Apple's is added with its rules once they are measured; `--any-version` runs with the rules of the nearest one, to measure them. Nothing to compare (an empty list, no input for the target, a glob without files) is status 2, never 0.
- A difference is reported as `FILE: FUNCTION: PATH: WHAT: Clang's | subc's`, PATH the kinds from the body down; the first of each function, with `-v` all. The last line is `TREES: OK` or `TREES: FAILED`; before it functions, declarations and nodes compared, each rule used with its count, and each thing Clang does not show with its count.
- `--list FILE`: the inputs, a line each: a path relative to the list, then `targets=...`, `clang=...` (versions) where not all apply. `--expected FILE`: lines `TARGET COMPILER inputs=N functions=N declarations=N nodes=N` and `TARGET COMPILER rule NAME N`; anything other than what is recorded fails, a target and compiler without a line too. `--floor FILE` in its place, with `--own DIR`: lines `TARGET COMPILER files=N functions=N nodes=N` of what is in DIR, which may not fall by more than 5 percent. `--write-expected` writes the lines of the targets and the compiler that ran and leaves the others, and only if nothing else failed.

**The nodes of Clang** as Clang facts 5, its table "Fields to compare", brought to subc's form:

| of Clang's | becomes | what is still compared |
|---|---|---|
| ids | numbers of entities and labels | see "Identity" |
| ConstantExpr, 23: ExprWithCleanups, MaterializeTemporaryExpr | its operand | its `value` with subc's, where both have it |
| OpaqueValueExpr | a leaf | its type and category; that its id is that of the conditional's own opaque |
| BinaryConditionalOperator (common, cond, true, false) | common, true, false | the whole of `common` with subc's `cond`; `true` with every conversion in it; Clang's `cond` must be the opaque, or conversions over it, or the failure is "unknown" |
| PredefinedExpr | itself, with its string | name, type, string |
| `array_filler` | the items, then holes | the number of elements, from the type |
| `{}` | `null` | its place |
| associations of `_Generic` | `Association` | the type, `selected`, the expression |
| AtomicExpr | a call: callee by name, operands in the order of the source (Clang facts 3) | name, all operands |
| `qualType` | a newline is a space; unnamed tags `(unnamed at F:L:C)` | keyword and place |
| implicit declarations, implicit and inherited attributes, `isUsed` and the other marks of Clang facts 4 | dropped | - |

A field or a kind of node of Clang's that is in no table is a **failure** ("unknown"), so that nothing is dropped without a word; so is one of subc's.

A number is compared as a number; a floating literal is read as an exact fraction and rounded to the target's format (binary16, 32, 64, x87, 128), to its encoding; a string is decoded to its code units.

**Identity.** Declarations are paired where they are **declared**: the declarations of file scope, parameters, members, enumerators, those in blocks, labels, by their place in the two trees. A pair binds Clang's id (and through `previousDecl` its chain) to subc's `decl`, one to one. A reference is right if its declaration is bound to the one subc names; one to a declaration that comes later (a builtin's implicit one, a `goto` forward) is judged at the end of the file or function. A reference to a declaration that Clang's dump never shows (tags in an expression, Clang facts 3; implicit functions) goes by kind, name and type, and is counted.

**The rules** are a table: name, reason with the design section, issue or source file that decides it, the versions of Clang it is for, the kinds of node and of parent it applies to, the **one field or wrapper** it is about, and a function. Those under "Decided before planning", and of "18 → 23" in the Clang facts, for the versions that need them:

- 1 to 6, 8 to 11 as written there, each on the field it names;
- 7 (an enumeration with a constant outside of `int`) is about the type of the reference and the conversion over the constant's expression: names, values and identities are still compared.

After a rule the rest of the two nodes, and their children, are compared as always.

- [ ] **Step 1:** Failing tests, with a fake Clang and a fake subc that write files kept as text (captured from the real ones for a function with about 40 kinds of node, positions removed): the two are equal; **then each compared field of each node is changed in turn, in Clang's and in subc's, and each change makes the script fail and name the node**; a node taken away, added, exchanged with its neighbour; a function missing on either side, one twice; output cut off on either side; a status that is not 0; a sanitizer's report; a time-out; a change of a literal, a reference and an operator **inside** the first operand of `a ?: b`; a project file and a header by turns, with line markers, where Clang leaves out the file; the bounds of `sizeof(int[n])`, `int (*)[n]`, a typedef and `typeof(int[n])`; each limit; text after the translation unit; an unknown field and an unknown kind; a reference that leads to a shadowed declaration of the same name, kind and type (a parameter and an object of file scope); a typedef that differs only under a pointer; each rule with the difference it is for (passes, counted) and the nearest one it is not for (fails); version unknown, no Clang at all (77); `--expected` with a count more and one less; `--write-expected` after a failure writes nothing.
- [ ] **Step 2:** Implement. `ProcessPoolExecutor` through `run_tasks()`; memory of the reader under 200 MB for `sqlite3.c`-like input (608 MB of JSON; Clang facts 1).
- [ ] **Step 3:** With the real tools over `src/*.c`: the differences in the report, by kind; none that is not a rule may be hidden; what subc must change is Task 6.
- [ ] **Step 4: Commit:** `Utils: compare-trees.py compares subc's trees with Clang's`

### Task 6: The inputs, and subc's own sources

**Files:**
- Create: `tests/trees/inputs/*.c` (from `~/work/subc-scratch/bodies3/inputs/`, comments that describe the code), `tests/trees/inputs.txt`, `tests/trees/expected.txt`, `tests/trees/own.txt`, `tests/trees/test_tree_kinds.py`
- Modify: `tests/CMakeLists.txt`; subc's sources where a tree differs for no reason; `tests/trees/test_compare_trees.py` for each new rule

- [ ] **Step 1:** The inputs: forms subc does not support yet (`asm`, statement expressions, labels as values, ranges of `case`, `__real__`, imaginary constants, vectors) go to files of their own, not in the list, for the GNU part: `inputs/gnu-*.c`, with a line in `inputs.txt` that is a comment and says why. What only one target or version compiles is marked so. The inputs include no header of the host. **Coverage:** a table in `tests/trees/test_tree_kinds.py` has a row for each enumerator of `ExprKind`, `ExprOp`, `CastKind`, `StmtKind` and `InitKind` (read from the headers): the kind and keys by which it shows in the dump over the list, or why it cannot (`EXPR_RECOVERY`, `EXPR_OVERLOAD_REF`: only with an error or without a tree of Clang's). An enumerator without a row fails, and so does a row that nothing in the inputs shows.
- [ ] **Step 2:** The four targets with Clang 18; x86-64 and AArch64 Linux with LLVM 23 (`~/opt/LLVM-23.1.4-Linux-X64/bin/clang-23`). Each difference: subc changes if there is no reason for it, with a unit test; or a rule, **only** with a reason of the kinds the design allows (C11, GCC's on Linux, not shown) and a line in the report under "New rules". `expected.txt` is written by the script.
- [ ] **Step 3:** `src/*.c` (without the templates, as `tests/own_sources.py` lists them): equal, 0 differences. Then by hand, with the numbers in the report: `tests/unit/*.c`; every FileCheck input that both take without an error; differences there are treated as in Step 2.
- [ ] **Step 4:** ctest: `trees_inputs` (the list, on the host's Clang, all targets it can do) and `trees_own_sources` (`src/`), `SKIP_RETURN_CODE 77`; the compiler is the first of `clang-18`, `clang`, `clang-23` that the script knows (`--cc` may be given several times: the first known one runs, 77 if none is), `cc` on macOS; `trees_own_sources` with `--floor tests/trees/own.txt`; `TIMEOUT 600`; their time in the report, `trees_own_sources` under 30 s in Debug.
- [ ] **Step 5:** Mutants of **subc**: 12 changes of your choice in sema, each giving a wrong tree and no diagnostic (another cast kind, a lost conversion, `->` for `.`, operands exchanged, a wrong member, the other arm, a shadowed name, a type without its qualifier...): `trees_inputs` finds each; one that is not found gets an input.
- [ ] **Step 6: Commit:** `Tests: The trees of subc's own sources are Clang's`

---

## After the tasks

- The final review of the whole range, then Codex's; the Mac, twice: first `--any-version` over the inputs with Apple clang 21, whose differences come back; then, with its rules in the table and 21 of Apple in `KNOWN_CLANGS`, ctest and `--write-expected` for its two targets, whose lines come back as a diff.
- `CLAUDE.md`: the option, the script and its tests, the modules `Tree` and `TreeDump`.
- For the parts to come: the header sweep calls `utils/tree_clang.py` and `utils/tree_compare.py` on a text it has already preprocessed.
