# Facts for the declaration dump and the layout assertions

Measured 2026-12-22 at HEAD 73c35a4: GCC 13.3.0, aarch64-linux-gnu-gcc 13.3.0, Clang 18.1.3.
Every run: `timeout 60 prlimit --as=4000000000 <cc> -std=c11 -fsyntax-only -x cpp-output F`,
with cc = gcc, aarch64-linux-gnu-gcc, `clang --target=x86_64-linux-gnu`,
`clang --target=aarch64-linux-gnu`. F starts with `# 1 "x.h"`. Spec: "The driver" and "Testing"
in `doc/superpowers/specs/2026-12-19-parser-declarations-design.md`.

## Part A: the APIs

### Driver and hook point
- `src/subc.c:53` `compile()` runs the parser: `Sema_init`, `Parser_parseTranslationUnit`
  (subc.c:74), `Parser_done`, `Sema_done` (subc.c:76). Dump and assertions go between subc.c:74
  and :76: `sema.scopes`, `sema.types`, the arena are all alive there.
- `Sema_actOnEndOfTranslationUnit` (decl `Sema.h:911`, def `SemaDecl.c:704`) is called at the end
  of `Parser_parseTranslationUnit` (`ParseExternal.c:603`). Tentative arrays are completed there
  (`int a[];` -> `int[1]`), never-completed ones marked `invalid`.
- `compile()` is called at subc.c:634; `TokenStream_registerPragmas` at :603. `compile()` returns
  nothing; errors are seen by `SourceMgr_hasErrors(&sm)` afterwards, so a "no output after
  errors" rule must call it inside `compile()`.
- Hidden option model: field `DriverOptions.h:81` (`tokenStreamOnly`), init `DriverOptions.c:90`,
  parse `DriverOptions.c:209-211` (no help text), passed at subc.c:634. `-fsyntax-only` is parsed
  at `DriverOptions.c:205`; `-c` and `-fsyntax-only` take the same path.

### File-scope declarations
- `Scope_fileDeclCount` / `Scope_fileDecl` (`Scope.h:118,124`; storage `Scopes::fileDecls_`,
  Scope.h:56), in order of declaration. `Scope_declare` at depth 1 and `Scope_recordHidden`
  (unnamed tags, `_Static_assert`, conflicting redeclarations) both append.
- The list contains: every redeclaration separately (dedupe by `Decl::first`); the three built-in
  typedefs, implicit builtin functions and implicit function declarations (all `Decl::implicit`,
  `Sema.c:26`, `SemaBuiltinTable.c:296`, `SemaExprRef.c:57`: skip them); invalid and hidden
  conflicting declarations (`Decl::invalid`); enumeration constants; tags declared inside record
  bodies (also children of the record); NOT members; NOT anything declared in a prototype scope
  (depth > 1), so prototype-scope tags never appear and need no flag.
- `Decl` (`Decl.h:170`): `kind` (DeclKind, :33), `storage` (SC_* bits), `linkage` (Linkage),
  `definition` (DEF_NONE/TENTATIVE/FULL, :94), `ident` (NULL if unnamed; `Decl_name()` :389),
  `type` (QualType; composite after redeclaration), `invalid`, `implicit`, `packed`,
  `alignedAttr`, `alignAs`, `extra->asmLabel`, `prev`/`first`; `Decl_defs(d)->lastValid/latest`
  give an object's or function's definition. `u.var.init`, `u.function.params/paramCount`,
  `u.staticAssert.cond`.
- Object alignment: `TypeTable_objectAlign(tt, type, alignedAttr, alignAs)` (`Type.h:957`).

### Tags
- A `DECL_TAG` per declaration or definition; `QualType_kind(d->type)` is TY_STRUCT/UNION/ENUM.
  `TagType_decl(type)` (Type.h:828) is the first one; `first->u.tag.definition` (set at
  `SemaTag.c:969`, `SemaEnum.c:298`) is the defining one, NULL if incomplete. On the defining
  one, `u.tag.children/childCount`: records, members + nested tags + `_Static_assert`s; enums,
  the constants.
- Creation and recording: `Sema_actOnTag` (`SemaTag.c:320`), `Scope_declare(NS_TAG)` :413,
  unnamed ones `Scope_recordHidden` :415.
- Name: `TagType_tag()` (NULL if unnamed, Type.h:812). Unnamed tag named by a typedef:
  `TagType_typedefName()` (:807), set by `nameAnonymousTag` (`SemaDecl.c:393-400`) only when the
  declarator's type is exactly the tag type (not for `typedef struct {..} *PT;` or a qualified
  one). Those tags are reached only through the typedef or some declaration's type.
- Typedefs: `DECL_TYPEDEF`, `type` is the typedef type; `TypedefType_underlying()` (:841).
- Eligibility: `QualType_isComplete` (:582), `QualType_hasConstantSize` (:588),
  `QualType_isTooLarge` (:718), `RecordType_isInvalid` (`RecordLayout.h:117`), `Decl::invalid`.
  Function typedefs: `QualType_kind == TY_FUNCTION`.

### Records
- `RecordType_memberCount/member/memberBitOffset` (`RecordLayout.h:139,145,151`), offsets in
  bits from the record's start; `RecordMember` (:12): `name` (NULL: unnamed bit-field or
  anonymous member), `type`, `bitWidth` (-1: not a bit-field), `alignedAttr`, `alignAs`,
  `packed`, `decl`. `RecordType_isPacked` (:134). `RecordType_findMember` (:168) gives the path
  through anonymous members; the emitter can simply recurse into unnamed members with a
  struct/union type (offsetof takes the inner name directly).
- Flexible array member: last member, array with `ArrayType_bound() == ARRAY_BOUND_UNKNOWN`.
- `QualType_sizeOf` (Type.h:723), `QualType_alignOf` (:727).

### Enumerations
- Constants: `DECL_ENUM_CONST`; `type` is the constant's type (Clang's rule on every target),
  `u.enumConst.value` (Int128), `u.enumConst.enumType`; `Decl_enumValue()` (Decl.h:404) gives a
  `ConstValue`; print with `ConstValue_format()` (`ConstValue.h:638`, integers in decimal by
  signedness). `EnumType_compatibleType()` (Type.h:914), `EnumType_isFixed`.
- Values beyond 64 bits are truncated as Clang does (`TypeTable_completeEnum` doc, Type.h); GCC
  keeps them (see B4).

### Initializers
- `d->u.var.init` is an `Init *` tree (`Init.h:221`; InitKind :139): INIT_EXPR (`u.expr`),
  INIT_STRING (`u.string.literal`, `.length`), INIT_LIST, INIT_UPDATE (`u.update.base/updater`).
- A list: records have a slot per member (`RecordType_member` order), arrays a slot per element,
  dense or sparse. Walk with `Init_entryCount` / `Init_entry(init, k, &first, &last)`
  (Init.h:328,347; a sparse run covers a range and must be printed as one), `Init_slot` (:323).
  NULL entry = hole (zero, or kept in an update with `keepHoles`). Nodes may be shared
  (`refs > 1`).
- `Init::value` (ConstValue) is cached only for const-qualified or compound-literal objects
  (`Sema_checkStaticInit(s, init, cacheValues)`, `SemaConstCheck.c:448`); for the others the dump
  must print the expression with `Expr_print` or evaluate. `ConstValue_format` asserts on unknown
  and complex values and does not do addresses.
- Compound literals: `EXPR_COMPOUND_LITERAL`, `e->u.compound.init` (`Expr.h:577`).
- `InitList_print` (Init.h:133) prints the syntax form only, which is not kept on the Decl.

### Printing
- `QualType_print` / `QualType_printQuoted` (`Type.h:968`, `TypePrint.c`) give Clang's diagnostic
  spelling. It is fine for the dump. It is NOT always valid C: unnamed tags print as
  `struct (unnamed struct at f:1:8)`, and a typedef-named unnamed tag prints as `struct T`,
  which names a different (undeclared) tag. There is no function that spells a type as a source
  type-name; the emitter needs its own: tag -> `struct NAME`; typedef -> `NAME`; otherwise
  `__typeof__(expr)` (B5). Builtin integer types print as valid C (`unsigned long`, `__int128`).
- `Expr_print(e, tt, canonicalTypes, out)` (`Expr.h:643`): Clang's StmtPrinter form, implicit
  conversions omitted; iterative.
- `_Atomic` is not supported (`ParseDecl.c:146`): no atomic types reach the emitter.

## Part B: measured forms

### B1. sizeof, _Alignof, messages
`_Static_assert(sizeof(struct S) == 48, "sizeof struct S");` is accepted by all four, silent
under `-Wall -Wextra -pedantic` (except Clang's note on line markers, below). The message is
worth having: GCC prints only the message, Clang also the values. From a wrong assertion:

    x.h:11:1: error: static assertion failed: "struct S size"                      (gcc)
    x.h:11:16: error: static assertion failed due to requirement 'sizeof(struct S) == 52': struct S size
    x.h:11:33: note: expression evaluates to '48 == 52'                            (clang)

Messages built from identifiers need no escaping. `_Static_assert` without a message is not C11.

- Under `-pedantic`, Clang warns `this style of line directive is a GNU extension
  [-Wgnu-line-marker]` on any `# N "file"`. Use `-w` or `-Wno-gnu-line-marker` (GCC does not know
  the latter and mentions it in a note when something else fails).
- Put `# 1 "subc-assertions"` before the appended text: all four then report failures as
  `subc-assertions:5:16: error: ...`, which separates them from errors in the header (the
  spec's oracle failure).
- Clang needs `-ferror-limit=0` (it stops at 20 errors).

### B2. __builtin_offsetof
All accepted by all four, warning-free under `-pedantic`, for
`struct S { int a; struct { int x; int y; }; union { int u; float f; }; struct { int b; int c[4]; } m; int arr[3]; };`:
`__builtin_offsetof(struct S, x)`, `(struct S, f)` (anonymous members: name directly),
`(struct S, m)`, `(struct S, m.c)`, `(struct S, m.c[2])`, `(struct S, arr[2])`,
`(struct S, m[1][2].a)` (arrays of unnamed structs), `(T, a)` with T a typedef.
Element designators are accepted but not needed: the spec asks for each named member only.
`m.b` is useful when `m`'s type is unnamed, since it checks the inner layout.

### B3. The type of an enumeration constant
`_Generic(E, T: 1, default: 0)` and `_Generic((E), ...)` behave the same. GCC and Clang differ
(assert it for Clang only, as the spec says). The type each gives (same on x86-64 and AArch64):

| constant | GCC | Clang |
|---|---|---|
| `enum E { A = 0x100000000 }` A | unsigned long | unsigned long |
| `enum F { B = -1, C = 0xffffffff }` B | long | int |
| C | long | long |
| `enum G { G0 = 0, G1 = 0x80000000 }` G0 | unsigned int | int |
| G1 | unsigned int | unsigned int |
| `H0 = 1`, `I0 = -1` | int | int |
| `J0 = 0xffffffffffffffffULL` | unsigned long | unsigned long |
| `enum K { K0 = -1, K1 = 0x100000000 }` K0 / K1 | long / long | int / long |
| `L0 = 0xffffffffU` | unsigned int | unsigned int |
| `M0 = INT64_MAX, M1 = INT64_MIN` | long | long |
| `enum N { N0 = -1, N1 = 0xffffffffffffffffULL }` N0 / N1 | __int128 / __int128 | int / long long |
| `P0 = (__int128)1 << 100` | unsigned __int128 | unsigned long long |
| packed `Q0 = 1, Q1 = 200` | int | int |

- The enum type itself cannot be told apart: it is compatible with its underlying type.
  `_Generic(A, enum E: 1, default: 0)` succeeds on all four (A has the compatible type
  `unsigned long`), and `_Generic(B, enum F: 1, default: 0)` succeeds on GCC but fails on Clang.
  So assert the builtin type name of `Decl::type`, never `enum E`.
- A list of several associations would fail on compatible duplicates; keep one type + default.

### B4. Enumeration values
`E == <literal>` with a signed/unsigned mismatch gives `-Wsign-compare` in GCC with `-Wextra` and
silently holds after conversion (`I0 == 0xffffffffffffffffULL` is true), so it checks too
little. `(E) < 0` on an unsigned constant gives GCC `-Wtype-limits`; `(E) <= 0` does not.
Warning-free under `-Wall -Wextra` on all four, and exact for every value of up to 64 bits:

    _Static_assert((unsigned long long)(E0) == 0x5ULL && ((E0) <= 0) == 0, "E0");

(low 64 bits in hex with `ULL`; second half 1 iff the value is <= 0. No INT64_MIN literal
problem: its bits are `0x8000000000000000ULL` with `<= 0` 1. `-pedantic` still warns on the
header's own enumerator beyond `int`, not on the assertion.)

Beyond 64 bits (`__int128` enumerations): GCC accepts and keeps the values, Clang truncates
them (`-Wenum-too-large`):

    x.h:3:68: note: expression evaluates to '0 == 68719476736'      (P0 = 1<<100, high half)
    x.h:5:19: note: expression evaluates to '-1 == 18446744073709551615'   (N1)

The expression form `((unsigned __int128)0xhiULL << 64 | 0xloULL)` works in both (GCC
`-pedantic`: `ISO C does not support '__int128' types`; `__extension__` in front of a
parenthesized expression is accepted). But subc follows Clang (truncated values, types at most
64 bits), so for a Linux enum whose compatible type is `__int128`/`unsigned __int128`, assert
value and type against Clang only; the 64-bit form above suffices. Its layout differs too:

    x.h:3:31: note: expression evaluates to '8 == 16'   (clang: sizeof(enum N), GCC: 16; also _Alignof)

subc gives GCC's 16 on Linux: an oracle disagreement.

### B5. Types without a usable name
Accepted by all four, warning-free under `-Wall -Wextra -pedantic`:

- `typedef struct { int a; } T;`: `sizeof(T)`, `_Alignof(T)`, `__builtin_offsetof(T, a)`.
- typedef of a qualified unnamed struct (`CV`): `__builtin_offsetof(CV, a)`.
- typedef of a pointer to one (`PT`): `__builtin_offsetof(__typeof__(*(PT)0), a)`.
- member types: `sizeof(__typeof__(((struct U *)0)->m))`, `_Alignof(...)`,
  `__builtin_offsetof(__typeof__(((struct U *)0)->m), a)`, also `->n[0]`, `*((struct S *)0)->p`.
- types reached only through objects or functions: `__typeof__(obj)`, `__typeof__(*pobj)`,
  `__typeof__(fn())` (not in the spec's eligible set, but available).
- array typedef: `sizeof(Arr) == 12`, `_Alignof(Arr) == 4`.
- `typedef int A16 __attribute__((aligned(16)));`: `_Alignof(A16) == 16`, `sizeof(A16) == 4`;
  `aligned(1)` int: 1; `aligned(2)` double: 2; `typedef struct Z ZA aligned(16)`: 16 / 4. GCC
  and Clang agree. But `sizeof(A16[2])` is an error in both ("alignment of array elements is
  greater than element size"): never form arrays of a typedef.
- `__builtin_va_list` typedefs: `sizeof` works.

`_Atomic` (subc does not support it yet; for later):
- offsetof on an atomic record: Clang error `offsetof requires struct, union, or class type,
  'AS' (aka '_Atomic(struct ...)') invalid`; GCC only warns `accessing a member 'a' of an atomic
  structure`. `__builtin_offsetof(__typeof__(((void)0, *(AS *)0)), a)` is silent in all four.
- `typedef _Atomic struct { char a[3]; } AS;`: GCC sizeof 3 / align 1, Clang 4 / 4.

### B6. Can the header redirect the assertions?
C11 has no way to remove or hide a file-scope tag or typedef at file scope, and the appended text
uses no macro. Measured: a same-named tag in a parameter list does not leak (`sizeof(struct S)`
stays 4; `struct R` declared only in a prototype stays incomplete), with
`-Wvisibility` warnings on the header's own lines. So the file-scope names always refer to what
subc recorded. What can still break the appended text, not by redirecting it:

- `#pragma GCC poison S a` surviving in the preprocessed text: all four error
  (`attempt to use poisoned "S"`). An oracle failure, but reported on the assertion lines.
- `__attribute__((unavailable))` on a typedef, enumeration constant or member: using it is an
  error (GCC: typedef, member, constant; Clang: typedef, constant; not the member in offsetof).
  subc drops the attribute (`Attr.c:382`, ATTR_DROP), so it cannot skip these today.
- `deprecated`: warnings only; the exit status is unaffected. `-w` silences them and keeps the
  static assertion errors.

### B7. Flexible array member
`__builtin_offsetof(struct F, data) == 4` and `sizeof(struct F) == 4` for
`struct F { int n; char data[]; };`: accepted by all four, warning-free.

## `tests/layout/check_parser_layouts.py`
It takes the fixture's C as `utils/measure-layout.py` writes it (`gen_c(fx)` up to
`MEASURE_START`) and appends, per expectation,
`_Static_assert(sizeof(T) == N, "T size");` and `_Static_assert(_Alignof(T) == N, "T align");`,
T being `struct X`, `union X`, `enum X` or a typedef name (objects skipped). No offsetof, no
enum constants; it runs only subc (`-fsyntax-only -ferror-limit=0 --target=...`). Its docstring's
reason (offsetof unsupported) predates the expression parser. `measure-layout.py` itself measures
with `sizeof`, `_Alignof` (`__alignof__` for objects) and `__builtin_offsetof(rt, a.b)`
(measure-layout.py:431-456).

## Recommended emitted forms

    # 1 "subc-assertions"
    _Static_assert(sizeof(struct S) == 48, "sizeof struct S");
    _Static_assert(_Alignof(struct S) == 4, "_Alignof struct S");
    _Static_assert(__builtin_offsetof(struct S, m.c) == 20, "struct S m.c");
    _Static_assert((unsigned long long)(B) == 0xffffffffffffffffULL && ((B) <= 0) == 1, "value B");
    _Static_assert(_Generic(B, int: 1, default: 0), "type B");        /* Clang only */

Reference flags: `-std=c11 -fsyntax-only -x cpp-output -w`, plus `-ferror-limit=0` for Clang.
The type assertions must be separable (their own option or lines that can be filtered), since
GCC fails them.
