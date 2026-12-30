/// \file TypeNoReturn.c
/// The function type under pointers, block pointers and arrays, which an attribute written behind a
/// typedef name of such a type is for, and the type that the attribute `noreturn` makes of it.

#include "GrowableBuffer.h"
#include "TypeInternal.h"

bool QualType_hasFunctionUnder(QualType t) {
  for (;;) {
    switch (QualType_kind(t)) {
    case TY_POINTER:
      t = PointerType_pointee(t);
      continue;
    case TY_BLOCK_POINTER:
      t = BlockPointerType_pointee(t);
      continue;
    case TY_ARRAY:
      t = ArrayType_element(t);
      continue;
    default:
      return QualType_kind(t) == TY_FUNCTION;
    }
  }
}

QualType TypeTable_withNoReturnUnder(TypeTable *tt, QualType t, bool isDeclared) {
  // The pointers and arrays, outermost first, then the function type under them.
  GrowableBuffer layers;
  GrowableBuffer_init(&layers, 8 * sizeof(QualType));
  QualType inner = t;
  TypeError error = QualType_error(t);
  for (;;) {
    TypeKind k = QualType_kind(inner);
    QualType layer = inner;
    if (k == TY_POINTER)
      inner = PointerType_pointeeAsWritten(inner);
    else if (k == TY_BLOCK_POINTER)
      inner = BlockPointerType_pointeeAsWritten(inner);
    else if (k == TY_ARRAY)
      inner = ArrayType_elementAsWritten(inner);
    else
      break;
    GrowableBuffer_append(&layers, &layer, sizeof(layer));
  }
  size_t count = layers.used / sizeof(QualType);
  // GCC makes a new type only of a pointer to a function that a declaration has, also if the
  // function type has the attribute already: that matters if there is an alignment to lose.
  bool isRemadeByGcc = isDeclared && count == 1;
  bool isGcc = followsGcc(tt->target_);
  bool keepsAlignment = isGcc && !isRemadeByGcc;
  bool losesAlignment = isGcc && isRemadeByGcc && QualType_alignedAttr(t);
  if (QualType_kind(inner) == TY_FUNCTION && (losesAlignment || !Type_isNoReturn(inner.type))) {
    t = TypeTable_withNoReturn(tt, inner, true);
    const QualType *l = (const QualType *)layers.data;
    for (size_t i = count; i-- > 0;) {
      const Type *bare = QualType_desugarTop(l[i]).type;
      if (bare->kind == TY_ALIGNED)
        bare = bare->u.aligned.underlying;
      if (bare->kind == TY_ARRAY) {
        t = (QualType){TypeTable_arrayForm(tt, bare, t), 0};
      } else {
        QualType p =
            bare->kind == TY_POINTER ? TypeTable_pointer(tt, t) : TypeTable_blockPointer(tt, t);
        t = QualType_withQuals(p, QualType_quals(l[i]));
      }
      unsigned align = keepsAlignment ? QualType_alignedAttr(l[i]) : 0;
      if (align) {
        QualType canon = QualType_canonical(t);
        t = (QualType){TypeTable_alignedType(tt, canon.type, align), canon.quals};
      }
    }
    if (error > QualType_error(t))
      t = TypeTable_withError(tt, t, error);
  }
  GrowableBuffer_done(&layers);
  return t;
}
