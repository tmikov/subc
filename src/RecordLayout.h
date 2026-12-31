#ifndef RECORDLAYOUT_H
#define RECORDLAYOUT_H

/// \file RecordLayout.h
/// The structures and unions of the type table (RecordLayout.c): their completion with their
/// members and attributes, laid out as the target's reference compiler lays them out, and what
/// a complete one holds.

#include "Type.h"

/// A member of a structure or a union, as written in its definition.
typedef struct RecordMember {
  /// The name; NULL for an unnamed bit-field or an anonymous structure or union member.
  const UniqString *name;
  /// The type; for an anonymous member, its structure or union type.
  QualType type;
  /// The width of a bit-field; -1 if the member is not a bit-field.
  int bitWidth;
  /// 0, or the N of `aligned(N)` on the member (Target::defaultAttributeAligned for `aligned`
  /// without an argument); the largest of several; at most TYPE_MAX_ALIGN.
  unsigned alignedAttr;
  /// 0, or the value of `_Alignas` on the member; the largest of several; at most
  /// TYPE_MAX_ALIGN.
  unsigned alignAs;
  /// Whether the member has the `packed` attribute.
  bool packed;
  /// The member's declaration (see Decl.h), which the table does not look at; NULL for a member
  /// of a built-in record.
  struct Decl *decl;
} RecordMember;

/// \param m A member.
/// \return whether it is an unnamed bit-field, which initializers skip.
static inline bool RecordMember_isUnnamedBitField(const RecordMember *m) {
  return !m->name && m->bitWidth >= 0;
}

/// The attributes of a structure or union definition, and the `#pragma pack` state at its
/// opening and at its closing brace (0: no packing). Which state lays the record out is the
/// target's rule, measured: on the Linux targets the closing brace's, as GCC lays a record out
/// at its end (`struct S { char a; #pragma pack(1) int b; #pragma pack() char c; }` is 12/4,
/// and after `#pragma pack(1)`, `struct T { char a; #pragma pack() int b; }` is 8/4); on the
/// macOS targets the opening brace's, as Clang does (S is 12/4, T 5/1).
typedef struct RecordAttrs {
  /// Whether the definition has the `packed` attribute.
  bool packed;
  /// 0, or the N of `aligned(N)` on the definition (Target::defaultAttributeAligned for
  /// `aligned` without an argument); of several, as the target combines them (see
  /// TypeTable_typeAligned()); at most TYPE_MAX_ALIGN.
  unsigned alignedAttr;
  /// The value of `#pragma pack` at the opening brace; 0 for none.
  unsigned pragmaPackAtOpen;
  /// The value of `#pragma pack` at the closing brace; 0 for none.
  unsigned pragmaPackAtClose;
} RecordAttrs;

/// Lay out and complete a structure or union made by TypeTable_newRecord(). Each member is
/// placed at the next offset that is a multiple of its alignment (every member of a union at
/// 0): the alignment of its type (an `aligned` typedef's own), lowered to 1 by `packed` on the
/// member or on the record, then raised by `aligned(N)` and `_Alignas` on the member (so that
/// in a packed record `aligned(2)` places an `int` at a multiple of 2; without `packed`, lowering
/// by `aligned` is ignored), then capped by `#pragma pack` (which caps `aligned` and `_Alignas`
/// on members too). The record's alignment is the largest of its members', raised, never
/// capped, by `aligned` on the definition; its size the end of its last member (the largest
/// member of a union) rounded up to its alignment. A flexible array member or a zero-length
/// array has its element's alignment and no size; an empty record is 0 bytes aligned to 1.
///
/// A record is too large (see QualType_isTooLarge()) when a member's type is too large, or when
/// its size would be TYPE_SIZE_LIMIT bytes or more, so that its size or a member's offset in
/// bits would not fit 64 bits. It is completed all the same, and its members are recorded, but
/// it has no size and the offsets of its members are unspecified. Neither compiler rejects such
/// a record (Clang wraps its size silently, GCC accepts one below 2^63 bytes); sema reports it.
///
/// Bit-fields are placed in bits, as the target's reference compiler places them (GCC on the
/// Linux targets, Clang on the macOS targets): each at the next free bit unless it must move
/// to a multiple of its alignment (a zero-width field always does; without `#pragma pack`, a
/// field that would straddle a unit of its type's alignment does), packed ones aligned to 1
/// bit; an ordinary member after them at the next byte that suits it, perhaps inside the last
/// bit-field's unit; in a union every bit-field at 0, taking its width rounded up to the byte.
/// An unnamed bit-field gives its record no alignment, except on a target where
/// Target::unnamedBitFieldAffectsAlign. Where the compilers differ: GCC always moves a field
/// whose type an `aligned` typedef aligned beyond its size (unless packed, under `#pragma
/// pack`, or of a width that is that of an integer type at a multiple of that width:
/// `typedef int T aligned(8); struct { char x[4]; T b:32; char c; }` has `b` at bit 32, `c` at
/// 8), aligns a field with `aligned(N)` to the pragma's value when N is above it, checks the
/// straddle after moving a field to its `aligned(N)`, and aligns a field whose width is that of
/// an integer type, at a multiple of that width, to the width (raising the record's alignment
/// above that of a type a typedef lowered).
///
/// \param tt The table that made \p record (must not be NULL).
/// \param record A structure or union type made by TypeTable_newRecord() and not completed
///   (sugar and qualifiers are looked through).
/// \param members The members in declaration order, with complete types of constant size but
///   for a flexible array member last; copied into the table's arena, so the array need not
///   outlive the call. A bit-field has a width no greater than its type's and no `_Alignas`.
///   May be NULL if \p count is 0.
/// \param count The number of members.
/// \param attrs The attributes of the definition and the `#pragma pack` state (must not be
///   NULL).
void TypeTable_completeRecord(
    TypeTable *tt,
    QualType record,
    const RecordMember *members,
    size_t count,
    const RecordAttrs *attrs);

/// Complete an invalid structure or union made by TypeTable_newRecord(), as Clang gives one: of
/// size 1 and alignment 1, whatever its members. The members are recorded, their offsets 0.
///
/// \param tt The table that made \p record (must not be NULL).
/// \param record A structure or union type made by TypeTable_newRecord() and not completed.
/// \param members The members in declaration order, copied; may be NULL if \p count is 0.
/// \param count The number of members.
void TypeTable_completeInvalidRecord(
    TypeTable *tt,
    QualType record,
    const RecordMember *members,
    size_t count);

/// \param t A type whose canonical type is a complete structure or union type (a TY_ALIGNED one
///   looked through).
/// \return whether it was completed by TypeTable_completeInvalidRecord().
bool RecordType_isInvalid(QualType t);

/// Make a complete union a transparent union (GNU `transparent_union`): as a parameter of a
/// function type, it is compatible with the type of any of its members (see
/// QualType_compatible()).
///
/// \param t A type whose canonical type is a complete union type (a TY_ALIGNED one looked
///   through).
void RecordType_setTransparentUnion(QualType t);

/// \param t A type.
/// \return whether its canonical type, a TY_ALIGNED one looked through, is a transparent union
///   (see RecordType_setTransparentUnion()).
bool RecordType_isTransparentUnion(QualType t);

/// \param t A type whose canonical type is a complete structure or union type.
/// \return whether its definition has the `packed` attribute.
bool RecordType_isPacked(QualType t);

/// \param t A type, not a function type or `void`.
/// \return whether an object of the type holds a value: not a structure or union without members,
///   or whose members are unnamed bit-fields and such types, nor an array of no elements or of
///   such a type. An array of unknown bound and an incomplete type hold none.
bool QualType_holdsValue(QualType t);

/// \param t A type whose canonical type is a structure or union type (a TY_ALIGNED one looked
///   through). It may be incomplete: a member of an incomplete type, an error at its declaration,
///   keeps its type in the structure, and what walks over members of members comes to it.
/// \return the number of its members, unnamed bit-fields and anonymous members included; 0 for an
///   incomplete type.
size_t RecordType_memberCount(QualType t);

/// \param t A type whose canonical type is a complete structure or union type (a TY_ALIGNED one
///   looked through).
/// \param i The index of a member, below RecordType_memberCount(), in declaration order.
/// \return the member, with its attributes, as given to TypeTable_completeRecord().
const RecordMember *RecordType_member(QualType t, size_t i);

/// \param t A type whose canonical type is a complete structure or union type (a TY_ALIGNED one
///   looked through).
/// \param i The index of a member, below RecordType_memberCount().
/// \return the offset of the member from the start of the record, in bits.
uint64_t RecordType_memberBitOffset(QualType t, size_t i);

/// \param t A type whose canonical type is a complete structure or union type (a TY_ALIGNED one
///   looked through).
/// \param i The index of a member, below RecordType_memberCount().
/// \return whether nothing is after the member in the record: it is the last one declared, unnamed
///   bit-fields included, or any of a union.
bool RecordType_isLastMember(QualType t, size_t i);

/// Find the member named \p name, also among the members of anonymous members (to any depth
/// within \p maxDepth); the first one in declaration order. An incomplete type, \p t or an
/// anonymous member's (an error at its declaration), has none.
///
/// \param t A type whose canonical type is a structure or union type (a TY_ALIGNED one looked
///   through).
/// \param name The name (must not be NULL).
/// \param path Receives the indices of the members from \p t to the one found: path[0] is a
///   member of \p t, path[1] a member of its type (an anonymous member's), and so on (must not
///   be NULL; room for \p maxDepth indices).
/// \param maxDepth The most members a path may have (at least 1).
/// \param depth Receives the number of indices in \p path (must not be NULL).
/// \param bitOffset Receives the offset of the member from the start of \p t, in bits (must not
///   be NULL).
/// \return false if there is no such member within \p maxDepth; then the outputs are
///   unspecified.
bool RecordType_findMember(
    QualType t,
    const UniqString *name,
    size_t *path,
    size_t maxDepth,
    size_t *depth,
    uint64_t *bitOffset);

#endif // RECORDLAYOUT_H
