/// \file SemaExprTrait.c
/// `sizeof` and `_Alignof` (C11 6.5.3.4), of a type and of an expression, whose alignment is its
/// declaration's, with Clang 18's diagnostics.

#include "SemaExprInternal.h"

#include "StringBuffer.h"

/// \param s The state.
/// \return the type of `sizeof`: the target's size_t, without its typedef, as in Clang.
static QualType sizeType(Sema *s) {
  return Sema_targetIntType(s, TypeTable_target(s->types)->sizeType);
}

/// \param spelling The keyword of the operator.
/// \return its name in Clang's diagnostics: `sizeof`, `alignof` for `_Alignof`, `_Alignas` for the
///   type name of that specifier, `__alignof` for the GNU spellings.
static const char *traitName(Keyword spelling) {
  switch (spelling) {
  case KW_sizeof:
    return "sizeof";
  case KW__Alignof:
    return "alignof";
  case KW__Alignas:
    return "_Alignas";
  default:
    return "__alignof";
  }
}

/// Check the operand type of `sizeof` or `_Alignof`, as Clang's
/// CheckUnaryExprOrTypeTraitOperand() does in C.
///
/// \param s The state.
/// \param spelling The keyword of the operator.
/// \param loc Where the diagnostics go.
/// \param t The type.
/// \return false after an error.
static bool checkTraitOperand(Sema *s, Keyword spelling, SMLoc loc, QualType t) {
  // An atomic void is a void here, as in GCC.
  TypeKind k = QualType_kind(QualType_valueType(t));
  if (k == TY_FUNCTION || k == TY_VOID) {
    SourceMgr_reportWarning(
        s->sm,
        loc,
        WARN_POINTER_ARITH,
        "invalid application of '%s' to a %s type",
        traitName(spelling),
        k == TY_VOID ? "void" : "function");
    return true;
  }
  // The alignment of an array is that of its elements (C11 6.5.3.4p3), which are complete: it needs
  // no bound.
  if (spelling != KW_sizeof && k == TY_ARRAY)
    return true;
  if (!QualType_isComplete(t)) {
    Sema_errorIncomplete(
        s, loc, t, "invalid application of '%s' to an incomplete type %T", traitName(spelling), t);
    return false;
  }
  return true;
}

/// The operand of `sizeof` is a parameter written as an array, which is a pointer (C11 6.7.6.3p7):
/// Clang's `sizeof on array function parameter will return size of 'int *' instead of 'int[3]'`,
/// with the note `declared here`.
///
/// \param s The state.
/// \param operand The operand of `sizeof`.
static void warnSizeofArrayParam(Sema *s, const Expr *operand) {
  const Expr *e = Expr_ignoreParensAndSelections(operand);
  if (e->kind != EXPR_DECL_REF || e->u.declRef.decl->kind != DECL_PARAM)
    return;
  const Decl *param = e->u.declRef.decl;
  QualType written = param->u.param.writtenType;
  if (QualType_kind(written) != TY_ARRAY)
    return;
  // For Clang an `_Atomic` in the brackets says nothing.
  unsigned quals = QualType_quals(param->type);
  QualType pointer = QualType_kind(param->type) == TY_ATOMIC
      ? QualType_withQuals(AtomicType_valueAsWritten(param->type), quals)
      : param->type;
  StringBuffer text;
  StringBuffer_init(&text);
  StringBuffer_append(&text, "sizeof on array function parameter will return size of ");
  QualType_printQuoted(pointer, &text);
  StringBuffer_append(&text, " instead of ");
  QualType_printQuotedParam(written, quals, param->u.param.bracketStatic, &text);
  DiagnosticInfo note = {
      .kind = DIAG_KIND_NOTE, .message = "declared here", .primaryLoc = param->nameRange.start};
  SMLoc loc = Sema_exprLoc(operand);
  Sema_reportRepeated(s, WARN_SIZEOF_ARRAY_PARAM, loc, loc, text.data, &note, 1);
  StringBuffer_done(&text);
}

/// Clang's warnOnSizeofOnArrayDecay(): the operand of `sizeof` is a binary operator one of whose
/// operands is an array decayed to the pointer that is the operator's type: `sizeof on pointer
/// operation will return size of 'int *' instead of 'int[3]'`, at the operator.
///
/// \param s The state.
/// \param operand The operand of `sizeof`.
static void warnSizeofArrayDecay(Sema *s, const Expr *operand) {
  const Expr *e = Expr_ignoreParensAndSelections(operand);
  if (e->kind != EXPR_BINARY)
    return;
  const Expr *sides[2] = {e->u.binary.lhs, e->u.binary.rhs};
  for (unsigned i = 0; i < 2; ++i) {
    const Expr *side = sides[i];
    if (side->kind == EXPR_IMPLICIT_CAST && side->u.cast.castKind == CAST_ARRAY_TO_POINTER_DECAY &&
        QualType_isSame(side->type, e->type)) {
      StringBuffer text;
      StringBuffer_init(&text);
      Sema_format(
          &text,
          "sizeof on pointer operation will return size of %T instead of %T",
          e->type,
          side->u.cast.operand->type);
      Sema_reportRepeated(s, WARN_SIZEOF_ARRAY_DECAY, e->loc, e->loc, text.data, NULL, 0);
      StringBuffer_done(&text);
    }
  }
}

/// \param t A type.
/// \return its alignment, or 1 if it has none (a function, `void`, or a type whose innermost
///   element is incomplete).
static unsigned alignOrOne(QualType t) {
  QualType base = t;
  while (QualType_kind(base) == TY_ARRAY)
    base = ArrayType_element(base);
  TypeKind k = QualType_kind(QualType_valueType(base));
  if (k == TY_VOID || k == TY_FUNCTION || !QualType_isComplete(base))
    return 1;
  return QualType_alignOf(t);
}

/// The alignment of the operand of `_Alignof` as Clang's GetAlignOfExpr() gives it when it names
/// a declaration (its getDeclAlign()): of an object, its `aligned` or `_Alignas` if it has one,
/// raising or lowering, else its type's; of a member, in a packed record or itself
/// packed, its `aligned` or 1, else the largest of its attribute and its type's, at most the
/// record's alignment and the largest power of 2 that divides its offset.
///
/// \param operand The operand.
/// \return the alignment, or 0 for an operand whose type's alignment is taken.
static unsigned declAlignment(const Expr *operand) {
  const Expr *e = Expr_ignoreParensAndSelections(operand);
  if (e->kind == EXPR_DECL_REF) {
    const Decl *d = e->u.declRef.decl;
    unsigned attr = d->alignedAttr > d->alignAs ? d->alignedAttr : d->alignAs;
    if (attr)
      return attr;
    return alignOrOne(d->type);
  }
  if (e->kind != EXPR_MEMBER)
    return 0;
  QualType record = e->u.member.record;
  size_t index = e->u.member.memberIndex;
  const RecordMember *m = RecordType_member(record, index);
  unsigned attr = m->alignedAttr > m->alignAs ? m->alignedAttr : m->alignAs;
  if (m->packed || RecordType_isPacked(record))
    return attr ? attr : 1;
  unsigned align = alignOrOne(m->type);
  if (attr > align)
    align = attr;
  uint64_t fieldAlign = 8 * (uint64_t)QualType_alignOf(record);
  uint64_t offset = RecordType_memberBitOffset(record, index);
  if (offset) {
    uint64_t low = offset & (~offset + 1);
    if (low < fieldAlign)
      fieldAlign = low;
  }
  return fieldAlign / 8 < align ? (unsigned)(fieldAlign / 8 ? fieldAlign / 8 : 1) : align;
}

/// \param spelling The keyword of the operator.
/// \return its node kind.
static ExprKind traitKind(Keyword spelling) {
  return spelling == KW_sizeof ? EXPR_SIZEOF : EXPR_ALIGNOF;
}

Expr *Sema_actOnTraitType(Sema *s, Keyword spelling, SMLoc kwLoc, QualType type, SMLoc end) {
  if (!checkTraitOperand(s, spelling, kwLoc, type))
    return NULL;
  SMRange range = {kwLoc, end};
  Expr *e = Expr_create(s->cur, traitKind(spelling), sizeType(s), range, kwLoc);
  e->u.trait.spelling = spelling;
  e->u.trait.isType = true;
  e->u.trait.argType = type;
  return Sema_finishExpr(e);
}

/// Make the node of `sizeof` or `_Alignof` of an expression.
///
/// \param s The state.
/// \param spelling The keyword of the operator.
/// \param kwLoc Where it is.
/// \param operand The operand, checked, or unchecked (see Expr_isUnchecked()).
/// \return the node.
static Expr *traitOfExpr(Sema *s, Keyword spelling, SMLoc kwLoc, Expr *operand) {
  SMRange range = {kwLoc, operand->range.end};
  Expr *e = Expr_create(s->cur, traitKind(spelling), sizeType(s), range, kwLoc);
  e->u.trait.spelling = spelling;
  e->u.trait.isType = false;
  e->u.trait.argType = operand->type;
  e->u.trait.argExpr = operand;
  if (spelling != KW_sizeof && !Expr_isUnchecked(operand))
    e->u.trait.declAlign = declAlignment(operand);
  return Sema_finishExpr(e);
}

Expr *Sema_actOnTraitExpr(Sema *s, Keyword spelling, SMLoc kwLoc, Expr *operand) {
  if (spelling == KW__Alignof) {
    SourceMgr_reportWarning(
        s->sm, kwLoc, WARN_ALIGNOF_EXPR, "'_Alignof' applied to an expression is a GNU extension");
  }
  if (!operand)
    return NULL;
  if (Expr_isUnchecked(operand))
    return traitOfExpr(s, spelling, kwLoc, operand);
  if (!Sema_checkUnevaluatedOperand(s, operand))
    return NULL;
  if (Expr_refersToBitField(operand)) {
    SourceMgr_reportError(
        s->sm,
        Sema_exprLoc(operand),
        "invalid application of '%s' to bit-field",
        traitName(spelling));
    return NULL;
  }
  // Not of an operand that `sizeof` evaluates; Clang says nothing of it for `_Alignof` either, nor
  // of a member, whose declaration alone `_Alignof` looks at.
  bool silent = QualType_isVariableArray(operand->type) ||
      (spelling != KW_sizeof && Expr_ignoreParensAndSelections(operand)->kind == EXPR_MEMBER);
  if (!Expr_hasFlag(operand, EXPR_FLAG_VALUE_UNKNOWN) && !silent)
    Sema_warnUnevaluatedSideEffects(s, operand, Sema_exprLoc(operand));
  if (!checkTraitOperand(s, spelling, operand->range.start, operand->type))
    return NULL;
  if (spelling == KW_sizeof) {
    warnSizeofArrayParam(s, operand);
    warnSizeofArrayDecay(s, operand);
  }
  return traitOfExpr(s, spelling, kwLoc, operand);
}

/// \param t The type that a `sizeof` measures.
/// \return the size that Clang's getTypeSize() gives it: 0 for `void`, a function type and an array
///   of variable length, which have no constant size.
static uint64_t constantSize(QualType t) {
  return QualType_hasConstantSize(t) && !QualType_isTooLarge(t) ? QualType_sizeOf(t) : 0;
}

/// \param e A `sizeof`.
/// \return the type that it measures.
static QualType measuredType(const Expr *e) {
  return e->u.trait.isType ? e->u.trait.argType
                           : Expr_ignoreParensAndSelections(e->u.trait.argExpr)->type;
}

void Sema_warnSizeofDivision(Sema *s, SMLoc opLoc, const Expr *lhs, const Expr *rhs) {
  if (lhs->kind != EXPR_SIZEOF || lhs->u.trait.isType || rhs->kind != EXPR_SIZEOF)
    return;
  const Expr *measured = Expr_ignoreParensAndSelections(lhs->u.trait.argExpr);
  QualType left = measured->type, right = measuredType(rhs);
  // As in Clang nothing is said of a type that depends on an error, as that of a selection does
  // when what it goes by has one.
  QualType divisor = rhs->u.trait.isType ? rhs->u.trait.argType : rhs->u.trait.argExpr->type;
  if (Sema_typeHasError(lhs->u.trait.argExpr->type) || Sema_typeHasError(divisor))
    return;
  // Nor of a size that Clang may know and subc does not.
  if (QualType_isSizeNotComputed(left) || QualType_isSizeNotComputed(right))
    return;
  TypeKind kind = QualType_kind(left);
  DiagnosticInfo notes[2] = {{.kind = DIAG_KIND_NOTE}, {.kind = DIAG_KIND_NOTE}};
  WarningID id;
  StringBuffer text, declared, silence;
  StringBuffer_init(&text);
  StringBuffer_init(&declared);
  StringBuffer_init(&silence);
  if (kind == TY_POINTER && QualType_kind(right) != TY_POINTER) {
    if (!QualType_isSameUnqualified(PointerType_pointee(left), right))
      goto done;
    id = WARN_SIZEOF_POINTER_DIV;
    StringBuffer_append(&text, "'");
    Expr_print(lhs, s->types, false, &text);
    StringBuffer_append(&text, "' will return the size of the pointer, not the array itself");
  } else if (kind == TY_ARRAY) {
    QualType element = ArrayType_element(left);
    TypeKind ek = QualType_kind(element);
    if (ek == TY_ARRAY || ek == TY_CHAR || ek == TY_SCHAR || ek == TY_UCHAR ||
        constantSize(element) == constantSize(right))
      goto done;
    id = WARN_SIZEOF_ARRAY_DIV;
    Sema_format(
        &text,
        "expression does not compute the number of elements in this array; element type is %T, not "
        "%T",
        ArrayType_elementAsWritten(left),
        right);
    StringBuffer_append(&silence, "place parentheses around the '");
    Expr_print(rhs, s->types, false, &silence);
    StringBuffer_append(&silence, "' expression to silence this warning");
  } else {
    goto done;
  }
  unsigned count = 0;
  if (measured->kind == EXPR_DECL_REF) {
    const Decl *d = measured->u.declRef.decl;
    StringBuffer_sprintf(
        &declared, "%s '%s' declared here", kind == TY_ARRAY ? "array" : "pointer", Decl_name(d));
    notes[count].message = declared.data;
    notes[count++].primaryLoc = d->nameRange.start;
  }
  if (kind == TY_ARRAY) {
    notes[count].message = silence.data;
    notes[count++].primaryLoc = opLoc;
  }
  Sema_reportRepeated(s, id, opLoc, opLoc, text.data, notes, count);
done:
  StringBuffer_done(&silence);
  StringBuffer_done(&declared);
  StringBuffer_done(&text);
}
