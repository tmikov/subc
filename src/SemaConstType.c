/// \file SemaConstType.c
/// The constants of declarations that make types and alignments: the alignment of `_Alignas`
/// and of the `aligned` attribute, and the folding of the variably modified types of
/// declarations that cannot have one, with Clang 18's diagnostics.

#include "SemaExprInternal.h"

#include <assert.h>

/// \param tt The table.
/// \param t An integer type or a complete enumeration type.
/// \return its width in bits.
static unsigned intWidth(TypeTable *tt, QualType t) {
  if (QualType_kind(t) == TY_ENUM)
    t = EnumType_compatibleType(t);
  return TypeTable_intWidth(tt, QualType_kind(t));
}

bool Sema_checkAlignment(Sema *s, Expr *e, SMLoc loc, bool isAlignas, unsigned *align) {
  *align = 0;
  if (Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN))
    return true;
  ConstValue v;
  if (Sema_checkConstant(s, e, CONST_ALIGNMENT, &v) != CONST_STATUS_ICE)
    return false;
  // Clang reads the bits of the value as an unsigned number.
  Int128 bits = Int128_truncate(ConstValue_int(&v), intWidth(s->types, v.type), false);
  uint64_t value = bits.lo;
  // C11 6.7.5p6: `_Alignas(0)` has no effect.
  if (isAlignas && !value && !bits.hi)
    return true;
  uint64_t word = bits.hi ? bits.hi : value;
  if (!word || (word & (word - 1)) || (bits.hi && value)) {
    SourceMgr_reportError(s->sm, loc, "requested alignment is not a power of 2");
    return false;
  }
  if (bits.hi || value > (UINT64_C(1) << 32)) {
    SourceMgr_reportError(s->sm, loc, "requested alignment must be 4294967296 bytes or smaller");
    return false;
  }
  *align = value > TYPE_MAX_ALIGN ? TYPE_MAX_ALIGN : (unsigned)value;
  return true;
}

// ---------------------------------------------------------------------------------------------
// Variably modified types

bool Sema_isVariableLengthArray(QualType t) {
  for (; QualType_kind(t) == TY_ARRAY; t = ArrayType_element(t)) {
    if (ArrayType_bound(t) == ARRAY_BOUND_VARIABLE)
      return true;
    if (ArrayType_bound(t) == ARRAY_BOUND_ERROR || ArrayType_bound(t) == ARRAY_BOUND_UNKNOWN)
      return false;
  }
  return false;
}

/// One pointer or array of a type that Sema_foldVariablyModified() takes apart.
typedef struct TypeLayer {
  /// The pointer type or the array type.
  QualType type;
} TypeLayer;

/// \param t A pointer type or an array type.
/// \return the type it points to, or its element type, as written.
static QualType innerType(QualType t) {
  return QualType_kind(t) == TY_POINTER ? PointerType_pointeeAsWritten(t)
                                        : ArrayType_elementAsWritten(t);
}

VMFold Sema_foldVariablyModified(Sema *s, QualType t, QualType *fixed, ConstValue *bound) {
  // Asked first: the walk below is as long as the type, and each declaration comes here.
  if (!QualType_isVariablyModified(t))
    return VM_FOLD_NONE;
  // As in Clang, a type with an error in another bound is not folded.
  if (QualType_hasError(t))
    return VM_FOLD_NOT_CONSTANT;
  TypeTable *tt = s->types;
  // How many pointers and arrays lead to the innermost variable length array.
  size_t depth = 0, layerCount = 0;
  bool underName = false;
  QualType cur = t;
  for (; QualType_kind(cur) == TY_POINTER || QualType_kind(cur) == TY_ARRAY; cur = innerType(cur)) {
    ++depth;
    if (QualType_kind(cur) == TY_ARRAY && ArrayType_bound(cur) == ARRAY_BOUND_VARIABLE)
      layerCount = depth;
    underName = underName || (QualType_isNamed(cur) && QualType_isVariablyModified(cur));
  }
  // Like Clang, look for no variable length array inside an atomic type: one there stays.
  if (QualType_kind(cur) == TY_ATOMIC && QualType_isVariablyModified(cur))
    return VM_FOLD_NOT_CONSTANT;
  assert(layerCount && "a variably modified type has a variable length array");
  // Those layers, outermost first, and the type under them, which stays as it is.
  GrowableBuffer layers;
  GrowableBuffer_init(&layers, layerCount * sizeof(TypeLayer));
  QualType base = t;
  for (size_t i = 0; i < layerCount; ++i) {
    TypeLayer layer = {base};
    GrowableBuffer_append(&layers, &layer, sizeof(layer));
    base = innerType(base);
  }
  // Rebuild them from the innermost out as declared, each variable bound folded.
  VMFold result = VM_FOLD_FOLDED;
  const TypeLayer *l = (const TypeLayer *)layers.data;
  for (size_t i = layers.used / sizeof(TypeLayer); i-- > 0 && result == VM_FOLD_FOLDED;) {
    QualType type = l[i].type;
    if (QualType_kind(type) == TY_POINTER) {
      base = QualType_withQuals(TypeTable_pointer(tt, base), QualType_quals(type));
      continue;
    }
    ArrayBound kind = ArrayType_bound(type);
    if (kind != ARRAY_BOUND_VARIABLE) {
      base = TypeTable_declaredArray(tt, base, kind, ArrayType_size(type), NULL);
      continue;
    }
    ConstValue v;
    if (!Sema_foldConstant(s, (const Expr *)ArrayType_sizeExpr(type), &v)) {
      result = VM_FOLD_NOT_CONSTANT;
      break;
    }
    Int128 n = ConstValue_int(&v);
    bool isSigned = TypeTable_isSignedInteger(tt, v.type);
    if (isSigned && Int128_isNegative(n)) {
      result = VM_FOLD_NEGATIVE;
      break;
    }
    QualType array =
        TypeTable_declaredArray(tt, base, ARRAY_BOUND_CONSTANT, n.hi ? UINT64_MAX : n.lo, NULL);
    if (n.hi || QualType_isTooLarge(array)) {
      *bound = v;
      result = VM_FOLD_TOO_LARGE;
      break;
    }
    base = array;
  }
  GrowableBuffer_done(&layers);
  if (result == VM_FOLD_FOLDED)
    *fixed = base;
  else if (underName)
    return VM_FOLD_NOT_CONSTANT;
  return result;
}
