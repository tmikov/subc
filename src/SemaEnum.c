/// \file SemaEnum.c
/// The constants of enumerations (Clang's ActOnEnumConstant() and CheckEnumConstant()), declared
/// as each is parsed with its provisional type and value, and the completion of an enumeration
/// at its closing brace (ActOnEnumBody()), which gives the constants their final types, with
/// Clang 18's diagnostics.

#include "SemaTagInternal.h"

#include "StringBuffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

void Sema_startEnum(Sema *s, Decl *tag, const TagHead *head) {
  TagFrame f;
  memset(&f, 0, sizeof(f));
  f.tag = tag;
  f.type = QualType_unqualified(tag->type);
  f.kwLoc = head->kwLoc;
  f.memberStart = s->tags_->enumConsts_.used / sizeof(Decl *);
  f.packAtOpen = PragmaPack_current(&s->pack);
  f.invalid = tag->invalid;
  Sema_processTagAttrs(s, &head->attrs, tag->type, &f.keywordAttrs);
  QualType modeType;
  if (EnumType_isFixed(f.type)) {
    f.headType = EnumType_fixedType(f.type);
    if (f.keywordAttrs.alignedAttr)
      TypeTable_alignFixedEnum(s->types, f.type, f.keywordAttrs.alignedAttr);
  } else if (f.keywordAttrs.mode && Sema_enumModeType(s, f.keywordAttrs.mode, &modeType)) {
    // As in Clang, `mode` after `enum` completes it at once, with its constants to come.
    TypeTable_completeEnumWithType(
        s->types, f.type, modeType, NULL, 0, f.keywordAttrs.alignedAttr, NULL, NULL);
    f.headType = modeType;
    f.modeAtHead = true;
  }
  SemaTags_push(s, &f);
}

/// \param s The state.
/// \param t An integer type or a complete enumeration type.
/// \return its width in bits (1 for `_Bool`).
static unsigned widthOf(Sema *s, QualType t) {
  if (QualType_kind(t) == TY_ENUM)
    t = EnumType_compatibleType(t);
  return TypeTable_intWidth(s->types, QualType_kind(t));
}

/// \param s The state.
/// \param v A value.
/// \param vSigned Whether its type is signed.
/// \param t An integer type or a complete enumeration type.
/// \return whether \p t represents \p v as Clang's isRepresentableIntegerValue() decides: a
///   negative value fits an unsigned type of as many bits as it has significant ones.
static bool representable(Sema *s, Int128 v, bool vSigned, QualType t) {
  unsigned width = widthOf(s, t);
  if (!vSigned || !Int128_isNegative(v)) {
    if (TypeTable_isSignedInteger(s->types, t))
      --width;
    return Int128_bitLength(v) <= width;
  }
  return Int128_bitLength(Int128_not(v)) + 1 <= width;
}

/// \param s The state.
/// \param t An integer type or a complete enumeration type.
/// \return the first of `short`, `int`, `long` and `long long` (or their unsigned forms, as \p t
///   is signed or not) that is larger than \p t, as Clang's getNextLargerIntegralType(); a NULL
///   type if none is.
static QualType nextLargerType(Sema *s, QualType t) {
  static const TypeKind kSigned[] = {TY_SHORT, TY_INT, TY_LONG, TY_LLONG};
  static const TypeKind kUnsigned[] = {TY_USHORT, TY_UINT, TY_ULONG, TY_ULLONG};
  const TypeKind *kinds = TypeTable_isSignedInteger(s->types, t) ? kSigned : kUnsigned;
  uint64_t size = QualType_sizeOf(t);
  for (size_t i = 0; i < 4; ++i) {
    QualType c = TypeTable_builtin(s->types, kinds[i]);
    if (QualType_sizeOf(c) > size)
      return c;
  }
  return (QualType){NULL, 0};
}

/// The value of a constant without one written (or after an error in it): the one before plus
/// 1, in its type or a larger one, as Clang's CheckEnumConstant() computes it.
///
/// \param s The state.
/// \param loc Where it is.
/// \param last The constant before it.
/// \param fixed Whether the enumeration has a fixed underlying type.
/// \param type Receives the type.
/// \return the value.
static Int128 nextValue(Sema *s, SMLoc loc, const Decl *last, bool fixed, QualType *type) {
  QualType lastType = last->type;
  Int128 lastValue = ConstValue_int(&last->u.enumConst.value);
  unsigned width = widthOf(s, lastType);
  bool isSigned = TypeTable_isSignedInteger(s->types, lastType);
  Int128 next = Int128_truncate(Int128_add(lastValue, Int128_fromU64(1)), width, isSigned);
  bool overflow = isSigned ? Int128_scmp(next, lastValue) < 0 : Int128_ucmp(next, lastValue) < 0;
  *type = lastType;
  if (!overflow)
    return next;
  QualType larger = nextLargerType(s, lastType);
  if (!larger.type || fixed) {
    // The value that is not representable, in twice the width: it does not wrap.
    Int256 wide = Int256_add(
        Int256_fromInt128(Int128_truncate(lastValue, width, false), false),
        Int256_fromInt128(Int128_fromU64(1), false));
    char digits[INT256_DECIMAL_SIZE];
    Int256_toDecimal(wide, false, digits);
    if (fixed) {
      StringBuffer sb;
      StringBuffer_init(&sb);
      QualType_printQuoted(lastType, &sb);
      SourceMgr_reportError(
          s->sm,
          loc,
          "enumerator value %s is not representable in the underlying type %s",
          digits,
          sb.data);
      StringBuffer_done(&sb);
    } else {
      SourceMgr_reportWarning(
          s->sm,
          loc,
          WARN_ENUMERATOR_INCREMENT_TOO_LARGE,
          "incremented enumerator value %s is not representable in the largest integer type",
          digits);
    }
  } else {
    *type = larger;
    width = widthOf(s, larger);
    isSigned = TypeTable_isSignedInteger(s->types, larger);
    next = Int128_truncate(
        Int128_add(Int128_truncate(lastValue, widthOf(s, lastType), false), Int128_fromU64(1)),
        width,
        isSigned);
  }
  if (larger.type)
    SourceMgr_reportWarning(s->sm, loc, WARN_ENUM_VALUE_OVERFLOW, "overflow in enumeration value");
  return next;
}

/// The value and type of a constant with an integer constant expression, as Clang's
/// CheckEnumConstant() computes them.
///
/// \param s The state.
/// \param loc Where the constant is.
/// \param v The value of the expression.
/// \param fixedType The type the enumeration has from its head (see TagFrame::headType), or a
///   NULL type.
/// \param type Receives the constant's type.
/// \return its value.
static Int128 valueOf(Sema *s, SMLoc loc, const ConstValue *v, QualType fixedType, QualType *type) {
  Int128 value = ConstValue_int(v);
  bool isSigned = TypeTable_isSignedInteger(s->types, v->type);
  if (fixedType.type) {
    *type = fixedType;
    if (!representable(s, value, isSigned, fixedType)) {
      StringBuffer sb;
      StringBuffer_init(&sb);
      QualType_printQuoted(fixedType, &sb);
      SourceMgr_reportError(
          s->sm, loc, "enumerator value is not representable in the underlying type %s", sb.data);
      StringBuffer_done(&sb);
    }
    return value;
  }
  QualType intType = TypeTable_builtin(s->types, TY_INT);
  if (representable(s, value, isSigned, intType)) {
    *type = intType;
    return value;
  }
  StringBuffer sb;
  StringBuffer_init(&sb);
  ConstValue_format(s->types, v, &sb);
  SourceMgr_reportWarning(
      s->sm,
      loc,
      WARN_ENUM_VALUE_NOT_INT,
      "ISO C restricts enumerator values to range of 'int' (%s is too %s)",
      sb.data,
      isSigned && Int128_isNegative(value) ? "small" : "large");
  StringBuffer_done(&sb);
  *type = v->type;
  return value;
}

/// Declare an enumeration constant in the current scope, as Clang's ActOnEnumConstant() does: a
/// name the scope declares already is an error, and the constant is dropped.
///
/// \param s The state.
/// \param d The constant.
/// \return false if it is dropped.
static bool declareConstant(Sema *s, Decl *d) {
  if (Scope_currentKind(&s->scopes) == SCOPE_FILE)
    return Sema_declare(s, d);
  const Decl *prev = Scope_lookupCurrent(&s->scopes, d->ident, NS_ORDINARY);
  if (!prev) {
    Scope_declare(&s->scopes, d, NS_ORDINARY);
    return true;
  }
  SourceMgr_reportError(
      s->sm,
      d->nameRange.start,
      prev->kind == DECL_ENUM_CONST ? "redefinition of enumerator '%s'" : "redefinition of '%s'",
      Decl_name(d));
  if (!prev->implicit)
    SourceMgr_reportNote(s->sm, prev->nameRange.start, "previous definition is here");
  d->invalid = true;
  return false;
}

void Sema_actOnEnumerator(Sema *s, Ident *id, SMRange range, Expr *value, const AttrList *attrs) {
  TagFrame *f = SemaTags_top(s);
  bool fixed = EnumType_isFixed(f->type);
  QualType headType = f->headType;
  SMLoc loc = range.start;
  QualType type = {NULL, 0};
  Int128 v = Int128_fromU64(0);
  ConstValue cv;
  bool hasValue = false;
  if (value) {
    ConstStatus status = Sema_checkConstant(s, value, CONST_ENUMERATOR, &cv);
    hasValue = status == CONST_STATUS_ICE || status == CONST_STATUS_FOLDED;
  }
  if (hasValue)
    v = valueOf(s, loc, &cv, headType, &type);
  else if (f->lastConst)
    v = nextValue(s, loc, f->lastConst, fixed, &type);
  else
    type = fixed ? headType : TypeTable_builtin(s->types, TY_INT);

  Decl *d = Decl_create(s->alloc, DECL_ENUM_CONST, id, range, range, type);
  ConstValue_initInt(&d->u.enumConst.value, s->types, type, v);
  if (!declareConstant(s, d)) {
    f->lastConst = NULL;
    return;
  }
  if (attrs->first) {
    DeclSpec ds;
    DeclSpec_init(&ds, loc);
    Declarator dc;
    memset(&dc, 0, sizeof(dc));
    dc.ident = id;
    dc.nameRange = dc.range = range;
    dc.attrs = *attrs;
    for (const Attr *a = attrs->first; a; a = a->next) {
      if (a->batch + 1 > dc.attrBatches)
        dc.attrBatches = a->batch + 1;
    }
    QualType t = type;
    DeclAttrs da;
    Sema_processDeclAttrs(s, DECL_ENUM_CONST, &ds, &dc, false, &t, &da);
    Sema_applyDeclAttrs(d, &da, &dc);
  }
  GrowableBuffer_append(&s->tags_->enumConsts_, &d, sizeof(d));
  f->lastConst = d;
}

void Sema_finishEnum(Sema *s, Decl *tag, const AttrList *attrs) {
  SemaTags *tags = s->tags_;
  TagFrame *f = SemaTags_top(s);
  assert(f->tag == tag && "the enumeration being defined");
  Decl **consts = (Decl **)tags->enumConsts_.data + f->memberStart;
  size_t count = tags->enumConsts_.used / sizeof(Decl *) - f->memberStart;
  DeclAttrs after;
  Sema_processTagAttrs(s, attrs, tag->type, &after);
  if (EnumType_isFixed(f->type)) {
    if (after.alignedAttr)
      TypeTable_alignFixedEnum(s->types, f->type, after.alignedAttr);
  } else if (f->modeAtHead) {
    // Those that fit `int` are `int`, the others of the mode's type (Clang's ActOnEnumBody()).
    QualType intType = TypeTable_builtin(s->types, TY_INT);
    for (size_t i = 0; i < count; ++i) {
      Decl *d = consts[i];
      const ConstValue *cv = &d->u.enumConst.value;
      Int128 v = ConstValue_int(cv);
      QualType t = representable(s, v, TypeTable_isSignedInteger(s->types, cv->type), intType)
          ? intType
          : f->headType;
      d->type = t;
      ConstValue_initInt(&d->u.enumConst.value, s->types, t, v);
    }
  } else {
    bool packed = f->keywordAttrs.packed || after.packed;
    unsigned aligned = f->keywordAttrs.alignedAttr;
    if (after.alignedAttr)
      aligned = TypeTable_typeAligned(s->types, aligned, after.alignedAttr);
    const Attr *mode = after.mode ? after.mode : f->keywordAttrs.mode;
    EnumValue *values = count ? xmallocArray(count, sizeof(EnumValue)) : NULL;
    QualType *types = count ? xmallocArray(count, sizeof(QualType)) : NULL;
    EnumValue *converted = count ? xmallocArray(count, sizeof(EnumValue)) : NULL;
    for (size_t i = 0; i < count; ++i) {
      const ConstValue *cv = &consts[i]->u.enumConst.value;
      Int128 v = ConstValue_int(cv);
      values[i].lo = v.lo;
      values[i].hi = v.hi;
      values[i].isUnsigned = !TypeTable_isSignedInteger(s->types, cv->type);
    }
    QualType modeType;
    if (mode && Sema_enumModeType(s, mode, &modeType)) {
      TypeTable_completeEnumWithType(
          s->types, f->type, modeType, values, count, aligned, types, converted);
    } else {
      StringBuffer warning;
      StringBuffer_init(&warning);
      TypeTable_completeEnum(
          s->types, f->type, values, count, packed, aligned, types, converted, &warning);
      if (warning.length)
        SourceMgr_reportWarning(
            s->sm, tag->nameRange.start, WARN_ENUM_TOO_LARGE, "%s", warning.data);
      StringBuffer_done(&warning);
    }
    for (size_t i = 0; i < count; ++i) {
      Decl *d = consts[i];
      d->type = types[i];
      ConstValue_initInt(
          &d->u.enumConst.value, s->types, types[i], (Int128){converted[i].lo, converted[i].hi});
    }
    free(values);
    free(types);
    free(converted);
  }
  if (f->invalid)
    tag->invalid = true;
  tags->enumConsts_.used = f->memberStart * sizeof(Decl *);
  SemaTags_pop(s);
}
