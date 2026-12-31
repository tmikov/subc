# subc's side of a tree comparison with Clang 18.1.3 (`d15055a`)

Paths are in `src/` unless said otherwise. "Measured" = by the throwaway dumper and comparer (section 7);
"read" = from the code only.

## 0. In short

- A dumper was quick, so the comparison was run: **all 20,497 function bodies that Clang sees in `src/*.c` (145 files,
  headers included), 1.05 million nodes, 8.5 s with 5 processes. subc's tree has the same nodes in the same order**,
  but for redundant implicit casts (26,333), and `AtomicExpr` (2), which subc has as a call.
- What differs is the casts, some types, the value category of a few nodes, and spellings.
- 26,319 of those casts (`CAST_TO_VOID` over `void` 26,154, doubled `CAST_INTEGRAL` 106, `CAST_NULL_TO_POINTER` over a pointer
  59) are gone after a change of two places in `SemaConvert.c` (`dumper/casts.patch`); all 120 ctest tests of subc pass with
  it (RelWithDebInfo, x86-64 Linux). The other 14 are `__builtin_va_start`.
- One conversion is **missing** in subc's tree: that of the first operand of `a ?: b` to the type of the result.

## 1. Inventory

### Expressions (`Expr.h`: kinds 44-108, operators 111-195, casts 197-261, node 356-485; sizes `Expr.c:14`)

Every node: `kind, category, flags, type, range, loc`. Same = same children in the same order, measured.

| subc (`EXPR_`) :line | fields | Clang | not one to one |
|---|---|---|---|
| INT_LITERAL 46, CHAR_LITERAL 50 | value, encoding | IntegerLiteral, CharacterLiteral | – |
| FLOAT_LITERAL 48 | `ConstValue *` | FloatingLiteral | text of the value: compare as a number |
| ENUM_CONST 52 | decl, value | DeclRefExpr to EnumConstantDecl | type `unsigned` against `int` if the enum has a value over INT_MAX (on purpose, `SemaEnum.c:5`) |
| PAREN 54 | sub | ParenExpr | same |
| UNARY 56 | op, operand | UnaryOperator | `*` of a `void *` is an lvalue, prvalue in Clang (`SemaExprRef.c:903`; subscripts are right, `:514`) |
| BINARY 58 | op, lhs, rhs | BinaryOperator | same |
| CONDITIONAL 60 | cond, lhs (NULL: `a ?: b`), rhs | ConditionalOperator, BinaryConditionalOperator | Clang repeats the first operand in two OpaqueValueExprs, the second under the **conversion to the type of the result**; subc has no node for that conversion (known, `Expr.h:445`; made at `SemaExprCond.c:260`): `d = i ?: 2.0` is a `double` over an `int` operand (measured, `chk.c`). Whoever generates code must derive it. **My comparer's rule skips this place**, so the runs do not count it |
| CAST 62 | castKind, operand, writtenType | CStyleCastExpr | `(_Atomic(int))x`: Clang keeps the atomic type |
| IMPLICIT_CAST 64 | castKind, operand | ImplicitCastExpr | see "casts" below |
| SIZEOF 66, ALIGNOF 68 | spelling, isType, argType, argExpr, declAlign | UnaryExprOrTypeTraitExpr | for a VLA **type name** Clang has the bound as a child; subc only in the type (`ArrayType_sizeExpr()`, `Type.h:1068`) |
| DECL_REF 70 | decl | DeclRefExpr | Clang's functions are prvalues (`VALUE_FUNCTION`: one rule); `<builtin fn type>` for `__builtin_*` |
| OVERLOAD_REF 75 | decl | UnresolvedLookupExpr | only in trees with an error |
| STRING_LITERAL 77 | data, length, encoding | StringLiteral | same as an expression; as an initializer see Init |
| SUBSCRIPT 79 | lhs, rhs, swapped | ArraySubscriptExpr | same, `1[p]` too |
| CALL 81 | callee, args | CallExpr | `__c11_atomic_*`, `__atomic_*`: AtomicExpr, no callee, operands in an order of its own (table in `compare_trees.py`); `__builtin_LINE` etc.: SourceLocExpr |
| MEMBER 83 | base, record, memberIndex, arrow, implicit | MemberExpr | same: the steps through anonymous members are nodes in both |
| ASSIGN 85 | op, lhs, rhs, **one** computeType | BinaryOperator `=`, CompoundAssignOperator | Clang has ComputeLHSTy and ComputeResultTy; no case found where they differ from the one |
| GENERIC 87 | control, controlType, assocs, selected | GenericSelectionExpr | all associations are in both; the control is **not converted** in subc (LValueToRValue, decay, AtomicToNonAtomic missing) |
| CHOOSE 89 | cond, lhs, rhs, chooseLhs | ChooseExpr | both have all three; Clang's dump does not say which |
| OFFSETOF 91 | type, comps | OffsetOfExpr | Clang shows only the index expressions: no type, no members |
| TYPES_COMPATIBLE 93 | a, b, value | TypeTraitExpr | Clang does not show the types |
| VA_ARG 95 | list | VAArgExpr | – |
| PREDEFINED 98 | kind, string | PredefinedExpr > StringLiteral | same |
| TRANSPARENT_UNION 102 | operand, memberIndex | CompoundLiteralExpr > InitListExpr | one node for two |
| COMPOUND_LITERAL 104 | writtenType, syntax, init, object | CompoundLiteralExpr | as a GNU array initializer Clang makes it a prvalue |
| RECOVERY 107 | subs | RecoveryExpr | only with an error |

**Casts.** The 30 kinds have Clang's names (`CastKind_name()`, `Expr.c`): no cast of the runs had another kind than Clang's
where both have one. Different numbers of casts, all in `Sema_implicitCast()` (`SemaConvert.c:67`, `keepsSameType()` `:52`):

| only in subc | where | Clang |
|---|---|---|
| ToVoid `void`→`void` | each `?:` of type `void`, so each `assert()` | `ImpCastExprToType()` makes none between equal types |
| NullToPointer `void *`→`void *` | `NULL` as argument, operand of `?:`, `=`, `return`, initializer | the same |
| IntegralCast twice, `unsigned char`→`int`→`unsigned` | usual arithmetic conversions, arguments | merges two implicit casts of one kind |
| LValueToRValue | second argument of `__builtin_va_start` | left an lvalue (dz `01a2bb49-43d5`) |
| FloatingCast `float`→`double` | argument of `__builtin_isnan` and the other classifications (table `SemaBuiltin.c:86`) | left `float`; no issue found |

### Statements (`Stmt.h:34-66`, node 68-190)

| subc (`STMT_`) | fields | Clang | not one to one |
|---|---|---|---|
| NULL, COMPOUND, EXPR, IF, SWITCH, WHILE, DO, BREAK, CONTINUE, RETURN, LABEL, GOTO | as expected | the same; EXPR is no node in Clang | `else` absent: no child in Clang, NULL in subc |
| FOR | init, cond, step, body | ForStmt | Clang has an empty place for a condition variable after init |
| CASE | value (converted), last, body, constant, target, next | CaseStmt > ConstantExpr | drop ConstantExpr; the folded value is `constant` |
| DEFAULT | the same member | DefaultStmt | – |
| DECL | decls | DeclStmt | same |
| ATTRIBUTED | attrs, callsBefore, body | AttributedStmt with attribute nodes | Clang also has one for `#pragma` loop hints, subc none |

Not there yet: GCCAsmStmt, IndirectGotoStmt, AddrLabelExpr, StmtExpr, `case` ranges.

### Initializers (`Init.h:148-178`, node from 246)

| subc (`INIT_`) | Clang | not one to one |
|---|---|---|
| EXPR 148 | the expression | – |
| STRING 150: literal, length | StringLiteral | Clang gives the literal the type of the array and makes it a prvalue; subc keeps `char[3]`, lvalue (`{"ab"}`: braces kept by Clang, not by subc) |
| LIST 163: dense slots or sparse runs, NULL = hole | InitListExpr | hole = ImplicitValueInitExpr, or NoInitExpr with `keepHoles`; holes at the end = array_filler; a range is one node in subc, one per element in Clang; union: `unionMember`; designators are gone in both; **type of nested lists is `const T` in subc, `T` in Clang** (the lists made at `SemaInitList.c:201` get the member's type as it is) |
| UPDATE 168: base, updater, `elided` | DesignatedInitUpdateExpr | `elided`: Clang keeps the later list alone (on purpose in subc: C11 6.7.9p19); `list.overridden` (union): no update in subc |
| ATOMIC 178 | an error in Clang | no reference |

Read through `Init_entryCount()`, `Init_entry()`, `Init_slot()`. A shared node (`Init_isShared()`) is dumped at each place.

### Declarations in blocks (`Decl.h:36-52`)

| what | subc | Clang |
|---|---|---|
| object, static, `extern`, `register` | DECL_VAR, `u.var.init` 369 | VarDecl; block `extern` alike |
| typedef, tag, label, `_Static_assert` | DECL_TYPEDEF, _TAG (`children` 439), _LABEL, _STATIC_ASSERT (`cond` 453) | the same; the condition is **not converted** to `_Bool` in subc |
| VLA bound | in the type | in the type (text), no child of the VarDecl |
| `typeof` operand | in the type (sugar) | text of the type only, in both dumps |
| K&R parameters | type as declared; `Decl_hasIdentifierList()` 590 | the same (`float b` stays `float`, function type `int (int, double)` in both) |
| attributes | on the Decl (`attrs`, `cleanup` 207, `asmLabel` 182) | nodes (AlignedAttr, UnusedAttr, …), one per attribute, inherited ones too |

## 2. Not in the tree, or only by derivation

| Clang shows | what it takes | issue |
|---|---|---|
| fewer casts | the patch | `01a29be4-9a5d`: what it describes (`ip = (void *)0`, `1 ? v : cp`) **does not differ any more**; close it or write these into it |
| type and category of a string as initializer | rule from `Init::type`, or a node | – |
| unqualified nested list type | unqualify when the list is made, or a rule | – |
| conversions of the `_Generic` control and of `_Static_assert` | rule; a node needs a second field | – |
| `*` of `void *` is a prvalue | one line, as for `[]` | `01a29be4-9a46` (`vp[0]` is done, `*vp` is not) |
| declared type of library functions after Clang's merge with its builtin (`unsigned long (const char *)`, `restrict` dropped) | rule: compare canonically, or Clang's merge | near `01a29116-0860` |
| type of special builtins, `va_list &` | rule by name | `01a29be4-96e8`, `-972c` |
| AtomicExpr order | table by number of operands | – |
| conversion of the first operand of `a ?: b` (OpaqueValueExpr) | a cast kind and type in the node, or an opaque node; the script must compare it | none found; documented at `Expr.h:445` |
| `__real__`, `__imag__`, asm, StmtExpr, labels as values, ranges, vectors, `__float128`, `\e`, `__builtin_LINE` | new nodes: later parts | `01a29be4-9880`, `01a29c51-026c` |
| `noreturn` in function types | rule for the text | `01a29be4-96d1` |
| `*const[79]`, parentheses as written | rule | `01a2b65c-712d` |
| K&R prototype with the typedef of the result | on purpose | `01a2ba72-584a` |
| attribute nodes | dump `Decl::attrs` by name; not the merged ones | – |
| `used`, `parent`, places of `else`, `while`, `)` | leave out | `01a2bc3b-6249` |

Clang shows less than subc knows: members of offsetof, types of `types_compatible_p`, the arm of ChooseExpr, the target
of a `goto` (an id only), folded values except in ConstantExpr. An error of subc there is **not found** by this comparison.
Bodies are given back right after the observer (`01a2bc3b-60a8`); this matters to code generation, not to a dump.

## 3. Walks

All without recursion, each with a stack of its own. Issue `01a2bc3b-5ee1` asks for one enumeration.

| where | visits | own order or choice |
|---|---|---|
| `ExprPrint.c:364` `printNode()`, `:586` `pushList()` | all, with texts between the children | as written |
| `SemaConst.c:71` `childCount()`, `:131` `childAt()`, `:876` `evaluateTree()` | evaluated children by index | right operand first at times; chosen arm only |
| `SemaExprConv.c:866` `analyze()`, `:793` `analyzeInit()`, `:194` `Sema_checkArrayAccess()` | Expr and Init | Clang's order, a context per child |
| `SemaExprWarn.c:552` `hasSideEffects()`, `:519` | Expr and Init | stops early |
| `SemaInit.c:113` `Sema_exprHasSideEffects()`, `:194` `Sema_initHasSideEffects()` | the same question again | stops early |
| `SemaConstCheck.c:387` `Sema_checkIntOverflow()` | operands, arguments, Init | Clang's |
| `SemaConstStatic.c:293` `checkInit()`, `:433`, `:487`; `SemaConstInit.c:99` | Init | leaves |
| `Init.c:379` `Init_release()`, `:417` `Init_copy()`; `InitDump.c:323` `pushChildren()` | Init | runs as one |
| `Stmt.c:65` `partAt()`, `:117` `hasBadExpr()`, `:188-233` `StmtWalk` | the statements in a Stmt; its expressions only for the error mark | source |
| one level, no walk: `SemaExpr.c:518` `Sema_finishExpr()` | flags from the direct children | – |
| a chain: `SemaExprRef.c:797`, `SemaInitUnion.c:34`, `SemaConstStatic.c:53`, `SemaExpr.c:174`, `SemaStaticAssert.c:93` | one child | need no enumeration |
| recursion, bounded by the depth of braces: `SemaInitList.c`; the syntax lists: `SemaRecovery.c:254` | InitList | – |

What one enumeration must give: every child in source order, NULL places included; the **role** of each, so that a client
leaves out what it does not want; no `default:`; crossing Stmt → Expr → Init → Expr, later Expr → Stmt (statement
expressions); entering and leaving; skipping a subtree; no recursion; runs of a sparse list as one entry with first and last.

```c
/// What a child is to its parent.
typedef enum TreeRole {
  TREE_OPERAND, TREE_CONDITION, TREE_CALLEE, TREE_ARGUMENT, TREE_BODY, TREE_ELSE, TREE_STEP,
  TREE_UNEVALUATED,   // sizeof, _Generic's control
  TREE_NOT_CHOSEN,    // _Generic, __builtin_choose_expr
  TREE_INDEX,         // offsetof
  TREE_ELEMENT, TREE_BASE, TREE_UPDATER,
} TreeRole;
/// A reference to a node of any sort: STMT, EXPR, INIT, DECL.
typedef struct TreeRef { TreeSort sort; TreeRole role; const void *node; uint64_t first, last; } TreeRef;

size_t Expr_childCount(const Expr *e);
TreeRef Expr_childAt(const Expr *e, size_t i);
size_t Init_childCount(const Init *init);              // entries, not elements
TreeRef Init_childAt(const Init *init, size_t i);
size_t Stmt_childCount(const Stmt *s);                 // statements, expressions and declarations
TreeRef Stmt_childAt(const Stmt *s, size_t i);

void TreeWalk_init(TreeWalk *w, TreeRef root);         // the frames as StmtWalk has them
bool TreeWalk_next(TreeWalk *w, TreeRef *ref, bool *entering);
void TreeWalk_skip(TreeWalk *w);
void TreeWalk_done(TreeWalk *w);
```

Can move to it: the two side-effect searches (one of them can go), `Sema_checkIntOverflow()`, `hasBadExpr()`,
`pushChildren()`, `StmtWalk`. Only `childAt()` can: `SemaConst.c` and `analyze()` keep their own order and stack, over
the shared enumeration. ExprPrint should stay as it is (text between the children); a unit test can hold it to the
enumeration. Bounds in types (`sizeof(int[n])`, VLA declarations, casts) are children of the type, not of the node: a
walk that needs them (reachability of a statement expression in a bound) must ask the type; proposed as a function of its
own, not as a child.

## 4. The existing dump (`-Xsubc-dump-decls`)

- `appendExpr()` `StmtDump.c:27`: one line per whole expression: text as written, its type, the implicit conversions
  **around the whole**. Left out: conversions, types and categories of all inner nodes, compute types, which declaration
  a name is. Of the casts too many it shows only those at the root of an expression.
- `Dump_appendDecl()` `DeclDump.c:215`, `StmtDump_print()` `StmtDump.c:211`, `InitDump.c:400` `writeNode()` (numbers
  shared lists, `as in #K`).
- Cost, `SemaConst.c` preprocessed (230 kB): parse alone 0.01 s; with the dump 0.01 s, 535 kB; my tree dump 0.03 s,
  1.3 MB; Clang's text 0.05 s, 1.8 MB, its JSON 0.14 s, 22 MB. One run each.
- 22 of 543 FileCheck tests use it; also `tests/own_sources.py`, `tests/unit/test_decl_dump.c`, `BodyReader.c`,
  `test_sema_switch.c`.
- **Proposal: another module** (`TreeDump`). The present format is for people and holds 22 tests; a comparison needs one
  line per node, no numbering, both forms of each type. Shared: the enumeration and the type printing.
- Bodies: only in the observer (`Parser_setBodyObserver()`, `Parser.h:224`; called at `ParseBody.c:313`), then
  `Sema_releaseBody()` `ParseBody.c:315` and the reset of the arena `ParseExternal.c:326,355`. One observer slot: two
  outputs at once need a chain or an error.
- File scope: initializers live as long as the compilation and can be dumped at the end (`Scope_fileDeclCount()`,
  `Scope_fileDecl()`, `Scope.h:151,157`); my dumper does, and the objects were compared too. Each declaration is
  there with its own type (`int[]`, then `int[3]`), as in Clang: match by name and order.

## 5. Types

| Clang's dump needs | subc |
|---|---|
| `qualType` (as written) | `QualType_print()` `Type.h:1303`, `TypePrint.c:365` |
| `desugaredQualType`: sugar off the outside, kept inside (`T *` stays `T *`) | **missing**; `QualType_printCanonical()` `:1338` takes all off. Can be made from `TypedefType_underlying()` `:1147` and `TypeofType_underlying()` `:1152`; the dumper has it in 20 lines |
| canonical, "aka" | `QualType_printCanonical()`, `QualType_printQuoted()` `:1347` |

| case | difference |
|---|---|
| unnamed records and enums | `union (unnamed union at f:1:25)` against `union Anon::(anonymous at f:1:25)`: rule; the place is the same |
| typedef for an unnamed record | desugared: Clang prints the typedef's name; canonical printing in subc does too (dumper: special case) |
| atomics | same, but a parameter of an atomic function pointer: `_Atomic(int (*)(_Atomic(int *)))` in subc, `(int *)` in Clang |
| VLA | same text (`int[n + 1]`) |
| qualified typedef of an array | desugared: Clang `volatile I[2]`; my dumper lost the qualifier (`I[2]`), as `QualType_withQuals()` on an array does not reach its elements. The fault is the dumper's: the real printer must push them in |
| function types with attributes | `__attribute__((noreturn))` missing in subc |
| `typeof` of a statement expression, vectors | not supported yet |

## 6. Clients

**Option**, as `-Xsubc-layout-asserts`: field `DriverOptions.h:90`; default `DriverOptions.c:92`; `strcmp` `:218` with the comment that
it is not in the help; `subc.c:97` → `printText(&sema, LayoutAssert_print)`; observer as at `subc.c:86`. Tests: FileCheck
(`layout-asserts*.check.c`, 9 files), scripts in ctest with fake compilers (`tests/CMakeLists.txt`), `tests/unit/` for a module.
No unit test of `DriverOptions` names these options; `driver-options.check.c` tests the command line. Documented in CLAUDE.md
(Commands, Layout) and in the header of the module.

**Scripts** (`utils/`):

| need | there |
|---|---|
| time, memory, killing of process groups | `reference_compilers.py:115` `Runner`, `:110` `limit_child()` |
| many files at once | `:201` `run_tasks()` |
| which Clang, version, target | `:220` `Compiler`, `:267` `probe()`, `:257` `version_of()`, `:250` `target_of()` |
| same text for both | subc `-E`, then `-x cpp-output -std=gnu11 -w` (its REFERENCE_OPTIONS), as the sweep does |
| unique places | `sweep_inventory.py:90` `renumbered()`: each line its own number |
| Clang's JSON tree | `sweep_parse.py:391` runs it, `sweep_inventory.py` reads declarations of it |
| subc's status and sanitizers | `subc_status.py:27,35,50` |
| files | `tests/own_sources.py` (the list, and "read to the end") |
| recorded differences with a total | the lists of the sweep (`--rejected`, `--differing`) |

New: reader of a function's JSON, reader of subc's lines, the walk over both, the rules. My comparer: 219 lines.

**JSON or text of Clang**: JSON. It has value category, cast kind, both types, ids of declarations, `array_filler`, `selected`.
It lacks `bitfield` (the text has it). 12 times the size, 0.14 s for a file.

## 7. The sample and the run

### Ten functions (`sample.c`; `sample.clang`, `sample.subc` are the two dumps)

| function | contents | differences |
|---|---|---|
| f1 | `(t + c) * 2`, typedef, promotion | none |
| f2 | `c += d; c <<= 1` | none (Clang's two compute types are equal) |
| f3 | anonymous union, bit-field | spelling of the unnamed union |
| f4 | `i ? A : i ?: B` | the two OpaqueValueExprs |
| f5 | VLA, designators | none; array_filler against a hole |
| f6 | `switch`, `case` in `case`, `for (;c;)` | ConstantExpr (rule), empty place in ForStmt |
| f7 | `k ? v() : (void)0; p = (void *)0; *p` | 2 ToVoid and 1 NullToPointer too many; `*p` an lvalue in subc |
| f8 | `_Generic`, offsetof, `sizeof(int[i])` | control not converted; bound not a child |
| f9 | K&R, block `extern`, `_Atomic +=` | none |
| f10 | static `const char t[4] = "ab"`, compound literal, `__func__` | the literal: `char[3]` lvalue against `const char[4]` prvalue |

Side by side, f7 (Clang | subc):

```
ConditionalOperator 'void'                         | ConditionalOperator void prvalue
  ImplicitCastExpr 'int' <LValueToRValue>          |   ImplicitCastExpr int LValueToRValue
    DeclRefExpr 'int' lvalue ParmVar 'k'           |     DeclRefExpr int lvalue k
                                                   |   ImplicitCastExpr void ToVoid            <- too many
  CallExpr 'void'                                  |     CallExpr void
    ImplicitCastExpr <FunctionToPointerDecay>      |       ImplicitCastExpr FunctionToPointerDecay
      DeclRefExpr 'void (void)' Function 'v'       |         DeclRefExpr void (void) v
                                                   |   ImplicitCastExpr void ToVoid            <- too many
  CStyleCastExpr 'void' <ToVoid>                   |     CStyleCastExpr void ToVoid
    IntegerLiteral 'int' 0                         |       IntegerLiteral int 0
BinaryOperator 'void *' '='                        | BinaryOperator void * =
  DeclRefExpr 'void *' lvalue ParmVar 'p'          |   DeclRefExpr void * lvalue p
                                                   |   ImplicitCastExpr void * NullToPointer   <- too many
  CStyleCastExpr 'void *' <NullToPointer>          |     CStyleCastExpr void * NullToPointer
    IntegerLiteral 'int' 0                         |       IntegerLiteral int 0
UnaryOperator 'void' prefix '*' (prvalue)          | UnaryOperator void lvalue *               <- category
  ImplicitCastExpr 'void *' <LValueToRValue>       |   ImplicitCastExpr void * LValueToRValue
    DeclRefExpr 'void *' lvalue ParmVar 'p'        |     DeclRefExpr void * lvalue p
```

### Runs

| input | files | functions | nodes |
|---|---|---|---|
| `src/*.c` (no templates) | 145 | 20,497 | 1,054,440 |
| `tests/unit/*.c` | 114 | 15,314 | 1,205,166 |
| FileCheck inputs valid for both | 122 of 543 | 159 | 112,277 |
| `/usr/include` headers | 4,727, 279 skipped | 1,125 | 56,081 |
| small old probes in `/tmp` | 8,554, 5,357 skipped | 2,170 | 51,651 |
| `inputs/` (the other agent's 23 files, with errors) | 23 | 171 | 10,068 |

Each function Clang has with a body was found in subc's output. Functions in headers count once per file that includes them.

### `src/*.c`: differences by kind

| count | files | difference | what to do |
|---|---|---|---|
| 26,154 | 144 | ToVoid too many | patch: 0 left |
| 106 | 83 | IntegralCast doubled | patch: 0 left |
| 59 | – | NullToPointer too many (21 argument, 20 `?:`, 13 `=`, 4 `return`, 1 object) | patch: 0 left |
| 14 | 4 | LValueToRValue, `__builtin_va_start` | fix (`01a2bb49-43d5`) |
| 1,638 | 12 | `const` on the type of nested InitListExpr | fix or rule |
| 24 | 10 | type and category of a string as initializer | rule |
| 622 references, 164 calls, 3 operators | 141 | declared types of library builtins (`size_t` / `unsigned long`) | rule |
| 2 | 1 | AtomicExpr | rule |
| 65,435 | 144 | text: `noreturn` | rule |
| 6,716 | 104 | text: unnamed tags | rule |
| 314 | 26 | text: `*const [` | rule |
| 2,035 | 78 | ConstantExpr dropped | rule |
| 42 | 3 | attribute nodes (41 StrictFPAttr) | left out |

### Kinds that only the other inputs have

| difference | count | input |
|---|---|---|
| `restrict` dropped in the library builtins (`printf`-like), with the `size_t` ones | 15,758 references | tests/unit |
| enumeration constants `unsigned int`, `int` in Clang | at most 31 references | headers |
| compound literal as an array initializer: prvalue in Clang | 22 | FileCheck |
| bound under `sizeof` of a type name | 12 | FileCheck |
| conversion of the `_Generic` control | 9 there, 20 in `inputs/` | both |
| DesignatedInitUpdateExpr against a list | 2 | FileCheck |
| `*` on `void *` | 5 in `/tmp`, 3 in `inputs/` | both |
| loop hint AttributedStmt | 2 | `/tmp` |
| classification builtins with `float` | 1 | `inputs/` |
| not supported yet: StmtExpr, asm, computed goto, `__label__`, ranges, `__auto_type`, vectors, `__float128`, `__real__`, imaginary literals, `\e` | – | `inputs/` |

`_Atomic(int *) p; p += 1;` is an error in Clang and accepted by subc (no tree to compare).

### How far to trust it

- The comparer was tested by changing 28 fields of subc's output: the differences rose by exactly 28. That tests the
  fields, not the rules: a rule can hide a real difference of its own sort.
- **Not compared**: the conversion in `a ?: b` (above); places; bit-field marks; folded values of `case`; targets of `goto`; what is in a tag or typedef declared in
  a block; attributes; members of `offsetof`; types of `types_compatible_p`; the arm of ChooseExpr; expressions in the
  bounds of types, but by their text.
- `src/*.c` is one style of C, without floating, complex, atomic or VLA code to speak of. The small inputs found every other
  kind above, with far fewer nodes.
- The four targets were run on three samples only (`targets.txt`): new there, `va_list` builtins on AArch64 and arm64 macOS (`01a29be4-96e8`).
- With an error in the body, the rest of the comparison is noise: the script needs inputs valid for both.

### Files (`~/work/subc-scratch/bodies3/subc/`)

`dumper/TreeDump.c,.h` (544 lines, recursive, throwaway), `dumper/compare_trees.py`, `dumper/casts.patch`; `build.1c8cwR/` (the
patched copy, `out/src/subc`), `o/bin/subc` (dumper without the cast patch); results `own.txt` (before), `own2.txt` (after
the patch), `unit.txt`, `fc.txt`, `hdr.txt`, `rows.txt`, `inputs.txt`, `targets.txt`, `ctest.txt`.

    python3 dumper/compare_trees.py o/bin/subc WORKDIR [--cpp OPT]... FILE...     # WHERE=3 VALID_ONLY=1 TARGET=... MUTATE=n

## 8. What to build first

1. The casts (patch above), the conversion in `a ?: b`, `*` on `void *`, `const` of nested lists, `va_start`, classification builtins: small, and
   they take away every difference of `src/*.c` that is not a rule.
2. The enumeration of children of Expr, Init and Stmt (`01a2bc3b-5ee1`), with roles.
3. `TreeDump` over it behind a hidden option, with the "outer sugar off" printer.
4. The script on Clang's JSON: named rules, each counted, totals recorded; `src/*.c` and the valid FileCheck inputs in it.
