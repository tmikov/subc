# Types and layout — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The compiler proper's representation of C11 types, with the four targets' sizes and alignments, compatibility and composite types, and the layout of structures, unions and enumerations (bit-fields, flexible arrays, `_Alignas`, `aligned`, `packed`, `#pragma pack`), matching the reference compilers on the measured fixtures (213 at the end of the part). No parser yet: tests build types directly, and the layout tests read a fixture file.

**Architecture:** A `TypeTable` per compilation owns unique `Type` objects in an arena; a `QualType` is a type pointer plus qualifier bits, passed by value. Typedefs are sugar objects over their underlying type; a typedef with an `aligned` attribute is an attributed typedef whose alignment layout honours. Records and enumerations are created incomplete and completed with their members; completion computes the layout from the members, their attributes and the `#pragma pack` state (a small `PragmaPack` stack the parser will drive in part 5). `Target` gains the few layout facts it lacks.

**Tech Stack:** C11 as the project builds it, CMake + Ninja, the unit tests in `tests/unit`, Python 3 for the measurement tool, GCC 13, `aarch64-linux-gnu-gcc` and Clang 18 (`--target=` for all four targets) as oracles.

**Spec:** `doc/superpowers/specs/2026-12-19-parser-declarations-design.md`: goals 1-2, "Approaches: Types", "Types and layout", "Testing" (the bit-field matrix), "The build order" part 3. **The measured facts:** `doc/superpowers/research/2026-12-19-layout-facts.md` (committed with this plan; its paths under `/tmp/p3research` name the files this plan imports). The spec wins over this plan and the facts; report any disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function, field and type, private fields end in `_`, allocate with the `xmalloc` family or the compilation's `BumpAlloc`, `Type_init`/`Type_done` on storage the caller gives. New modules are added as `CLAUDE.md` ("Adding a module") says. All new code is in `c99core`.
- `c99core` never touches the file system or process-wide state and has no mutable global state: two compilations alive in one process must not interfere.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang. The code is also built with Apple clang 21: initialize every local whose address is passed to a function taking a pointer to const; name nothing `TARGET_OS_*`.
- No host `__int128` or `long double` arithmetic in the compiler's own code: sizes and offsets are `uint64_t`; values of enumeration constants use the `EnumValue` of Task 4.
- Run `./utils/format.sh` before each commit. No line over 100 columns, except RUN and CHECK lines.
- Comments and the names of tests describe the code. They do not refer to a plan, a task, a review, a stage or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- After every commit, test-only ones included: the gcc build and the clang build (`CC=clang cmake -S . -B /tmp/sdd-clang-build -G Ninja -DCMAKE_BUILD_TYPE=Debug`) have no warning, and all tests pass with both.
- Commit only your task's files with `git add <paths>`. Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.
- **The oracle:** the measured results in `tests/layout/expected.txt` (Task 1), produced by `utils/measure-layout.py` from GCC and Clang: on the Linux targets GCC's result where the two differ (the design's layout rule), on the macOS targets Clang's. A layout row that subc cannot meet is reported, never edited by hand.
- **The facts document is a measurement, not a specification of the algorithm:** where its prose (section 4.1 in particular) disagrees with a measured fixture, the fixture wins. Known errors in it: a packed bit-field's alignment is 1 *bit*, not 1 byte (so `packed { unsigned char a:6; unsigned char b:4; }` puts `b` at bit 6, bytes `c0 03` in both compilers); the interactions of `packed` with `#pragma pack` and with a raised typedef need their own fixtures (Task 1 adds them). Clang's source the facts quote is in `/tmp/p3research/src` (Clang 18's `RecordLayoutBuilder.cpp`): when in doubt for the macOS targets, it is the reference; GCC's measured behaviour for the Linux targets.
- Every existing test passes without being edited, except the tests a task names.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
ctest --test-dir cmake-build-debug --output-on-failure
python3 -B utils/measure-layout.py tests/layout/fixtures.txt --expect /tmp/expected.txt   # Task 1
```

## Review Focus

- **The one ABI rule that differs between the four targets:** unnamed bit-fields (zero-width or not) contribute their type's alignment to the record only on Linux AArch64 (`struct { char a; int :0; char b; }` is 8/4 there and 5/1 on the other three; a zero-width field keeps its alignment there even under `packed` or `#pragma pack(1)`). Task 5.
- **`#pragma pack` against `packed` and `aligned`:** `#pragma pack` caps `aligned` and `_Alignas` on members but not `aligned` on the record; inside a `packed` record a member's `aligned(N)` is honoured and can lower an `int` to 2; any `#pragma pack(N)`, even 8 or 16, turns off the bit-field straddle rule. Tasks 4 and 5.
- **Typedefs that change alignment:** `typedef int T __attribute__((aligned(1)))` makes `struct { char a; T b; }` 5/1; a raised typedef bit-field is placed at its alignment by GCC (Linux) but not by Clang (macOS); the typedef sugar is kept for diagnostics, and the canonical type keeps the alignment (TY_ALIGNED). Tasks 2, 4, 5.
- **Compatibility of the types the system headers redeclare:** arrays of unknown and known size, unprototyped and prototyped functions (with default argument promotions), parameters adjusted from arrays and functions, qualifiers on parameters, enums and their compatible integer type, the composite type of each. Task 3.
- **Records that are empty, end in a flexible array, contain zero-length arrays or nest a record with a flexible array:** sizes 0, offsets without size, a flexible-array record inside another counted by its size. Task 4.

---

### Task 1: The target's layout facts, and the measured fixtures

**Files:**
- Modify: `src/Target.h`, `src/Target.c`, `tests/unit/test_target.c`
- Create: `utils/measure-layout.py` (from `/tmp/p3research/measure.py`, with its options and file names made those of this repository), `tests/layout/fixtures.txt` (from `/tmp/p3research/fixtures.txt`), `tests/layout/expected.txt` (generated by the script with `--expect`), and a short section in `CLAUDE.md` (the commands block: how to regenerate the expectations; the Layout section: the tool and the two files)

**Interfaces:**
- Produces, in `Target` (doc-comment each field with its values on the four targets):
  - `unsigned char longDoubleAlign` (16, 16, 8, 16 for x86_64-linux-gnu, aarch64-linux-gnu, arm64-apple-macos, x86_64-apple-macos); every other scalar's alignment equals its size on all four, so no field for those: say so in `Target.h`.
  - `unsigned char int128Size`, `int128Align` (16 and 16 on all four).
  - `TargetVaListKind vaListKind`: `TARGET_VA_LIST_X86_64_SYSV` (both x86-64 targets), `TARGET_VA_LIST_AAPCS64` (Linux AArch64), `TARGET_VA_LIST_CHAR_PTR` (Apple arm64).
  - `bool unnamedBitFieldAffectsAlign` (true only for aarch64-linux-gnu).
  - `unsigned char defaultAttributeAligned` (16 on all four: `aligned` without an argument).
- `utils/measure-layout.py` keeps the research script's behaviour: it reads the fixture format of the facts document (section 6.1), generates C, compiles for the four targets with Clang and the two Linux ones with GCC, reads the data from the assembler output, cross-checks Clang's bit-fields against its record dump in a separate run, and writes the expectation file. It is a developer tool (not run by `ctest`: it needs the cross compilers); `CLAUDE.md` says how to run it and that `tests/layout/expected.txt` is its output, never edited by hand.
- **Hardening.** The research script turns any exception into an expected "error" (with `PATH=/nonexistent` it exits 0 and writes `expect … error`). The imported one tells apart: a fixture the compilers reject (an `error` expectation, only when every compiler that ran printed a diagnostic for the fixture's source and returned non-zero), a tool failure (compiler missing or crashing), missing or malformed assembler data, a non-contiguous bit-field, and a mismatch with Clang's record dump; any of the last four ends the run with a non-zero status and no output file. Rows (a test of the script with `python3 -B`, run by hand or by a small ctest test that needs only Python and a fake compiler: your call, documented): a missing compiler, a compiler that prints nothing, a fixture both compilers reject.
- **The fixture format grows** (and the generator and the reader with it, the same attachment rules on both sides): `pack ...` lines may appear **inside** a record, between members (GCC uses the state at the record's closing brace, Clang the state at its opening; the expectations record each compiler's result per target as usual); attributes on a nested record's `end` line are split: `packed` and `aligned` written before the member name attach to the anonymous record type (C: after its closing brace), those after the name to the member (`end [TYPEATTR...] [NAME[DIM]... [MEMBERATTR...]]`); `alignas(N)` always attaches to the member, named or anonymous (C: `_Alignas(8) struct { char b; };` is a member specifier: `char a; _Alignas(8) struct { char b; }; char c` is 16/8, `b@8`, **`c@9`** in both compilers, a new fixture); `enum TAG [packed] [aligned(N)] V...` (an aligned enumeration: Clang 18 gives `enum E { A = 1 } __attribute__((aligned(16)))` 4/16 and `struct { char a; enum E b; }` 32 bytes, GCC 4/4 and 8); `object` lines keep their attributes.
- **New fixtures** (added to `tests/layout/fixtures.txt`, measured): a packed record with `unsigned char a:6; unsigned char b:4` (b at bit 6); `#pragma pack(2)` with a packed record `{ char a; unsigned int b:3; }` (2/2 in both); a raised typedef bit-field `{ char a; T b:3; char c; }`, `T` = `int aligned(8)`, in a packed record (3/1, `c@2` in both), as a packed field (3/1, `c@2`), and under `pack(2)` (4/2, `b` at bit 8, `c@2`); `pack(1)` at the opening and `pack()` before the second member (GCC 8/4, Clang 5/1), and the reverse direction; `char a; pack(1) int b; pack() char c` (GCC 12/4 `b@4 c@8`: the closing state decides, not each member's); the same inside a nested record; the anonymous member `struct { char x; int b; } __attribute__((packed));` (6/1, `b@2`) against the same with `packed` on the member after its name; an aligned enumeration as an ordinary member and as a bit-field type; and whatever else the review of the algorithm in Task 5 shows to be missing.

**Rows:** `test_target.c` asserts the new fields for each of the four targets. Run the hardened script on the imported fixtures and show that its output for them equals the imported `expected.txt` (`diff`), that it reports the three GCC/Clang differences of the facts (section 4.4), and the new fixtures' results; then commit the regenerated `expected.txt` with every fixture. The reader of Task 4 checks the number of fixtures and the exact set of fixtures expected to be errors, so a fixture silently turned into an error fails the tests.

- [ ] **Step 1:** Write the target rows; see them fail.
- [ ] **Step 2:** Add the fields and their values; import the script and the two files; update `CLAUDE.md`.
- [ ] **Step 3:** Regenerate `expected.txt` with the imported script and diff it with the imported copy (identical).
- [ ] **Step 4:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 5:** Commit — `Target, utils: The layout facts of the targets, and the measured fixtures`.

### Task 2: The type table

**Files:**
- Create: `src/Type.h`, `src/Type.c` (split by concern if past about 1000 lines), `tests/unit/test_type.c` (registered in the three places)

**Interfaces:**
- Produces, in `src/Type.h` (names may be refined by the builder; the information and the operations are fixed):

```c
/// The kind of a type. Integer kinds in rank order.
typedef enum TypeKind {
  TY_VOID, TY_BOOL, TY_CHAR, TY_SCHAR, TY_UCHAR, TY_SHORT, TY_USHORT, TY_INT, TY_UINT,
  TY_LONG, TY_ULONG, TY_LLONG, TY_ULLONG, TY_INT128, TY_UINT128,
  TY_FLOAT, TY_DOUBLE, TY_LDOUBLE,
  TY_COMPLEX,   // of a real floating or (GNU) integer type
  TY_POINTER, TY_ARRAY, TY_FUNCTION,
  TY_STRUCT, TY_UNION, TY_ENUM,
  TY_ALIGNED,   // canonical: a type with an alignment an `aligned` attribute gave it
  TY_TYPEDEF,   // sugar: a named alias
} TypeKind;

/// Qualifier bits of a QualType.
enum { QUAL_CONST = 1, QUAL_VOLATILE = 2, QUAL_RESTRICT = 4 };

/// A type with its qualifiers, passed by value. Accessed only through the functions below.
typedef struct QualType { const struct Type *type; unsigned quals; } QualType;

void TypeTable_init(TypeTable *tt, const Target *target, BumpAlloc *alloc);
void TypeTable_done(TypeTable *tt);
QualType TypeTable_builtin(TypeTable *tt, TypeKind kind);          // void .. long double
QualType TypeTable_complex(TypeTable *tt, TypeKind elementKind);
QualType TypeTable_pointer(TypeTable *tt, QualType pointee);
/// The bound of an array type.
typedef enum ArrayBound {
  ARRAY_BOUND_CONSTANT,   // T[N]
  ARRAY_BOUND_UNKNOWN,    // T[]: incomplete
  ARRAY_BOUND_STAR,       // T[*]: a VLA of unspecified size, prototype scope only
  ARRAY_BOUND_VARIABLE,   // T[e], e not an integer constant expression: a VLA
} ArrayBound;
/// A constant or unknown bound array is unique like every other type. A VLA is not: each call
/// with ARRAY_BOUND_VARIABLE makes a new type holding \p sizeExpr, an opaque pointer the
/// caller owns (part 6's expression node), and two such types are compatible but never the
/// same type. Qualifiers of \p elem stay on the element; a qualified array asked for by a
/// caller is normalized (QualType_withQuals on an array moves the bits to the element, C11
/// 6.7.3p9).
QualType TypeTable_array(TypeTable *tt, QualType elem, ArrayBound bound, uint64_t size,
                         const void *sizeExpr);
/// \p params are the parameter types as written; the function type stores them adjusted
/// (array to pointer, function to pointer, top-level qualifiers dropped: C11 6.7.6.3p7-8,
/// 6.7.6.3p15). prototyped false is `T f()`: no parameter information.
QualType TypeTable_function(TypeTable *tt, QualType ret, const QualType *params,
                            size_t count, bool variadic, bool prototyped);
/// A typedef named \p name of \p underlying; \p align is 0, or the alignment in bytes an
/// `aligned` attribute gave it (raising or lowering): then the typedef's underlying type is
/// the TY_ALIGNED type of \p underlying with that alignment, which is canonical (layout keeps
/// it), while compatibility looks through it (Task 3).
QualType TypeTable_typedef(TypeTable *tt, const UniqString *name, QualType underlying,
                           unsigned align);
/// The built-in typedef __builtin_va_list of the target (and __int128_t, __uint128_t).
QualType TypeTable_vaList(TypeTable *tt);
/// A new structure, union or enumeration type, incomplete (Task 4 completes them). Tags are
/// unique by identity: two calls give two types.
QualType TypeTable_newRecord(TypeTable *tt, bool isUnion, const UniqString *tag);
QualType TypeTable_newEnum(TypeTable *tt, const UniqString *tag);

QualType QualType_canonical(QualType t);   // typedef sugar removed (TY_ALIGNED kept),
                                           // qualifiers merged
bool QualType_isComplete(QualType t);
/// Whether \p t has a size known at compile time (false for a VLA or an array of VLAs).
bool QualType_hasConstantSize(QualType t);
uint64_t QualType_sizeOf(QualType t);      // asserts a complete object type of constant size
unsigned QualType_alignOf(QualType t);     // honours TY_ALIGNED

/// Read-only structure: what parts 5-7 traverse. Each returns the canonical components.
QualType PointerType_pointee(QualType t);
QualType ArrayType_element(QualType t);
ArrayBound ArrayType_bound(QualType t); uint64_t ArrayType_size(QualType t);
const void *ArrayType_sizeExpr(QualType t);
QualType FunctionType_return(QualType t); size_t FunctionType_paramCount(QualType t);
QualType FunctionType_param(QualType t, size_t i); bool FunctionType_isVariadic(QualType t);
bool FunctionType_isPrototyped(QualType t);
const UniqString *TagType_tag(QualType t);   // NULL for an anonymous record or enumeration
/// Print \p t as Clang prints it in diagnostics ('const int *', 'size_t' (aka 'unsigned
/// long'), 'int (*)(char)', 'struct S', 'int[3]').
void QualType_print(QualType t, StringBuffer *out);
```

**The rules.**
- Every distinct type structure exists once: asking twice for "pointer to const int" gives the same `Type *` (hash-consed in the table; records and enumerations are unique by identity, not by structure). Two `QualType`s are the same type iff their canonical forms are equal (`type` and `quals`).
- Sizes and alignments from `Target`: integer sizes from the existing fields, `__int128` from `int128Size`/`int128Align`, `long double` from `longDoubleSize`/`longDoubleAlign`, everything else size = alignment; a complex type has twice its element's size and its element's alignment (facts section 1); `_Bool` 1/1; pointers `pointerSize`.
- `__builtin_va_list` per `vaListKind` (facts section 2): on x86-64 an array of one built-in `struct __va_list_tag` (members `gp_offset`, `fp_offset` `unsigned int`, `overflow_arg_area`, `reg_save_area` `void *`; 24/8), on Linux AArch64 the built-in `struct __va_list` (`__stack`, `__gr_top`, `__vr_top` `void *`, `__gr_offs`, `__vr_offs` `int`; 32/8), on Apple arm64 `char *`. The built-in record tags are not visible to programs (part 5 must not find them by name). The record types are built with Task 4's record API once it exists; until then this task may build them with an internal helper that Task 4 replaces, as long as the rows pass.
- The attributed typedef: `QualType_alignOf` of a typedef with `align` is that alignment (lower or higher than the underlying type's); `QualType_sizeOf` is the underlying size (`typedef int I __attribute__((aligned(16)))` is 4/16, as both compilers give). Its canonical type is the TY_ALIGNED type (unique per underlying type and alignment): `int` and the canonical type of `I` differ, so layout can tell them apart through arrays, pointers' pointees, qualifiers and members. Parameter names and qualifiers that matter only to a declaration are not part of a function type.

**Rows** (`tests/unit/test_type.c`, for each of the four targets where a value depends on the target):

| Case | Expected |
|---|---|
| the size and alignment of every scalar kind and of each complex | facts section 1, table, per target |
| `pointer(const int)` twice | the same `Type *` |
| `pointer(int)` vs `pointer(const int)` | different |
| `array(const int, 3)` and `withQuals(array(int, 3), CONST)` | the same canonical type (qualifier on the element) |
| `function(int, {int[3], const char, int(void)}, ...)` | parameters stored as `int *`, `char`, `int (*)(void)` |
| `typedef size_t = unsigned long`: canonical, print | `unsigned long`; prints `size_t` and, where Clang does, `'size_t' (aka 'unsigned long')` |
| `typedef I = int aligned(1)`, `aligned(16)` | 4/1, 4/16; canonical TY_ALIGNED over `int`, not `int` |
| `const I` and `array(I, 2)` with `I` aligned(1) | the alignment kept (1) through the qualifier and as the element |
| `array(int, VARIABLE, e1)` twice with different `e1`, `e2` | two different types, `hasConstantSize` false, `sizeExpr` returns each |
| `pointer(array(int, VARIABLE, e))`, `array(array(int, STAR), 3)` | built; `hasConstantSize` false for the arrays |
| `newRecord(false, "S")` twice; `newEnum("E")` | different types each; incomplete; print `struct S`, `enum E` |
| `__builtin_va_list` on each target | size, alignment, shape and member offsets of facts section 2 |
| `QualType_print` of `int (*)(char)`, `char *const *`, `int[3]`, `int (*)[3]`, `struct S *`, `int[*]` | Clang's spellings |
| the accessors on a function, a pointer, each kind of array, a tag | the components given at construction |
| two type tables over one target, alive at once | independent (no shared state) |

- [ ] **Step 1:** Write the rows; see them fail.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `Type: The type table, qualifiers, typedefs and the targets' scalar types`.

### Task 3: Compatibility and composite types

**Files:**
- Modify: `src/Type.h`, `src/Type.c` (or a new `src/TypeCompat.c`); `tests/unit/test_type.c` (or a new `tests/unit/test_type_compat.c`, registered)

**Interfaces:**

```c
/// C11 6.2.7: whether \p a and \p b are compatible (qualifiers must match exactly).
bool QualType_compatible(QualType a, QualType b);
/// The composite type of two compatible types (C11 6.2.7p3).
QualType TypeTable_composite(TypeTable *tt, QualType a, QualType b);
```

**The rules** (C11 6.2.7, 6.7.2.2p4, 6.7.3p10, 6.7.6.1p2, 6.7.6.2p6, 6.7.6.3p15; Clang's behaviour where C11 leaves a choice):
- Same canonical type: compatible. Qualifiers must be the same set.
- Pointers: compatible pointees with the same qualifiers.
- Arrays: compatible elements; sizes equal when both are known; unknown (or variable) size is compatible with any size. Composite: the known size.
- Functions: compatible return types; both prototyped: same count, same variadic, each parameter compatible after adjustment, ignoring top-level qualifiers; one unprototyped (`T f()`) and the other prototyped: compatible iff the prototype is not variadic and each parameter type is compatible with its default argument promotion (C11 6.7.6.3p15: `float` and `char`, `short` parameters are not); both unprototyped: compatible returns. Composite: the prototype, with composite parameter types.
- Enumerations: an enumeration type is compatible with its compatible integer type; two different enumerations are not compatible with each other. (The enumeration rows are in Task 4, which completes enumerations.)
- TY_ALIGNED is looked through: `int` and an aligned typedef of `int` are compatible. `TypeTable_composite(tt, a, b)` merges as Clang 18's `mergeTypes` does, with `b` preferred: for two declarations of an object, `a` is the earlier declaration's type and `b` the later one's (Clang prefers the later); for a function, `a` is the later and `b` the earlier (Clang prefers the earlier). The alignment that `aligned` typedefs gave comes from the side Clang keeps: `typedef int T __attribute__((aligned(1)));` / `extern T x; extern int x;` gives `_Alignof(__typeof__(x)) == 4`, `extern int y; extern T y;` gives 1, `void f(T *); void f(int *);` gives `void (T *)`; at each pointer, array and function, the side whose part already is the composite part apart from alignment, else a new type without an alignment of its own. The rest of the composite as C11 says.
- Arrays with a VLA bound: compatible with any array of compatible element type (C11 6.7.6.2p6: the behaviour is undefined if the sizes differ at run time); the composite has the constant bound of either (C11), else the VLA of either (of two VLAs, the preferred side's), else `[*]` if either has it; `[*]` is compatible with any bound.
- Records and enumerations: compatible only with themselves within one translation unit.
- `char`, `signed char`, `unsigned char` are three incompatible types; `int` and `signed int` are one.

**Rows** (each pair, both directions for compatibility; composite where compatible, in the order given, earlier first):

| a | b | Compatible | Composite |
|---|---|---|---|
| `int[]` | `int[3]` | yes | `int[3]` |
| `int[2]` | `int[3]` | no | |
| `int (*)[]` | `int (*)[5]` | yes | `int (*)[5]` |
| `int f()` | `int f(int)` | yes | `int (int)` |
| `int f()` | `int f(char)` | no (promotion) | |
| `int f()` | `int f(float)` | no | |
| `int f()` | `int f(int, ...)` | no | |
| `int (int)` | `int (const int)` | yes | `int (int)` |
| `int (int[])` | `int (int *)` | yes | |
| `int (int (*)[])` | `int (int (*)[4])` | yes | `int (int (*)[4])` |
| `const int` | `int` | no | |
| `char` | `signed char` | no | |
| `long` | `long long` | no (distinct types, though the same size) | |
| `size_t` (typedef) | `unsigned long` | yes | the typedef's canonical type |
| `void (*)(void)` | `void (*)()` | yes | `void (*)(void)` |
| `int` (earlier) | aligned(1) typedef of `int` (later) | yes | the TY_ALIGNED type (alignment 1) |
| aligned(1) typedef of `int` (earlier) | `int` (later) | yes | `int` (alignment 4) |
| aligned(1) typedef (earlier) | aligned(2) typedef of `int` (later) | yes | alignment 2 |
| `int[e]` (VLA) | `int[3]` | yes | `int[3]` |
| `int (*)[e]` | `int (*)[*]` | yes | |

- [ ] **Step 1:** Write the rows; see them fail.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `Type: Compatibility and composite types`.

### Task 4: Records, enumerations, the pack state and the fixture reader

**Files:**
- Modify: `src/Type.h`, `src/Type.c` (or new `src/RecordLayout.c`, `src/RecordLayout.h`)
- Create: `src/PragmaPack.h`, `src/PragmaPack.c` (the stack of `#pragma pack`), `tests/unit/LayoutFixture.h`, `tests/unit/LayoutFixture.c` (the test-only reader of `tests/layout/expected.txt`), `tests/unit/test_record_layout.c`, `tests/unit/test_pragma_pack.c` (registered); the path of `tests/layout/expected.txt` reaches the tests through a compile definition in `tests/unit/CMakeLists.txt`

**Interfaces:**

```c
/// A member of a record being completed.
typedef struct RecordMember {
  const UniqString *name;    // NULL for an unnamed bit-field or an anonymous record member
  QualType type;
  int bitWidth;              // -1 if not a bit-field
  unsigned alignedAttr;      // 0, or the N of aligned(N) on the member (defaultAttributeAligned
                             // for `aligned` without an argument)
  unsigned alignas;          // 0, or the _Alignas value
  bool packed;               // packed on the member
} RecordMember;

/// Attributes of a record definition, and the #pragma pack state at its opening brace and at
/// its closing brace. Which one decides is the target's rule (measured): on the Linux targets
/// the closing brace's (GCC lays the record out at its end: `struct S { char a; #pragma
/// pack(1) int b; #pragma pack() char c; }` is 12/4 there, and `#pragma pack(1)` / `struct T
/// { char a; #pragma pack() int b; }` is 8/4), on the macOS targets the opening brace's
/// (Clang packs both by the opening state: T is 5/1; measure S with Clang and pin it).
typedef struct RecordAttrs {
  bool packed; unsigned alignedAttr; unsigned pragmaPackAtOpen; unsigned pragmaPackAtClose;
} RecordAttrs;

/// Lay out and complete a record made by TypeTable_newRecord() (Task 2). The members are
/// copied into the table's arena; the caller's array need not outlive the call.
void TypeTable_completeRecord(TypeTable *tt, QualType record, const RecordMember *members,
                              size_t count, const RecordAttrs *attrs);
/// The members in declaration order, unnamed bit-fields and anonymous members included, with
/// their attributes and layout: what positional initializers, the dump and the layout
/// assertions traverse.
size_t RecordType_memberCount(QualType record);
const RecordMember *RecordType_member(QualType record, size_t i);
uint64_t RecordType_memberBitOffset(QualType record, size_t i);
/// The member named \p name, searching anonymous members: the path of member indices from
/// \p record to it (at most \p maxDepth), and its bit offset from the start of \p record;
/// false if none.
bool RecordType_findMember(QualType record, const UniqString *name, size_t *path,
                           size_t maxDepth, size_t *depth, uint64_t *bitOffset);

/// The value of an enumeration constant as part 4's evaluator gives it: 128 bits, two's
/// complement, and whether its type is unsigned.
typedef struct EnumValue { uint64_t lo, hi; bool isUnsigned; } EnumValue;
/// Complete an enumeration made by TypeTable_newEnum() (Task 2) with the constants' values;
/// \p packed and \p alignedAttr for its attributes. Sets the compatible integer type and gives
/// back each constant's type in \p constTypes. Values beyond 64 bits are accepted, as both
/// compilers accept them, with the layout policy applied explicitly: the compatible type is
/// chosen as GCC chooses it on the Linux targets (with no negative value the first of
/// `unsigned int`, `unsigned long`, `unsigned __int128` holding all values; with a negative
/// value `int`, `long`, `__int128`: `{-1, 0xffffffffffffffffUL}` is `__int128`, 16/16) and as
/// Clang chooses it on the macOS targets (`long long` or `unsigned long long` beyond `long`'s
/// range, the values then truncated to 64 bits). Each constant's type and value are Clang's on
/// every target, whatever the Linux compatible type: `int` if its value fits `int`, else the
/// type Clang chooses for the enumeration (`long long` or `unsigned long long` for values
/// beyond `long`), the value converted to that type (Clang 18 on all four targets: `enum E {
/// A=-1, B=0xffffffffffffffffUL }` gives `B` type `long long`, value -1; `enum F {
/// C=((__int128)1<<100) }` gives `C` type `unsigned long long`, value 0). \p constTypes and
/// \p constValues receive them. \p warning receives Clang's warning text when Clang gives one
/// (`enumeration values exceed range of largest integer` for a negative value with one above
/// LLONG_MAX), empty otherwise; part 5 reports it.
void TypeTable_completeEnum(TypeTable *tt, QualType en, const EnumValue *values, size_t count,
                            bool packed, unsigned alignedAttr, QualType *constTypes,
                            EnumValue *constValues, StringBuffer *warning);
QualType EnumType_compatibleType(QualType en);
/// The alignment of an enumeration type: its compatible type's, raised by `aligned` on the
/// definition on the macOS targets (Clang: 4/16 for `aligned(16)`); on the Linux targets GCC
/// ignores the attribute there (4/4) and so does subc.
unsigned EnumType_align(QualType en);

/// The alignment of an object (a variable) of type \p t with an `aligned(N)` (0: none) and an
/// `_Alignas(N)` (0: none) on its declaration: `aligned` sets it both ways (`int o
/// __attribute__((aligned(1)))` has alignment 1 in both compilers), `_Alignas` only raises it
/// (lowering is a constraint violation part 5 reports). The fixture reader uses this for
/// `object` lines.
unsigned TypeTable_objectAlign(TypeTable *tt, QualType t, unsigned alignedAttr,
                               unsigned alignas);

/// The #pragma pack state of one translation unit.
void PragmaPack_init(PragmaPack *pp);
void PragmaPack_done(PragmaPack *pp);
/// Apply one action (TokenStream's PragmaPackAction with its value and label); reports Clang's
/// warnings through \p sm at \p loc (pop on an empty stack, a value
/// not 1/2/4/8/16, and `show`'s `value of #pragma pack(show) == N`).
void PragmaPack_apply(PragmaPack *pp, SourceMgr *sm, SMLoc loc, PragmaPackAction action,
                      bool hasValue, unsigned value, const UniqString *label);
unsigned PragmaPack_current(const PragmaPack *pp);   // 0: no packing
```

**The rules** (facts section 3, all four targets; bit-fields are Task 5: in this task a record with a bit-field asserts):
- Members in order; each at the next offset aligned to its alignment: the type's alignment (an attributed typedef's own), raised by `aligned(N)` and `_Alignas` on the member, lowered to 1 by `packed` on the member or the record (but inside a packed record a member's `aligned(N)` and `_Alignas(N)` are honoured, and `aligned(2)` lowers an `int` to 2); then capped by `#pragma pack` (which also caps `aligned` and `_Alignas` on members). The record's alignment: the largest member alignment, raised (never capped) by `aligned` on the record; lowering by `aligned` on the record or on a member without `packed` is ignored. Size: rounded up to the alignment. A union: every member at 0.
- Flexible array members and zero-length arrays: their element's alignment, no size; an empty record is 0/1; `struct { int z[0]; }` is 0/4; an empty member takes no space; a record ending in a flexible array counts as its size inside another.
- Anonymous members: one member of its own record type; its named members are found by `RecordType_findMember` with offsets relative to the outer record.
- Enumerations (facts section 5, and the boundary rule of `TypeTable_completeEnum()`): the compatible type is, with no negative value, the first of `unsigned int`, `unsigned long` holding all values, then on the Linux targets `unsigned __int128` (GCC) and on the macOS targets `unsigned long long` with truncation (Clang); with a negative value `int`, `long`, then `__int128` (Linux) or `long long` (macOS); a packed enumeration the smallest of `char`, `short`, `int`, `long` (signed if any value is negative). The constants' types and values are Clang's on every target, independent of the Linux compatible type: `int` if the value fits `int`, else the type Clang chooses for the enumeration (the macOS compatible type), the value converted to it.
- `PragmaPack`: push, pop (to a label), set, reset, show, as Clang 18 does them (facts section 3), with Clang's texts. A pop to a label that was never pushed is ignored silently and leaves the stack as it was (Clang 18: `pack(push, yes, 1)` / `pack(pop, no)` / `pack(show)` reports 1, with no other warning); a pop on an empty stack warns.

**The fixture reader.** `LayoutFixture` reads `tests/layout/expected.txt` (format: facts section 6.1 as Task 1 extended it): it builds each fixture's typedefs, enums, records and objects through the API above (objects through `TypeTable_objectAlign()`, never by reproducing the expected answer), with the pack state of its `pack` lines (also between members), the attributes of a nested record's `end` line attached as the format says, and for each `expect` line whose targets include the target under test compares the size, alignment, member offsets and bit-field positions (`bB:W`) with what was built. `test_record_layout.c` runs every fixture without bit-fields for each of the four targets and fails listing each mismatching fixture, target and value. It asserts the total number of fixtures in the file and the exact list of fixtures expected to be errors (both compilers reject them; part 5's sema reports them), so a fixture that silently became an error, or disappeared, fails the test.

**Rows:** besides the fixture file, unit rows for: the enum table of facts section 5 (each row: compatible type and each constant's type); the enumeration boundaries, per target, with their compatible type, size, constants' types and values and the warning: `{-1, 0xffffffffffffffffUL}` (compatible type Linux `__int128` 16/16, macOS `long long` 8/8; `B` type `long long` value -1 on all four; the warning), a value of `1 << 100` (compatible type Linux `unsigned __int128`, macOS `unsigned long long`; `C` type `unsigned long long` value 0 on all four), `{0, 0xffffffffffffffffUL}` (unsigned long everywhere); an aligned enumeration's alignment per target; the compatibility rows moved here from Task 3: `enum E` (compatible type `unsigned int`) with `unsigned int` (compatible) and with `int` (not); `PragmaPack`: push/pop/nested/labels/a label never pushed/reset/0/invalid values/pop on empty with Clang's texts; `RecordType_findMember` through two levels of anonymous members, with the path; member traversal in declaration order including anonymous members, after completion and after the caller's member array was freed (unnamed bit-fields: Task 5); a record's identity (two records with the same members are different types); `TypeTable_objectAlign()` with `aligned` raising and lowering and `_Alignas` raising.

- [ ] **Step 1:** Write the reader and the rows; see them fail.
- [ ] **Step 2:** Implement; replace Task 2's internal helper for the `__builtin_va_list` records with this API if Task 2 used one.
- [ ] **Step 3:** Run every non-bit-field fixture on the four targets: zero mismatches. Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `Type: Records, enumerations and #pragma pack`.

### Task 5: Bit-fields

**Files:**
- Modify: the layout code of Task 4; `tests/unit/test_record_layout.c` (all fixtures now, bit-fields included)

**The algorithm** (facts section 4.1 with its unit corrected, Clang 18 = GCC 13 except section 4.4; the fixtures decide where the prose is silent or wrong): the field's alignment from its declared type (an attributed typedef's alignment; an aligned enumeration's alignment on macOS), 1 **bit** if packed (record or field) and the width is not zero, raised by `aligned(N)` on the field, capped by `#pragma pack` when the width is not zero (the pragma is ignored for zero-width fields); placement: a zero-width field, or a field that would straddle an aligned unit of its type when no `#pragma pack` is in effect, moves to the next multiple of its alignment, otherwise it continues at the next free bit (an explicit `aligned(N)` on the field still aligns it); the record's alignment gets the field's alignment, except that an unnamed bit-field contributes 1 unless `Target::unnamedBitFieldAffectsAlign` (Linux AArch64, where a zero-width field contributes its type's alignment even under `packed` or `pack(1)`); data size rounds to the byte, a following ordinary member starts at the next suitably aligned byte, inside the bit-field's unit if it fits; in a union every bit-field is at 0. **On the Linux targets, a bit-field whose declared type is a typedef with a raised `aligned` is placed at a multiple of that alignment (GCC, facts section 4.4), except when `packed` (on the record or on the field) or a `#pragma pack` is in effect, which disables that forced placement: the field then continues at the next free bit, as any packed or pragma-packed bit-field does (`T` = `int aligned(8)`: `packed { char a; T b:3; char c; }` is 3/1 `c@2`; `{ char a; T b:3 packed; char c; }` 3/1 `c@2`; `{ char a; T b:3; char c; }` under `pack(2)` 4/2, `b` at bit 8 (bytes `00 07 00 00` for `{0, 7, 0}` in GCC 13 and aarch64 GCC), `c@2`; Task 1 adds the three fixtures); on the macOS targets it is not (Clang).** The combination of `packed` with `#pragma pack` follows the fixtures (`pack(2)` with packed `{ char a; unsigned int b:3; }` is 2/2 in both compilers). Enum bit-fields take the enumeration's compatible type for their unit and alignment (and an aligned enumeration's alignment on macOS).

**Rows:** every fixture of `expected.txt` on the four targets, zero mismatches (the three of section 4.4 included, with GCC's result on Linux and Clang's on macOS); member traversal of a record with unnamed and zero-width bit-fields (they are members, in order, with their bit offsets); and unit rows for a bit-field's signedness as the type table reports it (plain `char` per `charSigned`, enum per its compatible type, `_Bool` unsigned).

- [ ] **Step 1:** Enable the bit-field fixtures; see them fail.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** All the fixtures on the four targets: zero mismatches. Run `ctest`, the FileCheck tests and the clang build; run the sanitizer build (`cmake --build /tmp/dz-audit/build-san && ctest --test-dir /tmp/dz-audit/build-san`).
- [ ] **Step 4: Benchmarks.** `/tmp/ppbench/measure.sh` on Release builds of the commit before this plan's first commit and of the tip (from inside `/tmp/ppbench`, in a subshell): every `-E` and `-c` count within 1% (nothing on those paths uses types yet).
- [ ] **Step 5:** Commit — `Type: Bit-field layout`.
