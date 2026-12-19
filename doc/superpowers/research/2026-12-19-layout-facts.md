# Layout facts for part 3 ("types and layout")

Measured on 2026-12-19 with gcc 13.3.0 (x86-64, native), aarch64-linux-gnu-gcc 13.3.0, and
Ubuntu clang 18.1.3 with `--target=` for the four targets, all with `-std=gnu11`. Sizes and
offsets come from `sizeof`/`_Alignof`/`__builtin_offsetof` emitted as data and read back from
`-S` output. Bit positions come from initialized objects, read the same way. For Clang every bit
position was also checked against `-Xclang -fdump-record-layouts-complete` (480 of 480 agree).
The Clang algorithm quoted in §4 is from `clang/lib/AST/RecordLayoutBuilder.cpp` at tag
`llvmorg-18.1.3` (`ItaniumRecordLayoutBuilder::LayoutBitField`, `LayoutField`,
`InitializeLayout`, `FinishLayout`) and `clang/lib/Basic/Targets/AArch64.cpp`.

Abbreviations: **X64L** x86_64-linux-gnu, **A64L** aarch64-linux-gnu, **A64M**
arm64-apple-macos, **X64M** x86_64-apple-macos. `S/A` means size/alignment in bytes. In the
results, `m@N` is member `m` at byte offset N and `m@bB:W` is bit-field `m` at bit offset B
(from the start of the outermost record, LSB-first, `B = 8*byte + bit`) with width W.

Files in `/tmp/p3research`:
- `measure.py`: the measurement script (§6).
- `fixtures.txt`: the 160 fixtures of this research run (the repository's
  `tests/layout/fixtures.txt` has grown from them to 213, measured the same way by
  `utils/measure-layout.py`).
- `results.json`: the raw results (960 runs: 160 fixtures × 6 compiler/target pairs).
- `results.md`: the per-fixture report.
- `expected.txt`: the fixtures with `expect` lines (§6).
- `src/`: the Clang 18.1.3 sources and AAPCS64 text that are quoted here.

---

## 1. Scalars per target

Measured with `sizeof`/`_Alignof`. Clang and GCC agree on both Linux targets.

| type | X64L | A64L | A64M | X64M |
|---|---|---|---|---|
| `_Bool` | 1/1 | 1/1 | 1/1 | 1/1 |
| `char`, `signed char`, `unsigned char` | 1/1 | 1/1 | 1/1 | 1/1 |
| plain `char` signed? | yes | **no** | yes | yes |
| `short` | 2/2 | 2/2 | 2/2 | 2/2 |
| `int` | 4/4 | 4/4 | 4/4 | 4/4 |
| `long`, `long long` | 8/8 | 8/8 | 8/8 | 8/8 |
| `__int128` | 16/16 | 16/16 | 16/16 | 16/16 |
| `float` | 4/4 | 4/4 | 4/4 | 4/4 |
| `double` | 8/8 | 8/8 | 8/8 | 8/8 |
| `long double` | 16/16 (x87 80-bit) | 16/16 (binary128) | **8/8** (binary64) | 16/16 (x87) |
| `float _Complex` | 8/4 | 8/4 | 8/4 | 8/4 |
| `double _Complex` | 16/8 | 16/8 | 16/8 | 16/8 |
| `long double _Complex` | 32/16 | 32/16 | **16/8** | 32/16 |
| `void *`, function pointer | 8/8 | 8/8 | 8/8 | 8/8 |
| `wchar_t` | 4/4 `int` | 4/4 `unsigned int` | 4/4 `int` | 4/4 `int` |
| `char16_t` / `char32_t` | 2/2 / 4/4 | same | same | same |
| enum (values fit `int`) | 4/4 | 4/4 | 4/4 | 4/4 |
| enum with a value beyond 32 bits | 8/8 | 8/8 | 8/8 | 8/8 |
| `__attribute__((packed))` enum | smallest fitting: 1, 2, 4 or 8 | same | same | same |
| `__builtin_va_list` | 24/8 | 32/8 | 8/8 | 24/8 |
| GNU `_Complex char/short/int/long long` | 2/1, 4/2, 8/4, 16/8 | same | same | same |
| `__BIGGEST_ALIGNMENT__` | 16 | 16 | **8** | 16 |
| `__attribute__((aligned))` with no argument | 16 | 16 | **16** | 16 |

The rule for every real scalar: alignment = size, except `long double`. A complex type has
twice the size of its real type and the same alignment. On A64M, `aligned` with no argument
still gives 16 although `__BIGGEST_ALIGNMENT__` is 8: Clang uses
`TargetInfo::getDefaultAlignForAttributeAligned()`, which is 128 bits on every target (the
fixture `aligned_member_noarg` gives 16/16 on all four). GCC uses `BIGGEST_ALIGNMENT`, which is
16 on both Linux targets.

**What `Target` has:** the sizes of `short`/`int`/`long`/`long long`/pointer/`float`/`double`/
`long double`, the float formats, `charSigned`, `littleEndian`, and the `TargetIntType` of each
typedef (`size_t`, `wchar_t`, `char16_t`, ...).

**What it lacks, the fields to add:**
- The alignments: `shortAlign`, `intAlign`, `longAlign`, `longLongAlign`, `pointerAlign`,
  `floatAlign`, `doubleAlign`, `longDoubleAlign` (16/16/8/16). All except `longDoubleAlign`
  equal the size on all four targets, so a single `longDoubleAlign` plus "alignment = size"
  would also do.
- `int128Size`/`int128Align` (16/16 on all four), or a constant. `_Bool` is 1/1 on all four.
- `vaListKind`, an enum: X86_64_SYSV (an array of one `struct __va_list_tag`), AAPCS64
  (`struct __va_list`) or CHAR_PTR (Apple arm64). The layout follows from the kind (§2).
- `unnamedBitFieldAffectsAlign`: true only on A64L. This is Clang's
  `useZeroLengthBitfieldAlignment()`; GCC's `TARGET_ALIGN_ANON_BITFIELD` is true on AArch64.
  It is the one bit-field rule that differs between the four targets (§4).
- `defaultAttributeAlignedValue`: 16 on all four (for `aligned` with no argument). Possibly
  `biggestAlignment` (16/16/8/16) if subc's headers ever need it. Clang's layout does not use
  it.
- Nothing more is needed for layout. These are the same on all four targets:
  `useBitFieldTypeAlignment` (true), `useExplicitBitFieldAlignment` (true),
  `ZeroLengthBitfieldBoundary` (0), `useLeadingZeroLengthBitfield` (true), no ms_struct, and
  `#pragma pack` values 1/2/4/8/16.

## 2. `__builtin_va_list`

| | X64L, X64M | A64L | A64M |
|---|---|---|---|
| shape | `struct __va_list_tag[1]` (array of 1 record) | `struct __va_list` (record) | `char *` |
| size/align | 24/8 | 32/8 | 8/8 |
| members (offset: type name) | 0: `unsigned int gp_offset`; 4: `unsigned int fp_offset`; 8: `void *overflow_arg_area`; 16: `void *reg_save_area` | 0: `void *__stack`; 8: `void *__gr_top`; 16: `void *__vr_top`; 24: `int __gr_offs`; 28: `int __vr_offs` | none |

Clang's AST (`-Xclang -ast-dump`) shows these implicit typedefs:
- X64L/X64M: `TypedefDecl implicit referenced __builtin_va_list 'struct __va_list_tag[1]'` →
  `ConstantArrayType 'struct __va_list_tag[1]' 1` → `RecordType 'struct __va_list_tag'`.
- A64L: `TypedefDecl implicit referenced __builtin_va_list 'struct __va_list'`.
- A64M: `TypedefDecl implicit referenced __builtin_va_list 'char *'`.
- Every target also has an implicit `__builtin_ms_va_list 'char *'`.

Clang's diagnostics keep the sugar: `'__builtin_va_list'`, `'__builtin_va_list *'`. A parameter
declared `__builtin_va_list ap` on x86-64 is adjusted to `struct __va_list_tag *`, so Clang
prints `&ap` as `'struct __va_list_tag **'`, and passing it to a `__builtin_va_list *`
parameter warns (incompatible pointer types). GCC prints `'__va_list_tag (*)[1]'`,
`'__va_list_tag *'`, `'__va_list_tag **'` on x86-64 and `'__va_list'` on AArch64.

The builtin's record tag is not visible to the program, in either compiler. A user's
`struct __va_list_tag *p; sizeof(*p)` declares a new incomplete type and fails ("incomplete
type 'struct __va_list_tag'"); the same holds for `struct __va_list` on A64L.

## 3. Structures and unions: rules beyond "align each member, round to the max alignment"

Each line names its fixture in the appendix. Results are for all four targets unless a target is
named. GCC agrees with Clang on Linux in every item of this section.

**Flexible array members, zero-length arrays, empty records**
- A flexible member gets its element type's alignment but no size: `char c; double d[]` is
  8/8, `d@8` (`fam_double`). `int n; long double d[]` is 16/16 (8/8 on A64M) (`fam_ldouble`).
  In a packed struct the alignment is 1: `char c; int d[]` is 1/1, `d@1` (`fam_packed`).
  `aligned(8)` on the member gives 8/8 (`fam_aligned`).
- A zero-length array `T z[0]` behaves the same, also in the middle: `char c; double z[0]; char
  d` is 16/8 with `z@8 d@8` (`zero_len_array_middle`). `struct { int z[0]; }` is **0/4**
  (`only_zero_len`).
- An empty struct or union is **0/1** (`empty_struct`, `empty_union`). An empty member takes
  no space: `char a; struct E e; char b; struct E e2[4]; char c` is 3/1 with `e@1 b@1 e2@2
  c@2` (`empty_member`).
- A struct ending in a flexible member is accepted as a member of another struct: at the end
  (`fam_nested_end`: 8/4, `f@4`) or in the middle (`fam_nested_middle`: 8/4, `f@0 x@4`; the
  inner struct counts as 4 bytes).
- A flexible member in a union is an error in C in both compilers (Clang: "flexible array
  member 'd' in a union is not allowed"; GCC: "flexible array member in union")
  (`fam_in_union`).

**Anonymous members**
- An anonymous struct or union member is laid out as one member of its own type; its members
  are reachable by name and their offsets are relative to the outer record (`anon_struct`
  16/4, `anon_union` 24/8).
- Attributes after the closing brace of an anonymous member's definition (`struct { int b; }
  __attribute__((packed));`) apply to the anonymous type. In both compilers this gives 5/1 with
  `b@1` (`packed_anon_member`). `struct { char x; int b; } __attribute__((packed));` gives
  6/1 with `b@2`.
- **A Clang trap for the oracle:** `-Xclang -fdump-record-layouts-complete` lays out each
  record when its closing brace is parsed, before a trailing attribute applies. The stale
  layout is then *used for code generation*: with the option, `packed_anon_member` compiles to
  8/4, `b@4`. Take the dump in a separate run from the data. `measure.py` does this.

**`_Alignas` and `aligned`**
- `_Alignas(16)` on a member raises its alignment (`alignas_member`: 32/16, `b@16 c@17`).
  `_Alignas` below the natural alignment is an error in both (Clang: "requested alignment is
  less than minimum alignment of 4 for type 'int'"; GCC: "'_Alignas' specifiers cannot reduce
  alignment of 'b'") (`alignas_member_lower`). `_Alignas` cannot apply to a type, so "on the
  struct" means on an object or a member.
- `aligned(N)` on a member: raising works (`aligned_member_raise` 32/16). Lowering is ignored
  silently without `packed` (`aligned_member_lower`: `int b aligned(1)` stays at 4, 12/4).
- `aligned(N)` on a struct or union definition: raising works (`aligned_struct_raise` 16/16,
  `aligned_union` 8/8 for `char a[5]`). Lowering is ignored (`aligned_struct_lower` 8/4).
- `aligned(N)` on a typedef sets the typedef's alignment both ways, and a member of that type
  uses it: `typedef int T aligned(16)` gives a member at 16 (32/16). `typedef int T aligned(1)`
  gives 4/1 and `char a; T b` is **5/1, `b@1`** (`typedef_aligned_lower`). The same works for a
  record typedef: `struct In` 8/4 → `TI` 8/1, `char a; TI b` 9/1
  (`typedef_aligned_lower_record`), and raising it to 8 gives 1/8 (`typedef_aligned_struct_raise`).
- `packed` on a typedef of an already-defined record is ignored with a warning in both (Clang:
  `'packed' attribute ignored [-Wignored-attributes]`; GCC: `'packed' attribute ignored
  [-Wattributes]`): `TP` stays 8/4 (`typedef_packed_ignored`).
- An array of a typedef whose size is not a multiple of its alignment is an error in both
  (Clang: "size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its
  alignment (2 bytes)"; GCC: "alignment of array elements is greater than element size")
  (`typedef_aligned_array_error`).
- `aligned` on an object: `int o1 aligned(32)` gives `__alignof__` 32, and `_Alignas(16) char
  o2` gives 16. **Lowering on an object:** `int o3 __attribute__((aligned(1)))` gives
  `__alignof__(o3) == 1` in both compilers, and so does an object of the lowered typedef. For
  placement, GCC emits no `.align` for `o3`; Clang still emits `.p2align 2`
  (`object_aligned`).

**`packed`**
- `packed` on a definition: every member gets alignment 1 (`packed_struct`: 7/1). A member of
  record type keeps that record's own layout (`packed_struct_with_record`: `In` stays 8/4, the
  outer record is 9/1).
- `packed` on a member: only that member gets alignment 1 (`packed_member`: `char a; int b
  packed; char c` is **6/1**). The same holds for a member of record type
  (`packed_member_record`: 5/1).
- `packed` + `aligned(4)` on a definition: members packed, then the record aligned (8/4,
  `b@1`) (`packed_aligned_struct`).
- In a packed record, `aligned(N)` and `_Alignas(N)` on a member **are honored**:
  `aligned(4)` gives 12/4 with `b@4` (`packed_struct_aligned_member`), `_Alignas(8)` gives 16/8
  (`packed_struct_alignas_member`). `aligned(2)` on an `int` in a packed record *lowers* it to
  2 (`packed_struct_aligned2_member`: 6/2, `b@2`). The same holds for `packed aligned(2)` on one
  member (`packed_member_aligned2`: 8/2).
- A packed union is 4/1 (`packed_union`).

**`#pragma pack(N)`** (the state when the record is defined; it caps each member's alignment at
N)
- `pack(1)`: 5/1. `pack(2)`: `char a; int b; char c` is 8/2. `pack(4)`: `double` and `long
  double` at 4 (28/4; 20/4 on A64M). `pack(8)`: `long double`/`__int128` at 8 (40/8; 32/8 on
  A64M). `pack(16)` changes nothing for ordinary members.
- **`#pragma pack` overrides `aligned` and `_Alignas` on members** (unlike `packed`):
  `pack(1)` + `int b aligned(8)` is 5/1, `b@1` (`pragma_pack1_aligned_member`). `pack(1)` +
  `_Alignas(8) int b` is 5/1 (`pragma_pack1_alignas_member`). `pack(4)` + `aligned(16)` is 8/4
  (`pragma_pack4_aligned16_member`). A member whose typedef has alignment 8, under `pack(1)`,
  is at 1 (`pragma_pack1_packed_typedef`). A member of a 16-aligned record type under
  `pack(4)` is at 4 (`pragma_pack4_overaligned_member_type`: 20/4). A record type defined
  outside the pack keeps its layout but is placed with alignment 2 (`pragma_pack2_nested`:
  10/2).
- **`aligned(N)` on the record definition is not capped by `#pragma pack`:** `pack(2)` +
  `struct aligned(8)` is 8/8 with `b@2` (`pragma_pack2_aligned_struct`). `pack(1)` +
  `aligned(4)` is 8/4 with `b@1`.
- `pack(2)` + `packed` on the definition: `packed` wins (5/1) (`pragma_pack2_packed_struct`).
- Push and pop: `pack(push, 1)` … `pack(pop)` restores (`pragma_pack_push_pop`), and pop
  returns to an outer `pack(2)` (`pragma_pack_push_nested`). `pack()` and `pack(0)` reset to
  no packing. Values other than 1/2/4/8/16 are ignored with a warning in both (Clang:
  "expected #pragma pack parameter to be '1', '2', '4', '8', or '16'"). `pack(pop)` on an
  empty stack warns. Clang supports `pack(show)` (a warning with the current value); GCC does
  not.
- Clang's code: in `LayoutField`, `MaxFieldAlignment` (from `#pragma pack`) is applied with
  `min()` after the `aligned` attribute is folded in with `max()`, for packed and unpacked
  fields alike. `InitializeLayout` applies the record's own `aligned` through
  `UpdateAlignment` with no cap.
- `#pragma options align=packed|power|natural|reset` (a Darwin pragma) is accepted silently
  by Clang 18 on *every* target, Linux included, and works (`packed` gives 5/1). GCC ignores it
  silently. `align=mac68k` is an error on all four targets ("mac68k alignment pragma is not
  supported on this target"; it exists only for 32-bit Darwin).

## 4. Bit-fields

### 4.1 The algorithm of Clang (the macOS targets)

This is Clang 18's `LayoutBitField`, the rule of the macOS targets; on the Linux targets GCC's
placer (§4.1.1) gives the same results except where §4.4 says. Bits are allocated from the
least significant bit of each storage unit; the targets are little-endian, so bit offset B is
bit `B % 8` of byte `B / 8`. Writing 1 to a field always set its lowest bit (checked for every
field). Let T be the field's declared type, `S = 8*sizeof(T)`, `A = 8*_Alignof(T)` (for a
typedef of T with an `aligned` attribute, the typedef's alignment; for an enumeration with
`aligned`, the enumeration's own, which Clang sets), W the width, N the argument of an
`aligned(N)` on the field declaration (0 for none), and O the next free bit (all in bits) (the
data size in bits minus the unfilled bits of the last unit; 0 in a union).

1. `FieldAlign = A`. `packed` on the record or the field, with `W != 0`: `FieldAlign = 1`
   (one *bit*: `packed { unsigned char a:6; unsigned char b:4; }` puts `b` at bit 6, bytes
   `c0 03`). A zero-width field is never packed.
2. `aligned(N)` on the field: `FieldAlign = max(FieldAlign, 8*N)`, and `UnpackedAlign = max(A,
   8*N)`.
3. `#pragma pack(P)` in effect and `W != 0`: `UnpackedAlign = min(UnpackedAlign, 8*P)`;
   `FieldAlign` is then `UnpackedAlign` if the field is packed, else `min(FieldAlign, 8*P)`
   (this also caps `aligned`; with `pack(2)`, packed `{ char a; unsigned b:3; }` is 2/2). **The
   pragma is ignored for zero-width fields.**
4. Placement: with `AllowPadding = (no #pragma pack in effect)`:
   - if `W == 0`, or `AllowPadding && (O mod FieldAlign) + W > S`: `O = alignTo(O, FieldAlign)`;
   - else, if the field has an explicit `aligned(N)` and (no pack, or N ≤ P):
     `O = alignTo(O, 8*N)`.

   **Any `#pragma pack(N)`, even `pack(8)` or `pack(16)`, turns off the "does not fit in an
   aligned unit of its type" check:** `pack(8)` + `int a:30; int b:4` puts `b@b30`
   (`bf_pragma_pack8_straddle`, `bf_pragma_pack16_straddle`). `pack()` restores the check
   (`bf_pragma_pack_reset_straddle`: `b@b32`). GCC has the same rule: `place_field` enters the
   PCC_BITFIELD_TYPE_MATTERS block only when `maximum_field_alignment == 0`.
5. Record alignment: `UpdateAlignment(FieldAlign)`, **except that an unnamed bit-field (zero
   width or not) gives 1 on every target but A64L**. In Clang:
   `if (!useZeroLengthBitfieldAlignment() && !D->getIdentifier()) FieldAlign = 1`. On A64L
   an unnamed field contributes the FieldAlign of steps 1-3: the type's alignment, 1 if packed
   with W ≠ 0, raised by `aligned`, capped by pack if W ≠ 0. For zero width, the type's
   alignment even under `packed` or `#pragma pack(1)`.
6. Data size: `alignTo(O + W, 8)`; the unfilled bits of the last byte are left for the next
   bit-field. A following non-bit-field member starts at the next byte boundary aligned to its
   alignment, inside the bit-field's storage unit if it fits (`bf_then_member`: `int a:3; char
   b; int c:3` is 4/4 with `b@1 c@b16`). In a union every bit-field is at 0 and the size is the
   maximum of `alignTo(W, 8)`.
7. The record's size is rounded up to its alignment (`FinishLayout`). A trailing zero-width
   field still moves the data size: `char a; int :0` is **4/1** on X64L/A64M/X64M (4/4 on
   A64L) (`bf_zw_trailing`).

#### 4.1.1 The placer of GCC (the Linux targets)

GCC 13 (`place_field`, `update_alignment_for_field` and `layout_decl` in `stor-layout.cc`) as
`placeBitFieldGcc()` in `src/RecordLayout.c` implements it and the fixtures (and some 31,000
random records) confirm it. The notation is that of §4.1, and the `#pragma pack` that lays the
record out is the one in force at its closing brace (§3).

1. A zero-width field moves to the next multiple of `max(A, 8*N)`, whatever the packing, and
   contributes that alignment (on A64L only, as in §4.1 step 5).
2. Any other field has its own alignment: `8*N`, or 1 bit without `aligned(N)`; raised to W
   when the field is not packed, W is 8, 16, 32, 64 or 128 and O is already a multiple of W
   (GCC gives such a field the integer type of that width; a packed field of 8 bits at a byte
   would get the same offset and alignment); capped by `8*P` under `#pragma pack(P)`. The field
   moves to the next multiple of that alignment.
3. Then, without `#pragma pack`, a field that is not packed and was not given an integer type
   moves to the next multiple of A if it would span more units of A than T has: always for a
   typedef aligned beyond its size (`typedef int TA aligned(8)` has no whole unit), otherwise
   when it straddles a unit of A.
4. Both moves round only the remainder of O below the record's offset unit, `max(aligned on
   the record, 16)` bytes (BIGGEST_ALIGNMENT, the alignment `aligned` alone gives); the
   remainder may reach the unit itself.
5. The record gets `max(the field's alignment, A capped by 8*P under #pragma pack, else by 8 if
   packed)`; an unnamed field gives nothing but on A64L.

A bit-field wider than its type is an error in C, so Clang's `LayoutWideBitField` is not
needed. Bit-field signedness (Clang, folded at compile time; GCC, run natively and under
qemu-aarch64, the same): plain `int`/`long`/`signed` fields are signed; plain `char` follows
`charSigned` (unsigned on A64L); an enum field follows the enum's compatible type (`{0,3}` gives
unsigned, `{-1,3}` signed); `_Bool` fields are unsigned.

### 4.2 The ABI documents
- x86-64 psABI (System V): "unnamed bit-fields' types do not affect the alignment of a
  structure or union"; otherwise the storage-unit rule of step 4. Apple x86-64 has the same
  rules.
- AAPCS64 §"Bit-fields" (`src/aapcs64.rst`, line 2997): "The container type contributes to the
  alignment of the containing aggregate in the same way a plain (not bit-field) member of that
  type would, **without exception for zero-sized or anonymous bit-fields**." And line 3001:
  "...it is unclear whether or not an anonymous bit-field of non-zero size should contribute to
  an aggregate's alignment. Under this ABI it does." On packing (line 3076): "ARMCC uses an
  alignment of A=8 in these cases, but GCC uses an alignment of A=1." Both GCC and Clang follow
  AAPCS64 on A64L.
- Apple arm64 departs from AAPCS64 here. `DarwinAArch64TargetInfo` sets
  `UseZeroLengthBitfieldAlignment = false` (AArch64.cpp line 1585), so unnamed fields
  contribute nothing, as on x86-64. This is why A64M behaves like X64L in every bit-field
  fixture.

### 4.3 Measured examples (Clang = GCC unless noted; "others" = X64L, A64M, X64M)

| fixture | definition | result |
|---|---|---|
| `bf_basic` | `int a:3; int b:5; int c:24` | 4/4, `a@b0 b@b3 c@b8` |
| `bf_straddle_int` | `int a:30; int b:4` | 8/4, `b@b32` |
| `bf_char_then_int30` | `char a:3; int b:30` | 8/4, `b@b32` |
| `bf_after_char_fits` | `char a; int b:24` | 4/4, `b@b8` |
| `bf_after_char_nofit` | `char a; int b:32` | 8/4, `b@b32` |
| `bf_short_straddle` | `char a; short b:9` | 4/2, `b@b16` |
| `bf_align_contrib` | `char a; int b:1` | 4/4 (a named field contributes `int`'s alignment) |
| `bf_mixed_pack` | `char a:4; short b:6; int c:10` | 4/4, `b@b4 c@b10` (one shared unit) |
| `bf_int_then_char` | `int a:4; char b:6` | 4/4, `b@b8` (the `char` unit at byte 0 is too small) |
| `bf_char_then_llong` | `char a:4; long long b:60` | 8/8, `b@b4` |
| `bf_llong_straddle` | `int a:30; long long b:40` | 16/8, `b@b64` |
| `bf_int128_fits` | `char a; __int128 b:100` | 16/16, `b@b8` |
| `bf_int128_straddle` | `long long a:60; unsigned __int128 b:70` | 32/16, `b@b128` |
| `bf_bool` | `_Bool a:1; _Bool b:1; int c:3; _Bool d:1` | 4/4, `b@b1 c@b2 d@b5` |
| `bf_enum_uint` / `bf_enum_big` / `bf_enum_packed` | enum `{0,3}` / `{0,2^32}` / packed `{0,3}` | 4/4 / 8/8 / 2/1 with `e@b8` |
| `bf_unnamed_between` | `int a:3; int :5; int b:3` | 4/4, `b@b8` |
| `bf_unnamed_straddle` | `int a:30; int :4; int b:2` | 8/4, `b@b36` (the unnamed field moved to b32) |
| `bf_unnamed_align` | `char a; int :1` | others **2/1**; A64L **4/4** |
| `bf_unnamed_llong` | `char a; long long :3; char b` | others 3/1; A64L 8/8 |
| `bf_only_unnamed` | `int :3` | others 1/1; A64L 4/4 |
| `bf_unnamed_in_union` | union `char a; int :5` | others 1/1; A64L 4/4 |
| `bf_zw_char_int_char` | `char a; int :0; char b` | others **5/1**; A64L **8/4**; `b@4` everywhere |
| `bf_zw_char_int_char_packed` | the same, `packed` | others 5/1; A64L 8/4 |
| `bf_zw_pragma_pack1` / `bf_zw_pragma_pack2` | the same under `pack(1)` / `pack(2)` | others 5/1; A64L 8/4 (pack ignored for `:0`) |
| `bf_zw_first` | `int :0; char b` | others 1/1; A64L 4/4 |
| `bf_zw_trailing` | `char a; int :0` | others **4/1**; A64L 4/4 |
| `bf_zw_only` | `int :0` | others 0/1; A64L **0/4** |
| `bf_zw_after_bf` | `char a:3; int :0; char b:3` | others 5/1; A64L 8/4; `b@b32` |
| `bf_zw_same_unit` | `int a:3; int :0; int b:3` | 8/4, `b@b32` |
| `bf_zw_char_type` | `int a:3; char :0; int b:3` | 4/4, `b@b8` |
| `bf_zw_llong` / `bf_zw_int128` | `char a; T :0; char b` | others 9/1 / 17/1; A64L 16/8 / 32/16 |
| `bf_zw_llong_pragma_pack4` | `pack(4)`: `char a; long long :0; char b` | others 9/1, A64L 16/8; `b@8` (not 4) |
| `bf_zw_short_llong` | `short a:3; long long :0; short b:3` | others 10/2; A64L 16/8 |
| `bf_zw_in_union` | union `char a; int :0` | others 1/1; A64L 4/4 |
| `bf_zw_aligned_member_after` | `char a; int :0; char b; short c` | others 8/2; A64L 8/4 |
| `bf_zw_in_anon` | `char a; struct { char b; int :0; }; char c` | others 6/1 (`c@5`); A64L 12/4 (`b@4 c@8`) |
| `bf_zw_aligned` | `char a; int :0 aligned(8); char b` | others 9/1; A64L 16/8; `b@8` |
| `bf_unnamed_then_zw` | `char a; int :1; int :0; char b` | others 5/1; A64L 8/4 |
| `bf_unnamed_packed` / `bf_unnamed_pragma_pack1` | `char a; int :1`, `packed` / `pack(1)` | 2/1 on all four, A64L included |
| `bf_aligned_unnamed` | `char a; int :3 aligned(8); char b` | others **10/1** (moved to b64, no alignment); A64L 16/8 |
| `bf_packed_straddle` | packed: `char a:3; int b:30` | 5/1, `b@b3` |
| `bf_packed_mixed` | packed: `char a; int b:9; char c` | 4/1, `b@b8 c@3` |
| `bf_packed_member` | `char a:3; int b:30 packed; char c` | 6/1, `b@b3 c@5` |
| `bf_packed_member_char_straddle` | `char a:6; char b:4 packed` | 2/1, `b@b6` (straddles a byte) |
| `bf_packed_member_short_straddle` | `char a:6; short b:12 packed` | 3/1, `b@b6` |
| `bf_packed_llong` | packed: `char a; long long b:60; char c` | 10/1, `b@b8 c@9` |
| `bf_int128_after_char_packed` | packed: `char a; __int128 b:100` | 14/1 |
| `bf_pragma_pack1` | `pack(1)`: `char a:3; int b:30` | 5/1, `b@b3` |
| `bf_pragma_pack2` | `pack(2)`: `char a:3; int b:30; char c` | 6/2, `b@b3 c@5` |
| `bf_pragma_pack2_align` | `pack(2)`: `char a; int b:3` | 2/2, `b@b8` |
| `bf_pragma_pack4_llong` | `pack(4)`: `char a; long long b:60` | 12/4, `b@b8` |
| `bf_pragma_pack4_llong_straddle` | `pack(4)`: `int a:30; long long b:40` | 12/4, `b@b30` |
| `bf_pragma_pack8_straddle` | `pack(8)`: `int a:30; int b:4` | 8/4, **`b@b30`** |
| `bf_aligned_member` | `char a; int b:3 aligned(8)` | 16/8, `b@b64` |
| `bf_pragma_pack1_aligned` | `pack(1)`: `char a; int b:3 aligned(8)` | 2/1, `b@b8` (pack beats `aligned`) |
| `bf_packed_struct_aligned_bf` | packed: `char a; int b:3 aligned(4)` | 8/4, `b@b32` |
| `bf_packed_aligned_struct_bf` | `packed aligned(2)`: `char a:3; int b:20` | 4/2, `b@b3` |
| `bf_union` | union `int a:3; char b; long long c:40` | 8/8 |
| `bf_union_packed` / `bf_union_pragma1` | union with `long long c:40`, packed / `pack(1)` | 5/1 |
| `bf_union_aligned_member` | union `char a:3; int b:5 aligned(16)` | 16/16 |
| `bf_anon_struct_then_bf` | `struct { int a:3; }; int b:3` | 8/4, `b@b32` (no sharing across a member record) |
| `bf_named_nested` | `char x; struct { short p:3; short q:9; } n; int y:5` | 8/4, `n@2 p@b16 q@b19 y@b32` |
| `bf_typedef_aligned_lower` | `typedef int T1 aligned(1)`; `char a; T1 b:20` | 4/1, `b@b8` |
| `bf_typedef_aligned_lower_straddle` | `T1` as above; `char a:7; T1 b:30` | 5/1, `b@b8` |

### 4.4 Where GCC and Clang disagree on Linux (both targets the same)

In the research run, 3 of 160 fixtures disagreed, all from the first rule below. Of the 213
fixtures of `tests/layout/expected.txt`, 27 disagree, in these groups (GCC's result is the
expectation on Linux, Clang's on macOS):

- **A typedef with a raised `aligned` as a bit-field's type** (§4.1.1 step 3). GCC places the
  field at a multiple of that alignment, as if the field had the attribute itself; Clang uses
  the typedef's alignment only for the straddle check and for the record's alignment:
  `bf_typedef_aligned` (`typedef int TA aligned(8)`; `char a; TA b:3`: GCC 16/8 `b@b64`, Clang
  8/8 `b@b8`), `bf_typedef_aligned_after_bf`, `bf_typedef_aligned2_short`,
  `bf_typedef_aligned_of_typedef`, `bf_typedef_aligned_unnamed`,
  `bf_typedef_aligned_field_aligned_lower`, and beyond the record's offset unit
  `bf_typedef_aligned_beyond_offset_unit` (`c@b384` against `b256`).
- **A width of an integer type at a multiple of it** (§4.1.1 step 2). GCC aligns the field to
  its width, which raises the record's alignment above that of a typedef that lowered it
  (`bf_typedef_aligned_lower_int_width`: `typedef int T1 aligned(1)`; `T1 b:32` is 4/4 with GCC,
  4/1 with Clang; `_after`, `_union`, `_unnamed` on A64L, and
  `bf_typedef_aligned_lower_int128_width` for 128 bits), and spares it the move of a raised typedef
  (`bf_typedef_aligned_int_width`: `b@b32` against `b64`).
- **`aligned(N)` on a field under `#pragma pack` or with `packed`.** GCC aligns the field to
  the pragma's value when N is above it; Clang does not move it (`bf_pragma_pack2_aligned4`,
  `bf_pragma_pack2_packed_aligned4`: `b@b16` against `b8`).
- **`aligned(N)` lower than the type, and the straddle check after the move.** GCC checks the
  straddle after moving the field to its N (`bf_aligned_lower_straddle`: `short a:10; int b:20
  aligned(2)` puts `b` at b32 with GCC, b16 with Clang).
- **The `#pragma pack` state that lays a record out:** GCC's at the closing brace, Clang's at
  the opening one (`pack_inside_open1_close_reset`, `pack_inside_open_reset_close1`,
  `pack_inside_nested_close1`, `pack_inside_nested_open1`).
- **`aligned` on an enumeration:** GCC ignores it; Clang sets the enumeration's alignment to it,
  raising or lowering (`enum_aligned_member`, `enum_aligned_bitfield`, `enum_packed_aligned`).
- **Several `aligned` on one record definition or one typedef:** GCC takes the last it applies,
  Clang the largest (`aligned_several_record_lower`: `struct S aligned(8) aligned(4)` is 4/4
  with GCC, 8/8 with Clang; `aligned_several_nested_open_end`, `aligned_several_typedef`,
  `aligned_several_typedef_bare`). On a member or an object both take the largest
  (`aligned_several_member_object`). The order in which GCC applies those of a typedef is in
  `TypeTable_typeAligned()` (`src/Type.h`).

One more difference is outside the fixtures, whose format has no labels: **`#pragma pack(pop,
label)` with a label that is not on the stack.** GCC 13 warns (`'#pragma pack(pop, b)'
encountered without matching '#pragma pack(push, b)'`) and pops one entry; Clang ignores it
silently. After `#pragma pack(push, a, 1)` and `#pragma pack(pop, b)`, `struct { char c; long
l; }` has `l` at 8 with GCC, at 1 with Clang. `PragmaPack` follows GCC on Linux.

The ABI documents are silent on all of these: `aligned`, `packed` and `#pragma pack` are
extensions, so neither compiler can be called the ABI-conforming one. GCC invented them, and the
design's rule makes subc follow GCC on Linux. Clang's rule is the only one available for macOS;
whether Apple clang matches upstream Clang here is to be confirmed on the Mac.

## 5. Enumerations

Measured with `_Generic` on `(enum E)0` (the compatible type) and on each constant (the
constant's type), after the closing brace. Codes: i=int, u=unsigned int, l=long, ul=unsigned
long, uc/sc/s/us = unsigned char/signed char/short/unsigned short. The results are the same on
all four targets.

| enum | compatible type (Clang = GCC) | size | constants: Clang | constants: GCC 13 |
|---|---|---|---|---|
| `{0, 1}` | **u** | 4 | i, i | i, i |
| `{-1, 1}` | i | 4 | i, i | i, i |
| `{INT_MIN, INT_MAX}` | i | 4 | i, i | i, i |
| `{0, 0x80000000}` | u | 4 | i, **u** | **u, u** |
| `{INT_MAX, next}` (next = 2^31) | u | 4 | i, u | u, u |
| `{0, 0xffffffff}` | u | 4 | i, u | u, u |
| `{-1, 0xffffffff}` | l | 8 | i, l | l, l |
| `{-1, 0xffffffffU}` | l | 8 | i, l | l, l |
| `{0, 0x100000000}` | ul | 8 | i, **ul** (the literal is `long`) | ul, ul |
| `{0, 0x100000000UL}` | ul | 8 | i, ul | ul, ul |
| `{-1, 0x100000000}` | l | 8 | i, l | l, l |
| `{0, 0xffffffffffffffff}` | ul | 8 | i, ul | ul, ul |
| `{-1, 0x7fffffffffffffff}` | l | 8 | i, l | l, l |
| `{0xffffffffU, next}` | ul | 8 | ul, ul | ul, ul |
| `{(unsigned char)1, (short)2}` | u | 4 | i, i | i, i |
| packed `{0, 255}` | uc | 1 | i, i | i, i |
| packed `{-1, 127}` | sc | 1 | i, i | i, i |
| packed `{0, 256}` | us | 2 | i, i | i, i |
| packed `{-129}` | s | 2 | i | i |
| packed `{0x10000}` | u | 4 | i | i |
| packed `{0x100000000}` | ul | 8 | ul | ul |
| packed `{0}` | uc | 1 | i | i |

- **Compatible type (both compilers):** with no negative value, the first of `unsigned int`,
  `unsigned long` that holds all values, even when they all fit `int` (`{0,1}` is `unsigned
  int`). With a negative value: `int`, then `long`. `long long` is never chosen, because
  `long` is 64 bits on all four. A `packed` enum takes the smallest of char, short, int, long
  that holds all values (signed if any value is negative).
- **Beyond `long`** (a value that needs more than 64 bits, or a negative value with one above
  `LLONG_MAX`): GCC takes `__int128` or `unsigned __int128` (`{-1, 0xffffffffffffffffUL}` is
  16/16), Clang `long long` or `unsigned long long` (8/8), with the warning `enumeration values
  exceed range of largest integer` when a value is negative (`{-((__int128)1 << 100)}` warns
  too). The compatible type follows each target's compiler; the constants have Clang's types
  and values on every target (`B` of `{A = -1, B = 0xffffffffffffffffUL}` is `long long` -1).
- **Constants, Clang:** a constant whose value fits `int` has type `int`; any other constant
  has the enum's compatible type (`BestType` in Sema::ActOnEnumBody). This explains `{0,
  0x100000000}`: `B` is `unsigned long`, not the literal's `long`.
- **Constants, GCC 13 (also with `-std=gnu2x`):** if every value fits `int`, all are `int`.
  Otherwise *every* constant, including those that fit `int`, has the compatible type. This is
  the design's "named deviation".
- **Packed enums in headers:** none in `/usr/include` or `/usr/aarch64-linux-gnu/include`
  (searched for `enum ... __attribute__((packed))` and `__packed`). Not checked in the macOS
  SDK; the Mac agent should grep for them.
- An enum bit-field follows the compatible type for its storage unit and alignment
  (`bf_enum_big`: 8/8; `bf_enum_packed`: 1-byte unit), and for its signedness.

## 6. The fixture format and `measure.py`

### 6.1 The format (line-based, for a small C reader in `tests/unit/`)

One item per line, tokens separated by blanks, `#` to the end of the line is a comment. There
is no expression syntax, and every token is a keyword, a name, a number or an attribute with a
parenthesized number, so the reader is a tokenizer plus a switch on the first word.

```
fixture NAME                     # starts a fixture (one translation unit)
pack N | pack push [N] | pack pop | pack reset
                                 # #pragma pack(N) / (push[, N]) / (pop) / (); applies to the
                                 # records defined after it, as the pragma does
enum TAG [packed] V...           # enum TAG { TAG_0 = V0, TAG_1 = V1, ... }
typedef NAME TYPE [ATTR...]      # typedef TYPE NAME ATTRS;
object NAME TYPE [ATTR...]       # an object at file scope (sizeof, __alignof__ measured)
struct TAG [ATTR...]             # a record definition (ATTRs on the definition), its members
union TAG [ATTR...]              #   one per line, closed by 'end'
  TYPE NAME[DIM]... [:W] [ATTR...]   # a member; DIM is a number, 0, or empty (flexible)
  TYPE :W [ATTR...]                  # an unnamed bit-field
  struct [ATTR...]                   # a nested record of unnamed type...
    ...
  end [NAME[DIM]...] [ATTR...]       # ...closed with the member's name (none: anonymous
end                                  #    member) and the member's own attributes
expect TARGET[,TARGET...] KIND:NAME size=N align=N MEMBER=OFFSET BITFIELD=bBIT:WIDTH
expect TARGET[,TARGET...] error     # the expectations (written by measure.py --expect)

TYPE: bool char schar uchar short ushort int sint uint long ulong llong ullong int128 uint128
      float double ldouble cfloat cdouble cldouble ptr | struct:TAG | union:TAG | enum:TAG |
      a typedef NAME of the fixture
ATTR: packed | aligned | aligned(N) | alignas(N)    (alignas: members and objects only)
```

`sint` is an explicitly `signed int` (for signedness, if wanted). A member path in `expect`
uses dots through named nested members (`n.p=b16:3`); members of anonymous members use their
own names. Every record with a tag, every typedef, every enum and every object is measured;
members inside array members are not. The test reader needs only the items above, and every
item maps to something part 3 builds directly: a record type with members, attributed
typedefs, the pragma-pack state handed to layout, objects with alignment.

Example (`expected.txt`):
```
fixture bf_zw_char_int_char
struct S
  char a
  int :0
  char b
end
expect x86_64-linux-gnu,arm64-apple-macos,x86_64-apple-macos struct:S size=5 align=1 a=0 b=4
expect aarch64-linux-gnu struct:S size=8 align=4 a=0 b=4
```

### 6.2 `measure.py`

`python3 measure.py fixtures.txt [--json R.json] [--md R.md] [--expect E.txt] [--only NAME...]
[--c NAME] [--keep DIR]`

- It generates C for each fixture: the definitions, then `unsigned long long m__[] = {
  sizeof, _Alignof, __builtin_offsetof ... }`. For each named bit-field, `bfaN__` with the
  field set to -1 (1 for `_Bool`) and the rest zero, and `bfbN__` with the field set to 1.
  Under `__clang__` it also emits `bfsN__ = ((T){.f = -1}).f < 0` (signedness; Clang folds
  it).
- It compiles with `-std=gnu11 -O0 -w -fno-common -S` for the four targets with Clang and the
  two Linux ones with GCC (in parallel; the 160 fixtures took about 2 s).
- It parses the assembler's data directives, per architecture: `.byte .short .value .hword
  .2byte .long .int .4byte .quad .xword .8byte`, `.word` (2 bytes on x86, 4 on AArch64),
  `.zero/.space N[,v]`, `.ascii/.asciz/.string`, and Mach-O `.zerofill seg,sect,sym,size`.
  It gets each symbol's bytes from these. A field's bits are the set bits of `bfa`; they must
  be contiguous, and `bfb`'s single set bit must be the lowest. Padding is not assumed to be
  zero, because only the difference matters: static zero-initialization zeroes it anyway, and
  any other set bit would be reported as non-contiguous.
- For Clang it cross-checks each bit-field against `-fdump-record-layouts-complete` in a
  *separate* `-fsyntax-only` run (§3: the option perturbs layout).
- Its outputs: JSON (one object per fixture × target × compiler: `layout` →
  `{"struct S": {"size", "align", "a": offset, "b": {"bit", "width", "signed"}}}`, or
  `error`, plus `notes` for any anomaly; there were none). A markdown report groups the
  targets with equal results and flags GCC/Clang differences. The `--expect` file holds the
  fixtures with `expect` lines: GCC's result on a Linux target where the two disagree, with
  Clang's as a comment; Clang's for macOS. `measure.py` reads its own `--expect` output back,
  and doing so gives identical results.
- To extend it for the Mac: add Apple clang (`cc -arch arm64` / `-arch x86_64`) as a third
  compiler for the macOS targets in `TARGETS`/`GCC`. The parser already handles Mach-O
  (`_` prefixes, `;` comments, `.zerofill`).

Run on the 160 fixtures of the appendix: 18 results are errors (3 fixtures that both compilers
reject), 480 Clang bit-field positions are all confirmed by Clang's dump, and the only GCC/Clang
differences are the three fixtures of the first group of §4.4.

## 7. What the macOS targets may differ in (to check with Apple clang 21 on a Mac)

The A64M and X64M results above come from upstream Clang 18 cross targets. Expected to be the
same, but worth confirming:
1. **Zero-width and unnamed bit-fields on arm64:** upstream sets `UseZeroLengthBitfieldAlignment
   = false` for Darwin AArch64 (5/1 for `char a; int :0; char b`). Apple's own ABI page does not
   mention bit-fields, so the fixtures `bf_zw_*` and `bf_unnamed_*` should be run with Apple
   clang.
2. **`long double` = `double`** on arm64 (8/8; `_Complex long double` 16/8). `pragma_pack4_double`
   and `pragma_pack8_ldouble` show the knock-on effects.
3. **`__BIGGEST_ALIGNMENT__` is 8 on arm64, but `aligned` with no argument gives 16** in
   upstream Clang. Confirm with Apple clang, and check `max_align_t` in Apple's
   `<stddef.h>`, since subc ships its own headers.
4. **`#pragma pack` semantics:** upstream has `-fapple-pragma-pack` (off by default), under which
   `#pragma pack(N)` behaves like push and `#pragma pack()` like pop. Measured with Clang 18:
   `pack(push,1); pack(2); pack(); struct A` gives A 8/4 by default and 5/1 with
   `-fapple-pragma-pack`. Check that Apple clang does not enable it by default (`cc -###`), and
   grep the SDK for `#pragma pack(` sequences whose meaning differs between the two semantics.
5. **`#pragma options align=...`** (`packed`, `power`, `natural`, `reset`): Clang honors it on
   every target. Grep the SDK's C headers for it; if it is used, subc needs it on macOS
   (`mac68k` is an error on 64-bit targets).
6. **The typedef-`aligned` bit-field rule (§4.4):** confirm that Apple clang places the field as
   upstream Clang does.
7. **Enums in the SDK:** packed enums (`__attribute__((packed))`) and enums with a fixed
   underlying type (`enum E : uint8_t`, behind `__enum_decl`/`CF_ENUM`/`OS_ENUM`-style
   macros) both change the size. Clang 18 accepts a fixed underlying type in C (`enum E :
   unsigned char` is 1 byte; it warns only under `-pedantic`: "enumeration types with a fixed
   underlying type are a Clang extension"), and `__has_extension(cxx_fixed_enum)` is 1 in C
   mode. The SDK's macros normally test such features, and subc (and the sweep's reference)
   answer 0, so the plain fallback should be selected. Grep the SDK to confirm that no header
   on the corpus reaches a fixed underlying type or a packed enum unconditionally.
8. Everything else (va_list, the scalar table, `#pragma pack` capping, `packed`/`aligned`
   interplay) is target-independent in Clang's `ItaniumRecordLayoutBuilder` apart from the
   flags in §1. A difference in Apple clang would be a divergence from upstream, not an ABI
   rule.

---

## Appendix: results for the 160 fixtures of the research run

These are the first 160 of the fixtures now in `tests/layout/expected.txt`, which holds the
results of all 213. Each fixture is shown on one line (lines of the fixture joined by ` ; `), followed by Clang's
result grouped by target. GCC on a Linux target is listed only where it differs.

- **`basic`** `struct S ; char a ; int b ; char c ; end`
  - X64L,A64L,A64M,X64M: struct S: 12/4 a@0 b@4 c@8
- **`scalars_ld_i128`** `struct S ; char a ; ldouble ld ; char b ; int128 i ; char c ; cldouble cld ; char d ; cdouble cd ; end`
  - X64L,A64L,X64M: struct S: 144/16 a@0 ld@16 b@32 i@48 c@64 cld@80 d@112 cd@120
  - A64M: struct S: 96/16 a@0 ld@8 b@16 i@32 c@48 cld@56 d@72 cd@80
- **`union_basic`** `union U ; char a ; int b ; double c ; char d[13] ; end`
  - X64L,A64L,A64M,X64M: union U: 16/8 a@0 b@0 c@0 d@0
- **`array_members`** `struct S ; char a ; short arr[3] ; char b ; ldouble x[2] ; end`
  - X64L,A64L,X64M: struct S: 48/16 a@0 arr@2 b@8 x@16
  - A64M: struct S: 32/8 a@0 arr@2 b@8 x@16
- **`fam_char`** `struct S ; int n ; char d[] ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/4 n@0 d@4
- **`fam_int_after_char`** `struct S ; char c ; int d[] ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/4 c@0 d@4
- **`fam_double`** `struct S ; char c ; double d[] ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/8 c@0 d@8
- **`fam_ldouble`** `struct S ; int n ; ldouble d[] ; end`
  - X64L,A64L,X64M: struct S: 16/16 n@0 d@16
  - A64M: struct S: 8/8 n@0 d@8
- **`zero_len_array`** `struct S ; char c ; int z[0] ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/4 c@0 z@4
- **`zero_len_array_middle`** `struct S ; char c ; double z[0] ; char d ; end`
  - X64L,A64L,A64M,X64M: struct S: 16/8 c@0 z@8 d@8
- **`empty_struct`** `struct E ; end`
  - X64L,A64L,A64M,X64M: struct E: 0/1
- **`empty_union`** `union U ; end`
  - X64L,A64L,A64M,X64M: union U: 0/1
- **`empty_member`** `struct E ; end ; struct S ; char a ; struct:E e ; char b ; struct:E e2[4] ; char c ; end`
  - X64L,A64L,A64M,X64M: struct E: 0/1; struct S: 3/1 a@0 e@1 b@1 e2@2 c@2
- **`only_zero_len`** `struct S ; int z[0] ; end`
  - X64L,A64L,A64M,X64M: struct S: 0/4 z@0
- **`fam_nested_end`** `struct F ; int n ; char d[] ; end ; struct S ; int x ; struct:F f ; end`
  - X64L,A64L,A64M,X64M: struct F: 4/4 n@0 d@4; struct S: 8/4 x@0 f@4
- **`fam_nested_middle`** `struct F ; int n ; char d[] ; end ; struct S ; struct:F f ; char x ; end`
  - X64L,A64L,A64M,X64M: struct F: 4/4 n@0 d@4; struct S: 8/4 f@0 x@4
- **`fam_in_union`** `union U ; int a ; char d[] ; end`
  - X64L,A64L,A64M,X64M: ERROR: flexible array member 'd' in a union is not allowed
- **`anon_struct`** `struct S ; char a ; struct ; int b ; char c ; end ; char d ; end`
  - X64L,A64L,A64M,X64M: struct S: 16/4 a@0 b@4 c@8 d@12
- **`anon_union`** `struct S ; char a ; union ; short b ; double c ; end ; char d ; end`
  - X64L,A64L,A64M,X64M: struct S: 24/8 a@0 b@8 c@8 d@16
- **`anon_struct_packed_type`** `struct S ; char a ; struct packed ; char b ; int c ; end ; char d ; end`
  - X64L,A64L,A64M,X64M: struct S: 7/1 a@0 b@1 c@2 d@6
- **`named_nested`** `struct S ; char a ; struct ; char b ; long c ; end n ; char d ; end`
  - X64L,A64L,A64M,X64M: struct S: 32/8 a@0 n@8 n.b@8 n.c@16 d@24
- **`alignas_member`** `struct S ; char a ; char b alignas(16) ; char c ; end`
  - X64L,A64L,A64M,X64M: struct S: 32/16 a@0 b@16 c@17
- **`alignas_member_lower`** `struct S ; char a ; int b alignas(1) ; end`
  - X64L,A64L,A64M,X64M: ERROR: requested alignment is less than minimum alignment of 4 for type 'int'
- **`aligned_member_raise`** `struct S ; char a ; int b aligned(16) ; end`
  - X64L,A64L,A64M,X64M: struct S: 32/16 a@0 b@16
- **`aligned_member_lower`** `struct S ; char a ; int b aligned(1) ; char c ; end`
  - X64L,A64L,A64M,X64M: struct S: 12/4 a@0 b@4 c@8
- **`aligned_member_noarg`** `struct S ; char a aligned ; end`
  - X64L,A64L,A64M,X64M: struct S: 16/16 a@0
- **`aligned_struct_raise`** `struct S aligned(16) ; char a ; end`
  - X64L,A64L,A64M,X64M: struct S: 16/16 a@0
- **`aligned_struct_lower`** `struct S aligned(1) ; int a ; char b ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@0 b@4
- **`aligned_union`** `union U aligned(8) ; char a[5] ; end`
  - X64L,A64L,A64M,X64M: union U: 8/8 a@0
- **`typedef_aligned_raise`** `typedef T int aligned(16) ; struct S ; char a ; T b ; end`
  - X64L,A64L,A64M,X64M: typedef T: 4/16; struct S: 32/16 a@0 b@16
- **`typedef_aligned_lower`** `typedef T int aligned(1) ; struct S ; char a ; T b ; end`
  - X64L,A64L,A64M,X64M: typedef T: 4/1; struct S: 5/1 a@0 b@1
- **`typedef_aligned_lower_record`** `struct In ; int a ; char b ; end ; typedef TI struct:In aligned(1) ; struct S ; char a ; TI b ; end`
  - X64L,A64L,A64M,X64M: struct In: 8/4 a@0 b@4; typedef TI: 8/1; struct S: 9/1 a@0 b@1
- **`typedef_packed_ignored`** `struct In ; char c ; int i ; end ; typedef TP struct:In packed ; struct S ; char a ; TP b ; end`
  - X64L,A64L,A64M,X64M: struct In: 8/4 c@0 i@4; typedef TP: 8/4; struct S: 12/4 a@0 b@4
- **`typedef_aligned_array_error`** `typedef T char aligned(2) ; struct S ; T arr[3] ; end`
  - X64L,A64L,A64M,X64M: ERROR: size of array element of type 'T' (aka 'char') (1 bytes) isn't a multiple of its alignment (2 bytes)
- **`object_aligned`** `object o1 int aligned(32) ; object o2 char alignas(16) ; object o3 int aligned(1) ; typedef T int aligned(1) ; object o4 T`
  - X64L,A64L,A64M,X64M: object o1: 4/32; object o2: 1/16; object o3: 4/1; typedef T: 4/1; object o4: 4/1
- **`packed_struct`** `struct S packed ; char a ; int b ; short c ; end`
  - X64L,A64L,A64M,X64M: struct S: 7/1 a@0 b@1 c@5
- **`packed_member`** `struct S ; char a ; int b packed ; char c ; end`
  - X64L,A64L,A64M,X64M: struct S: 6/1 a@0 b@1 c@5
- **`packed_member_record`** `struct In ; int x ; end ; struct S ; char a ; struct:In i packed ; end`
  - X64L,A64L,A64M,X64M: struct In: 4/4 x@0; struct S: 5/1 a@0 i@1
- **`packed_struct_with_record`** `struct In ; char c ; int x ; end ; struct S packed ; char a ; struct:In i ; end`
  - X64L,A64L,A64M,X64M: struct In: 8/4 c@0 x@4; struct S: 9/1 a@0 i@1
- **`packed_aligned_struct`** `struct S packed aligned(4) ; char a ; int b ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@0 b@1
- **`packed_struct_aligned_member`** `struct S packed ; char a ; int b aligned(4) ; char c ; end`
  - X64L,A64L,A64M,X64M: struct S: 12/4 a@0 b@4 c@8
- **`packed_struct_alignas_member`** `struct S packed ; char a ; int b alignas(8) ; end`
  - X64L,A64L,A64M,X64M: struct S: 16/8 a@0 b@8
- **`packed_union`** `union U packed ; char a ; int b ; end`
  - X64L,A64L,A64M,X64M: union U: 4/1 a@0 b@0
- **`pragma_pack1`** `pack 1 ; struct S ; char a ; int b ; end`
  - X64L,A64L,A64M,X64M: struct S: 5/1 a@0 b@1
- **`pragma_pack2`** `pack 2 ; struct S ; char a ; int b ; char c ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/2 a@0 b@2 c@6
- **`pragma_pack4_double`** `pack 4 ; struct S ; char a ; double d ; ldouble ld ; end`
  - X64L,A64L,X64M: struct S: 28/4 a@0 d@4 ld@12
  - A64M: struct S: 20/4 a@0 d@4 ld@12
- **`pragma_pack8_ldouble`** `pack 8 ; struct S ; char a ; ldouble x ; int128 i ; end`
  - X64L,A64L,X64M: struct S: 40/8 a@0 x@8 i@24
  - A64M: struct S: 32/8 a@0 x@8 i@16
- **`pragma_pack16`** `pack 16 ; struct S ; char a ; int b ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@0 b@4
- **`pragma_pack1_aligned_member`** `pack 1 ; struct S ; char a ; int b aligned(8) ; end`
  - X64L,A64L,A64M,X64M: struct S: 5/1 a@0 b@1
- **`pragma_pack2_aligned_struct`** `pack 2 ; struct S aligned(8) ; char a ; int b ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/8 a@0 b@2
- **`pragma_pack1_alignas_member`** `pack 1 ; struct S ; char a ; int b alignas(8) ; end`
  - X64L,A64L,A64M,X64M: struct S: 5/1 a@0 b@1
- **`pragma_pack2_nested`** `struct In ; char c ; int x ; end ; pack 2 ; struct S ; char a ; struct:In i ; end`
  - X64L,A64L,A64M,X64M: struct In: 8/4 c@0 x@4; struct S: 10/2 a@0 i@2
- **`pragma_pack_push_pop`** `pack push 1 ; struct A ; char a ; int b ; end ; pack pop ; struct B ; char a ; int b ; end`
  - X64L,A64L,A64M,X64M: struct A: 5/1 a@0 b@1; struct B: 8/4 a@0 b@4
- **`pragma_pack_push_nested`** `pack 2 ; pack push 1 ; struct A ; char a ; int b ; end ; pack pop ; struct B ; char a ; int b ; end`
  - X64L,A64L,A64M,X64M: struct A: 5/1 a@0 b@1; struct B: 6/2 a@0 b@2
- **`pragma_pack1_packed_typedef`** `pack 1 ; typedef T int aligned(8) ; struct S ; char a ; T b ; end`
  - X64L,A64L,A64M,X64M: typedef T: 4/8; struct S: 5/1 a@0 b@1
- **`pragma_pack4_aligned16_member`** `pack 4 ; struct S ; char a ; int b aligned(16) ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@0 b@4
- **`bf_basic`** `struct S ; int a :3 ; int b :5 ; int c :24 ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/4 a@b0:3 b@b3:5 c@b8:24
- **`bf_straddle_int`** `struct S ; int a :30 ; int b :4 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@b0:30 b@b32:4
- **`bf_char_then_int30`** `struct S ; char a :3 ; int b :30 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@b0:3 b@b32:30
- **`bf_after_char_fits`** `struct S ; char a ; int b :24 ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/4 a@0 b@b8:24
- **`bf_after_char_nofit`** `struct S ; char a ; int b :32 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@0 b@b32:32
- **`bf_short_straddle`** `struct S ; char a ; short b :9 ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/2 a@0 b@b16:9
- **`bf_align_contrib`** `struct S ; char a ; int b :1 ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/4 a@0 b@b8:1
- **`bf_mixed_pack`** `struct S ; char a :4 ; short b :6 ; int c :10 ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/4 a@b0:4 b@b4:6 c@b10:10
- **`bf_int_then_char`** `struct S ; int a :4 ; char b :6 ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/4 a@b0:4 b@b8:6
- **`bf_after_members`** `struct S ; char a ; char b ; int c :16 ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/4 a@0 b@1 c@b16:16
- **`bf_after_array`** `struct S ; char a[3] ; int b :9 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@0 b@b32:9
- **`bf_char_pair`** `struct S ; char a :7 ; char b :2 ; end`
  - X64L,A64L,A64M,X64M: struct S: 2/1 a@b0:7 b@b8:2
- **`bf_short_pair`** `struct S ; short a :10 ; short b :10 ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/2 a@b0:10 b@b16:10
- **`bf_full_width`** `struct S ; int a :32 ; int b :1 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@b0:32 b@b32:1
- **`bf_then_member`** `struct S ; int a :3 ; char b ; int c :3 ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/4 b@1 a@b0:3 c@b16:3
- **`bf_llong_first`** `struct S ; llong a :1 ; char b ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/8 b@1 a@b0:1
- **`bf_long`** `struct S ; char a ; long b :40 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/8 a@0 b@b8:40
- **`bf_llong_fits`** `struct S ; char a ; llong b :40 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/8 a@0 b@b8:40
- **`bf_llong_straddle`** `struct S ; int a :30 ; llong b :40 ; end`
  - X64L,A64L,A64M,X64M: struct S: 16/8 a@b0:30 b@b64:40
- **`bf_int128_fits`** `struct S ; char a ; int128 b :100 ; end`
  - X64L,A64L,A64M,X64M: struct S: 16/16 a@0 b@b8:100
- **`bf_int128_straddle`** `struct S ; llong a :60 ; uint128 b :70 ; end`
  - X64L,A64L,A64M,X64M: struct S: 32/16 a@b0:60 b@b128:70
- **`bf_bool`** `struct S ; bool a :1 ; bool b :1 ; int c :3 ; bool d :1 ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/4 a@b0:1 b@b1:1 c@b2:3 d@b5:1
- **`bf_signedness`** `enum EU 0 3 ; enum EN -1 3 ; struct S ; char c :4 ; schar sc :4 ; uchar uc :4 ; int i :4 ; sint si :4 ; uint ui :4 ; long l :4 ; enum:EU eu :4 ; enum:EN en :4 ; end`
  - X64L,A64L,A64M,X64M: enum EU: 4/4; enum EN: 4/4; struct S: 8/8 c@b0:4 sc@b4:4 uc@b8:4 i@b12:4 si@b16:4 ui@b20:4 l@b24:4 eu@b28:4 en@b32:4
- **`bf_enum_uint`** `enum E 0 3 ; struct S ; enum:E e :2 ; char c ; end`
  - X64L,A64L,A64M,X64M: enum E: 4/4; struct S: 4/4 c@1 e@b0:2
- **`bf_enum_big`** `enum E 0 0x100000000 ; struct S ; char c ; enum:E e :40 ; end`
  - X64L,A64L,A64M,X64M: enum E: 8/8; struct S: 8/8 c@0 e@b8:40
- **`bf_enum_packed`** `enum E packed 0 3 ; struct S ; char c ; enum:E e :3 ; end`
  - X64L,A64L,A64M,X64M: enum E: 1/1; struct S: 2/1 c@0 e@b8:3
- **`bf_typedef_aligned`** `typedef TA int aligned(8) ; struct S ; char a ; TA b :3 ; end`
  - X64L,A64L,A64M,X64M: typedef TA: 4/8; struct S: 8/8 a@0 b@b8:3
  - **GCC on X64L differs:** typedef TA: 4/8; struct S: 16/8 a@0 b@b64:3
  - **GCC on A64L differs:** typedef TA: 4/8; struct S: 16/8 a@0 b@b64:3
- **`bf_typedef_aligned_lower`** `typedef T1 int aligned(1) ; struct S ; char a ; T1 b :20 ; end`
  - X64L,A64L,A64M,X64M: typedef T1: 4/1; struct S: 4/1 a@0 b@b8:20
- **`bf_unnamed_align`** `struct S ; char a ; int :1 ; end`
  - X64L,A64M,X64M: struct S: 2/1 a@0
  - A64L: struct S: 4/4 a@0
- **`bf_unnamed_llong`** `struct S ; char a ; llong :3 ; char b ; end`
  - X64L,A64M,X64M: struct S: 3/1 a@0 b@2
  - A64L: struct S: 8/8 a@0 b@2
- **`bf_unnamed_between`** `struct S ; int a :3 ; int :5 ; int b :3 ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/4 a@b0:3 b@b8:3
- **`bf_only_unnamed`** `struct S ; int :3 ; end`
  - X64L,A64M,X64M: struct S: 1/1
  - A64L: struct S: 4/4
- **`bf_zw_char_int_char`** `struct S ; char a ; int :0 ; char b ; end`
  - X64L,A64M,X64M: struct S: 5/1 a@0 b@4
  - A64L: struct S: 8/4 a@0 b@4
- **`bf_zw_char_int_char_packed`** `struct S packed ; char a ; int :0 ; char b ; end`
  - X64L,A64M,X64M: struct S: 5/1 a@0 b@4
  - A64L: struct S: 8/4 a@0 b@4
- **`bf_zw_pragma_pack1`** `pack 1 ; struct S ; char a ; int :0 ; char b ; end`
  - X64L,A64M,X64M: struct S: 5/1 a@0 b@4
  - A64L: struct S: 8/4 a@0 b@4
- **`bf_zw_first`** `struct S ; int :0 ; char b ; end`
  - X64L,A64M,X64M: struct S: 1/1 b@0
  - A64L: struct S: 4/4 b@0
- **`bf_zw_trailing`** `struct S ; char a ; int :0 ; end`
  - X64L,A64M,X64M: struct S: 4/1 a@0
  - A64L: struct S: 4/4 a@0
- **`bf_zw_only`** `struct S ; int :0 ; end`
  - X64L,A64M,X64M: struct S: 0/1
  - A64L: struct S: 0/4
- **`bf_zw_after_bf`** `struct S ; char a :3 ; int :0 ; char b :3 ; end`
  - X64L,A64M,X64M: struct S: 5/1 a@b0:3 b@b32:3
  - A64L: struct S: 8/4 a@b0:3 b@b32:3
- **`bf_zw_same_unit`** `struct S ; int a :3 ; int :0 ; int b :3 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@b0:3 b@b32:3
- **`bf_zw_char_type`** `struct S ; int a :3 ; char :0 ; int b :3 ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/4 a@b0:3 b@b8:3
- **`bf_zw_llong`** `struct S ; char a ; llong :0 ; char b ; end`
  - X64L,A64M,X64M: struct S: 9/1 a@0 b@8
  - A64L: struct S: 16/8 a@0 b@8
- **`bf_zw_int128`** `struct S ; char a ; int128 :0 ; char b ; end`
  - X64L,A64M,X64M: struct S: 17/1 a@0 b@16
  - A64L: struct S: 32/16 a@0 b@16
- **`bf_zw_short_llong`** `struct S ; short a :3 ; llong :0 ; short b :3 ; end`
  - X64L,A64M,X64M: struct S: 10/2 a@b0:3 b@b64:3
  - A64L: struct S: 16/8 a@b0:3 b@b64:3
- **`bf_unnamed_then_zw`** `struct S ; char a ; int :1 ; int :0 ; char b ; end`
  - X64L,A64M,X64M: struct S: 5/1 a@0 b@4
  - A64L: struct S: 8/4 a@0 b@4
- **`bf_zw_in_union`** `union U ; char a ; int :0 ; end`
  - X64L,A64M,X64M: union U: 1/1 a@0
  - A64L: union U: 4/4 a@0
- **`bf_unnamed_in_union`** `union U ; char a ; int :5 ; end`
  - X64L,A64M,X64M: union U: 1/1 a@0
  - A64L: union U: 4/4 a@0
- **`bf_zw_aligned_member_after`** `struct S ; char a ; int :0 ; char b ; short c ; end`
  - X64L,A64M,X64M: struct S: 8/2 a@0 b@4 c@6
  - A64L: struct S: 8/4 a@0 b@4 c@6
- **`bf_zw_in_anon`** `struct S ; char a ; struct ; char b ; int :0 ; end ; char c ; end`
  - X64L,A64M,X64M: struct S: 6/1 a@0 b@1 c@5
  - A64L: struct S: 12/4 a@0 b@4 c@8
- **`bf_packed_straddle`** `struct S packed ; char a :3 ; int b :30 ; end`
  - X64L,A64L,A64M,X64M: struct S: 5/1 a@b0:3 b@b3:30
- **`bf_packed_mixed`** `struct S packed ; char a ; int b :9 ; char c ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/1 a@0 c@3 b@b8:9
- **`bf_packed_member`** `struct S ; char a :3 ; int b :30 packed ; char c ; end`
  - X64L,A64L,A64M,X64M: struct S: 6/1 c@5 a@b0:3 b@b3:30
- **`bf_packed_llong`** `struct S packed ; char a ; llong b :60 ; char c ; end`
  - X64L,A64L,A64M,X64M: struct S: 10/1 a@0 c@9 b@b8:60
- **`bf_pragma_pack1`** `pack 1 ; struct S ; char a :3 ; int b :30 ; end`
  - X64L,A64L,A64M,X64M: struct S: 5/1 a@b0:3 b@b3:30
- **`bf_pragma_pack2`** `pack 2 ; struct S ; char a :3 ; int b :30 ; char c ; end`
  - X64L,A64L,A64M,X64M: struct S: 6/2 c@5 a@b0:3 b@b3:30
- **`bf_pragma_pack4_llong`** `pack 4 ; struct S ; char a ; llong b :60 ; end`
  - X64L,A64L,A64M,X64M: struct S: 12/4 a@0 b@b8:60
- **`bf_pragma_pack1_llong_align`** `pack 1 ; struct S ; char a ; llong b :3 ; end`
  - X64L,A64L,A64M,X64M: struct S: 2/1 a@0 b@b8:3
- **`bf_aligned_member`** `struct S ; char a ; int b :3 aligned(8) ; end`
  - X64L,A64L,A64M,X64M: struct S: 16/8 a@0 b@b64:3
- **`bf_aligned_unnamed`** `struct S ; char a ; int :3 aligned(8) ; char b ; end`
  - X64L,A64M,X64M: struct S: 10/1 a@0 b@9
  - A64L: struct S: 16/8 a@0 b@9
- **`bf_pragma_pack1_aligned`** `pack 1 ; struct S ; char a ; int b :3 aligned(8) ; end`
  - X64L,A64L,A64M,X64M: struct S: 2/1 a@0 b@b8:3
- **`bf_packed_struct_aligned_bf`** `struct S packed ; char a ; int b :3 aligned(4) ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@0 b@b32:3
- **`bf_union`** `union U ; int a :3 ; char b ; llong c :40 ; end`
  - X64L,A64L,A64M,X64M: union U: 8/8 b@0 a@b0:3 c@b0:40
- **`bf_union_packed`** `union U packed ; int a :3 ; llong c :40 ; end`
  - X64L,A64L,A64M,X64M: union U: 5/1 a@b0:3 c@b0:40
- **`bf_anon_struct_then_bf`** `struct S ; struct ; int a :3 ; end ; int b :3 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@b0:3 b@b32:3
- **`bf_named_nested`** `struct S ; char x ; struct ; short p :3 ; short q :9 ; end n ; int y :5 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 x@0 n@2 n.p@b16:3 n.q@b19:9 y@b32:5
- **`bf_pragma_pack8_straddle`** `pack 8 ; struct S ; int a :30 ; int b :4 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@b0:30 b@b30:4
- **`bf_pragma_pack16_straddle`** `pack 16 ; struct S ; int a :30 ; int b :4 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@b0:30 b@b30:4
- **`bf_pragma_pack_reset_straddle`** `pack 1 ; pack reset ; struct S ; int a :30 ; int b :4 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@b0:30 b@b32:4
- **`bf_pragma_pack4_llong_straddle`** `pack 4 ; struct S ; int a :30 ; llong b :40 ; end`
  - X64L,A64L,A64M,X64M: struct S: 12/4 a@b0:30 b@b30:40
- **`bf_pragma_pack2_align`** `pack 2 ; struct S ; char a ; int b :3 ; end`
  - X64L,A64L,A64M,X64M: struct S: 2/2 a@0 b@b8:3
- **`bf_packed_member_char_straddle`** `struct S ; char a :6 ; char b :4 packed ; end`
  - X64L,A64L,A64M,X64M: struct S: 2/1 a@b0:6 b@b6:4
- **`bf_packed_member_short_straddle`** `struct S ; char a :6 ; short b :12 packed ; end`
  - X64L,A64L,A64M,X64M: struct S: 3/1 a@b0:6 b@b6:12
- **`bf_unnamed_packed`** `struct S packed ; char a ; int :1 ; end`
  - X64L,A64L,A64M,X64M: struct S: 2/1 a@0
- **`bf_unnamed_pragma_pack1`** `pack 1 ; struct S ; char a ; int :1 ; end`
  - X64L,A64L,A64M,X64M: struct S: 2/1 a@0
- **`bf_zw_pragma_pack2`** `pack 2 ; struct S ; char a ; int :0 ; char b ; end`
  - X64L,A64M,X64M: struct S: 5/1 a@0 b@4
  - A64L: struct S: 8/4 a@0 b@4
- **`bf_zw_llong_pragma_pack4`** `pack 4 ; struct S ; char a ; llong :0 ; char b ; end`
  - X64L,A64M,X64M: struct S: 9/1 a@0 b@8
  - A64L: struct S: 16/8 a@0 b@8
- **`bf_zw_then_named`** `struct S ; char a ; int :0 ; int b :3 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@0 b@b32:3
- **`bf_zw_aligned`** `struct S ; char a ; int :0 aligned(8) ; char b ; end`
  - X64L,A64M,X64M: struct S: 9/1 a@0 b@8
  - A64L: struct S: 16/8 a@0 b@8
- **`bf_unnamed_straddle`** `struct S ; int a :30 ; int :4 ; int b :2 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@b0:30 b@b36:2
- **`bf_char_then_llong`** `struct S ; char a :4 ; llong b :60 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/8 a@b0:4 b@b4:60
- **`bf_short_then_int17`** `struct S ; short a ; int b :17 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@0 b@b32:17
- **`bf_three_chars_int9`** `struct S ; char a ; char b ; char c ; int d :9 ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@0 b@1 c@2 d@b32:9
- **`bf_aligned_struct_lower`** `struct S aligned(1) ; char a ; int b :4 ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/4 a@0 b@b8:4
- **`bf_packed_struct_llong_first`** `struct S packed ; char a ; llong b :3 ; end`
  - X64L,A64L,A64M,X64M: struct S: 2/1 a@0 b@b8:3
- **`bf_packed_aligned_struct_bf`** `struct S packed aligned(2) ; char a :3 ; int b :20 ; end`
  - X64L,A64L,A64M,X64M: struct S: 4/2 a@b0:3 b@b3:20
- **`bf_enum_signed_packed`** `enum E packed -1 100 ; struct S ; char c ; enum:E e :7 ; end`
  - X64L,A64L,A64M,X64M: enum E: 1/1; struct S: 2/1 c@0 e@b8:7
- **`bf_int128_after_char_packed`** `struct S packed ; char a ; int128 b :100 ; end`
  - X64L,A64L,A64M,X64M: struct S: 14/1 a@0 b@b8:100
- **`bf_union_aligned_member`** `union U ; char a :3 ; int b :5 aligned(16) ; end`
  - X64L,A64L,A64M,X64M: union U: 16/16 a@b0:3 b@b0:5
- **`bf_union_pragma1`** `pack 1 ; union U ; char a ; llong c :40 ; end`
  - X64L,A64L,A64M,X64M: union U: 5/1 a@0 c@b0:40
- **`packed_struct_aligned2_member`** `struct S packed ; char a ; int b aligned(2) ; end`
  - X64L,A64L,A64M,X64M: struct S: 6/2 a@0 b@2
- **`packed_member_aligned2`** `struct S ; char a ; int b packed aligned(2) ; char c ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/2 a@0 b@2 c@6
- **`pragma_pack2_packed_struct`** `pack 2 ; struct S packed ; char a ; int b ; end`
  - X64L,A64L,A64M,X64M: struct S: 5/1 a@0 b@1
- **`pragma_pack1_aligned_struct`** `pack 1 ; struct S aligned(4) ; char a ; int b ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/4 a@0 b@1
- **`pragma_pack4_overaligned_member_type`** `struct In aligned(16) ; char c ; end ; pack 4 ; struct S ; char a ; struct:In i ; end`
  - X64L,A64L,A64M,X64M: struct In: 16/16 c@0; struct S: 20/4 a@0 i@4
- **`pragma_pack1_union`** `pack 1 ; union U ; char a[5] ; int b ; end`
  - X64L,A64L,A64M,X64M: union U: 5/1 a@0 b@0
- **`union_alignas`** `union U ; char a alignas(8) ; short b ; end`
  - X64L,A64L,A64M,X64M: union U: 8/8 a@0 b@0
- **`typedef_aligned_struct_raise`** `struct In ; char c ; end ; typedef TI struct:In aligned(8) ; struct S ; char a ; TI b ; char c ; end`
  - X64L,A64L,A64M,X64M: struct In: 1/1 c@0; typedef TI: 1/8; struct S: 16/8 a@0 b@8 c@9
- **`alignas_on_anon_member`** `struct S ; char a ; struct ; char b ; end alignas(8) ; end`
  - X64L,A64L,A64M,X64M: struct S: 16/8 a@0 b@8
- **`packed_anon_member`** `struct S ; char a ; struct ; int b ; end packed ; end`
  - X64L,A64L,A64M,X64M: struct S: 5/1 a@0 b@1
- **`fam_packed`** `struct S packed ; char c ; int d[] ; end`
  - X64L,A64L,A64M,X64M: struct S: 1/1 c@0 d@1
- **`fam_aligned`** `struct S ; char c ; int d[] aligned(8) ; end`
  - X64L,A64L,A64M,X64M: struct S: 8/8 c@0 d@8
- **`bf_typedef_aligned_after_bf`** `typedef TA int aligned(8) ; struct S ; int a :3 ; TA b :3 ; end`
  - X64L,A64L,A64M,X64M: typedef TA: 4/8; struct S: 8/8 a@b0:3 b@b3:3
  - **GCC on X64L differs:** typedef TA: 4/8; struct S: 16/8 a@b0:3 b@b64:3
  - **GCC on A64L differs:** typedef TA: 4/8; struct S: 16/8 a@b0:3 b@b64:3
- **`bf_typedef_aligned_lower_straddle`** `typedef T1 int aligned(1) ; struct S ; char a :7 ; T1 b :30 ; end`
  - X64L,A64L,A64M,X64M: typedef T1: 4/1; struct S: 5/1 a@b0:7 b@b8:30
- **`bf_typedef_aligned2_short`** `typedef T2 short aligned(4) ; struct S ; char a ; T2 b :3 ; char c ; end`
  - X64L,A64L,A64M,X64M: typedef T2: 2/4; struct S: 4/4 a@0 c@2 b@b8:3
  - **GCC on X64L differs:** typedef T2: 2/4; struct S: 8/4 a@0 c@5 b@b32:3
  - **GCC on A64L differs:** typedef T2: 2/4; struct S: 8/4 a@0 c@5 b@b32:3
