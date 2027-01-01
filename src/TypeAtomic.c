/// \file TypeAtomic.c
/// Atomic types (C11 6.2.5p27, 6.7.2.4): their making, the types they wrap, and how the size and
/// the alignment of the wrapped type become theirs.

#include "Type.h"

#include "TypeInternal.h"

#include <assert.h>
#include <string.h>

/// The largest size in bytes of a type whose atomic type may have another size or alignment.
#define MAX_PROMOTED_SIZE 16

QualType TypeTable_atomic(TypeTable *tt, QualType value) {
  assert(QualType_quals(value) == 0 && "the wrapped type has no qualifiers");
  assert(
      QualType_kind(value) != TY_ARRAY && QualType_kind(value) != TY_FUNCTION &&
      QualType_kind(value) != TY_ATOMIC && "not an array, a function or an atomic type");
  Type probe;
  memset(&probe, 0, sizeof(probe));
  probe.kind = TY_ATOMIC;
  probe.variablyModified = QualType_isVariablyModified(value);
  probe.surelyModified = QualType_canonBase(value)->surelyModified;
  probe.error = value.type->error;
  probe.u.atomic.target = tt->target_;
  probe.u.atomic.value = value;
  uintptr_t key = TypeTable_derivedKey(tt, TY_ATOMIC, value);
  const Type *found = TypeTable_findUnique(tt, key, &probe);
  if (found)
    return (QualType){found, 0};
  QualType canonValue = QualType_canonical(value);
  if (!QualType_equals(canonValue, value))
    probe.canon = TypeTable_atomic(tt, canonValue);
  return (QualType){TypeTable_insertUnique(tt, key, &probe), 0};
}

QualType TypeTable_atomicQualified(TypeTable *tt, QualType t) {
  if (QualType_kind(t) == TY_ATOMIC)
    return t;
  QualType value = QualType_unqualified(t);
  // A typedef looked through for its qualifiers may have given an alignment.
  if (followsGcc(tt->target_) && QualType_alignedAttr(t) != QualType_alignedAttr(value))
    value = (QualType){t.type->canon.type, 0};
  return (QualType){TypeTable_atomic(tt, value).type, QualType_quals(t)};
}

QualType TypeTable_anonymousAtomic(TypeTable *tt, QualType record) {
  const Type *base = QualType_canonBase(record);
  assert(
      (base->kind == TY_STRUCT || base->kind == TY_UNION) && base->u.tag.complete &&
      "a complete structure or union");
  unsigned align = QualType_alignOf(TypeTable_atomic(tt, record));
  if (!followsGcc(tt->target_) || align == QualType_alignOf(record))
    return record;
  return (QualType){TypeTable_alignedType(tt, base, align), 0};
}

QualType AtomicType_value(QualType t) {
  const Type *a = QualType_canonBase(t);
  assert(a->kind == TY_ATOMIC && "not an atomic type");
  return a->u.atomic.value;
}

QualType AtomicType_valueAsWritten(QualType t) {
  QualType bare = QualType_desugarTop(t);
  if (bare.type->kind != TY_ATOMIC)
    return AtomicType_value(t);
  return bare.type->u.atomic.value;
}

QualType QualType_valueType(QualType t) {
  return QualType_kind(t) == TY_ATOMIC ? AtomicType_valueAsWritten(t) : QualType_unqualified(t);
}

/// \param size A size in bytes, from 1 to MAX_PROMOTED_SIZE.
/// \return the least power of two that is not below it.
static unsigned roundUpToPowerOfTwo(uint64_t size) {
  unsigned p = 1;
  while (p < size)
    p *= 2;
  return p;
}

uint64_t AtomicType_sizeFrom(const Target *target, uint64_t size) {
  if (followsGcc(target) || size > MAX_PROMOTED_SIZE)
    return size;
  return size == 0 ? 1 : roundUpToPowerOfTwo(size);
}

unsigned AtomicType_alignFrom(const Target *target, uint64_t size, unsigned align) {
  if (size == 0 || size > MAX_PROMOTED_SIZE)
    return align;
  unsigned rounded = roundUpToPowerOfTwo(size);
  if (!followsGcc(target))
    return rounded;
  return rounded == size && rounded > align ? rounded : align;
}

unsigned
AtomicType_elementAlignFrom(const Target *target, uint64_t size, unsigned align, unsigned natural) {
  bool dropped = size <= MAX_PROMOTED_SIZE && size % align != 0;
  return AtomicType_alignFrom(target, size, dropped ? natural : align);
}
