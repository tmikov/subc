/// \file SemaConstType.c
/// The constants of declarations that make types and alignments: the alignment of `_Alignas`
/// and of the `aligned` attribute, and the folding of the variably modified types of
/// declarations that cannot have one, with Clang 18's diagnostics.

#include "SemaExprInternal.h"

#include "StringBuffer.h"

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

/// One pointer, array or atomic type of a type that is taken apart.
typedef struct TypeLayer {
  /// The type.
  QualType type;
} TypeLayer;

/// Fold the bound of one array of a variably modified type.
///
/// \param s The state.
/// \param type An array of variable length (see QualType_isVariableArray()).
/// \param elem Its element type, folded.
/// \param array Receives the array of constant bound.
/// \param bound Receives the bound, unless it is no constant.
/// \return what was made of it, not VM_FOLD_NONE.
static VMFold foldArray(Sema *s, QualType type, QualType elem, QualType *array, ConstValue *bound) {
  TypeTable *tt = s->types;
  const Expr *size = ArrayType_sizeExpr(type);
  if (!size) {
    // Of variable length for its elements alone.
    ConstValue_initInt(
        bound, tt, TypeTable_builtin(tt, TY_ULLONG), Int128_fromU64(ArrayType_size(type)));
  } else if (!Sema_foldConstant(s, size, bound)) {
    return VM_FOLD_NOT_CONSTANT;
  }
  Int128 n = ConstValue_int(bound);
  if (TypeTable_isSignedInteger(tt, bound->type) && Int128_isNegative(n))
    return VM_FOLD_NEGATIVE;
  *array = TypeTable_declaredArray(tt, elem, ARRAY_BOUND_CONSTANT, n.hi ? UINT64_MAX : n.lo, NULL);
  return n.hi || QualType_isTooLarge(*array) ? VM_FOLD_TOO_LARGE : VM_FOLD_FOLDED;
}

VMFold Sema_foldVariablyModified(Sema *s, QualType t, QualType *fixed, ConstValue *bound) {
  // Asked first: the walk below is as long as the type, and each declaration comes here.
  if (!QualType_isVariablyModified(t))
    return VM_FOLD_NONE;
  // As in Clang, a type with an error in another bound is not folded.
  if (QualType_hasError(t))
    return VM_FOLD_NOT_CONSTANT;
  // The pointers and arrays above the innermost variable length array, outermost first, then the
  // type under them, which stays as it is.
  GrowableBuffer layers;
  GrowableBuffer_init(&layers, 8 * sizeof(TypeLayer));
  VMFold result = VM_FOLD_FOLDED;
  QualType base = t;
  while (result == VM_FOLD_FOLDED && QualType_isVariablyModified(base)) {
    TypeLayer layer = {base};
    TypeKind k = QualType_kind(base);
    // Clang looks through no name, and folds no variable length array under one, under an array of
    // constant length (of pointers), a function or an atomic type.
    if (QualType_isNamed(base) || (k != TY_POINTER && !QualType_isVariableArray(base))) {
      result = VM_FOLD_NOT_CONSTANT;
      break;
    }
    GrowableBuffer_append(&layers, &layer, sizeof(layer));
    base = k == TY_POINTER ? PointerType_pointeeAsWritten(base) : ArrayType_elementAsWritten(base);
  }
  // Rebuild them from the innermost out as declared, each bound folded.
  const TypeLayer *l = (const TypeLayer *)layers.data;
  for (size_t i = layers.used / sizeof(TypeLayer); i-- > 0 && result == VM_FOLD_FOLDED;) {
    QualType type = l[i].type;
    if (QualType_kind(type) == TY_POINTER)
      base = QualType_withQuals(TypeTable_pointer(s->types, base), QualType_quals(type));
    else
      result = foldArray(s, type, base, &base, bound);
  }
  GrowableBuffer_done(&layers);
  if (result == VM_FOLD_FOLDED)
    *fixed = base;
  return result;
}

QualType Sema_passedParamType(Sema *s, QualType t) {
  if (!QualType_isVariablyModified(t))
    return t;
  TypeTable *tt = s->types;
  // The types with an array in them, outermost first, then what is under them, which stays.
  GrowableBuffer layers;
  GrowableBuffer_init(&layers, 8 * sizeof(TypeLayer));
  QualType base = t;
  while (QualType_isVariablyModified(base)) {
    TypeLayer layer = {base};
    TypeKind k = QualType_kind(base);
    if (k == TY_POINTER)
      base = PointerType_pointeeAsWritten(base);
    else if (k == TY_ARRAY)
      base = ArrayType_elementAsWritten(base);
    else if (k == TY_ATOMIC)
      base = AtomicType_valueAsWritten(base);
    else
      break;
    GrowableBuffer_append(&layers, &layer, sizeof(layer));
  }
  const TypeLayer *l = (const TypeLayer *)layers.data;
  for (size_t i = layers.used / sizeof(TypeLayer); i-- > 0;) {
    QualType type = l[i].type;
    TypeKind k = QualType_kind(type);
    if (k == TY_ARRAY) {
      ArrayBound bound = QualType_isVariableArray(type) ? ARRAY_BOUND_STAR : ArrayType_bound(type);
      base = TypeTable_array(tt, base, bound, ArrayType_size(type), NULL);
    } else {
      base = k == TY_POINTER ? TypeTable_pointer(tt, base) : TypeTable_atomic(tt, base);
      base = QualType_withQuals(base, QualType_quals(type));
    }
  }
  GrowableBuffer_done(&layers);
  return base;
}

void Sema_reportFold(Sema *s, SMLoc loc, VMFold fold, const ConstValue *bound) {
  if (fold == VM_FOLD_FOLDED) {
    SourceMgr_reportWarning(
        s->sm,
        loc,
        WARN_VLA_FOLDED,
        "variable length array folded to constant array as an extension");
  } else if (fold == VM_FOLD_NEGATIVE) {
    SourceMgr_reportError(s->sm, loc, "array size is negative");
  } else {
    assert(fold == VM_FOLD_TOO_LARGE && "a bound with a value");
    StringBuffer sb;
    StringBuffer_init(&sb);
    ConstValue_format(s->types, bound, &sb);
    SourceMgr_reportError(s->sm, loc, "array is too large (%s elements)", sb.data);
    StringBuffer_done(&sb);
  }
}

bool Sema_foldOrReport(Sema *s, SMLoc loc, QualType *type, const char *failure) {
  QualType fixed;
  ConstValue bound;
  VMFold fold = Sema_foldVariablyModified(s, *type, &fixed, &bound);
  if (fold == VM_FOLD_NONE)
    return true;
  if (fold != VM_FOLD_NOT_CONSTANT)
    Sema_reportFold(s, loc, fold, &bound);
  else if (failure)
    SourceMgr_reportError(s->sm, loc, "%s", failure);
  if (fold == VM_FOLD_FOLDED)
    *type = fixed;
  return fold == VM_FOLD_FOLDED;
}
