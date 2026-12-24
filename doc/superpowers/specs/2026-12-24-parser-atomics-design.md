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
2. **Layout** on the four targets, by stage 1's rule: GCC's on Linux, Clang's on macOS.
3. **Expressions.** Everything C11 says of atomic operands: lvalue conversion to the unqualified
   non-atomic type, assignment, compound assignment, `++` and `--`, initializers, `_Generic`,
   compatibility and composite types, pointer conversions, casts.
4. **The builtins** `__c11_atomic_*`, which stage 1 checks but which so far had no valid operand;
   `__atomic_*` and `__sync_*` refuse atomic operands as in Clang.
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

Those of stage 1 (`2026-12-19-parser-declarations-design.md`, "Constraints") and `CLAUDE.md`.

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

A new kind in the type table, with the type it wraps. It is unique, so two spellings give one
type. The wrapped type is unqualified and not atomic. Qualifiers written beside `_Atomic` are on
the atomic type (`const _Atomic int` is a const-qualified atomic type). It prints as Clang prints
it: `_Atomic(int)`.

Clang's constraints, with its texts: `_Atomic cannot be applied to` an array, function, incomplete,
atomic or qualified type; a bit-field cannot have an atomic type (C11 leaves that to the
implementation; both compilers refuse it).

### Layout

Measured with GCC 13 and Clang 18 on the four targets, for a type of size S:

| | macOS (Clang) | Linux (GCC) |
|---|---|---|
| scalar types, `_Complex` included | S rounded and aligned as below | the same |
| S is 1, 2, 4, 8 or 16 | alignment raised to S | the same |
| another S below 16 | size and alignment rounded up to the next power of two | that of the type |
| S above 16 | that of the type | the same |
| S is 0 (GNU's empty structure) | size 1, alignment 1 | that of the type |

GCC and Clang differ only on Linux, in the third and fifth rows: `_Atomic struct { char a[3]; }`
is 3 bytes aligned to 1 in GCC and 4 aligned to 4 in Clang. The plan measures the combinations the
table does not settle (typedefs with `aligned`, packed and over-aligned structures, atomic members
of packed structures, arrays of atomics) and adds all of them to `tests/layout/fixtures.txt`.

### Expressions

Reading an atomic lvalue gives a value of the wrapped type. That conversion is a node, as today;
its operand's type says that the read is atomic. An assignment, a compound assignment, `++` or
`--` whose left operand has atomic type is an atomic store or update; its result has the wrapped
type. An atomic structure is read, assigned and passed whole. Access to a member of one is
Clang's error `accessing a member of an atomic structure or union is undefined behavior`, where
Clang reports it (not in an unevaluated operand).

### Where Clang 18 rejects valid C11

subc follows Clang where C leaves a choice. Here it does not: GCC accepts these, C11 gives them a
meaning, and Clang 18 reports an error. **subc accepts them:**

| Code | Clang 18 |
|---|---|
| `_Atomic int a = {5};` | `illegal initializer type '_Atomic(int)'` |
| `_Atomic struct S s = {1, 2};` | the same, with `'_Atomic(struct S)'` |
| `_Atomic(int *) p; ... p += 1;` | `invalid operands to binary expression` |
| `int x = (_Atomic int)4;` | the cast, like a call of a function returning an atomic type, gives an atomic value that nothing can use |

In the last case the result has the wrapped type, as in GCC. (C11 6.5.4 is not explicit; C17, by
defect report 423, is: the value of a cast, and what a function returns, is unqualified.) Each is
a named deviation with a test. Any other such case the work finds is handled by the same rule and
listed here.

### `<stdatomic.h>` and the macros

The header is subc's own: neither glibc nor the macOS SDK has one. It is built on `__c11_atomic_*`
as Clang's is, and it includes the C library's `<stdint.h>` for the types of `atomic_int_least8_t`
and the like, as Clang's does. subc's other own headers are plain C11 for any compiler; **this one
is not:** only subc and Clang have those builtins. So the check of the headers with the building
compiler covers it when that compiler is Clang, and is without it for GCC.

`Target` predefines what both GCC and Clang do and the header needs: `__ATOMIC_RELAXED` to
`__ATOMIC_SEQ_CST`, and `__GCC_ATOMIC_*_LOCK_FREE`, each 2 on all four targets. Not
`__CLANG_ATOMIC_*`, as subc does not say it is Clang.

## Testing

- **Layout:** the fixtures, measured with GCC and Clang, and their check through the parser and
  through the assertions the real compilers compile.
- **Types and expressions:** unit tests of the type table, and FileCheck tests whose expected
  diagnostics are Clang 18's, measured. The deviations are tested against GCC's acceptance.
- **The header:** every type, macro and generic function of 7.17 used at file scope
  (`_Static_assert`, `sizeof`, `_Generic`, initializers) on the four targets; the same file
  accepted by Clang with subc's header.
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

- The deviations of "Where Clang 18 rejects valid C11".
- Which macros are predefined.
- The check of subc's own sources becomes a test now, not in stage 2: it needs nothing more, and
  stage 2 starts with it.

## Left to the builder

- Where the code goes, and how the fixtures' format and the layout assertions spell an atomic type.
- Texts of diagnostics that this design does not name: Clang 18's.
