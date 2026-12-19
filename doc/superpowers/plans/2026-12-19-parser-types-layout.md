# Types and layout — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The compiler proper's representation of C11 types, with the four targets' sizes and alignments, compatibility and composite types, and the layout of structures, unions and enumerations (bit-fields, flexible arrays, `_Alignas`, `aligned`, `packed`, `#pragma pack`), matching the reference compilers on 160 measured fixtures. No parser yet: tests build types directly, and the layout tests read a fixture file.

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
- **Typedefs that change alignment:** `typedef int T __attribute__((aligned(1)))` makes `struct { char a; T b; }` 5/1; a raised typedef bit-field is placed at its alignment by GCC (Linux) but not by Clang (macOS); the typedef sugar is kept for diagnostics while the canonical type is the underlying one. Tasks 2, 4, 5.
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

**Rows:** `test_target.c` asserts the new fields for each of the four targets. Run the script and show that its output equals the imported `expected.txt` byte for byte (`diff`), and that it still reports the three GCC/Clang differences of the facts (section 4.4).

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
  TY_TYPEDEF,   // sugar: a named alias, possibly with an alignment of its own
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
/// size is the number of elements; ARRAY_SIZE_UNKNOWN for T[], ARRAY_SIZE_VARIABLE for a VLA
/// (its size expression belongs to part 6). Qualifiers of \p elem stay on the element; a
/// qualified array asked for by a caller is normalized (QualType_withQuals on an array moves
/// the bits to the element, C11 6.7.3p9).
QualType TypeTable_array(TypeTable *tt, QualType elem, uint64_t size);
/// \p params are the parameter types as written; the function type stores them adjusted
/// (array to pointer, function to pointer, top-level qualifiers dropped: C11 6.7.6.3p7-8,
/// 6.7.6.3p15). prototyped false is `T f()`: no parameter information.
QualType TypeTable_function(TypeTable *tt, QualType ret, const QualType *params,
                            size_t count, bool variadic, bool prototyped);
/// A typedef named \p name of \p underlying; \p align is 0, or the alignment in bytes an
/// `aligned` attribute gave it (raising or lowering).
QualType TypeTable_typedef(TypeTable *tt, const UniqString *name, QualType underlying,
                           unsigned align);
/// The built-in typedef __builtin_va_list of the target (and __int128_t, __uint128_t).
QualType TypeTable_vaList(TypeTable *tt);

QualType QualType_canonical(QualType t);   // typedefs removed, qualifiers merged
bool QualType_isComplete(QualType t);
uint64_t QualType_sizeOf(QualType t);      // asserts a complete object type
unsigned QualType_alignOf(QualType t);     // honours an attributed typedef's alignment
/// Print \p t as Clang prints it in diagnostics ('const int *', 'size_t' (aka 'unsigned
/// long'), 'int (*)(char)', 'struct S', 'int[3]').
void QualType_print(QualType t, StringBuffer *out);
```

**The rules.**
- Every distinct type structure exists once: asking twice for "pointer to const int" gives the same `Type *` (hash-consed in the table; records and enumerations are unique by identity, not by structure). Two `QualType`s are the same type iff their canonical forms are equal (`type` and `quals`).
- Sizes and alignments from `Target`: integer sizes from the existing fields, `__int128` from `int128Size`/`int128Align`, `long double` from `longDoubleSize`/`longDoubleAlign`, everything else size = alignment; a complex type has twice its element's size and its element's alignment (facts section 1); `_Bool` 1/1; pointers `pointerSize`.
- `__builtin_va_list` per `vaListKind` (facts section 2): on x86-64 an array of one built-in `struct __va_list_tag` (members `gp_offset`, `fp_offset` `unsigned int`, `overflow_arg_area`, `reg_save_area` `void *`; 24/8), on Linux AArch64 the built-in `struct __va_list` (`__stack`, `__gr_top`, `__vr_top` `void *`, `__gr_offs`, `__vr_offs` `int`; 32/8), on Apple arm64 `char *`. The built-in record tags are not visible to programs (part 5 must not find them by name). The record types are built with Task 4's record API once it exists; until then this task may build them with an internal helper that Task 4 replaces, as long as the rows pass.
- The attributed typedef: `QualType_alignOf` of a typedef with `align` is that alignment (lower or higher than the underlying type's); `QualType_sizeOf` is the underlying size (`typedef int I __attribute__((aligned(16)))` is 4/16, as both compilers give); the canonical type is the underlying one.

**Rows** (`tests/unit/test_type.c`, for each of the four targets where a value depends on the target):

| Case | Expected |
|---|---|
| the size and alignment of every scalar kind and of each complex | facts section 1, table, per target |
| `pointer(const int)` twice | the same `Type *` |
| `pointer(int)` vs `pointer(const int)` | different |
| `array(const int, 3)` and `withQuals(array(int, 3), CONST)` | the same canonical type (qualifier on the element) |
| `function(int, {int[3], const char, int(void)}, ...)` | parameters stored as `int *`, `char`, `int (*)(void)` |
| `typedef size_t = unsigned long`: canonical, print | `unsigned long`; prints `size_t` and, where Clang does, `'size_t' (aka 'unsigned long')` |
| `typedef I = int aligned(1)`, `aligned(16)` | 4/1, 4/16; canonical `int` |
| `__builtin_va_list` on each target | size, alignment, shape and member offsets of facts section 2 |
| `QualType_print` of `int (*)(char)`, `char *const *`, `int[3]`, `int (*)[3]`, `struct S *` | Clang's spellings |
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
- Enumerations: an enumeration type is compatible with its compatible integer type (Task 4 sets it); two different enumerations are not compatible with each other.
- Records and enumerations: compatible only with themselves within one translation unit.
- `char`, `signed char`, `unsigned char` are three incompatible types; `int` and `signed int` are one.

**Rows** (each pair, both directions; composite where compatible):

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
| `enum E` (compatible type `unsigned int`) | `unsigned int` | yes | |
| `enum E` | `int` | no | |
| `size_t` (typedef) | `unsigned long` | yes | the typedef's canonical type |
| `void (*)(void)` | `void (*)()` | yes | `void (*)(void)` |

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

/// Attributes of a record definition and the pack state in effect at its closing brace.
typedef struct RecordAttrs { bool packed; unsigned alignedAttr; unsigned pragmaPack; } RecordAttrs;

/// A record type, incomplete until RecordType_complete().
QualType TypeTable_newRecord(TypeTable *tt, bool isUnion, const UniqString *tag);
/// Lay out and complete. Offsets of named members of anonymous members are reachable through
/// the lookup below.
void TypeTable_completeRecord(TypeTable *tt, QualType record, const RecordMember *members,
                              size_t count, const RecordAttrs *attrs);
/// The member named \p name (searching anonymous members), its byte offset, and for a
/// bit-field its bit offset from the start of the record; false if none.
bool RecordType_findMember(QualType record, const UniqString *name, uint64_t *bitOffset,
                           QualType *type, int *bitWidth);

/// The value of an enumeration constant: magnitude bits and sign.
typedef struct EnumValue { uint64_t bits; bool negative; } EnumValue;
QualType TypeTable_newEnum(TypeTable *tt, const UniqString *tag);
/// Complete with the constants' values; \p packed for __attribute__((packed)). Sets the
/// compatible integer type (facts section 5) and gives back each constant's type (Clang's
/// rule) in \p constTypes.
void TypeTable_completeEnum(TypeTable *tt, QualType en, const EnumValue *values, size_t count,
                            bool packed, QualType *constTypes);
QualType EnumType_compatibleType(QualType en);

/// The #pragma pack state of one translation unit.
void PragmaPack_init(PragmaPack *pp);
void PragmaPack_done(PragmaPack *pp);
/// Apply one action (TokenStream's PragmaPackAction with its value and label); reports Clang's
/// warnings through \p sm at \p loc (pop on an empty stack, pop to a label not pushed, a value
/// not 1/2/4/8/16, and `show`'s `value of #pragma pack(show) == N`).
void PragmaPack_apply(PragmaPack *pp, SourceMgr *sm, SMLoc loc, PragmaPackAction action,
                      bool hasValue, unsigned value, const UniqString *label);
unsigned PragmaPack_current(const PragmaPack *pp);   // 0: no packing
```

**The rules** (facts section 3, all four targets; bit-fields are Task 5: in this task a record with a bit-field asserts):
- Members in order; each at the next offset aligned to its alignment: the type's alignment (an attributed typedef's own), raised by `aligned(N)` and `_Alignas` on the member, lowered to 1 by `packed` on the member or the record (but inside a packed record a member's `aligned(N)` and `_Alignas(N)` are honoured, and `aligned(2)` lowers an `int` to 2); then capped by `#pragma pack` (which also caps `aligned` and `_Alignas` on members). The record's alignment: the largest member alignment, raised (never capped) by `aligned` on the record; lowering by `aligned` on the record or on a member without `packed` is ignored. Size: rounded up to the alignment. A union: every member at 0.
- Flexible array members and zero-length arrays: their element's alignment, no size; an empty record is 0/1; `struct { int z[0]; }` is 0/4; an empty member takes no space; a record ending in a flexible array counts as its size inside another.
- Anonymous members: one member of its own record type; its named members are found by `RecordType_findMember` with offsets relative to the outer record.
- Enumerations (facts section 5): the compatible type is, with no negative value, the first of `unsigned int`, `unsigned long` holding all values; with a negative value `int`, then `long`; a packed enumeration the smallest of `char`, `short`, `int`, `long` (signed if any value is negative); each constant `int` if its value fits `int`, else the compatible type (Clang).
- `PragmaPack`: push, pop (to a label), set, reset, show, as Clang 18 does them (facts section 3), with Clang's texts.

**The fixture reader.** `LayoutFixture` reads `tests/layout/expected.txt` (format: facts section 6.1): it builds each fixture's typedefs, enums, records and objects through the API above, with the pack state of its `pack` lines, and for each `expect` line whose targets include the target under test compares the size, alignment, member offsets and bit-field positions (`bB:W`) with what was built. `test_record_layout.c` runs every fixture without bit-fields for each of the four targets and fails listing each mismatching fixture, target and value. Fixtures that expect an error (three: both compilers reject them) are skipped with a count; the rejections are part 5's sema.

**Rows:** besides the fixture file, unit rows for: the enum table of facts section 5 (each row: compatible type and each constant's type); `PragmaPack`: push/pop/nested/labels/reset/0/invalid values/pop on empty with Clang's texts; `RecordType_findMember` through two levels of anonymous members; a record's identity (two records with the same members are different types).

- [ ] **Step 1:** Write the reader and the rows; see them fail.
- [ ] **Step 2:** Implement; replace Task 2's internal helper for the `__builtin_va_list` records with this API if Task 2 used one.
- [ ] **Step 3:** Run every non-bit-field fixture on the four targets: zero mismatches. Run `ctest`, the FileCheck tests and the clang build.
- [ ] **Step 4:** Commit — `Type: Records, enumerations and #pragma pack`.

### Task 5: Bit-fields

**Files:**
- Modify: the layout code of Task 4; `tests/unit/test_record_layout.c` (all fixtures now, bit-fields included)

**The algorithm** (facts section 4.1, verbatim rules, Clang 18 = GCC 13 except section 4.4): the field's alignment from its declared type (an attributed typedef's alignment), 1 byte if packed (record or field) and the width is not zero, raised by `aligned(N)` on the field, capped by `#pragma pack` when the width is not zero (the pragma is ignored for zero-width fields); placement: a zero-width field, or a field that would straddle an aligned unit of its type when no `#pragma pack` is in effect, moves to the next multiple of its alignment, otherwise it continues at the next free bit (an explicit `aligned(N)` on the field still aligns it); the record's alignment gets the field's alignment, except that an unnamed bit-field contributes 1 unless `Target::unnamedBitFieldAffectsAlign` (Linux AArch64, where a zero-width field contributes its type's alignment even under `packed` or `pack(1)`); data size rounds to the byte, a following ordinary member starts at the next suitably aligned byte, inside the bit-field's unit if it fits; in a union every bit-field is at 0. **On the Linux targets, a bit-field whose declared type is a typedef with a raised `aligned` is placed at a multiple of that alignment (GCC, facts section 4.4); on the macOS targets it is not (Clang).** Enum bit-fields take the enumeration's compatible type for their unit and alignment.

**Rows:** every fixture of `expected.txt` on the four targets, zero mismatches (the three of section 4.4 included, with GCC's result on Linux and Clang's on macOS); and unit rows for a bit-field's signedness as the type table reports it (plain `char` per `charSigned`, enum per its compatible type, `_Bool` unsigned).

- [ ] **Step 1:** Enable the bit-field fixtures; see them fail.
- [ ] **Step 2:** Implement.
- [ ] **Step 3:** All 160 fixtures on the four targets: zero mismatches. Run `ctest`, the FileCheck tests and the clang build; run the sanitizer build (`cmake --build /tmp/dz-audit/build-san && ctest --test-dir /tmp/dz-audit/build-san`).
- [ ] **Step 4: Benchmarks.** `/tmp/ppbench/measure.sh` on Release builds of the commit before this plan's first commit and of the tip (from inside `/tmp/ppbench`, in a subshell): every `-E` and `-c` count within 1% (nothing on those paths uses types yet).
- [ ] **Step 5:** Commit — `Type: Bit-field layout`.
