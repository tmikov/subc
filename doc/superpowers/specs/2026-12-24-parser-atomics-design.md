# The compiler proper, stage 1.5: atomic types

## Intent

subc is meant to compile itself, and two of its own files need C11's atomics: `FileReader.c`
includes `<stdatomic.h>` for a signal fence, `ParseHostFloat.c` has a `static _Atomic(locale_t)`.
Stage 1 reports `_Atomic` as not supported and predefines `__STDC_NO_ATOMICS__`. This stage adds
atomic types and the header, before function bodies.

The order of the stages, decided by the owner (2026-12-24), each designed, built and landed alone:

- **1.5 (this design): atomics.**
- **2: function bodies,** finished when subc's own sources and the inline functions of the system
  headers parse (inline assembly included, which those have).
- **2.1: real C programs** (such as Lua, zlib, SQLite), subc's trees compared with Clang's.

## Goals

1. **The types.** `_Atomic` as a qualifier and `_Atomic ( type-name )` as a specifier, wherever
   C11 6.7.2.4 and 6.7.3 allow them, for every type they allow, structures and unions included.
2. **Layout** on the four targets, by stage 1's rule: GCC's on Linux, Clang's on macOS, with one
   exception for arrays (see "Layout").
3. **Expressions.** Everything C11 says of atomic operands: lvalue conversion to the unqualified
   non-atomic type, assignment, compound assignment, `++` and `--`, initializers, `_Generic`,
   compatibility and composite types, pointer conversions, casts.
4. **The builtins** `__c11_atomic_*`, checked in full as Clang checks them (so far only their
   argument counts are, as they had no valid operand); `__atomic_*` and `__sync_*` refuse atomic
   operands as in Clang.
5. **`<stdatomic.h>`,** complete by C11 7.17, among subc's own headers.
6. **The macros.** `__STDC_NO_ATOMICS__` is gone; what the header needs is predefined.

## Non-goals

- Code generation: which operations are lock-free instructions and which call a library.
- `<threads.h>`; C23's atomics; `__has_feature(c_atomic)`, which stays 0 like every feature test.
- Checks inside function bodies, which are still skipped: stage 2 makes them.

## Anti-goals

- **A silent wrong layout.** An atomic object whose size or alignment differs from the reference's.
- **`_Atomic` lost on the way.** A type that becomes its non-atomic version anywhere but where C11
  converts it: a code generator would then emit a plain access, a data race nobody is told about.
- **Stage 2 having to change it.** An expression that reads, writes or updates an atomic object
  must show it by its types and nodes alone.

## Constraints

The measured facts are in `doc/superpowers/research/2026-12-24-atomics.md` ("the facts" below).
The rest is stage 1's (`2026-12-19-parser-declarations-design.md`, "Constraints") and `CLAUDE.md`.

## Approaches

- **A, chosen by the owner: a type of its own, as in Clang.** `_Atomic(T)` is a new kind of type
  around `T`. Its size and alignment are its own, `_Atomic T` and `_Atomic(T)` are one type, and
  Clang's diagnostics and spellings follow. Everything that looks into types must know the kind.
- B: a qualifier bit, as in GCC. Less code at first, but no other qualifier changes the layout, so
  every question about size, alignment or compatibility would need an exception.
- C: A for scalars only, atomic structures an error. Enough for subc itself; it leaves C11's
  feature incomplete for little less work.

## Design

### The type

A new kind in the type table, with the type it wraps. The canonical type is unique, so
`_Atomic int` and `_Atomic(int)` are one type. The wrapped type has no qualifiers and is not
atomic. Qualifiers written beside `_Atomic` are on the atomic type (`const _Atomic int` is a
const-qualified atomic type). It prints as Clang prints it: `_Atomic(int)`. Like a pointer, it
keeps the wrapped type as written, for the spelling and for the alignment a typedef gives.

**The two forms have constraints of their own** (C11 6.7.2.4p3, 6.7.3p3), reported with Clang's
texts, `_Atomic cannot be applied to ...`:

- the specifier `_Atomic(T)`: `T` may not be an array, a function, an atomic or a qualified type;
- the qualifier: not on an array or a function type. On a type that a typedef made qualified or
  atomic it is fine: `typedef const int CI; _Atomic CI x;` is a const-qualified atomic `int`, and
  repeating `_Atomic` through a typedef changes nothing (6.7.3p5).

**An atomic type of an incomplete type is a type** (`struct S; _Atomic struct S *p;`,
`_Atomic void *p`): neither constraint forbids it. Its size and alignment are those of the moment
they are asked for, so it is complete when the wrapped type is. An object, a member or a `sizeof`
that needs it complete gets the error the wrapped type would get.

An atomic type is variably modified when the wrapped type is, whatever its size: `_Atomic(int
(*)[n])` is allowed in a prototype and is Clang's `variably modified type declaration not allowed
at file scope` elsewhere, also where Clang folds the bound of a plain pointer to such an array.
Whatever rebuilds a type (a composite type, added qualifiers on an array's elements) rebuilds the atomic type around the new wrapped type.

In a parameter, `int p[_Atomic]` is an `_Atomic(int *)`, as C11 6.7.6.3p7 says.

A bit-field cannot have an atomic type (6.7.2.1p5 leaves it to the implementation; both compilers
refuse it). `restrict` on an atomic pointer is Clang's error: C11 is not clear there.

### What removes what

Three questions, three functions; every caller of today's `QualType_unqualified()` is assigned one:

1. **without `const`, `volatile`, `restrict`:** the atomic type stays. This is what the standard's
   text means where it speaks of qualified versions of a type: parameters in the compatibility and
   the composite of function types (`void f(_Atomic int); void f(int);` conflict, in both
   compilers), assignment to a `const` lvalue, qualifiers of the pointed-to types.
2. **the value type:** the wrapped type, unqualified; of a type that is not atomic, the type
   without qualifiers. The type of every value: the result of reading an lvalue, of an assignment,
   an increment, a cast, a call.
3. **the kind to look at** ("is it a pointer, a structure"): never through an atomic type by
   accident. A caller that means the value asks for the value type first.

Compatible: two atomic types whose wrapped types are; never an atomic and a non-atomic type.
Composite: the atomic type of the composite. So `_Atomic int *` and `int *` are pointers to
incompatible types, with Clang's warnings.

A function's type keeps the return type as declared: `_Atomic int f(void);` and `int f(void);`
conflict, in GCC and in Clang.

### Layout

S and A are the size and the alignment of `T` as named, with what an `aligned` typedef gives it.
The rule was checked against 1081 measurements, without an exception:

| | size of `_Atomic(T)` | alignment |
|---|---|---|
| Linux (GCC): S is 1, 2, 4, 8 or 16 | S | the larger of A and S |
| Linux (GCC): any other S, 0 included | S | A |
| macOS (Clang): S is 0 | 1 | A |
| macOS (Clang): S from 1 to 16 | S rounded up to a power of two | that size, whatever A is |
| macOS (Clang): S above 16 | S | A |

So Clang sets the alignment where GCC only raises it: with `typedef int T aligned(16)`,
`_Atomic(T)` is aligned to 16 on Linux and to 4 on macOS. `aligned`, `_Alignas`, `packed` and
`#pragma pack` outside the atomic type act on it as on any other type of that size and alignment.

**The exception: arrays.** GCC 13 aligns an array of atomics as if its elements were not atomic: in
`struct { char c; _Atomic struct { int a, b; } s[2]; }` it puts `s` at 4, although one such element
is aligned to 8, and then reads `s[0]` with instructions that need 8 (`ldar` on AArch64, which may
trap). No object may be aligned to less than its type (C11 6.2.8), and no system header has such an
array. subc gives an array the alignment of its elements, as Clang does and as C requires. The
layout tests record the difference from GCC. The same holds for GCC's treatment of a qualified
typedef of an atomic type whose alignment was lowered: subc keeps the typedef's alignment.

One more rule for arrays, on Linux. With `typedef int A aligned(16)` one `_Atomic(A)` has the size 4
and the alignment 16 there, as in GCC, and no array can have such elements; yet GCC and Clang both
accept `_Atomic(A) x[2]`, with 8 bytes aligned to 4 (GCC forgets the typedef's alignment, Clang never
gave it to the atomic type). So where the size of `_Atomic(T)`, at most 16, is not a multiple of an
alignment that a typedef gave `T`, the elements of an array are aligned as `_Atomic` of `T` without
that typedef's alignment, by the table: 1 for a structure of 3 characters, 8 for one of 8. In the
other cases the error stays (`size of array element of type ... isn't a multiple of its alignment`):
`T` above 16 bytes, and an `aligned` typedef of the atomic type itself. A single object, a member,
`sizeof` and `_Alignof` of the element's type are not affected.

Two known differences remain on Linux, in code nobody is expected to write. An array of
`typedef _Atomic struct { char a[5]; } B aligned(2)` is that error, though Clang accepts it (its size
is 8) and GCC does (it forgets the alignment). And in an array of `_Atomic C`, where `C` is an
`aligned` typedef of a *qualified* structure of more than 16 bytes, both compilers forget the
typedef's alignment; subc keeps it, as GCC does for a single `_Atomic C`.

### Expressions

An lvalue conversion of an atomic lvalue gives a value of the value type. It is a node, as today,
whose operand has the atomic type. An assignment, a compound assignment, `++` or `--` whose left
operand has atomic type is one atomic store, or one atomic read-modify-write, **sequentially
consistent** (6.5.16.2p3, 6.5.2.4p2); its left operand keeps the atomic type, nothing loads it
apart, and its result has the value type. The initialization of an atomic object is not an atomic
access (7.17.2.1); the declaration or the compound literal shows it. A structure is read, assigned
and passed whole. Access to a member of an atomic structure is Clang's error `accessing a member
of an atomic structure or union is undefined behavior`, where Clang reports it (not in an
unevaluated operand).

The conversions into an atomic destination are checked as into its value type, with Clang's
texts, which name the atomic type in some places and the wrapped one in others, and with the
warnings Clang does not give there (`_Atomic char c = 300;` is silent). The facts list them.

The constant evaluator reads a `const` atomic object where it reads a `const` one today, as Clang
does (GNU folding, not an integer constant expression).

### Where Clang 18 rejects valid C11, or loses an `_Atomic`

subc follows Clang where C leaves a choice. Here it does not: C11 gives the code a meaning, GCC
accepts it, and Clang 18 reports an error or changes the type. **subc does what C11 says:**

| Code | Clang 18 |
|---|---|
| `_Atomic int a = {5};` and any other braces around the initializer of an atomic object, element, member or compound literal, a structure's designators and brace elision included | `illegal initializer type '_Atomic(int)'` |
| `p += 1`, `p -= 1` on an atomic pointer | `invalid operands to binary expression` |
| any use of the value of a call of a function that returns an atomic type, or of a cast to one: `int x = (_Atomic int)4;`, `-f()`, `f().member` | the value has the atomic type, and most uses are errors |
| an atomic type of an incomplete type | `_Atomic cannot be applied to incomplete type` |
| `int p[_Atomic]` in a parameter | the `_Atomic` is dropped silently |
| `void f(); void f(_Atomic char);`, invalid by 6.7.6.3p15 | accepted |
| `void h(int n, int (*_Atomic p)[*]) {}`, invalid by 6.7.6.2p4 (`[*]` in a definition) | accepted |
| `struct { char c; _Atomic struct { char a[3], b; }; }`, an anonymous atomic structure | the `_Atomic` is dropped silently: subc keeps its alignment on Linux, as GCC (size 8, alignment 4), and has Clang's layout on macOS (5 and 1); its members are reached as those of any anonymous structure |
| assignment to an atomic structure with a `const` member, which is not a modifiable lvalue (6.3.2.1p1) | accepted: subc has the error of the plain structure |
| `f().m`, a member of atomic type of a structure that is a value | the value has the atomic type, as in the third row |
| an `_Atomic float` argument in the `...` or without a prototype (6.5.2.2p6) | passed as `float`, not promoted to `double` |
| `+`, `-`, `*`, `[]`, `&` on an `_Atomic void *` | `_Atomic void` is refused: subc treats it as `void *`, as GCC does |

The third row follows defect report 423, which C17 took over: the value of a cast, and of a call,
has the unqualified type (so `_Generic(f(), _Atomic int: 1, int: 2)` is 2, as in GCC). Errors
inside accepted braces are those of the wrapped type. Each row is a named deviation with a test;
any other such case the work finds is handled by the same rule and listed here.

`va_arg(ap, _Atomic int)` is Clang's error (`... is of non-POD type '_Atomic(int)'`, an error by
default) although GCC accepts it: no argument has an atomic type, as the value of an atomic object
has the wrapped one (6.3.2.1p2). After the error the expression is a value of the wrapped type.

Three small ones in the builtins, where Clang's answer looks like an oversight: `__atomic_load` of an
`int (*)[]` is refused, as in GCC; `__atomic_always_lock_free(1ull << 63, 0)` is 0 (Clang's size is
signed); and in `__atomic_always_lock_free(8, ap)` with `ap` an `int *_Atomic` the alignment is that
of `int`, so the answer is 0.

### The builtins

For each `__c11_atomic_*`, as measured in the facts: the kinds of the object (any value for load,
store, exchange, compare-exchange and `init`; integers and pointers for `fetch_add` and
`fetch_sub`, floating too where Clang takes them; integers for the bitwise ones), `const` refused
where Clang refuses it, `volatile` allowed, the operand converted to the value type (`ptrdiff_t`
for pointer arithmetic), the expected value of a compare-exchange a pointer to the value type, the
result's type, and Clang's warnings on constant memory orders that an operation cannot have. The
faults the measurement found in subc's `__atomic_*`, `__sync_*` and fence builtins (the order of two
checks, the missing warnings on memory orders, the lock-free builtins not folded, false warnings
of side effects) are corrected in the same work.

### `<stdatomic.h>` and the macros

The header is subc's own: neither glibc nor the macOS SDK has one. It is built on `__c11_atomic_*`
as Clang's is, with every macro, type and function of C11 7.17. The functions that are not generic
(the fences and those on `atomic_flag`) are declared as well as defined as macros; the generic ones
are macros alone, as 7.17.1p6 allows. subc's other own headers are plain C11 for any compiler; **this one is not:**
only subc and Clang have those builtins. The check of the headers with the building compiler
covers it when that compiler is Clang, and is without it for GCC.

It includes no header. The least and fast types of `<stdint.h>` it needs come from predefined
macros, as in GCC's header, so it works with `-nostdlibinc` and brings no other names in. `Target`
predefines, with values common to GCC and Clang, `__ATOMIC_RELAXED` to `__ATOMIC_SEQ_CST` and
`__GCC_ATOMIC_*_LOCK_FREE` (2 on all four targets); and `__INT_LEASTn_TYPE__`,
`__INT_FASTn_TYPE__` and their unsigned versions, with the types the C library has: GCC's on Linux
(`int_fast16_t` is `long`), Clang's on macOS (`short`). Not `__CLANG_ATOMIC_*`, as subc does not
say it is Clang.

## Testing

- **Layout:** fixtures over sizes, alignments, `aligned` typedefs, members, `packed`,
  `#pragma pack`, `_Alignas` and arrays, measured with GCC and Clang, and their check through the
  parser and through the assertions the real compilers compile. The array exception is recorded
  where the comparison with GCC fails because of it, and nowhere else.
- **The layout assertions go through atomic types** as through pointers and arrays: the size and
  the alignment asserted are those of the atomic type, and the members of an unnamed structure
  inside one (`typedef _Atomic(struct { char c; int i; }) A;`) are asserted on the wrapped
  structure wherever a compiler lets them be named. A test checks which assertions are written,
  not only that a compiler accepts them; what cannot be named is counted, as today.
- **Types:** unit tests of the type table: uniqueness, the three functions of "What removes what",
  compatibility and composites, completion after the atomic type was made, variably modified
  types and their rebuilding through several layers, printing.
- **Typed trees:** the tree of each kind of access is asserted, not only accepted: a load, a
  store, each compound assignment, `++` and `--` before and after, a whole structure read,
  assigned and passed, an initialization, a builtin's arguments, a cast and a call; with the
  type of every node, and that an update has one node with an atomic left operand and no load.
- **Diagnostics:** FileCheck tests whose expected texts are Clang 18's, measured. The deviations
  are tested one by one, against GCC's acceptance.
- **The header:** every type, macro and function of 7.17 used at file scope (`_Static_assert`,
  `sizeof`, `_Generic`, initializers) on the four targets, with wrong uses too; before and after
  `<stdint.h>`, whose types must agree; with `-nostdlibinc`; the same file accepted by Clang with
  subc's header.
- **The system headers:** the four sweeps, with and without the parser. Without
  `__STDC_NO_ATOMICS__` a header may take another path; the reference gets the same macros, so
  nothing but the totals may change, and each change is explained.
- Linux, x86-64 and AArch64, and the Mac through its channel.

## Done when

The goals are tested as above; the sweeps pass on Linux and on macOS; and all of subc's own `.c`
files, `FileReader.c` and `ParseHostFloat.c` included, parse with no error and no warning that
Clang does not give (their bodies skipped), as a test in the suite. Today all but those two do.
Clang's one warning, with subc's macros, is on `INFINITY` in `ConstFloatHost.c`: glibc makes it
`1e10000f` for a compiler that does not say it is GCC.

## Calls made by the author

- The deviations of "Where Clang 18 rejects valid C11, or loses an `_Atomic`".
- **The array exception to the owner's layout rule** ("Layout"): GCC's layout there would make a
  code generator's atomic accesses trap.
- `restrict` on an atomic pointer follows Clang, as C11 is unclear.
- Which macros are predefined, and that the header includes no other.
- The check of subc's own sources becomes a test now, not in stage 2: it needs nothing more, and
  stage 2 starts with it.

## Left to the builder

- Where the code goes, and how the fixtures' format and the layout assertions spell an atomic type.
- Texts of diagnostics that this design does not name: Clang 18's.
