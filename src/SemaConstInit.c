/// \file SemaConstInit.c
/// The values the nodes of an initializer give, for the constant evaluator (see SemaConst.c): the
/// zero of a hole, the expression in the braces of a scalar, the complex number of a braced list.
/// The reads of the objects initialized are SemaConstAddress.c's, the check of an initializer,
/// which keeps the values of its leaves, SemaConstCheck.c's.

#include "SemaConstInternal.h"

#include "Init.h"

#include <assert.h>

void SemaConst_zeroValue(TypeTable *tt, QualType type, ConstValue *out) {
  TypeKind k = QualType_kind(type);
  if (k == TY_POINTER || k == TY_BLOCK_POINTER) {
    ConstAddress a;
    ConstAddress_initNull(&a, k == TY_POINTER ? PointerType_pointee(type) : type);
    ConstValue_initAddress(out, type, &a);
    return;
  }
  if (SemaConst_isAggregate(type)) {
    ConstValue_initAggregate(out, tt, type);
    return;
  }
  ConstValue zero;
  ConstValue_initInt(&zero, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(0));
  ConstDetail d;
  ConstValue_convert(tt, &zero, type, out, &d);
}

Init *SemaConst_unbracedPart(Init *part) {
  while (part && part->kind == INIT_LIST && QualType_kind(part->type) != TY_COMPLEX)
    part = Init_slot(part, 0);
  return part;
}

bool SemaConst_complexOfList(TypeTable *tt, const Init *list, QualType type, ConstValue *out) {
  QualType partType = ComplexType_element(type);
  ConstValue parts[2];
  for (unsigned i = 0; i < 2; ++i) {
    const Init *part =
        SemaConst_unbracedPart(i < Init_entryCount(list) ? Init_slot(list, i) : NULL);
    ConstValue zero;
    ConstValue_initInt(&zero, tt, TypeTable_builtin(tt, TY_INT), Int128_fromU64(0));
    const ConstValue *v = &zero;
    if (part) {
      if (part->kind != INIT_EXPR || !part->value)
        return false;
      v = part->value;
      if (QualType_kind(part->type) == TY_COMPLEX) {
        // The whole value, already converted to the list's type by the check of the list: only
        // the sugar of the type changes.
        assert(
            QualType_isSame(QualType_unqualified(part->type), QualType_unqualified(type)) &&
            "a complex part has the list's type");
        *out = *v;
        out->type = type;
        return true;
      }
    }
    ConstDetail d;
    if (v->kind == CONST_VALUE_ADDRESS ||
        ConstValue_convert(tt, v, partType, &parts[i], &d) != CONST_PROBLEM_NONE)
      return false;
  }
  if (QualType_isRealFloatingType(partType))
    ConstValue_initComplexFloat(out, tt, type, &parts[0].u.f, &parts[1].u.f);
  else
    ConstValue_initComplexInt(out, tt, type, parts[0].u.i, parts[1].u.i);
  return true;
}
