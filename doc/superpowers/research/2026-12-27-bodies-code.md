# Function bodies, part 2: what the code has today

Audit of branch `bodies` at 65bda4b for the plan of part 2 of
`doc/superpowers/specs/2026-12-26-parser-bodies-design.md` ("the design"). All paths without a
directory are in `src/`; `File.c:12` is a line of that commit. "Measured" means run with Clang
18.1.3 or with a build of subc, the inputs being in `/tmp/bodies2/code/p`; everything else was read.

1. File scope: every place that assumes it
2. Memory
3. State per declaration, function, block and expression
4. Recursion and the stack
5. Expressions in a body
6. Declarations in blocks, rule by rule; attributes
7. Outputs and the sweep
8. Files, splits, new modules
9. Order of tasks, risks, what the design leaves open

---

## 1. Every place that assumes file scope

### 1.1 The parser

| Where | Today | A block needs |
|---|---|---|
| `Parser.h:154`, `Parser.h:171` | doc: trees live as long as sema's arena; bodies skipped | the new contract: a body lives until it is given back |
| `Parser.c:436` `Parser_skipFunctionBody()` | counts braces, applies `#pragma pack` | goes, or stays for Clang's skips only; the pragmas are applied by the statement parser |
| `ParseExternal.c:34` `mightBeDeclarator()` | Clang's rule for file scope | whether Clang's rule is another in a block is to be measured |
| `ParseExternal.c:77` `expectSemi()` | static, 2 users | shared: every statement ends with it |
| `ParseExternal.c:107` `parseDeclarationAfterDeclarator()` | arena and "evaluated" the same for all objects (112 to 130) | after `Sema_actOnDeclarator()` (112) storage and type are known: here the arena is chosen |
| `ParseExternal.c:173` `parseFunctionDefinition()` | K&R is an error (175 to 180); **the `Decl` of 183 is dropped**; body skipped (185) | keep the `Decl`, open the function, declare the parameters, parse the body |
| `ParseExternal.c:248` `parseDeclaration()` | `DECLARATOR_FILE` (253, 255, 263, 310); definition branch (276); "expected ';' after top level declarator" (319) | a context parameter: no definition branch ("function definition is not allowed here"), "expected ';' at end of declaration" |
| `ParseExternal.c:470` `Parser_parseStaticAssert()` | file scope or members | usable as it is; the statement keeps the `Decl` (see 1.2, `Scope_recordHidden()`) |
| `ParseExternal.c:534` `parseExternalDeclaration()` | "extra ';' outside of a function" (552) | not for blocks: `;` is a null statement |
| `ParseExternal.c:601` | assert, once per external declaration: no undeclared identifier open or waiting | also once per full expression (section 3) |
| `ParseDecl.c:477` `parseIdentifierList()` | the names go on `params_` and are **thrown away** (504); only a flag and a place are kept | K&R: names and places kept in the `DeclChunk` |
| `ParseDecl.c:569` `parseFunctionParams()` | `SCOPE_PROTOTYPE` opened (575) and closed (616) before anyone knows whether a body follows | parameters, and the tags and enumerators declared among them, are declared again in the scope of the body |
| `ParseDecl.c:655, 685, 739, 750, 754, 818` | tests of `DeclaratorContext` | a new `DECLARATOR_BLOCK` (and one for the first clause of `for`) must be looked at in each |
| `ParseAttr.c:335` | "meaningless '%s' on asm outside function" | in a block `asm volatile (...)` is a statement (part 5) |
| `ParsePostfix.c:396`, `586` | statement expression: `Sema_reportStatementExpression()` | in a body "not supported yet" until part 5; "not allowed at file scope" outside |
| `ParsePostfix.c:655` | `Sema_actOnPredefined()` | the current function |

### 1.2 Scopes

| Where | Today | A block needs |
|---|---|---|
| `Scope.h:25-34` | `SCOPE_BLOCK` ("a block, or the parameters of a function definition") and `SCOPE_FUNCTION` exist, unused by the compiler | used as they are |
| `Scope.c:45` push, `Scope.c:56` pop | pop zeroes `Decl::scopeDepth_`, which allows declaring a parameter again (`Scope.h:77-79` foresees it) | nothing |
| `Scope.c:77` `Scope_declare()` | asserts `scopeDepth_ == 0`; always into the innermost scope | **a label found in a nested block belongs to the outer `SCOPE_FUNCTION`**, and `visible_` is one stack (`Scope.h:54`): it cannot be put there. See 9.3 |
| `Scope.c:91` `Scope_recordHidden()` | outside the file scope records nothing | tags of a block, redeclarations, `_Static_assert` and invalid declarations are then in no list: the declaration statement must hold them |
| `Scope.c:111` `Scope_lookupCurrent()` | the innermost scope | right for blocks once parameters are in the body's own scope |
| `IdentTable.h:44` | `ordinary`, `tag`, `label` heads | one more: the latest declaration **with linkage**, closed scopes included (section 6.2) |

### 1.3 Sema

| Where | Today | A block needs |
|---|---|---|
| `SemaRedecl.c:850` `Sema_declare()` | `SCOPE_BLOCK`, `SCOPE_FUNCTION`: `assert(false)` (863 to 871) | the branch that comment describes |
| `SemaRedecl.c:800` `declareAtFileScope()` | `DEF_TENTATIVE` without `extern` (808); own linkage (810) | a sibling `declareInBlock()`: a local object is a definition at once |
| `SemaRedecl.c:65` `ownLinkage()` | internal with `static`, else external | none for a local object without `extern`; functions external |
| `SemaRedecl.c:121` `makeVisible()` | sets `DeclDefs::latest` | **not from a block**: `latest` is what Clang finds at file scope (`Decl.h:117`), read by `ConstAddress.c:473` and `LayoutAssert.c:521` |
| `SemaRedecl.c:129` `Sema_updateOverloadSet()`, `154` `previousDecl()`, `719` `declareOverload()` (724: "Only the file scope is open") | follow `Decl::shadowed` | `shadowed` crosses scopes: the walks must stop at the declaration's own depth |
| `SemaDecl.c:178` `checkVarSpecifiers()` | "illegal storage class on file-scoped variable" (180), `register` (187) | `auto` and `register` allowed; the errors of 6.1 |
| `SemaDecl.c:305` `foldFileScopeType()`, called at 478 | texts "... not allowed at file scope" (328, 333), "function declaration cannot have variably modified type" (310) | texts and rule by storage (6.3) |
| `SemaDecl.c:436` `Sema_actOnDeclarator()` | doc `Sema.h:934`: "with only the file scope open" | storage duration set on the `Decl` |
| `SemaDecl.c:703` `Sema_actOnUninitializedDecl()` | looks at tentative definitions only | "variable has incomplete type", "definition of variable with array type needs an explicit size or an initializer" |
| `SemaDecl.c:753` `Sema_actOnEndOfTranslationUnit()` | walks file declarations (759) | nothing: no tentative definitions in blocks |
| `SemaType.c:727` | `CONST_ARRAY_SIZE_FILE` for every declarator but members | a context for blocks: a variable bound stays, without a fold |
| `SemaInit.c:328-330`, `339` | every compound literal is static, its initializer must be constant | by context (section 5.3) |
| `SemaInit.c:470`, `536`, `537` | redefinition, `Sema_checkStaticInit()` always, `DEF_FULL` | "extern in a block has an initializer" error; the static check by storage |
| `ConstAddress.c:498` `ConstAddress_isGlobal()` | 506: "Every object declared outside a function body has static storage duration" | asks the storage duration of the `Decl` |
| `SemaExprRef.c:52` `declareImplicitFunction()` | visible only if the scope is `SCOPE_FILE` (58) | visible in the block (measured, 6.2) |
| `SemaBuiltinTable.c:284` `Sema_lookupBuiltin()` | visible only in `SCOPE_FILE` (302) | the builtin belongs to the translation unit whatever scope uses it first |
| `SemaTag.c:335` `Sema_actOnTag()` | references look in every scope, definitions in the current one (342) | works; only the comment at 431 to 435 |
| `SemaTag.c:415` | "will not be visible outside of this function" for `SCOPE_PROTOTYPE` | **still given for a definition's parameters** (measured, `z1.c:7`): keep it as it is |
| `SemaTag.c:608` `checkFieldType()` | folds as at file scope, "fields must have a constant size ..." | the same text in a block (measured, `z2.c:2`): nothing |
| `SemaEnum.c:189` | any scope, through `declareEnumConstant()` (`SemaRedecl.c:755`) | nothing |
| `SemaStaticAssert.c:273` | `Scope_recordHidden()` | returns the `Decl` for the statement |
| `SemaExprRef.c:357` `Sema_actOnPredefined()` | outside a function | the name and the type of the current function |
| `SemaBuiltin.c:820` | "statement expression not allowed at file scope" (823) | the text by context |
| `SemaTypo.c` | works over all open scopes | nothing; its limit is 50 per translation unit (`Sema.h:114`), as in Clang |

A definition today: `Sema_actOnDeclarator(.., DEF_FULL, bodyLoc)` checks the parameters
(`SemaDecl.c:376` `checkDefinitionParams()`), `main` (229), the attributes, and declares; nothing
reads the result, no function has a pointer to its body, and `Decl.h` has no field for one.

Comments that say it and nothing else: `Decl.h:97, 117, 233, 267`, `Sema.h:11, 85, 229-240, 764,
887-940, 1022, 1044`, `SemaExpr.h:73, 336, 545, 584, 642, 766-772`, `SemaExprInternal.h:215, 244`,
`SemaInit.c:328, 336`, `SemaRedecl.c:63, 116, 149, 724, 770, 796`, `SemaTag.h:136`,
`SemaTagInternal.h:71`, `ParserInternal.h:253-259, 304, 517`, `ParsePostfix.c:3`, `DeclDump.h:8`.

---

## 2. Memory

### 2.1 Result

Two experiments on a copy of the tree with separate arenas (2.5). **Only two things are really read
after their expression is done: the bounds of arrays, and initializers** (with the constant values
taken from them). The design's list of what to clear is too short for the second (2.4).

### 2.2 Every pointer that outlives its expression

"Dangles": after the arena of a body is reset, if the design's switches are made.

| Pointer | Written | Read later by | Arena | Dangles? |
|---|---|---|---|---|
| `Type` array bound `sizeExpr` (`TypeInternal.h:57`) | `Type.c:206, 403` from `SemaType.c:731, 738` | `TypePrint.c:240` (diagnostics), `SemaConstType.c:117` (folding), `SemaInitList.c:689`, `SemaRecovery.c:209` | compilation | no, **if `SemaType.c:725` is covered** (2.5) |
| `Type` typeof text (`TypeInternal.h:160`) | `SemaBuiltin.c:852` | `TypePrint.c` | compilation | no. It is a **text**: no type holds the operand's `Expr` (design: "the operand of `typeof`") |
| `Decl::u.var.init` (`Decl.h:288`) | `Sema_actOnInitializer()` (`SemaInit.c:450-544`) | `SemaConstRead.c:377` `readDecl()`, `SemaInitUnion.c:92`, the dumps | by storage | **yes**, 2.4 |
| `Decl::u.var.constValue` (`Decl.h:293`) | `SemaConstCheck.c:836` | `readDecl()` | by storage | **yes**, and copies of it, 2.4 |
| `Init::value`, `Init::source` (`Init.h:262, 267`) | `SemaConstCheck.c:515, 504` | `readDecl()` through leaves | as the initializer | with it |
| `Init` list `alloc` (`Init.h:298`) | `Init_create()` | `Init.c:244`: **allocates while an element is read** | as the initializer | a read after the reset would write into the arena |
| `ConstAddress::base.string` | evaluator | `ConstAddress.c:697` (print), reads of characters | that of the literal | **yes** through a kept value |
| `ConstAddress::base.literal` (`ConstAddress.h:40-62`), its `expr`, `owner` | `SemaInit.c:325` | `ConstAddress.c:510, 700`, `SemaInitUnion.c:92` | that of the literal | **yes** through a kept value |
| `ConstAddress::path` (`ConstAddress.h:64-78`) | evaluator, `ConstAddress.c:101` | `ConstAddress.c:75` and all comparisons | current | **yes**: entries are shared by copies of the value |
| `Decl::u.param.bound` (`Decl.h:314`) | `Sema_actOnParam()` | `static`/VLA parameters | compilation (declarator bracket) | no |
| `Decl::u.function.params` (`Decl.h:301`) | `Decl.c:40`, `ParseDecl.c:619` | calls, notes | compilation | no |
| `Decl::u.staticAssert.cond` (`Decl.h:359`) | `SemaStaticAssert.c:272` | nobody | either | unread |
| `Attr::u.align.expr` (`Attr.h:152`) | `ParseAttr.c:55`, `SemaType.c:397` | `SemaAttr.c:488, 495, 555, 557`, while the declaration is made | either | unread later, though the `Attr` stays in `DeclExtra::attrs` (`SemaAttr.c:769`) |
| `DeclExtra` texts: `deprecated` message, asm label | `ParseAttr.c:83, 367` | dumps | compilation | no |
| `Sema::deferredTypos_`, `lateTypos_` (`Sema.h:116, 121`) | `SemaExprRef.c:110-166` | end of `offsetof`; **end of the unit** | texts: compilation (`SemaExprRef.c:112`) | no |
| `Sema::evalFrames_`, `evalResults_`, `evalOverflows_` (`Sema.h:124-142`) | evaluator | evaluator | own buffers of `Expr *` | empty between evaluations |
| `Sema::initOwner` (`Sema.h:101`) | `ParseExternal.c:118` | `SemaInit.c:330` | a `Decl` | no |
| `Sema::builtinDecls_`, `tags_` | | | `Decl`s, `Attr`s | no |
| `DiagRecorder` records | `DiagRecorder.c:33, 43, 106` | until the outermost range ends | arena given at `Sema.c:54` | no: deep copies. **Scratch that grows the compilation arena** |
| `Ident` heads (`IdentTable.h:44`) | `Scope.c` | lookup | `Decl`s | no |
| `TypeTable` caches (`Type.c:26, 503`), `RecordMember::decl` | | | types, `Decl`s | no |
| Parser stacks (`Parser.h:99-134`) | | | empty between external declarations | no |

New ones part 2 makes: function to body, label to its statement, `break`/`continue`/`case` to the
statement they belong to (all inside the body but the label's), and the declaration statement to its
`Decl`s (inward to outward: safe).

### 2.3 Every allocation

`s->alloc` and what reaches it, by the arena it needs.

| Arena | Sites |
|---|---|
| **Compilation** | `Sema.c:24`; `SemaAttr.c:726, 765`; `SemaBuiltin.c:852`; `SemaBuiltinTable.c:293, 297`; `SemaDecl.c:492, 502, 507, 566`; `SemaEnum.c:214`; `SemaExprRef.c:54, 112`; `SemaRedecl.c:97, 103, 264, 270, 354, 485, 491`; `SemaStaticAssert.c:271`; `SemaTag.c:63, 270, 405, 720, 813`; `SemaType.c:391`; `ParseAttr.c:83, 240, 367`; `ParseDecl.c:619`; through a parameter: `Decl.c:17, 40, 75`. Their own arena pointer: `Type.c:26, 503`, `TypeBuiltin.c:17`, `IdentTable.c:57`, `RecordLayout.c:366, 406` |
| **Current: expressions** | `SemaBuiltin.c:536, 540, 568, 579, 676, 808, 811`; `SemaConvert.c:69, 499`; `SemaExpr.c:629, 643, 644, 656, 687, 777, 934, 950`; `SemaExprAssign.c:623, 777`; `SemaExprBinary.c:590, 933, 982`; `SemaExprCall.c:982, 1000`; `SemaExprRef.c:68, 82, 243, 343, 348, 368, 370, 376, 442, 685, 764, 772, 801, 829, 882`; `SemaRecovery.c:26, 32, 87, 103, 128, 146, 156, 181, 191`; `Expr.c:76` |
| **Current: initializers** | `ParseInit.c:124, 134, 217, 260`; `SemaInit.c:20, 103, 319, 325`; `SemaInitDesig.c:99, 357`; `SemaInitList.c:165-370`; `SemaInitUnion.c:193, 213`; `SemaConstCheck.c:504, 515, 836`; `Init.c:244` and the other `alloc` parameters of `Init.c` |
| **Scratch of the evaluator**, kept only if the value is | `SemaConstAddress.c:101, 132, 327, 420`; `SemaConstBuiltin.c:666`; `SemaConstRead.c:97`; `ConstAddress.c:101` |
| **Scratch** | `SemaExprConv.c:736` (`ConvSeen`); `SemaInitDesig.c:408` (`RangeMemo`); `DiagRecorder.c:33, 43, 106`. `SemaConstInit.c:197, 435, 452` has an arena of its own, the model |

So: 31 sites in sema and the parser keep `s->alloc`; the others change to `s->cur`. Scratch may
simply use the current arena: it goes with the body.

### 2.4 What the design's rule misses: constants copied from automatic objects

The design clears "the initializer and the cached value of the automatic objects whose initializer
is in it". But a value is **copied out** of a `const` object into what stays. Clang accepts all of
this inside a function (measured), so it is not a corner to refuse:

    char *const q = "abc";                 static char *const r = q;
    int *const p = &g.b[1];                static int *const p2 = p;
    const struct S s = {{1, 2, 3}};        static const struct S s2 = s;
    static int k = r[0] == 97;             static int x = s2.a[1];

With the automatic object's initializer in the body's arena, and cleared at its end as designed
(measured in the copy, AddressSanitizer):

| Case | After the body is given back |
|---|---|
| `r` from `q` | heap-use-after-free: `base.string` and the path are the body's (`ConstAddress.c:75`) |
| `p2` from `p` | the same, through the shared path entries |
| `s2` from `s` | no crash, **a wrong answer**: `int x[s2.a[1]]` becomes "not a constant", because an aggregate copy is read by following into the source's `Init` (`SemaConstRead.c:421-425`) |
| `static int x = n;` | fine: integers are values |

Recommendation (**R1**): the initializer of every object of a `const`-qualified type
(`QualType_hasElementQual(type, QUAL_CONST)`, the condition of `Sema_cacheConstantObject()`,
`SemaConstCheck.c:807`) goes to the compilation's arena whatever its storage. The type is known
before the `=` (`ParseExternal.c:112`). Then the evaluator never reads anything of a body's arena:
`readDecl()` reads only `const` objects, and compound literals inside a constant are in the same
initializer. To clear remain the `u.var.init` of automatic objects that are not `const`. Copying
values out instead would have to copy paths, string literals, compound literals and whole `Init`
trees; that is the copying the design forbids.

### 2.5 The experiments

Everything of the rows "current" and "scratch of the evaluator" allocated from an arena that is
freed after each external declaration; a switch per grammar place selects the compilation's. The 388
FileCheck tests under AddressSanitizer (2 skipped):

| Switch off | Tests that fail | Reader |
|---|---|---|
| none | 0 | |
| all | 50 | |
| array bound (`parseArraySuffix()`) | 6 | `ExprPrint.c:367` from `TypePrint.c:240` |
| initializer | 46 | `SemaConstRead.c:404` |
| `_Alignas`, `typeof` operand, bit-field width, enumerator, attribute arguments, `_Static_assert` | 0 each | |
| conversion of the bound in `arrayType()` (`SemaType.c:725`) | 0 | **a hand-written input fails** |

The last row: `Sema_readIfAtomic()` makes a node when the declarator becomes a type, after the
parser has left the bracket. `_Atomic int n; extern int (*q)[n];` and a later message that prints
the type of `q` reads freed memory. No existing test finds it. The rule for sema: **an expression
made in `Sema_typeForDeclarator()` is the compilation's.**

### 2.6 Where the grammar switches

| Construct | Function | Kept? |
|---|---|---|
| bound of an array | `parseArraySuffix()` `ParseDecl.c:410`, expression at 442 | yes |
| its conversion | `arrayType()` `SemaType.c:676`, at 725 | yes |
| operand of `typeof` | `parseTypeof()` `ParseDecl.c:229`, at 241 and 264 | the text only |
| initializer of a static or `const` object | `parseDeclarationAfterDeclarator()` `ParseExternal.c:107`, 113 to 130 | yes |
| enumerator | `parseEnumBody()` `ParseTag.c:287`, at 313 | no (value: `Int128`) |
| bit-field width | `ParseTag.c:181` | no |
| `_Alignas` | `parseAlignAs()` `ParseDecl.c:117`, at 144 | unread |
| attribute arguments | `parseExpressionArguments()` `ParseAttr.c:41`, at 49 | unread |
| `_Static_assert` | `Parser_parseStaticAssert()` `ParseExternal.c:470`, at 480 | unread |

Only the first four are necessary. For the unread ones either null the pointer or switch too; I
recommend switching `_Alignas`, attribute arguments and `_Static_assert` (three lines, rare, and no
pointer in a `Decl` or an `Attr` is ever bad), and leaving width and enumerator in the body.
Everything nested inside (casts, `sizeof`, compound literals) needs nothing: it takes the current
arena.

### 2.7 `BumpAlloc`

Offers `init`, `alloc`, `done` (`BumpAlloc.h:56, 69, 88`); `done` then `init` again is legal
(64 to 66). Lacks: reset that keeps a segment, marks, giving back a part, "is this pointer in it".
First segment and large allocations are `xmalloc`ed (`BumpAlloc.c:28, 54, 69`), so AddressSanitizer
sees a use after `done()`, but not after a reset that keeps a segment.

Needed: `BumpAlloc_reset()` that frees all segments but the first. For the tests: with
`NDEBUG` not defined it overwrites the kept segment with a pattern; under a sanitizer it frees that
too and makes a new one. That gives "every run of every test exercises the rule". Marks are not
needed. A pointer test (`BumpAlloc_owns()`, asserts only) would let `Sema_declare()`-time code check
that no `Decl` or `Type` points into the body's arena; cheap to write over `segments_` if each
segment's size is kept.

---

## 3. State, and what must reset it

| State | Where | Today | In bodies |
|---|---|---|---|
| `openUndeclared_`, `deferredTypos_`, `deferTypos_` | `Sema.h:107-116` | closed at each place that takes an expression, asserted at `ParseExternal.c:601` | **per full expression**, condition, `return` operand, `case` value: each `Sema_openUndeclared()`/`Sema_closeUndeclared()` (`Sema.h:358, 378`), else one undeclared identifier empties later expressions |
| `lateTypos_` | `Sema.h:121` | reported at the end of the unit (`SemaDecl.c:755`) | the same in Clang by construction; texts are safe. Needs a measurement for bodies |
| `typosCorrected_` | `Sema.h:114` | per unit | per unit |
| `evaluated` | `Sema.h:98`, set at `ParseExternal.c:117` | false but in initializers | true for statements; false again in constant expressions **and in the bound of a declarator** (measured, 5.1) |
| `unevaluated` | `Sema.h:92` | saved by each `sizeof`, zeroed in a bound (`ParseDecl.c:440`) | the same; 0 at the start of a body (assert) |
| `initOwner` | `Sema.h:101` | per object | NULL in a statement; saved by a nested declaration (statement expressions, part 5) |
| `scopes` | `Sema.h:87` | one level, or prototypes | per block; assert the depth at the end of a body |
| `tags_` | `Sema.h:144` | stacks per definition being parsed | a definition in a body nests nothing outside; assert empty at `{` of a body (not once statement expressions exist: `struct { int a[({ struct T {..} x; 1; })]; }`) |
| `pack` | `Sema.h:89` | applied as tokens go by (`Parser.c:114`) | not reset: a pragma in a body stays in force after it |
| `recorder` | `Sema.h:152` | per range | nothing |
| cost counters | `Sema.h:129-139` | per unit | nothing |
| `prevEnd_`, `cutOff_`, `eof_`, `synthesized_` | `Parser.h:65-79` | per unit | nothing; `cutOff_` ends every statement loop |
| `prototypeDepth_`, `inRecord_`, `skipping_` | `Parser.h:69, 72, 89` | restored by their constructs | saved and zeroed at a body (needed from part 5 on) |
| `parenStart_`, `colonTaken_` | `Parser.h:82, 86` | per expression | per expression; `colonTaken_` is set for `case x:` and for labels (`Parser_setColonTaken()`, `ParserInternal.h:102`) |
| *new* | | | per function: its `Decl`, return type, labels, whether it is `noreturn`, K&R parameters, the arena. Per block: scope, the pending statements. Per statement: enclosing `switch`, and the targets of `break` and `continue` |

The two groups in one place: a `FunctionState` that the parser puts on the machine stack at a
definition and sema points to (`Sema::function`, NULL at file scope). "Are we in a body" is then one
question with one answer.

---

## 4. Recursion and the stack

What recurses today, always into a bracket, so at most 256 deep per kind (`Parser.h:20-28, 42`):
parenthesized expressions and declarators (`parseDeclaratorLevel()`, `ParseDecl.c:811`), type names,
bounds, parameters (127, `Parser.h:47`), record bodies, brace initializers and their check
(`SemaInitList.c:15`), `_Generic`, `offsetof`, `typeof`.

What does not, the models:

| Model | Where | How |
|---|---|---|
| binary, conditional, assignment chains | `ParseExpr.c:40-69`, `parseBinary()` 771 | `PendingOp` on `operators_`, `ParserStack_push()`/`truncate()` (`ParserInternal.h:31-51`); a level remembers the count it started from |
| prefix chains | `ParseExpr.c:72-99` | `PendingPrefix` on `prefixes_` |
| skipping | `Parser.c:322` | `skipFrames_` |
| large state of a level that does recurse | `Parser.h:134` | `frames_`, a `FixedSizePool` |
| evaluator | `SemaConst.c:841`, `SemaConstInternal.h:94` | `evalFrames_`, `evalResults_` |
| marks (`HAS_ERROR`, `NEVER_CONSTANT`) | `Sema_finishExpr()` `SemaExpr.c:536` | computed from the children when a node is made: no walk |
| side effects, overflow, conversions | `SemaInit.c:112`, `SemaConstCheck.c:863`, `SemaExprConv.c:893` | a `GrowableBuffer` of nodes, `UintptrVoidTable` for shared ones |
| printing, initializer dump | `ExprPrint.c:5`, `DeclDump.c:562` | a stack of nodes and texts still to write |

**Statements.** The machine stack is used per `{` (256 deep, as `(`), never per statement. Inside
one compound statement a loop with a stack `pendingStmts_` in the parser:

- a prefix of a statement (`if (c)`, `else`, `while (c)`, `for (...)`, `switch (c)`, `do`, label,
  `case`, `default`) is parsed, sema is told (`Sema_startIf()` ...), and a `PendingStmt` pushed:
  kind, places, the parts so far, scopes opened, what `break` and `continue` meant before;
- a simple statement or a compound one completes a `Stmt`; then the loop pops: the innermost
  pending one takes it (`Sema_finishIf()` ...) and becomes the statement completed, until one waits
  for more (an `if` whose next token is `else`; a `do` that wants its `while`) or the base is
  reached.

`else if` chains are then pushes and pops of the same stack: 3,000 levels cost 3,000 entries on the
heap. **What it must also bound:** each level opens scopes (6.8.4p3: two per
`if`), so `Scopes::frames_` grows to thousands; it is a growing array (`Scope.h:47-50`), fine.

Walks over statements (dump, labels, jumps, reachability, giving back) need a common iterator so
that nobody writes a recursive one: `StmtWalk` with enter and leave events over a `GrowableBuffer`.
A test of the stack does not exist yet: nothing in `tests/` or `utils/` limits or measures it
(searched for `RLIMIT_STACK` and `ulimit`). A generated file parsed under `ulimit -s` would do.

---

## 5. Expressions in a body

### 5.1 Evaluated or not

`Sema_isEvaluatedContext()` is `s->evaluated && !s->unevaluated` (`SemaExprConv.c:23`). In a body
`evaluated` is true. Measured (`z4.c`): Clang gives "division by zero is undefined" for `int k = n /
0;` and for `sizeof(int[n / 0])`, **not** for the bound of the declaration `int a[n / 0];` nor for
the operand of `__typeof__`. So a declarator's bound saves, clears and restores `evaluated`, though
the bound runs; a type name in `sizeof` is different and needs its own test.

Users, that is, the warnings which Clang withholds where code cannot run. Part 4 must be able to
attach each to an expression, so part 2 should already send them through one function
(`Sema_warnIfReached(s, e, ...)`), which reports at once for now:

| Warning | Where |
|---|---|
| division or remainder by zero | `SemaExprBinary.c:333` |
| shift count, negative shifted value | `SemaExprBinary.c:359` (not the overflow of `<<`, `Sema_warnShiftOverflow()`, given in any case) |
| index out of bounds | `Sema_checkArrayAccess()` `SemaExprConv.c:170`; `SemaExprRef.c:471` |
| null passed to a parameter that must not be | `SemaBuiltinAtomic.c:498` (atomics only; `nonnull` is dropped, 6.6) |
| `va_arg` of a promotable type | `SemaBuiltin.c:611` |

Given in any case (not kept): conversions, comparisons, `Sema_checkIntOverflow()`, unused values.

### 5.2 Constants

- A read of an object that is not `const` is never a constant: `isNeverReadable()`
  (`SemaExpr.c:193`) marks the node when it is made. It asks nothing about storage:
  right for locals as it is.
- A read of a `const` local with a constant initializer is folded by Clang wherever it folds (`case
  n:`, `enum { E = n }`, `_Static_assert(n == 3, "")`, a bit-field width; measured). `readDecl()`
  (`SemaConstRead.c:377`) does the same if `Decl_defs(d)->lastValid` and `constStatus` are set for
  locals: both follow from `Decl_recordDefinition()` and `Sema_cacheConstantObject()`.
- **But for a `const` aggregate** the latter (`SemaConstCheck.c:807-816`) takes the values of the
  leaves from the check of the initializer, that is, from `Sema_checkStaticInit(.., true)`, which
  must not run (and report) for an automatic object. It needs a mode that evaluates the leaves,
  keeps the values and reports nothing, or the evaluation at the first read. Without it `const
  struct S s = {{1, 2, 3}}; static int x = s.a[1];`, which Clang takes, is an error.
- `Sema_checkConstant()` (`SemaConstCheck.c:182`) has the contexts of `SemaExpr.h:549-576`. New: the
  value of `case` ("expression is not an integer constant expression", measured) and the bound of
  an array in a block, which is not reported when it is not constant.
- `Sema_finishExpr()` marks come from the children only. All 8 bits of `Expr::flags` are taken
  (`Expr.h:263-310`): a ninth needs `unsigned short`.

### 5.3 Static initializers and compound literals

`Sema_checkStaticInit()` (`SemaConstCheck.c:593`) is right for `static` locals; what changes is what
an address constant is: `ConstAddress_isGlobal()` (`ConstAddress.c:498`). Measured (`z5.c`): `static
int *p = q;`, `= &x;` and `= &(struct S){..}` are "initializer element is not a compile-time
constant"; `&v` of a local `extern int v` is fine. Hence:

- the `Decl` says its storage duration; `DECL_PARAM` has the automatic one;
- a compound literal is static only **outside a function**; inside the initializer of a `static`
  local it is automatic all the same. So `SemaInit.c:329` becomes `isStatic = !s->function`, and
  `Sema_checkStaticInit()` at 339 runs only if it is static;
- `ConstCompoundLiteral::owner` (`ConstAddress.h:56`) keeps its meaning.

### 5.4 Conversions: what can be used as it is

| Statement needs | Use | Missing |
|---|---|---|
| `return e;` | `Sema_checkAssignment()` (`SemaExprAssign.c:636`), then `Sema_checkCompletedExpr()` and `Sema_checkIntOverflow()`, as `Sema_checkInitializer()` does (`SemaExprConv.c:926`) | `ASSIGN_RETURNING` in `SemaExprInternal.h:471`, and its texts in `diagnoseAssignment()`: "returning 'int' from a function with incompatible result type 'struct S'", "incompatible integer to pointer conversion returning ..." (measured) |
| condition | `Sema_defaultConversion()`, `Sema_isScalarType()`, `Sema_warnCondition()` (`SemaExprWarn.c:298`), `Sema_warnAlwaysNonNull()` (`SemaExprConv.c:240`), `Sema_convertToBool()` (`SemaExpr.c:703`); the order as in `checkedConditional()` (`SemaExprBinary.c:913`) | "statement requires expression of scalar type ('T' invalid)" |
| operand of `switch` | `Sema_usualUnaryConversion()` | "statement requires expression of integer type ('T' invalid)" |
| value of `case` | `Sema_checkConstant()`, then a conversion to the promoted type | the context; the overflow warning |
| expression statement | `Sema_checkCompletedExpr()` (`SemaExprConv.c:903`), `Sema_checkIntOverflow()` | unused values: `Sema_warnUnusedLeft()` (`SemaExprWarn.c:385`) has the whole logic with the text of the comma; give it a context. Calls and casts to `void` are marked by `isUnusedQuiet()` (`SemaExpr.c:128`); a call of a `const` or `pure` function needs 6.6 |
| `for` clauses | the three above | |

`Sema_checkCompletedExpr()` must run once per full expression: it is what gives the conversion and
array warnings, and nothing asserts that it was called. A single `Sema_finishFullExpr(s, e)` that
all statements use, next to `Sema_closeUndeclared()`, avoids the omission.

### 5.5 The unused value of a builtin

Clang marks a call of a builtin with attribute `c` or `U` of its table `const` or `pure`:
`__builtin_abs(1);` is "ignoring return value of function declared with const attribute" (measured,
`z1.c:6`). `builtins.def` has these letters in its third column and `SemaBuiltinTable.c:30` keeps
them, so no new data is needed.

---

## 6. Declarations in blocks

### 6.1 Specifiers and declarators (measured texts, `z2.c`, `z1.c`)

| Rule | Exists | Change, where |
|---|---|---|
| `auto`, `register` allowed | refused, `SemaDecl.c:180, 187` | by scope |
| `register` with `_Alignas` | `SemaDecl.c:188` | the same text in a block (measured): nothing |
| `&` of a `register` object | `SemaExprRef.c:789` | nothing |
| `_Thread_local` without `static` or `extern` | not possible at file scope | "'_Thread_local' variables must have global storage" |
| `extern` with initializer | allowed at file scope | "declaration of block scope identifier with linkage cannot have an initializer" |
| `static` function | allowed | "function declared in block scope cannot have 'static' storage class", `checkFunctionSpecifiers()` `SemaDecl.c:107` |
| incomplete object | only for tentative ones | "variable has incomplete type 'T'" with the note; `reportIncompleteVar()` `SemaDecl.c:415` exists |
| `int a[];` | tentative | "definition of variable with array type needs an explicit size or an initializer" |
| redefinition in the same block | `redeclareVar()` | for objects without linkage "redefinition of 'p'", or "... with a different type"; the parameter counts as the same scope (measured, `z1.c:7`) |
| function definition in a block (`z6.c`) | `parseDeclaration()` 276 | "function definition is not allowed here", and the body skipped as Clang does |
| attributes on a definition, `deprecated` etc. | `SemaAttr.c:707, 746` | 6.6 |

### 6.2 Linkage of local `extern` and functions

Measured (`z3.c`, `z1.c`): after the block is closed, conflicts are still found

    void g(void) { extern int b[3]; } extern int b[4];   // 'int[4]' vs 'int[3]'
    void l(void) { int m2(int); } int m2(float);         // conflicting types for 'm2'
    void f(void) { g1(); }
    void h(void) { extern float g1(void); }   // conflicting; "previous implicit declaration"

but the **type does not leak**: after `extern int a[]; void f(void) { extern int a[3]; }` the
array is incomplete again at file scope. Nor does the name: a function declared implicitly or by
`extern` in one block is undeclared in the next.

What exists compares with the visible head of the file scope only. Needed:

- `Ident` gets `linked`, the latest declaration with linkage in any scope (set by both declaring
  functions), and `previousDecl()` for a declaration with linkage is: the visible one of this scope;
  else a visible one with linkage; else `linked`;
- `linkRedeclaration()` (`SemaRedecl.c:175`) for a declaration in a block: joins the chain
  (`first`, `prev`), takes linkage and attributes, takes the composite type **only** from a visible
  one, and does not set `DeclDefs::latest`; a file-scope declaration does not take the type of a
  local one;
- 6.2.2p4 is at `SemaRedecl.c:542`: `extern` after a visible `static` is internal. A local
  `extern` under a hiding local object is external;
- `overloadSet`: stop at the depth of the declaration (`SemaRedecl.c:129, 154, 719`).

### 6.3 Variably modified types

| Declaration | Clang (measured, `z2.c`, `z5.c`) | Today |
|---|---|---|
| automatic object, typedef name | real; `const int n = 3; int q[n];` too | folded or refused, `SemaDecl.c:305` |
| `static`, `extern` | folded with "variable length array folded to constant array as an extension", else "variable length array declaration cannot have 'static' storage duration" (`'extern' linkage`) | the fold exists: `Sema_foldVariablyModified()` `SemaConstType.c:117`, `reportFold()` `SemaDecl.c:130`; other texts |
| `extern int (*p)[n]` | "variably modified type declaration cannot have 'extern' linkage"; `static int (*q)[n]` is **allowed** (`z6.c`) | refused, `SemaDecl.c:333` |
| with initializer | folded, else "variable-sized object may not be initialized" | `foldInitializedArray()` `SemaDecl.c:156` |
| member | as today | `SemaTag.c:608` |
| function | not reached by the probes | "function declaration cannot have variably modified type", `SemaDecl.c:310` |
| parameters `int a[n]`, `[*]` | `checkDefinitionParams()` `SemaDecl.c:376` | as today; the bound (`Decl::u.param.bound`) is evaluated at entry: the tree of a definition has it |

`sizeof` of such an object is not a constant: `SemaExpr.c:930` (`Sema_actOnTraitType()`) and the
evaluator already know it, through types with an `ARRAY_BOUND_VARIABLE`; their operand is then
**evaluated** (C11 6.5.3.4p2), which `unevaluated` does not know (measured above: the warning in
`sizeof(int[n / 0])`).

### 6.4 `__func__`

`Sema_actOnPredefined()` (`SemaExprRef.c:357`) makes a string literal and the node over it (368,
376). It needs the name of the function (all three spell the same in C but
`__PRETTY_FUNCTION__`, which is the declarator: `int f(int)`), through `Sema::function`. The text is
the name, so the literal takes the current arena; under R1 that is safe. `static char s[] =
__func__;` is "array initializer must be an initializer list or string literal" (measured).

### 6.5 K&R definitions

| Step | Where | Now |
|---|---|---|
| keep the names | `parseIdentifierList()` `ParseDecl.c:477-505` | thrown away; `DeclChunk` (`Sema.h:711`) gets names and places, in the compilation's arena |
| declaration list | `parseFunctionDefinition()` `ParseExternal.c:175` | an error; parse declarations with a new `DECLARATOR_KNR_PARAM`, match them with the names |
| the `Decl`s | `Decl_setParams()` `Decl.c:40` | `hasPrototype` false and a count of parameters: representable |
| the type | `declareAtFileScope()` asserts that `hasPrototype` and `FunctionType_isPrototyped()` agree (`SemaRedecl.c:804-807`) | **the assert is wrong for these**, see below |
| an earlier prototype | `SemaRedecl.c:629-668` | written for this form already (it takes `FunctionType_paramCount()` of a definition without a prototype). Missing: the comparison with promoted parameters, and `-Wknr-promoted-parameter`: "promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype" |
| a reference | `Sema_makeDeclRef()` `SemaExprRef.c:65` takes `d->type` | the type `int ()` if the declaration has no prototype |
| calls | `checkedCall()` `SemaExprCall.c:947-980` | the branch without a prototype only promotes (975). If the function has a K&R definition: count and convert against the parameters of its type; "too many arguments in call to 'k'" is a warning (`z1.c:5`). `checkArgumentCount()` (701) and `convertArguments()` (773) take a function type: give them the definition's |
| errors | | "parameter 'b' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int" (the last parameter first), "parameter named 'z' is missing" |
| warning | `SemaRedecl.c:650` needs an earlier declaration | "a function definition without a prototype is deprecated in all versions of C and is not supported in C23", also without one |

Measured (`z7.c`, and Clang's dump): the definition `int k(a, b) float a; char b; {...}` has the
type **`int (double, int)`**: a type with parameters, the promoted ones; only the declaration says
that no prototype was written. A use of `k` has the type `int ()`. After `int p(float, char);` the
K&R definition of `p` has the type `int (float, char)`. So the design's sentence "The function's
type has no prototype" is not Clang's. Following Clang costs less here: `TypeTable_function()`
refuses parameters without a prototype (assert, `Type.c:517`), and `SemaRedecl.c:629-668` expects
such a type.

### 6.6 Attributes

`Attr.c:23` has the table. What is done with each: `ATTR_ACT` ones act (`actOnAttr()`,
`SemaAttr.c:519`), `ATTR_REJECT` is an error (`ParseAttr.c:248`), `ATTR_IGNORE` gives "attribute
ignored", `ATTR_DROP` does nothing, silently (`SemaAttr.c:534-541`). Clang's results are measured
(`a1.c`).

| Attribute | Line of `Attr.c` | Today | In a body, Clang | Verdict |
|---|---|---|---|---|
| `cleanup` | 86 | dropped | runs a function; undeclared name is an error; on `static` "'cleanup' attribute only applies to local variables" | **wrong tree**: on the `Decl`, with the function |
| `musttail` | 185 | dropped | on a `return` | **wrong code**: error, as the design says; with `ATTR_REJECT` the parser reports it wherever it stands (`ParseAttr.c:248`) |
| `fallthrough` | 138 | dropped | statement; "fallthrough annotation is outside switch statement" | its statement |
| `nomerge`, `opencl_unroll_hint` | 232, 279 | dropped | on statements, silent | keep dropping, but parsed as a statement's |
| `unused`, `packed`, ... before a statement | | | `__attribute__((unused)) ;` "'unused' attribute cannot be applied to a statement"; before an expression "expected identifier or '('", as it is a declaration | the parser's decision |
| on a label | | | `unused` fine; `cold` "only applies to functions" | after the `:` |
| `warn_unused_result` | 402 | dropped | "ignoring return value of function declared with 'warn_unused_result' attribute" | flag on the function |
| `pure`, `const`, `__const` | 305, 91, 28 | dropped | "... declared with pure attribute" | flags; also for builtins (5.5) |
| `noreturn` on a type | 234 | on a function: kept. On a pointer to function: accepted and **lost** (`SemaAttr.c:423, 582`) | a call through it does not return | in the function type; needed by part 4 (`Type.h:1233` says types do not have it) |
| `naked` | 186 | dropped | "non-ASM statement in naked function is not supported" | error until part 5: the body means something else |
| `deprecated` | 110 | kept (`Decl`), no use is reported | warning at each use, with a note | **missing warning**; also at file scope today |
| `unavailable` | 382 | dropped | error at each use | **missing error**, same |
| `enable_if`, `diagnose_if` | 123, 117 | dropped | "no matching function for call"; its own warning or error | missing; rare |
| `sentinel`, `nonnull` | 338, 233 | dropped | "missing sentinel in function call"; "null passed to a callee that requires a non-null argument" | missing warnings |
| `error`, `warning` | 128, 403 | dropped | nothing with `-fsyntax-only` | right |
| `section`, `alias`, `weak`, `tls_model`, `used` on a local | 330, 44, 404, 375, 388 | dropped | errors ("only applies to ...", "weak declaration cannot have internal linkage") or a warning | missing; the code generator needs them on statics |
| `returns_twice` | 327 | dropped | silent | right for sema; part of the tree for a code generator |
| `aligned`, `mode`, `packed`, `transparent_union`, `may_alias`, `unused`, `overloadable`, `gnu_inline` | 46, 182, 291, 376, 177, 386, 287, 150 | act | the same in a block | right |
| `common`, `nocommon`, `uninitialized`, `annotate`, `visibility`, `noinline`, `always_inline` | 90, 223, 383, 57, 397, 231, 50 | dropped | silent | right |

A drop is recorded nowhere except the kept list (`SemaAttr.c:726`, for definitions).

### 6.7 The rest

- Tags and enumerators work in any scope (`SemaTag.c:342`, `SemaRedecl.c:755`). Those in the
  parameters of a definition live in the closed prototype scope: they must be found from the body
  (`z1.c:7` measured), so they are collected with the parameters.
- `typedef` in a block: `redeclareTypedef()` (`SemaRedecl.c:402`) is used by the same scope only.
- Initializers: `SemaInit*.c` compute conversions without a word on storage. The only static checks
  are those of 5.3. A constant initializer is then not required, and `Sema_checkCompletedInit()`
  (`SemaExprConv.c:917`) gives the warnings.
- An initializer sees its own object: the scope is entered before the `=`, as today.

---

## 7. The outputs and the sweep

**DeclDump.** `DeclDump_print()` (`DeclDump.c:777`) walks the file scope after the whole parse
(`subc.c:83-90`). Local `Decl`s are in no list; bodies are gone by then. So the text of a body is
made when its function ends. Options: a callback `Parser_setBodyObserver(p, fn, ctx)`, called before
the arena is given back, which appends to a buffer kept by function and printed under its line; or
printed at once, before all declarations. I recommend the callback with a buffer: the existing
tests' order stays, and the comparison (part 3) uses the same callback.

- `dumpDecl()` (668) has no depth, `dumpInit()` gets the depth 1 (706): both need one.
- `kindWord()` (617) asserts a file-scope kind (635).
- `noteShownElsewhere()` (754) and `numbers_` work on the whole file: a body has its own instance.
- Names of types of a block: `appendType()` prints as diagnostics do; two local `struct S` are the
  same text. The definition's line precedes the use, so it can be read; the comparison needs more.
- **Printed later**: after the body is given back, the declaration part prints initializers of file
  scope only. That is safe with R1.

**LayoutAssert** (`LayoutAssert.c:695, 705`) walks the file scope twice. A block's types cannot be
named at the end of the file: nothing to add. `latest` (521) must not be a local declaration.

**Sweep.** `run_subc()` (`utils/sweep_parse.py:241`) calls a header "refused" if subc's status is
not 0 **or it writes anything to stderr**, and a refusal fails the run (505 to 523). The recorded
lists (`sweep-rejected*.txt`) are of headers a *reference* rejects. There is no list of refusals,
so the design's "headers that have them are the known exceptions of the sweep until part 5" has no
mechanism. Two effects:

- GNU forms. Measured, with `subc -E` over 1,525 headers of this machine (x86-64, not exactly the
  sweep's selection): 222 have bodies, 371 different bodies, **84 headers contain `asm`, all
  through the same two bodies** (a byte swap, `asm/byteorder.h`; the query of `x86_feature_1` in
  the shadow stack's header); no statement expression, computed `goto` or `case` range. On AArch64
  (1,490 headers, 366 bodies): none. (The design counts 851 and 356 bodies: the selection and the
  count differ, not explained here.)
- Warnings. subc is right to warn where Clang does, but the references run with `-w`. One such
  warning in a body refuses the header. Pass `-w` to subc too; diagnostics are part 3's subject.

`sweep_inventory.py` (260 to 302) takes only top-level nodes of Clang's JSON: locals are not wanted,
nothing changes.

**`tests/own_sources.py`** wants status 0, no output, and the end of the file reached. With bodies
it is the finish test of part 2 as it stands. Checked: preprocessed by subc on this Linux, the
sources of `src/` have no `asm`, statement expression, label as value, or `case` range, bodies of
the C library's headers included. (`assert()` expands to `__assert_fail(..., __func__)`.) On a Mac
subc says it is GCC 4.2.1: not checked.

---

## 8. Files

### 8.1 Splits before the work (pure moves)

Lines now; new sizes from the functions' places.

| File | Lines | Move | To | Leaves |
|---|---|---|---|---|
| `SemaType.c` | 1041 | 18 to 650: `DeclSpec` | `SemaDeclSpec.c` | ~400 |
| `SemaTag.c` | 1014 | 454 to 1014: members, their layout | `SemaField.c` | ~455 |
| `SemaExprCall.c` | 1006 | 19 to 660: overload sets | `SemaOverload.c` | ~360 |
| `SemaExprBinary.c` | 1000 | 735 to 1000: `?:` | `SemaExprCond.c` | ~735 |
| `SemaExpr.c` | 986 | 795 to 986: `sizeof`, `_Alignof` | `SemaExprTrait.c` | ~795 |
| `SemaConstCheck.c` | 980 | 359 to 840: static initializers | `SemaConstStatic.c` | ~500 |
| `SemaAttr.c` | 965 | 112 to 250, 800 to 965: `transparent_union`, tags | `SemaAttrTag.c` | ~660 |
| `ParseDecl.c` | 900 | 375 to 900: declarators, type names | `ParseDeclarator.c` | ~375 |
| `SemaRedecl.c` | 872 | 565 to 750: functions, overloads | `SemaRedeclFunction.c` | ~690 |
| `DeclDump.c` | 806 | 160 to 585: initializers | `InitDump.c` | ~380 |
| `SemaDecl.c` | 792 | 190 to 300, 338 to 410: `main`, parameters of a definition | `SemaFunction.c` | ~610 |
| `ParseExternal.c` | 606 | 18 to 323 but `parseFunctionDefinition()`: a declaration | `ParseDeclaration.c` | ~330 |
| `Sema.h` | 1047 | 399 to 885: specifiers, declarators | `SemaDeclSpec.h` | ~560 |

Needed before the work: `SemaType.c`, `SemaRedecl.c`, `SemaDecl.c`, `ParseExternal.c`,
`DeclDump.c`, `Sema.h`, `SemaExprCall.c` (K&R calls), `SemaConstCheck.c` (contexts, storage). The
others grow by a few lines; they can wait. `SemaExprInternal.h` (1186) and `Type.h` (1252) are over
the guideline and get about 5 declarations each: leave them.

### 8.2 New modules

| Module | Interface in outline | Needs |
|---|---|---|
| `Stmt.{h,c}` | `Stmt *Stmt_create(BumpAlloc *, StmtKind, SMRange)`, sized by kind as `Expr_create()`; `StmtWalk_init()`, `StmtWalk_next(w, &stmt, &entering)`, `StmtWalk_done()` | `Decl`, `Expr`, no sema |
| `ParseStmt.c` | `Stmt *Parser_parseFunctionBody(Parser *)`, `Parser_parseCompoundStatement()`; static: the loop of section 4, `isDeclarationStart()` | `Parser_expectSemi()`, `Parser_parseDeclaration(p, context, ...)` |
| `ParseDeclaration.c` | `bool Parser_parseDeclaration(Parser *, DeclaratorContext, AttrList *, SMRange, DeclGroup *out)` | shared by file scope, blocks, `for`, K&R |
| `SemaFunction.{h,c}` | `struct FunctionState`; `Sema_startFunctionBody(s, FunctionState *, Decl *fn, BumpAlloc *body)`, `Sema_finishFunctionBody(s, Stmt *)`, `Sema_releaseBody(s, Decl *)`; `BumpAlloc *Sema_setArena(Sema *, BumpAlloc *)` | the parameters' `Decl`s and tags |
| `SemaStmt.{h,c}` | `Sema_finishFullExpr()`, `Sema_checkCondition(s, e, kind)`, `Sema_actOnExprStmt()`, `Sema_actOnReturn()`, `Sema_startIf()`/`Sema_finishIf()` and so on for each pending kind, `Sema_actOnBreak()`, `Sema_actOnContinue()` | `Sema_checkAssignment()` |
| `SemaSwitch.c` | `Sema_startSwitch()`, `Sema_actOnCase()`, `Sema_finishSwitch()` (duplicates by a sorted copy: thousands of cases) | `Sema_checkConstant()` |
| `SemaLabel.c` | `Decl *Sema_lookupLabel(s, id, range)`, `Sema_defineLabel()`, `Sema_finishLabels()` | `FunctionState` |
| `SemaBlockDecl.c` | `Sema_declareInBlock()`, linkage of locals | `SemaRedecl.c` through a small `SemaRedeclInternal.h` |
| `StmtDump.c` | `StmtDump_print(Sema *, const Decl *fn, StringBuffer *)` | `InitDump.c`, `ExprPrint.c`, `StmtWalk` |

---

## 9. Order, risks, open points

### 9.1 Tasks

| # | Task | Tested by | Risk |
|---|---|---|---|
| 1 | Splits of 8.1 | all tests, unchanged | conflicts with other work in progress |
| 2 | Arenas: `Sema::cur`, `Sema_setArena()`, the switches of 2.6, `BumpAlloc_reset()`, scratch out of the compilation's. **With no bodies yet**, give an arena back after each external declaration in a test mode: this is experiment 1, permanent | all FileCheck tests in the sanitizer build; the case of `SemaType.c:725`; unit tests of `BumpAlloc` | a site missed: only the sanitizer shows it. Do it before anything allocates statements |
| 3 | Storage duration on `Decl`, `FunctionState`, `Ident::linked`, `Sema_declareInBlock()`; `ConstAddress_isGlobal()`, compound literals by context | unit tests through `SemaFixture`, opening `SCOPE_BLOCK` by hand | linkage: many cases; measure first |
| 4 | `Stmt`, `StmtWalk`, `ParseStmt.c` with the pending stack: compound, null, expression, `if`, loops, `break`, `continue`, `return`; definitions keep their `Decl`, parameters in the body's scope, `__func__`; the dump and its callback; bodies are parsed; what is not there yet is skipped with "not supported yet" | FileCheck; the 3,000-level tests under a small stack | large |
| 5 | Declarations in blocks through `Parser_parseDeclaration()`: specifiers, VLAs, statics, R1 | FileCheck by 6.1 to 6.3; memory test of 2.4 | texts |
| 6 | `switch`, `case`, `default`; labels and `goto` (defined, undefined, twice; no jump checks) | FileCheck | thousands of cases, quadratic checks |
| 7 | K&R definitions and calls to them | FileCheck, `z7.c` | redeclarations in both orders |
| 8 | Attributes in bodies: `cleanup`, statement attributes, `musttail` refused, flags for unused results | FileCheck, `a1.c` | small |
| 9 | Recovery inside statements; GNU forms "not supported yet" once each; `-w` and the exceptions in the sweep; `own_sources.py` green; time and memory | own sources, sweeps | bodies become the default: every test with a body in its input may give new diagnostics (up to 207 of the 388 FileCheck files: those with a `) {`). Shows what 4 to 8 missed; leave time |

**The tree stays green only with a switch.** From task 4 on a body with a statement not supported
yet would be an error, and `own_sources_parse` (a ctest test) and the sweeps would fail until task
9. So tasks 4 to 8 parse bodies only under a hidden option (`-Xsubc-parse-bodies`, given by the new
tests and the fixture), the default being the skip of today; task 9 makes it the default, removes
the option and `Parser_skipFunctionBody()`, and settles the existing tests. Run `own_sources.py`
with the option from task 5 on, to see its list shrink.

### 9.2 What the design has wrong or does not say

| # | Design | Fact | Recommendation |
|---|---|---|---|
| R1 | clear only initializer and cached value of automatic objects | values, paths, literals and aggregates are copied from `const` automatic objects into statics (2.4) | initializers of all `const`-qualified objects in the compilation's arena; clear the others |
| R2 | types hold "the operand of `typeof`" | they hold its text (2.2) | keep the switch around the operand; add the expression to the type when a code generator needs it (only for a variably modified operand, which is evaluated) and say so |
| R3 | the grammar selects the arena | sema makes the conversion of a bound outside the brackets (2.5) | plus the rule for `Sema_typeForDeclarator()` |
| R4 | the function has a scope for its labels | `Scopes` cannot declare into an outer scope (1.2) | labels in `FunctionState`: `Ident::label` as the map, a list to restore it at the end. `SCOPE_FUNCTION` goes, or comes back with `__label__` in part 5 |
| R5 | known exceptions of the sweep | no mechanism; warnings refuse too (7) | a list `sweep-refused.txt` with the first error, judged like the rejections, removed in part 5; `-w` for subc. 84 headers, 2 bodies: small |
| R6 | attributes: five are named | also lost or missing: `noreturn` in function types, `naked`, `deprecated`, `unavailable`, `sentinel`, `nonnull`, `enable_if`, `diagnose_if`, errors on locals (6.6) | part 2: `cleanup`, `musttail`, statement attributes, flags, `naked` refused. Part 4: `noreturn` types, `nonnull` (it is withheld in dead code), `deprecated` and `unavailable`, `sentinel`. An issue for `enable_if` and `diagnose_if` |
| R7 | the test outputs write a body before it is given back | they run after the parse (7) | the callback; order in the output: under the function's line |
| R8 | "everything else stays valid" | `Attr::u.align.expr` and the condition of `_Static_assert` stay in what is kept, unread | switch there too (2.6) |
| R9 | K&R: "the function's type has no prototype" | the declaration's has one, of the promoted parameters; that of a reference has none (6.5) | as Clang |
| R10 | (nothing) | a definition that is invalid, or a second one, has a body too | `Sema_startFunctionBody()` takes an invalid `Decl` and checks the body as Clang does; measure |

### 9.3 Not established here

- Clang's order of diagnostics between a body and what waits (`lateTypos_`, analysis-based
  warnings): that `-Wnonnull` came after the errors of its body in `a1.c` is one sample.
- The macOS side: headers' GNU forms, Apple's texts.
- 6.1 and 6.3 to 6.6 give the texts met in the probes, not all texts.
- Speed: nothing measured.
- R1 is reasoned from `readDecl()` and from the runs with all switches on; it was not run with
  `const` objects alone in the compilation's arena.
- The experiments ran the FileCheck tests, not the unit tests, and treated file-scope objects as
  automatic by name; real blocks may show a reader more.
