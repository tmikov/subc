/// \file RecordLayout.c
/// The completion of structures, unions and enumerations: the layout of records, the
/// compatible integer type of enumerations and the types of their constants, the alignment of
/// objects.
///
/// Where GCC and Clang lay out differently, a target follows its reference compiler: GCC on the
/// Linux targets, Clang on the macOS targets (see followsGcc()).

#include "RecordLayout.h"

#include "TypeInternal.h"

#include <assert.h>
#include <string.h>

/// \param t A type made by TypeTable_newRecord() or TypeTable_newEnum(), perhaps under sugar
///   and qualifiers.
/// \return its canonical type, the one that completion changes.
static Type *tagToComplete(QualType t) {
  const Type *c = t.type->canon.type;
  assert(
      (c->kind == TY_STRUCT || c->kind == TY_UNION || c->kind == TY_ENUM) &&
      "not a structure, union or enumeration type");
  assert(!c->u.tag.complete && "already complete");
  return (Type *)c;
}

/// \param t A type.
/// \return the canonical complete record type of \p t.
static const Type *canonRecord(QualType t) {
  const Type *c = QualType_canonBase(t);
  assert(
      (c->kind == TY_STRUCT || c->kind == TY_UNION) && c->u.tag.complete &&
      "not a complete structure or union type");
  return c;
}

/// \param t A type.
/// \return the canonical record type of \p t, or NULL if it is incomplete: one without members.
static const Type *canonRecordIfComplete(QualType t) {
  const Type *c = QualType_canonBase(t);
  assert((c->kind == TY_STRUCT || c->kind == TY_UNION) && "not a structure or union type");
  return c->u.tag.complete ? c : NULL;
}

/// \param t A type.
/// \return the canonical complete enumeration type of \p t.
static const Type *canonEnum(QualType t) {
  const Type *c = QualType_canonBase(t);
  assert(c->kind == TY_ENUM && c->u.tag.complete && "not a complete enumeration type");
  return c;
}

// ---------------------------------------------------------------------------------------------
// Records

/// \param v A value.
/// \param align A power of two.
/// \return \p v rounded up to a multiple of \p align.
static uint64_t alignTo(uint64_t v, unsigned align) {
  return (v + align - 1) & ~(uint64_t)(align - 1);
}

/// \param m A member, not a bit-field.
/// \param recordPacked Whether its record is packed.
/// \param pack The `#pragma pack` value that lays the record out; 0 for none.
/// \return the alignment of the member in the record.
static unsigned memberAlign(const RecordMember *m, bool recordPacked, unsigned pack) {
  unsigned align = m->packed || recordPacked ? 1 : QualType_alignOf(m->type);
  // `aligned` and `_Alignas` on the member raise it, also from the 1 of `packed`.
  if (m->alignedAttr > align)
    align = m->alignedAttr;
  if (m->alignAs > align)
    align = m->alignAs;
  // `#pragma pack` caps everything.
  if (pack && align > pack)
    align = pack;
  return align;
}

/// \param m A member, not a bit-field, of a type that is not too large.
/// \return the size the member takes: 0 for a flexible array member.
static uint64_t memberSize(const RecordMember *m) {
  if (QualType_kind(m->type) == TY_ARRAY && ArrayType_bound(m->type) == ARRAY_BOUND_UNKNOWN)
    return 0;
  assert(QualType_hasConstantSize(m->type) && "a member has a complete type of constant size");
  return QualType_sizeOf(m->type);
}

/// The state of a record's layout while its members are placed.
typedef struct RecordLayout {
  /// The target.
  const Target *target;
  /// Whether the record is a union, whose members are all at 0.
  bool isUnion;
  /// Whether the record is packed.
  bool packed;
  /// The `#pragma pack` value that lays the record out, in bits; 0 for none.
  unsigned packBits;
  /// In a structure, the next free bit: the end of the last member (the unfilled bits of the
  /// last byte of a bit-field are free for the next bit-field). In a union, the size in bits of
  /// the largest member, bit-fields rounded up to the byte. At most MAX_BITS.
  uint64_t end;
  /// Whether the record is too large: a member's type is, or an offset or the end went beyond
  /// MAX_BITS. The members after the one that made it so are not placed.
  bool tooLarge;
  /// The alignment of the record so far, in bits; at least 8.
  unsigned alignBits;
  /// GCC's unit of offsets in the record, in bits: its `aligned` attribute's alignment, at least
  /// BIGGEST_ALIGNMENT (the alignment `aligned` alone gives on the Linux targets). GCC keeps the
  /// next free bit as a multiple of it plus a remainder below it, and moving a bit-field to a
  /// multiple of an alignment below the unit rounds up only the remainder, which may then reach
  /// the unit itself until the field is placed.
  unsigned gccOffsetAlign;
} RecordLayout;

/// The largest offset or end in bits of a record that is not too large: its size in bytes is
/// below TYPE_SIZE_LIMIT.
#define MAX_BITS (8 * (TYPE_SIZE_LIMIT - 1))

/// \param l The layout.
/// \param a An offset or a size in bits.
/// \param b An offset or a size in bits.
/// \return \p a + \p b; if that is beyond MAX_BITS, the record is too large and the result is 0.
static uint64_t addBits(RecordLayout *l, uint64_t a, uint64_t b) {
  if (a > MAX_BITS || b > MAX_BITS - a) {
    l->tooLarge = true;
    return 0;
  }
  return a + b;
}

/// \param l The layout.
/// \param v An offset in bits.
/// \param align An alignment in bits, a power of two.
/// \return \p v rounded up to a multiple of \p align; if that is beyond MAX_BITS, the record is
///   too large and the result is 0.
static uint64_t alignBits(RecordLayout *l, uint64_t v, unsigned align) {
  uint64_t rest = v % align;
  return rest ? addBits(l, v, align - rest) : v;
}

/// \param a A value.
/// \param b A value.
/// \return the larger.
static unsigned maxU(unsigned a, unsigned b) {
  return a > b ? a : b;
}

/// \param a A value.
/// \param b A value.
/// \return the smaller.
static unsigned minU(unsigned a, unsigned b) {
  return a < b ? a : b;
}

/// \param target The target.
/// \param fieldAlign The alignment in bits of an unnamed bit-field.
/// \return the alignment in bits that the field gives its record: \p fieldAlign on a target
///   where unnamed bit-fields count (Target::unnamedBitFieldAffectsAlign), else 1.
static unsigned unnamedContribution(const Target *target, unsigned fieldAlign) {
  return target->unnamedBitFieldAffectsAlign ? fieldAlign : 1;
}

/// Place a bit-field as Clang does (`LayoutBitField` in Clang's `RecordLayoutBuilder.cpp`).
/// Its alignment: its declared type's (an `aligned` typedef's or enumeration's own), 1 bit if
/// packed (the record or the field) and the width is not 0, raised by `aligned(N)` on the
/// field, capped by `#pragma pack` when the width is not 0 (packing then lowers it no further).
/// It moves to the next multiple of that alignment if its width is 0, or, without `#pragma
/// pack`, if it would straddle an aligned unit of its type; otherwise it stays at the next free
/// bit, moved only to a multiple of the N of its `aligned(N)` (when not above the pragma's).
///
/// \param l The layout.
/// \param m The bit-field.
/// \param offset The next free bit (0 in a union).
/// \param contribution Receives the alignment in bits it gives the record.
/// \return its offset in bits.
static uint64_t placeBitFieldClang(
    RecordLayout *l,
    const RecordMember *m,
    uint64_t offset,
    unsigned *contribution) {
  uint64_t width = (uint64_t)m->bitWidth;
  uint64_t unit = 8 * QualType_sizeOf(m->type);
  unsigned typeAlign = 8 * QualType_alignOf(m->type);
  unsigned explicitAlign = 8 * m->alignedAttr;
  bool packed = l->packed || m->packed;
  unsigned fieldAlign = packed && width ? 1 : typeAlign;
  unsigned unpackedAlign = maxU(typeAlign, explicitAlign);
  fieldAlign = maxU(fieldAlign, explicitAlign);
  if (l->packBits && width) {
    unpackedAlign = minU(unpackedAlign, l->packBits);
    fieldAlign = packed ? unpackedAlign : minU(fieldAlign, l->packBits);
  }
  if (!width || (!l->packBits && offset % fieldAlign + width > unit))
    offset = alignBits(l, offset, fieldAlign);
  else if (explicitAlign && (!l->packBits || explicitAlign <= l->packBits))
    offset = alignBits(l, offset, explicitAlign);
  *contribution = m->name ? fieldAlign : unnamedContribution(l->target, fieldAlign);
  return offset;
}

/// \param v A value, not 0.
/// \return its lowest set bit.
static uint64_t lowestBit(uint64_t v) {
  return v & (0 - v);
}

/// Place a bit-field as GCC does (`place_field`, `update_alignment_for_field` and `layout_decl`
/// in GCC's `stor-layout.cc`, as measured). A zero-width field moves to the next multiple of
/// the larger of its type's alignment and its `aligned(N)`, whatever the packing. Any other
/// field first moves to a multiple of its own alignment: the N of `aligned(N)`, else 1 bit;
/// raised to the width when the field is not packed, the width is that of an integer type (8
/// to 128 bits) and the next free bit is already a multiple of it (GCC then gives the field that
/// integer type; a packed field of 8 bits at a byte would get the same offset and alignment);
/// capped by `#pragma pack`.
/// Then, without `#pragma pack`, a field that is not packed and was not given an integer type
/// moves to the next multiple of its type's alignment if it would span more units of that
/// alignment than its type has: always when an `aligned` typedef aligned the type beyond its
/// size, as it then has no whole unit. Both moves round up only the remainder of the offset
/// below RecordLayout::gccOffsetAlign, as GCC does. The record gets the larger of the field's
/// alignment and its type's (capped by the pragma, else by `packed` to a byte).
///
/// \param l The layout.
/// \param m The bit-field.
/// \param offset The next free bit (0 in a union).
/// \param contribution Receives the alignment in bits it gives the record.
/// \return its offset in bits.
static uint64_t
placeBitFieldGcc(RecordLayout *l, const RecordMember *m, uint64_t offset, unsigned *contribution) {
  uint64_t width = (uint64_t)m->bitWidth;
  uint64_t unit = 8 * QualType_sizeOf(m->type);
  unsigned typeAlign = 8 * QualType_alignOf(m->type);
  unsigned explicitAlign = 8 * m->alignedAttr;
  bool packed = l->packed || m->packed;
  if (!width) {
    unsigned a = maxU(typeAlign, explicitAlign);
    *contribution = unnamedContribution(l->target, a);
    return alignBits(l, offset, a);
  }
  unsigned fieldAlign = explicitAlign ? explicitAlign : 1;
  // A width of an integer type, at a multiple of it, makes an ordinary integer field.
  bool integerField = (width == 8 || width == 16 || width == 32 || width == 64 || width == 128) &&
      !packed && (offset == 0 || lowestBit(offset) >= width);
  if (integerField)
    fieldAlign = maxU(fieldAlign, (unsigned)width);
  if (l->packBits)
    fieldAlign = minU(fieldAlign, l->packBits);
  // The offset as GCC holds it: a multiple of its unit of offsets, and the rest.
  uint64_t base = offset - offset % l->gccOffsetAlign;
  uint64_t rest = offset % l->gccOffsetAlign;
  if (fieldAlign < l->gccOffsetAlign) {
    // Only the rest is rounded up, and it may reach the unit.
    rest = alignTo(rest, fieldAlign);
  } else {
    base = alignBits(l, offset, fieldAlign);
    rest = 0;
  }
  offset = addBits(l, base, rest);
  if (!integerField && !packed && !l->packBits &&
      (offset % typeAlign + width + typeAlign - 1) / typeAlign > unit / typeAlign) {
    // GCC rounds up only the rest, here to the type's alignment: beyond the unit, that is the
    // alignment past the base (`int128 aligned(32)` after 144 bits goes to 384; `int
    // aligned(32)` with `aligned(8)` after 72 bits, its rest rounded to the unit, to 256).
    offset = addBits(l, base, alignTo(rest, typeAlign));
  }
  unsigned typeContribution = typeAlign;
  if (l->packBits)
    typeContribution = minU(typeAlign, l->packBits);
  else if (packed)
    typeContribution = minU(typeAlign, 8);
  unsigned a = maxU(fieldAlign, typeContribution);
  *contribution = m->name ? a : unnamedContribution(l->target, a);
  return offset;
}

/// Place a bit-field and account for it in the layout.
///
/// \param l The layout.
/// \param m The bit-field.
/// \return its offset in bits.
static uint64_t placeBitField(RecordLayout *l, const RecordMember *m) {
  assert(m->alignAs == 0 && "_Alignas does not apply to a bit-field");
  assert(
      (uint64_t)m->bitWidth <= 8 * QualType_sizeOf(m->type) &&
      "a bit-field is not wider than its type");
  uint64_t start = l->isUnion ? 0 : l->end;
  unsigned contribution;
  uint64_t offset = followsGcc(l->target) ? placeBitFieldGcc(l, m, start, &contribution)
                                          : placeBitFieldClang(l, m, start, &contribution);
  uint64_t width = (uint64_t)m->bitWidth;
  if (l->isUnion) {
    uint64_t bytes = alignTo(width, 8);
    if (bytes > l->end)
      l->end = bytes;
  } else {
    l->end = addBits(l, offset, width);
  }
  l->alignBits = maxU(l->alignBits, contribution);
  return offset;
}

/// Place an ordinary member (not a bit-field) and account for it in the layout: at the next
/// byte that is a multiple of its alignment (see memberAlign()), perhaps inside the unit of a
/// bit-field before it.
///
/// \param l The layout.
/// \param m The member.
/// \return its offset in bits.
static uint64_t placeMember(RecordLayout *l, const RecordMember *m) {
  if (QualType_isTooLarge(m->type)) {
    l->tooLarge = true;
    return 0;
  }
  unsigned a = memberAlign(m, l->packed, l->packBits / 8);
  uint64_t size = 8 * memberSize(m);
  uint64_t offset = l->isUnion ? 0 : alignBits(l, l->end, 8 * a);
  if (l->isUnion) {
    if (size > l->end)
      l->end = size;
  } else {
    l->end = addBits(l, offset, size);
  }
  l->alignBits = maxU(l->alignBits, 8 * a);
  return offset;
}

/// \param members The members of a structure or union.
/// \param count Their number.
/// \return whether one holds a value.
static bool anyHoldsValue(const RecordMember *members, size_t count) {
  for (size_t i = 0; i < count; ++i) {
    if (!RecordMember_isUnnamedBitField(&members[i]) && QualType_holdsValue(members[i].type))
      return true;
  }
  return false;
}

void TypeTable_completeRecord(
    TypeTable *tt,
    QualType record,
    const RecordMember *members,
    size_t count,
    const RecordAttrs *attrs) {
  Type *rec = tagToComplete(record);
  assert(rec->kind != TY_ENUM && "not a structure or union type");
  assert(attrs->alignedAttr <= TYPE_MAX_ALIGN && "the alignment is at most TYPE_MAX_ALIGN");
  for (size_t i = 0; i < count; ++i) {
    assert(
        members[i].alignedAttr <= TYPE_MAX_ALIGN && members[i].alignAs <= TYPE_MAX_ALIGN &&
        "a member's alignment is at most TYPE_MAX_ALIGN");
  }
  RecordLayout l;
  l.target = tt->target_;
  l.isUnion = rec->kind == TY_UNION;
  l.packed = attrs->packed;
  l.packBits = 8 * (followsGcc(tt->target_) ? attrs->pragmaPackAtClose : attrs->pragmaPackAtOpen);
  l.end = 0;
  l.tooLarge = false;
  l.alignBits = 8;
  l.gccOffsetAlign = 8 * maxU(attrs->alignedAttr, tt->target_->defaultAttributeAligned);

  RecordMember *copy = NULL;
  uint64_t *offsets = NULL;
  if (count) {
    copy = BumpAlloc_alloc(tt->alloc_, count * sizeof(RecordMember));
    memcpy(copy, members, count * sizeof(RecordMember));
    offsets = BumpAlloc_alloc(tt->alloc_, count * sizeof(uint64_t));
  }
  for (size_t i = 0; i < count; ++i) {
    offsets[i] = 0;
    if (!l.tooLarge)
      offsets[i] = copy[i].bitWidth >= 0 ? placeBitField(&l, &copy[i]) : placeMember(&l, &copy[i]);
  }

  // `aligned` on the definition raises the alignment, and is not capped by `#pragma pack`.
  unsigned align = maxU(l.alignBits / 8, attrs->alignedAttr);
  // The end is at most MAX_BITS, so neither rounding overflows.
  uint64_t size = alignTo(l.end / 8 + (l.end % 8 != 0), align);
  if (l.tooLarge || size >= TYPE_SIZE_LIMIT) {
    rec->u.tag.tooLarge = true;
    size = 0;
  }
  rec->size = size;
  rec->align = align;
  rec->u.tag.packed = attrs->packed;
  rec->u.tag.holdsValue = anyHoldsValue(copy, count);
  rec->u.tag.members = copy;
  rec->u.tag.bitOffsets = offsets;
  rec->u.tag.memberCount = count;
  rec->u.tag.complete = true;
}

void TypeTable_completeInvalidRecord(
    TypeTable *tt,
    QualType record,
    const RecordMember *members,
    size_t count) {
  Type *rec = tagToComplete(record);
  assert(rec->kind != TY_ENUM && "not a structure or union type");
  RecordMember *copy = NULL;
  uint64_t *offsets = NULL;
  if (count) {
    copy = BumpAlloc_alloc(tt->alloc_, count * sizeof(RecordMember));
    memcpy(copy, members, count * sizeof(RecordMember));
    offsets = BumpAlloc_alloc(tt->alloc_, count * sizeof(uint64_t));
    memset(offsets, 0, count * sizeof(uint64_t));
  }
  rec->size = 1;
  rec->align = 1;
  rec->u.tag.holdsValue = anyHoldsValue(copy, count);
  rec->u.tag.members = copy;
  rec->u.tag.bitOffsets = offsets;
  rec->u.tag.memberCount = count;
  rec->u.tag.invalid = true;
  rec->u.tag.complete = true;
}

bool RecordType_isInvalid(QualType t) {
  return canonRecord(t)->u.tag.invalid;
}

void TagType_setTypedefName(QualType t, const UniqString *name) {
  Type *c = (Type *)QualType_canonBase(t);
  assert(
      (c->kind == TY_STRUCT || c->kind == TY_UNION || c->kind == TY_ENUM) && !c->u.tag.tag &&
      "an anonymous tag");
  c->u.tag.typedefName = name;
}

const UniqString *TagType_typedefName(QualType t) {
  const Type *c = QualType_canonBase(t);
  assert((c->kind == TY_STRUCT || c->kind == TY_UNION || c->kind == TY_ENUM) && "not a tag type");
  return c->u.tag.typedefName;
}

void RecordType_setTransparentUnion(QualType t) {
  Type *c = (Type *)canonRecord(t);
  assert(c->kind == TY_UNION && "not a union");
  c->u.tag.transparent = true;
}

bool RecordType_isPacked(QualType t) {
  return canonRecord(t)->u.tag.packed;
}

bool RecordType_isTransparentUnion(QualType t) {
  const Type *c = QualType_canonBase(t);
  return c->kind == TY_UNION && c->u.tag.transparent;
}

bool QualType_holdsValue(QualType t) {
  for (; QualType_kind(t) == TY_ARRAY; t = ArrayType_element(t)) {
    if (ArrayType_bound(t) != ARRAY_BOUND_CONSTANT || !ArrayType_size(t))
      return false;
  }
  t = QualType_valueType(t);
  TypeKind k = QualType_kind(t);
  if (k != TY_STRUCT && k != TY_UNION)
    return true;
  const Type *r = canonRecordIfComplete(t);
  return r && r->u.tag.holdsValue;
}

size_t RecordType_memberCount(QualType t) {
  const Type *r = canonRecordIfComplete(t);
  return r ? r->u.tag.memberCount : 0;
}

const RecordMember *RecordType_member(QualType t, size_t i) {
  const Type *r = canonRecord(t);
  assert(i < r->u.tag.memberCount && "no such member");
  return &r->u.tag.members[i];
}

uint64_t RecordType_memberBitOffset(QualType t, size_t i) {
  const Type *r = canonRecord(t);
  assert(i < r->u.tag.memberCount && "no such member");
  return r->u.tag.bitOffsets[i];
}

bool RecordType_isLastMember(QualType t, size_t i) {
  return QualType_kind(t) == TY_UNION || i + 1 == RecordType_memberCount(t);
}

bool RecordType_findMember(
    QualType t,
    const UniqString *name,
    size_t *path,
    size_t maxDepth,
    size_t *depth,
    uint64_t *bitOffset) {
  assert(name && maxDepth >= 1 && "a name and room for a path");
  const Type *r = canonRecordIfComplete(t);
  for (size_t i = 0; r && i < r->u.tag.memberCount; ++i) {
    const RecordMember *m = &r->u.tag.members[i];
    if (m->name == name) {
      path[0] = i;
      *depth = 1;
      *bitOffset = r->u.tag.bitOffsets[i];
      return true;
    }
    // An anonymous member: unnamed, of record type, and not a bit-field.
    if (m->name || m->bitWidth >= 0 || maxDepth < 2)
      continue;
    TypeKind k = QualType_kind(m->type);
    if (k != TY_STRUCT && k != TY_UNION)
      continue;
    size_t innerDepth;
    uint64_t innerOffset;
    if (!RecordType_findMember(m->type, name, path + 1, maxDepth - 1, &innerDepth, &innerOffset))
      continue;
    path[0] = i;
    *depth = innerDepth + 1;
    *bitOffset = r->u.tag.bitOffsets[i] + innerOffset;
    return true;
  }
  return false;
}

// ---------------------------------------------------------------------------------------------
// Enumerations

/// \param v A value.
/// \return whether \p v is negative: of a signed type with bit 127 set.
static bool enumValueIsNegative(const EnumValue *v) {
  return !v->isUnsigned && (v->hi >> 63) != 0;
}

/// \param hi The high 64 bits of a 128-bit value.
/// \param lo The low 64 bits.
/// \return the number of bits up to the highest set bit (0 for 0).
static unsigned activeBits(uint64_t hi, uint64_t lo) {
  unsigned n = 128;
  uint64_t word = hi;
  if (!word) {
    n = 64;
    word = lo;
  }
  if (!word)
    return 0;
  while (!(word >> 63)) {
    word <<= 1;
    --n;
  }
  return n;
}

/// The bits the values of an enumeration need, as Clang counts them.
typedef struct EnumBits {
  /// The most bits a non-negative value needs as an unsigned number (at least 1 if there is
  /// one); 0 if there is none.
  unsigned positive;
  /// The most bits a negative value needs in two's complement, its sign included; 0 if there
  /// is none.
  unsigned negative;
} EnumBits;

/// \param values The values.
/// \param count Their number.
/// \param gccValues Whether to count GCC's values: 2^64 more than a wrapped one (see
///   EnumValue::wrapped).
/// \return the bits they need.
static EnumBits countEnumBits(const EnumValue *values, size_t count, bool gccValues) {
  EnumBits bits = {0, 0};
  for (size_t i = 0; i < count; ++i) {
    EnumValue gccValue;
    const EnumValue *v = &values[i];
    if (gccValues && v->wrapped) {
      gccValue = *v;
      ++gccValue.hi;
      v = &gccValue;
    }
    unsigned n;
    if (enumValueIsNegative(v)) {
      n = activeBits(~v->hi, ~v->lo) + 1;
      if (n > bits.negative)
        bits.negative = n;
    } else {
      n = activeBits(v->hi, v->lo);
      if (n < 1)
        n = 1;
      if (n > bits.positive)
        bits.positive = n;
    }
  }
  return bits;
}

/// \param tt The table.
/// \param kind An integer kind.
/// \return the width of the built-in type of \p kind in bits.
static unsigned kindWidth(TypeTable *tt, TypeKind kind) {
  return (unsigned)(8 * tt->builtin_[kind]->size);
}

/// \param kind An integer kind other than TY_BOOL and TY_CHAR.
/// \return whether it is unsigned.
static bool kindIsUnsigned(TypeKind kind) {
  return kind == TY_UCHAR || kind == TY_USHORT || kind == TY_UINT || kind == TY_ULONG ||
      kind == TY_ULLONG || kind == TY_UINT128;
}

/// \param tt The table.
/// \param kind An integer kind other than TY_BOOL and TY_CHAR.
/// \param bits The bits an enumeration's values need.
/// \return whether the type of \p kind holds every value.
static bool kindHolds(TypeTable *tt, TypeKind kind, EnumBits bits) {
  unsigned width = kindWidth(tt, kind);
  if (kindIsUnsigned(kind))
    return bits.negative == 0 && bits.positive <= width;
  return bits.negative <= width && bits.positive < width;
}

/// The type an enumeration takes when its values need \p bits.
///
/// \param tt The table.
/// \param bits The bits the values need.
/// \param packed Whether the enumeration is packed.
/// \param gcc Whether to choose as GCC does beyond `long` (`__int128`), rather than as Clang
///   does (`long long`).
/// \return the kind of the type.
static TypeKind enumTypeKind(TypeTable *tt, EnumBits bits, bool packed, bool gcc) {
  static const TypeKind kSigned[] = {TY_SCHAR, TY_SHORT, TY_INT, TY_LONG};
  static const TypeKind kUnsigned[] = {TY_UCHAR, TY_USHORT, TY_UINT, TY_ULONG};
  bool negative = bits.negative != 0;
  const TypeKind *kinds = negative ? kSigned : kUnsigned;
  // A packed enumeration may take the character type and short; any other starts at int.
  for (size_t i = packed ? 0 : 2; i < 4; ++i) {
    if (kindHolds(tt, kinds[i], bits))
      return kinds[i];
  }
  // Beyond long. GCC takes the 128-bit type even if it does not hold every value (a negative
  // value with an unsigned one of 128 bits).
  if (gcc)
    return negative ? TY_INT128 : TY_UINT128;
  return negative ? TY_LLONG : TY_ULLONG;
}

/// Convert a value to an integer type: truncate it to the width of the type, then extend it to
/// 128 bits by the type's signedness.
///
/// \param tt The table.
/// \param v The value.
/// \param kind The integer kind of the type, of 32 bits or more.
/// \return the converted value.
static EnumValue convertEnumValue(TypeTable *tt, EnumValue v, TypeKind kind) {
  unsigned width = kindWidth(tt, kind);
  bool isUnsigned = kindIsUnsigned(kind);
  EnumValue r = {v.lo, v.hi, isUnsigned, v.wrapped};
  if (width >= 128)
    return r;
  assert((width == 32 || width == 64) && "a constant has a type of 32 bits or more");
  if (width == 32)
    r.lo &= UINT64_C(0xffffffff);
  bool sign = !isUnsigned && ((r.lo >> (width - 1)) & 1) != 0;
  if (sign && width == 32)
    r.lo |= ~UINT64_C(0xffffffff);
  r.hi = sign ? ~UINT64_C(0) : 0;
  return r;
}

/// \param v A value.
/// \return whether \p v fits `int` (of 32 bits on every target).
static bool fitsInt(const EnumValue *v) {
  if (enumValueIsNegative(v))
    return v->hi == ~UINT64_C(0) && v->lo >= ~UINT64_C(0x7fffffff);
  return v->hi == 0 && v->lo <= UINT64_C(0x7fffffff);
}

/// \param values The values of the constants of an enumeration.
/// \param count Their number.
/// \return whether every value fits `int`: only then are the constants of type `int`.
static bool allFitInt(const EnumValue *values, size_t count) {
  for (size_t i = 0; i < count; ++i) {
    if (!fitsInt(&values[i]))
      return false;
  }
  return true;
}

void TypeTable_completeEnum(
    TypeTable *tt,
    QualType en,
    const EnumValue *values,
    size_t count,
    bool packed,
    unsigned alignedAttr,
    QualType *constTypes,
    EnumValue *constValues,
    StringBuffer *warning) {
  Type *e = tagToComplete(en);
  assert(e->kind == TY_ENUM && "not an enumeration type");
  assert(alignedAttr <= TYPE_MAX_ALIGN && "the alignment is at most TYPE_MAX_ALIGN");
  assert(kindWidth(tt, TY_INT) == 32 && "int is 32 bits");
  EnumBits bits = countEnumBits(values, count, false);
  bool gcc = followsGcc(tt->target_);
  // GCC's type is chosen for GCC's values.
  TypeKind compat = enumTypeKind(tt, gcc ? countEnumBits(values, count, true) : bits, packed, gcc);
  // The type Clang chooses, which the constants have if not all of them fit int.
  TypeKind clangType = gcc ? enumTypeKind(tt, bits, packed, false) : compat;

  unsigned llongWidth = kindWidth(tt, TY_LLONG);
  if (bits.negative && (bits.negative > llongWidth || bits.positive >= llongWidth))
    StringBuffer_append(warning, "enumeration values exceed range of largest integer");

  TypeKind k = allFitInt(values, count) ? TY_INT : clangType;
  for (size_t i = 0; i < count; ++i) {
    constTypes[i] = TypeTable_builtin(tt, k);
    constValues[i] = convertEnumValue(tt, values[i], k);
  }

  const Type *ct = tt->builtin_[compat];
  e->u.tag.compatible = ct;
  e->size = ct->size;
  e->align = ct->align;
  // Clang sets the alignment to that of `aligned`, raising or lowering; GCC ignores it.
  if (alignedAttr && !gcc)
    e->align = alignedAttr;
  e->u.tag.complete = true;
}

/// Convert a value to an integer type of any width as an integer conversion does.
///
/// \param tt The table.
/// \param v The value.
/// \param kind The integer kind of the type, not TY_BOOL nor TY_CHAR.
/// \return the converted value.
static EnumValue truncateEnumValue(TypeTable *tt, EnumValue v, TypeKind kind) {
  unsigned width = kindWidth(tt, kind);
  if (width == 32 || width >= 64)
    return convertEnumValue(tt, v, kind);
  bool isUnsigned = kindIsUnsigned(kind);
  uint64_t mask = (UINT64_C(1) << width) - 1;
  EnumValue r = {v.lo & mask, 0, isUnsigned, v.wrapped};
  if (!isUnsigned && ((r.lo >> (width - 1)) & 1) != 0) {
    r.lo |= ~mask;
    r.hi = ~UINT64_C(0);
  }
  return r;
}

void TypeTable_completeEnumWithType(
    TypeTable *tt,
    QualType en,
    QualType compatible,
    const EnumValue *values,
    size_t count,
    unsigned alignedAttr,
    QualType *constTypes,
    EnumValue *constValues) {
  Type *e = tagToComplete(en);
  assert(e->kind == TY_ENUM && "not an enumeration type");
  assert(alignedAttr <= TYPE_MAX_ALIGN && "the alignment is at most TYPE_MAX_ALIGN");
  const Type *ct = QualType_canonBase(compatible);
  assert(ct->kind > TY_BOOL && ct->kind <= TY_UINT128 && "an integer type");
  // Plain char converts as the character type of its signedness.
  TypeKind kind = ct->kind;
  if (kind == TY_CHAR)
    kind = tt->target_->charSigned ? TY_SCHAR : TY_UCHAR;
  // A type narrower than int may not hold a value that int does.
  bool narrow = kindWidth(tt, kind) < kindWidth(tt, TY_INT);
  bool allInt = allFitInt(values, count);
  for (size_t i = 0; i < count; ++i) {
    bool isInt = narrow ? fitsInt(&values[i]) : allInt;
    constTypes[i] = isInt ? TypeTable_builtin(tt, TY_INT) : (QualType){ct, 0};
    constValues[i] = truncateEnumValue(tt, values[i], isInt ? TY_INT : kind);
  }
  e->u.tag.compatible = ct;
  e->size = ct->size;
  e->align = ct->align;
  if (alignedAttr && !followsGcc(tt->target_))
    e->align = alignedAttr;
  e->u.tag.complete = true;
}

QualType EnumType_compatibleType(QualType t) {
  return (QualType){canonEnum(t)->u.tag.compatible, 0};
}

/// \param t A type.
/// \return the canonical enumeration type of \p t, complete or not.
static const Type *canonAnyEnum(QualType t) {
  const Type *c = QualType_canonBase(t);
  assert(c->kind == TY_ENUM && "not an enumeration type");
  return c;
}

void TypeTable_alignFixedEnum(TypeTable *tt, QualType en, unsigned alignedAttr) {
  Type *e = (Type *)canonAnyEnum(en);
  assert(e->u.tag.fixed.type && "an enumeration with a fixed underlying type");
  assert(
      alignedAttr && (alignedAttr & (alignedAttr - 1)) == 0 && alignedAttr <= TYPE_MAX_ALIGN &&
      "a power of two, at most TYPE_MAX_ALIGN");
  if (followsGcc(tt->target_))
    return;
  e->u.tag.fixedAligned = maxU(e->u.tag.fixedAligned, alignedAttr);
  e->align = e->u.tag.fixedAligned;
}

bool EnumType_isFixed(QualType t) {
  return canonAnyEnum(t)->u.tag.fixed.type != NULL;
}

QualType EnumType_fixedType(QualType t) {
  const Type *c = canonAnyEnum(t);
  assert(c->u.tag.fixed.type && "an enumeration with a fixed underlying type");
  return c->u.tag.fixed;
}

unsigned EnumType_align(QualType t) {
  return canonEnum(t)->align;
}

// ---------------------------------------------------------------------------------------------
// Objects

unsigned TypeTable_typeAligned(const TypeTable *tt, unsigned sofar, unsigned next) {
  assert(next && (next & (next - 1)) == 0 && "the alignment is a power of two");
  assert(next <= TYPE_MAX_ALIGN && "the alignment is at most TYPE_MAX_ALIGN");
  // GCC sets the alignment at each attribute; Clang takes the largest.
  if (followsGcc(tt->target_))
    return next;
  return maxU(sofar, next);
}

unsigned TypeTable_objectAlign(TypeTable *tt, QualType t, unsigned alignedAttr, unsigned alignAs) {
  (void)tt;
  assert(
      alignedAttr <= TYPE_MAX_ALIGN && alignAs <= TYPE_MAX_ALIGN &&
      "the alignment is at most TYPE_MAX_ALIGN");
  unsigned align = alignedAttr ? alignedAttr : QualType_alignOf(t);
  return alignAs > align ? alignAs : align;
}
