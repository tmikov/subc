/// \file TypeSize.c
/// Which types are complete, the sizes of types and their alignments.

#include "Type.h"

#include "TypeInternal.h"

#include <assert.h>

/// What is known of the size of a canonical array type (Type::u.array.sizeState). Only what
/// cannot change is recorded: an incomplete element type can be completed later.
enum ArraySizeState {
  /// Not known yet, or not constant because an element type is incomplete for now.
  ARRAY_SIZE_UNKNOWN,
  /// Constant and not too large: Type::u.array.byteSize holds it, Type::u.array.byteAlign the
  /// alignment.
  ARRAY_SIZE_KNOWN,
  /// Constant, but too large (see QualType_isTooLarge()).
  ARRAY_SIZE_TOO_LARGE,
  /// Not constant: the bound of the array, or of an array element, is not constant.
  ARRAY_SIZE_NOT_CONSTANT,
};

static unsigned arraySizeState(const Type *t);
static bool typeIsTooLarge(const Type *t);

bool Type_canonIsComplete(const Type *t) {
  switch (t->kind) {
  case TY_VOID:
  case TY_FUNCTION:
  case TY_UNKNOWN:
    return false;
  case TY_ARRAY: {
    if (t->u.array.bound == ARRAY_BOUND_UNKNOWN)
      return false;
    // A constant size known means complete, without walking the elements again.
    unsigned state = arraySizeState(t);
    if (state == ARRAY_SIZE_KNOWN || state == ARRAY_SIZE_TOO_LARGE)
      return true;
    if (t->u.array.isComplete)
      return true;
    const Type *elem = t->u.array.elem.type->canon.type;
    if (!Type_canonIsComplete(elem))
      return false;
    Type *a = (Type *)t;
    a->u.array.elemTooLarge = typeIsTooLarge(elem);
    a->u.array.isComplete = true;
    return true;
  }
  case TY_STRUCT:
  case TY_UNION:
  case TY_ENUM:
    return t->u.tag.complete;
  case TY_ATOMIC:
    return Type_canonIsComplete(t->u.atomic.value.type->canon.type);
  case TY_ALIGNED:
    return Type_canonIsComplete(t->u.aligned.underlying);
  default:
    return true;
  }
}

bool QualType_isComplete(QualType t) {
  return Type_canonIsComplete(t.type->canon.type);
}

static uint64_t typeSize(const Type *t);
static unsigned arrayAlign(const Type *t);

/// \param t A canonical type, unqualified.
/// \return whether it is a complete object type of constant size.
static bool typeHasConstantSize(const Type *t);

/// Compute what is known of the size of a canonical array type, and record what cannot change.
///
/// \param t A canonical array type, unqualified.
/// \return its ArraySizeState.
static unsigned arraySizeState(const Type *t) {
  Type *a = (Type *)t;
  if (a->u.array.sizeState != ARRAY_SIZE_UNKNOWN)
    return a->u.array.sizeState;
  if (t->u.array.bound != ARRAY_BOUND_CONSTANT) {
    a->u.array.sizeState = ARRAY_SIZE_NOT_CONSTANT;
    return ARRAY_SIZE_NOT_CONSTANT;
  }
  const Type *elem = t->u.array.elem.type->canon.type;
  if (elem->kind == TY_ALIGNED)
    elem = elem->u.aligned.underlying;
  uint64_t elemSize;
  if (elem->kind == TY_ARRAY) {
    unsigned es = arraySizeState(elem);
    if (es != ARRAY_SIZE_KNOWN) {
      // The state of an element still unknown (incomplete) is not recorded.
      if (es != ARRAY_SIZE_UNKNOWN)
        a->u.array.sizeState = (unsigned char)es;
      return es;
    }
    elemSize = elem->u.array.byteSize;
  } else {
    if (!Type_canonIsComplete(elem))
      return ARRAY_SIZE_UNKNOWN;
    if (typeIsTooLarge(elem)) {
      a->u.array.sizeState = ARRAY_SIZE_TOO_LARGE;
      return ARRAY_SIZE_TOO_LARGE;
    }
    elemSize = typeSize(elem);
  }
  // size * elemSize >= TYPE_SIZE_LIMIT, without overflow.
  if (elemSize != 0 && t->u.array.size > (TYPE_SIZE_LIMIT - 1) / elemSize) {
    a->u.array.sizeState = ARRAY_SIZE_TOO_LARGE;
    return ARRAY_SIZE_TOO_LARGE;
  }
  // An `aligned` typedef of an array may give the elements an alignment that their size is no
  // multiple of. The elements keep their size; that of the whole array is rounded up.
  uint64_t mask = arrayAlign(t) - 1;
  uint64_t size = (t->u.array.size * elemSize + mask) & ~mask;
  if (size >= TYPE_SIZE_LIMIT) {
    a->u.array.sizeState = ARRAY_SIZE_TOO_LARGE;
    return ARRAY_SIZE_TOO_LARGE;
  }
  a->u.array.byteSize = size;
  a->u.array.byteAlign = (unsigned)(mask + 1);
  a->u.array.sizeState = ARRAY_SIZE_KNOWN;
  return ARRAY_SIZE_KNOWN;
}

static bool typeHasConstantSize(const Type *t) {
  if (t->kind == TY_ALIGNED)
    t = t->u.aligned.underlying;
  if (t->kind == TY_ARRAY) {
    unsigned state = arraySizeState(t);
    return state == ARRAY_SIZE_KNOWN || state == ARRAY_SIZE_TOO_LARGE;
  }
  return Type_canonIsComplete(t);
}

bool QualType_hasConstantSize(QualType t) {
  return typeHasConstantSize(t.type->canon.type);
}

/// \param t A canonical type, unqualified, complete and of constant size.
/// \return its size in bytes.
static uint64_t typeSize(const Type *t) {
  switch (t->kind) {
  case TY_ARRAY: {
    unsigned state = arraySizeState(t);
    assert(state == ARRAY_SIZE_KNOWN && "the array has no constant size");
    (void)state;
    return t->u.array.byteSize;
  }
  case TY_ATOMIC:
    return AtomicType_sizeFrom(t->u.atomic.target, typeSize(t->u.atomic.value.type->canon.type));
  case TY_ALIGNED:
    return typeSize(t->u.aligned.underlying);
  default:
    assert(Type_canonIsComplete(t) && "the type is not a complete object type");
    return t->size;
  }
}

/// \param t A canonical type, unqualified.
/// \return whether it is too large (see QualType_isTooLarge()).
static bool typeIsTooLarge(const Type *t) {
  switch (t->kind) {
  case TY_ARRAY: {
    unsigned state = arraySizeState(t);
    if (state == ARRAY_SIZE_KNOWN || state == ARRAY_SIZE_TOO_LARGE)
      return state == ARRAY_SIZE_TOO_LARGE;
    // Without a constant size, too large only through its element.
    if (t->u.array.isComplete)
      return t->u.array.elemTooLarge;
    return typeIsTooLarge(t->u.array.elem.type->canon.type);
  }
  case TY_ATOMIC:
    return typeIsTooLarge(t->u.atomic.value.type->canon.type);
  case TY_ALIGNED:
    return typeIsTooLarge(t->u.aligned.underlying);
  case TY_STRUCT:
  case TY_UNION:
    return t->u.tag.complete && t->u.tag.tooLarge;
  default:
    return false;
  }
}

bool QualType_isTooLarge(QualType t) {
  return typeIsTooLarge(t.type->canon.type);
}

uint64_t QualType_sizeOf(QualType t) {
  assert(QualType_hasConstantSize(t) && "the type has no constant size");
  assert(!QualType_isTooLarge(t) && "the type is too large to have a size");
  return typeSize(t.type->canon.type);
}

/// \param t A canonical type, unqualified: the element type of an array.
/// \return the alignment in bytes of the elements (see QualType_elementAlignOf()).
static unsigned elementAlign(const Type *t) {
  if (t->kind == TY_ATOMIC) {
    const Type *value = t->u.atomic.value.type->canon.type;
    if (value->kind == TY_ALIGNED)
      return AtomicType_elementAlignFrom(
          t->u.atomic.target,
          typeSize(value),
          value->u.aligned.align,
          Type_canonAlign(value->u.aligned.underlying));
  }
  return Type_canonAlign(t);
}

/// \param t A canonical array type, unqualified, of complete elements.
/// \return its alignment in bytes: that of its elements, without what an `aligned` typedef gave
///   them if the array leaves that out.
static unsigned arrayAlign(const Type *t) {
  const Type *elem = t->u.array.elem.type->canon.type;
  return t->u.array.elemAlignLeftOut ? Type_canonAlign(elem->u.aligned.underlying)
                                     : elementAlign(elem);
}

unsigned Type_canonAlign(const Type *t) {
  switch (t->kind) {
  case TY_ARRAY:
    return t->u.array.sizeState == ARRAY_SIZE_KNOWN ? t->u.array.byteAlign : arrayAlign(t);
  case TY_ATOMIC: {
    const Type *value = t->u.atomic.value.type->canon.type;
    return AtomicType_alignFrom(t->u.atomic.target, typeSize(value), Type_canonAlign(value));
  }
  case TY_ALIGNED:
    return t->u.aligned.align;
  default:
    assert(Type_canonIsComplete(t) && "the type is not a complete object type");
    return t->align;
  }
}

unsigned QualType_alignOf(QualType t) {
  return Type_canonAlign(t.type->canon.type);
}

unsigned QualType_elementAlignOf(QualType t) {
  return elementAlign(t.type->canon.type);
}
