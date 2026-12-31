# What Clang's AST dump shows of function bodies (facts for the tree comparison)

Clang 18.1.3 (`clang`) = "18"; LLVM 23.1.4 = "23". Inputs: `inputs/NN-*.c` (cited as `NN`). Probes: `clang/probes/*`.
Dumps: `clang/dump/NAME.{18,23}.{json,txt,flat}`, made by `clang/bin/redump.sh` with
`-std=c11 -w -fsyntax-only -Xclang -ast-dump[=json]`. All 23 inputs compile without an error on x86-64 Linux with
both; `-std=gnu11` gives the same trees (checked with 18). `flat` = one line per node, ids as ordinals
(`clang/bin/flat.py`); `clang/bin/norm.sh` removes the spelling differences 18/23. `clang/kinds{18,23}.txt`: each kind with
its JSON fields and count (`?` = not always there). Source of the dumpers: `clang/src18`, `clang/src23`.

## 1. JSON or text

| What | JSON | text | from |
|---|---|---|---|
| kind, type, one level of desugaring, value category, cast kind, opcode | yes, own keys | yes, in one line | all |
| type identity below the outermost sugar | no | no | 12, 19 |
| floating literal | digits that tell the values apart (`0.10000000000000001`) | `%e`, 6 digits: `0.1f` = `0.1`; `1e4000L` prints INF, `1e-4940L` 0 | 02 |
| `case` value | no | no | cs.c |
| other `ConstantExpr` | `value` | child line `value: Int 8` | 14, 17 |
| storage class, tls, `inline`, `previousDecl` | keys | words in the line | 15 |
| bit-field lvalue | no (`isBitfield` only on the FieldDecl) | `lvalue bitfield` | bf.c |
| goto: the label's name | only `targetLabelDeclId` | name and pointer | 01 |
| attribute arguments | section, visibility, tls_model, cleanup_function, message, `aligned` value; not asm label, format, mode, constructor priority, alloc_size | nearly all | 14 |
| `_Alignas` or `aligned` | no | yes | 14 |
| floating-point pragmas | `fpoptions` of a CompoundStmt, only what differs from the default; the implicit `StrictFPAttr` | also on each expression | 21 |
| asm: template, constraints, clobbers, names, `volatile`, labels | **no**: only the operand expressions, outputs then inputs | **no** | 20 |
| `offsetof`: record type and members | **no**: only the index expressions | **no** | 11 |
| `__builtin_types_compatible_p`: its name and types | **no** (23: types as children, not the name) | same | 11 |
| `__builtin_LINE` or `_FILE`... | no | no | 11 |
| prefix of a character literal | no (its type only) | no | 02 |
| `static` and qualifiers in `int a[static n]` | no | no | 10 |

**Size and time**

| Input | JSON | text |
|---|---|---|
| `src/SemaExprConv.c` preprocessed (298 KB; 221 bodies, 12,570 nodes in them) | 23.7 MB, 0.11 s | 2.0 MB, 0.05 s |
| sqlite3.c preprocessed (2.9 MB; 2554 bodies, 462,649 nodes) | 608 MB, 1.95 s (23: 1.38 s); Clang's RSS ~110 MB | 46 MB, 0.78 s |

**Streaming** (`clang/bin/stream.py`, on a pipe). The JSON is indented by 2 a level: a child of the translation unit
starts at the line that is exactly `    {` and ends at `    }` or `    },`. One child at a time to `json.loads`:
sqlite 4.3 s, 184 MB peak; without `loc`/`range` and the indentation 5.0 s, 54 MB (largest function: 37.6 MB → 4 MB).
Ids must be kept over the whole file: a few numbers per declaration, no trees.

| Limit | Fact |
|---|---|
| depth, size | the indentation makes the JSON quadratic: `x+x+...` of 1000 terms 150 MB, 2400 858 MB, 4000 2.4 GB raw (1.3 MB stripped, 4.7 s). Never to a file or to `subprocess` output in memory |
| depth, Python 3.12 | `json.loads` raises RecursionError between 4900 and 5100 nested nodes; `setrecursionlimit` does not move it |
| `x ?: 1` nested in its left operand | the source is dumped again under each OpaqueValueExpr: ×~11 every 2 levels (2: 45 KB, 6: 6.7 MB, 8: 75 MB, 10: 805 MB) |
| `static int a[1000000] = {[999999] = 1}` | 471 MB: one node per hole up to the last designator |

**Filter.** `-ast-dump-filter=X`: X is a substring of the qualified name (a local's is its bare name). Prints
`Dumping name:` and a tree (text), or several JSON values one after the other; does not look for more inside a match. Loses
the declarations the bodies refer to, so of no use for the comparison.
**`-Xclang -ast-dump-decl-types -Xclang -ast-dump-filter=NAME`** prints the type of the named declaration as a tree
(text only; nothing without a filter). The only view of the bounds of a local VLA, of the outermost bound of a parameter
(`DecayedType` → `VariableArrayType`) and of the operand of any declaration's `typeof` (bounds.c, ord.c):

    VariableArrayType 'int[n + 1]' variably_modified
    |-BuiltinType 'int'
    `-BinaryOperator 'int' '+' ...

`-fno-color-diagnostics`: needed only for text on a terminal.

## 2. The kinds of nodes

Every expression: `type {qualType, desugaredQualType?, typeAliasDeclId?}`, `valueCategory`, `inner`. "—": no other field.

| Node | Other fields | Children, in order | Inputs |
|---|---|---|---|
| CompoundStmt | fpoptions? | statements | all |
| DeclStmt | — | declarations, with the records and enumerations declared there, before the variable | 15 |
| NullStmt, BreakStmt, ContinueStmt | — | none | 01 |
| IfStmt | hasElse? | cond, then, else | 01 |
| WhileStmt / DoStmt | — | cond, body / body, cond | 01 |
| ForStmt | — | **always 5**: init, condition variable (always `{}` in C), cond, inc, body; an absent one is `{}` | 01 |
| SwitchStmt | — | cond, body | 01, 17 |
| CaseStmt | isGNURange? | value, (end), statement | 01, 20 |
| DefaultStmt | — | statement | 01 |
| LabelStmt | name, declId | statement (23: attributes too) | 01, 14 |
| GotoStmt | targetLabelDeclId = `declId` of the LabelStmt | none | 01 |
| IndirectGotoStmt | — | operand, converted to `const void *` | 20 |
| ReturnStmt | — | value? | 01 |
| AttributedStmt | — | attributes, statement | 14, 21 |
| GCCAsmStmt | — | outputs, inputs | 20 |
| IntegerLiteral | value: **string**, decimal, unsigned if the type is | none | 02, 22 |
| CharacterLiteral | value: **number**, the 32 bits unsigned (`'\xff'` of a signed `char` = 4294967295) | none | 02 |
| FloatingLiteral | value: string | none | 02 |
| ImaginaryLiteral | — | the literal | 06 |
| StringLiteral | value: spelled again with prefix, quotes, escapes | none | 02 |
| PredefinedExpr | name | StringLiteral | 16 |
| DeclRefExpr | referencedDecl {id, kind, name, type}, nonOdrUseReason? | none | all |
| MemberExpr | name, isArrow, referencedMemberDecl (id only) | base | 19 |
| ArraySubscriptExpr | — | as written (`1[p]`: 1, p) | 03 |
| CallExpr | — | callee, arguments | 18 |
| UnaryOperator | opcode, isPostfix, canOverflow? (only if false) | operand | 03 |
| BinaryOperator | opcode | left, right | 03 |
| CompoundAssignOperator | opcode, computeLHSType, computeResultType | left, **not converted**; right, converted to the type computed in | 03, 06 |
| ConditionalOperator | — | cond, true, false | 03 |
| BinaryConditionalOperator | — | common, OpaqueValueExpr as cond, the same (maybe in casts) as true, false | 20 |
| OpaqueValueExpr | — | its source, **dumped again** (same ids) | 20 |
| ParenExpr | — | operand | 03 |
| ImplicitCastExpr | castKind, isPartOfExplicitCast? | operand | 04 |
| CStyleCastExpr | castKind | operand | 05 |
| UnaryExprOrTypeTraitExpr | name (`sizeof`, `alignof`, `__alignof`), argType? | the expression; or the bounds of a VLA type written there | 11, 10 |
| OffsetOfExpr | — | index expressions | 11 |
| TypeTraitExpr, SourceLocExpr | — | none | 11 |
| GenericSelectionExpr | — | control (converted), its type node, associations: **no `kind`**, `associationKind`, `selected?`, inner = type node (not of `default`), expression | 11, 16 |
| ChooseExpr | — | cond, both operands | 11 |
| ConstantExpr | value? | expression | 14, 17 |
| CompoundLiteralExpr | — | InitListExpr | 09 |
| InitListExpr | field?, **`inner` or `array_filler`** | see 3 | 08 |
| ImplicitValueInitExpr, NoInitExpr | — | none | 08 |
| DesignatedInitUpdateExpr | — | base, InitListExpr | 08 |
| StmtExpr | — | CompoundStmt | 20 |
| AddrLabelExpr | name, labelDeclId | none | 20 |
| VAArgExpr | — | the list | 18 |
| AtomicExpr | name | arguments, **in another order** (see 3) | 07 |
| ShuffleVectorExpr, ConvertVectorExpr | — | operands | 23 |
| ExprWithCleanups; MaterializeTemporaryExpr | —; storageDuration | operand (**23 only**) | 18, 20 |
| RecoveryExpr | — | what was parsed; type `<dependent type>`, lvalue (only after an error) | rec.c |
| FunctionDecl | name, mangledName, storageClass?, inline?, variadic?, isImplicit?, previousDecl?, parentDeclContextId? | ParmVarDecls, **body, then attributes** | 14, 18 |
| VarDecl | name, storageClass?, tls?, init? (`"c"`: has an initializer), previousDecl? | initializer, then attributes | 15 |
| RecordDecl, EnumDecl | name?, tagUsed (records), completeDefinition?, previousDecl? | FieldDecl, IndirectFieldDecl / EnumConstantDecl (its ConstantExpr if written) | 15, 19 |
| FieldDecl | name?, isBitfield?, isImplicit? | width as ConstantExpr | 17 |
| TypedefDecl | name | the type as a tree of type nodes | 10, 12 |
| StaticAssertDecl | — | cond (in an IntegralToBoolean cast to `_Bool`), message (type `NULL TYPE`) | 15 |

Cast kinds, implicit (04, 06, 07): ArrayToPointerDecay, AtomicToNonAtomic, BitCast, BuiltinFnToFnPtr, FloatingCast,
FloatingComplexCast, FloatingComplexToBoolean, FloatingComplexToIntegralComplex, FloatingComplexToReal,
FloatingRealToComplex, FloatingToBoolean, FloatingToIntegral, FunctionToPointerDecay, IntegralCast,
IntegralComplexCast, IntegralComplexToBoolean, IntegralComplexToFloatingComplex, IntegralComplexToReal,
IntegralRealToComplex, IntegralToBoolean, IntegralToFloating, LValueToRValue, NoOp, NonAtomicToAtomic, NullToPointer,
PointerToBoolean, ToVoid, VectorSplat. Explicit only (05): IntegralToPointer, PointerToIntegral, ToUnion.

**Attributes that leave a trace** (14): on declarations all but the ignored; on statements FallThrough, MustTail, NoMerge,
LoopHint. `noinline`/`always_inline` on a statement and, in 18, attributes of a label leave nothing.

## 3. Not shown, or shown oddly

| What | Fact | Smallest input |
|---|---|---|
| operand of `typeof` | the text in `qualType` (`typeof (i + 1)`; with a newline if a statement expression is in it), the result in `desugaredQualType`. Its tree: only under a TypedefDecl, in types of `_Generic`, and with `-ast-dump-decl-types`; not in casts, `sizeof`, compound literals | `typeof(i + 1) x;` |
| bounds of VLAs | text in `qualType`. Tree: under a TypedefDecl, in types of `_Generic`, under `sizeof(int[n])` and `_Alignof(int[n])` written directly (each dimension of the outermost arrays; not through a typedef, `typeof` or pointer) | `int a[n + 1];` |
| outermost bound of a parameter | gone, even as text: `int *` | `void f(int n, int a[n])` |
| VLA types | each written type is its own: a BitCast between two spelled the same | 10 |
| `_Generic` | everything is there, associations not selected too; its type and category are the selected one's | 11 |
| `case` value | `ConstantExpr` **without `value`**; the conversion to the switch's type is an ImplicitCastExpr **over** it. The value must be computed, or left to the subtree | `case A+1:` in cs.c |
| `value` of a ConstantExpr | there for enumerators, bit-field widths, `aligned`, the condition of ChooseExpr | 17 |
| InitListExpr | **semantic form only**: elided braces are there, designators are gone, overridden items too; one child per named member (unnamed bit-fields have none), ImplicitValueInitExpr where nothing was given; a union has `field` and at most one child | `struct{int a,b;} s={.b=1};` |
| arrays with trailing elements not given | the key is `array_filler`, **not `inner`**: first the filler, then the initializers; holes before the last designator are the filler again (same id) | `int a[9]={1,[3]=2};` |
| `[a ... b] = x` | the node of `x` repeated, same id | 08 |
| scalar `{x}`, `{{x}}` | one InitListExpr of the scalar type | 08 |
| string into an array | StringLiteral prvalue **of the array's type** (`char[10]`), its text not padded; braces and parentheses around it stay | `char s[10]="abc";` |
| `.p = e, .p.x = 1` | DesignatedInitUpdateExpr(e, InitListExpr with NoInitExpr) | 08 |
| ArrayInitLoopExpr, FullExpr | never seen in C (18: no ExprWithCleanups either) | all |
| ParenExpr | always there | 03 |
| nodes shown twice | under OpaqueValueExpr; GNU ranges; the filler. Same id each time (`clang/bin/dups.py`) | 20, 08 |
| typedefs | `desugaredQualType` takes off the outermost sugar only, down to a type that is none; **`T *`, `T[3]`, `int (T)` have none**, so the canonical type under a pointer is not in the dump. `typeAliasDeclId`: the outermost typedef | 12, 19 |
| unnamed records | `struct (unnamed struct at F:L:C)`, desugared `struct (unnamed at F:L:C)`; F and L are the presumed ones (p.i: `zz/k.h:700:2`), so both sides must read the same text | 19, p.i |
| members through unnamed members | an implicit MemberExpr per level, `name` `""` | 19 |
| tags declared in an expression | the RecordDecl is **nowhere**; `referencedMemberDecl` then is an unknown id | `sizeof(struct Q{int z;})` in ord.c |
| `referencedDecl` | the most recent declaration in sight: a local `extern`, a later redeclaration. `previousDecl` leads back; shadowed names have their own ids | ord.c |
| forward ids | the implicit FunctionDecl of a builtin is a top-level node near the function that uses it, before **or after** it | 18, 21 |
| builtins | callee: type `<builtin fn type>`, cast BuiltinFnToFnPtr. `malloc` and others: an implicit declaration first, the header's has `previousDecl`; implicit attributes | 18 |
| type-checked atomics | AtomicExpr in the order **ptr, order, val1, order of failure, val2, weak** | at.c |
| compound assignment | no cast on the left operand: the conversion is only in `computeLHSType` | `c += 1.0` |
| K&R function | FunctionDecl has the promoted prototype (`int (int, double)`), a use of it `int ()`; ParmVarDecls their declared types (`float`) | 13 |
| `main() {}` | `int ()` | 13 |
| `__extension__` | gone | 20 |
| a function's designator | prvalue in C; a string literal lvalue; an enumeration constant prvalue | 03 |
| member of a struct prvalue | 18: MemberExpr prvalue, no LValueToRValue | `g().x` |

AtomicExpr (at.c: `C`/`A` object, `V`, `R`, `W` pointers, 5 and 2 orders, 1 value, 0 weak; the same in 18 and 23):

| Builtin | as written | in the dump |
|---|---|---|
| `__c11_atomic_init`, all loads but the next | p, (order) | the same |
| `__atomic_load` | p, ret, order | p, order, ret |
| stores, `exchange`(`_n`), all fetch-and-op | p, val, order | p, order, val |
| `__atomic_exchange` | p, val, ret, order | p, order, val, ret |
| `__c11_..._compare_exchange_*` | p, exp, val, succ, fail | p, succ, exp, fail, val |
| `__atomic_compare_exchange`(`_n`) | p, exp, val, weak, succ, fail | p, succ, exp, fail, val, weak |

## 4. Traps

| Trap | Fact | From |
|---|---|---|
| ids | addresses: differ from run to run (ASLR), equal under `setarch -R`; as ordinals of first appearance the dumps are equal | ord.c, mac.c |
| positions | `file` and `line` only when they differ from the last ones printed, over the **whole** dump: who drops positions cannot restore them. `presumedFile`/`presumedLine` with line markers; `spellingLoc` and `expansionLoc` in macros; none matters for preprocessed text | mac.c, lm.i |
| system headers | bodies in `# 1 "x.h" 1 3 4` are dumped as any other | lm.i |
| macros | expanded; no trace in the tree but the positions | mac.c |
| `-w` | the tree is the same with `-w` and `-Weverything` (04, 11, 13) | |
| errors | a statement with a syntax error, and a whole `switch` with a duplicate `case`, are **silently gone**; a function defined twice is there twice (text: `invalid`). Compare only when Clang's status is 0 | rec.c |
| dropped bodies | none without an error: unused `static`, gnu `extern inline`, after `#pragma clang optimize off` are all there | small.c |
| floating literals | shortest text that is exact enough for the *format*, `+Inf` for overflow: `0.1L` = `0.100000000000000000001` (x87), `0.100000000000000000000000000000000005` (AArch64 Linux), `0.10000000000000001` (arm64 macOS). Parse and round to the format; never compare as text | 02, 22 |
| large integers | strings, up to 128 bits | 22 |
| strings | octal escapes for NUL and all bytes that are not ASCII (`"\000\000a\200\303\251"`); `L"\x12345678" "a"` is split after the hexadecimal escape; wide characters as `\uXXXX`, `\UXXXXXXXX`, below 0x100 octal; UTF-8 of `"é"` as bytes | 02, ord.c |
| attribute order | as written, inherited ones first on a redeclaration (`inherited`) | ord.c |
| marks of Clang's own | `isUsed`, `isReferenced`, `nonOdrUseReason`, `canOverflow`, `isPartOfExplicitCast`, `mangledName`: leave out | |
| stderr | mixes with the dump if joined | |

**Targets** (`--target=` with 18, all inputs, dumps compared without ids). x86-64 macOS = x86-64 Linux but for the implicit
attributes of library functions (`ConstAttr`) and the form of `section` names. The others:

| | x86-64 | AArch64 Linux | arm64 macOS |
|---|---|---|---|
| `__builtin_va_list` | `struct __va_list_tag[1]` | `struct __va_list` | `char *` |
| use of a `va_list` variable | ArrayToPointerDecay to `struct __va_list_tag *` | **the lvalue itself**, no cast | the lvalue itself |
| a parameter `va_list ap` | `struct __va_list_tag *`, used with LValueToRValue | `va_list` | `va_list` |
| prototype of `__builtin_va_start` | `void (struct __va_list_tag *, ...)` | `void (__builtin_va_list &, ...)` | same as AArch64 |
| `wchar_t`, `L'a'` | `int` | `unsigned int` | `int` |
| `'\xff'` | 4294967295 | 255 | 4294967295 |
| `long double` | x87, 80 bits | binary128 | binary64 (`1e4000L` = `+Inf`) |

Not portable in the inputs: 23 (x86-64 Linux only), 20 (registers `rsp`, `eax`: x86 only), 14 (`section` names: not on macOS).

## 5. Recommendation

**Read `-ast-dump=json`**, of the text subc itself preprocessed (`-x cpp-output -std=gnu11 -w`), from a pipe, one top-level
declaration at a time by the lines `    {` / `    }`, leaving out `loc`, `range` and the indentation. The text dump is 13
times smaller but cannot tell `0.1f` from `0.1` and has no keys. What only text has (`bitfield`, FP options of an
expression) follows from the rest. Set a limit on the size of one declaration and on its depth (4900), and report what is
over it; do not skip it in silence.

**Fields to compare**

| Node | Compare |
|---|---|
| each expression | kind, `qualType` normalized, `desugaredQualType` if there, `valueCategory`, number and order of children |
| casts | castKind |
| UnaryOperator, BinaryOperator | opcode; isPostfix |
| CompoundAssignOperator | opcode, computeLHSType, computeResultType |
| IntegerLiteral, CharacterLiteral | value as a number |
| FloatingLiteral | value, parsed and rounded to the target's format (exact rationals: Python has no x87 or binary128) |
| StringLiteral | value, decoded to code units; type |
| DeclRefExpr | the declaration: kind, name, ordinal of the *first* declaration of its `previousDecl` chain |
| MemberExpr | name, isArrow, position of the member in its record if the id is known |
| GotoStmt, AddrLabelExpr | the label, through `declId` |
| ConstantExpr | value if there |
| UnaryExprOrTypeTraitExpr | name, argType |
| InitListExpr | children, filler, `field` by name |
| AtomicExpr | name; children put back in source order |
| CaseStmt, IfStmt, ForStmt | isGNURange; hasElse; which children are `{}` |
| VarDecl | name, type, storageClass, tls, init |
| CompoundStmt | fpoptions |

**Normalize on Clang's side**

1. ids → ordinals; chains of `previousDecl` → their first declaration. Resolve only at the end of the file (forward ids).
2. Do not go below OpaqueValueExpr (or the size explodes), nor below PredefinedExpr.
3. `array_filler` → (filler, items); `{}` → an absent child.
4. `_Generic` associations: a kind of their own; drop type nodes (`*Type`), or compare their `type` only.
5. AtomicExpr: the table above.
6. Top-level implicit declarations and implicit or inherited attributes: drop.
7. Newlines in `qualType` → a space; unnamed records → `(unnamed at F:L:C)`.
8. The marks of Clang's own (section 4): drop.

**Never covered by this comparison; test otherwise:** asm but its operands, `offsetof` members, the types of
`__builtin_types_compatible_p`, `case` values (computed), bounds of VLAs and operands of `typeof` but as text
(`-ast-dump-decl-types` with a filter shows the tree: right for a few fixed tests, one process per name).

**18 → 23, as rules**

| # | Difference | Rule | Input |
|---|---|---|---|
| 1 | `sizeof`, `_Alignof`, `offsetof`: `__size_t` (desugared `unsigned long`); pointer difference `__ptrdiff_t` (`long`) | replace the names | 11, small.c |
| 2 | unnamed records: one spelling, `struct f()::(unnamed at ...)`, and `(anonymous at ...)` for members | keep keyword and position | 08, 15, 19 |
| 3 | `typedef struct {} R`: 18 `R`, 23 `R` desugared `struct R` | ignore the desugared type of such an `R` | 19 |
| 4 | type nodes: no ElaboratedType, `isTagOwned` | no type nodes compared | 10, 11 |
| 5 | member of a struct prvalue: ExprWithCleanups, LValueToRValue, MemberExpr **xvalue**, MaterializeTemporaryExpr | in 23 drop the two wrappers, xvalue → prvalue, and the LValueToRValue | 18, 20 |
| 6 | complex with an integer operand: 18 converts to the real type, then FloatingRealToComplex; 23 leaves the real one | accept either in `+ - * / == !=` | 06 |
| 7 | an enumeration with a constant outside of `int`: 23 gives **every** constant the wide type, with a cast over the ConstantExpr | leave out such enumerations on a newer Clang | 02 |
| 8 | `__atomic_test_and_set`, `__atomic_clear`: CallExpr → AtomicExpr | by name | 07 |
| 9 | TypeTraitExpr has its types as children; ConstantExpr around some constant arguments of builtins (`__builtin_assume_aligned`, shuffles) | drop both | 10, 11, 23 |
| 10 | attributes on labels are children of the LabelStmt; `{}` for an absent attribute argument; text: `external-linkage` | drop | 14 |
| 11 | `__builtin_classify_type(i)`: 23 converts the argument (LValueToRValue) | by name | 11 |
| 12 | parameters of implicit declarations of library functions have `_Nonnull` | not compared (implicit) | 11, 18 |

After rules 1-4 there is no difference in 01, 03, 04, 05, 09, 13, 16, 17, 21, 22. The Mac's Clang is neither of the two: run
the inputs there first and see which rules it needs.
