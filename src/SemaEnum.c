/// \file SemaEnum.c
/// The constants of enumerations (Clang's ActOnEnumConstant() and CheckEnumConstant()), declared
/// as each is parsed with its provisional type and value, and the completion of an enumeration
/// at its closing brace (ActOnEnumBody()), which gives the constants their final types, with
/// Clang 18's diagnostics. The final types are not Clang 18's but C23's (see
/// TypeTable_completeEnum()).

#include "SemaAvailability.h"
#include "SemaExprInternal.h"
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
  f.memberStart = s->tags_.enumConsts_.used / sizeof(Decl *);
  f.packAtOpen = PragmaPack_current(&s->pack);
  f.invalid = tag->invalid;
  f.usesStart = s->uses_.used;
  Sema_processTagAttrs(s, &head->attrs, tag->type, &f.keywordAttrs);
  Sema_takeForwardAttrs(s, tag->type, &f.keywordAttrs);
  Sema_applyTagAttrs(s, tag, &f.keywordAttrs);
  if (tag->prev)
    Sema_inheritAvailability(s, tag, tag->prev);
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
  Sema_pushTagFrame(s, &f);
}

unsigned Sema_integerWidth(const Sema *s, QualType t) {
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
  unsigned width = Sema_integerWidth(s, t);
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
/// \param wrapped Receives whether the value is Clang's wrap of the increment at 64 bits, or
///   follows one (GCC's value is 2^64 more).
/// \return the value.
static Int128
nextValue(Sema *s, SMLoc loc, const Decl *last, bool fixed, QualType *type, bool *wrapped) {
  QualType lastType = last->type;
  Int128 lastValue = last->u.enumConst.value;
  unsigned width = Sema_integerWidth(s, lastType);
  bool isSigned = TypeTable_isSignedInteger(s->types, lastType);
  Int128 next = Int128_truncate(Int128_add(lastValue, Int128_fromU64(1)), width, isSigned);
  bool overflow = isSigned ? Int128_scmp(next, lastValue) < 0 : Int128_ucmp(next, lastValue) < 0;
  *type = lastType;
  *wrapped = last->u.enumConst.wrapped;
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
      Sema_error(
          s,
          loc,
          "enumerator value %s is not representable in the underlying type %T",
          digits,
          lastType);
    } else {
      // GCC goes on in a wider type, up to 128 bits.
      *wrapped = width == 64;
      SourceMgr_reportWarning(
          s->sm,
          loc,
          WARN_ENUMERATOR_INCREMENT_TOO_LARGE,
          "incremented enumerator value %s is not representable in the largest integer type",
          digits);
    }
  } else {
    *type = larger;
    width = Sema_integerWidth(s, larger);
    isSigned = TypeTable_isSignedInteger(s->types, larger);
    next = Int128_truncate(
        Int128_add(
            Int128_truncate(lastValue, Sema_integerWidth(s, lastType), false), Int128_fromU64(1)),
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
      Sema_error(
          s, loc, "enumerator value is not representable in the underlying type %T", fixedType);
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

Decl *Sema_actOnEnumerator(Sema *s, Ident *id, SMRange range, Expr *value, const AttrList *attrs) {
  TagFrame *f = Sema_tagFrame(s);
  bool fixed = EnumType_isFixed(f->type);
  QualType headType = f->headType;
  SMLoc loc = range.start;
  QualType type = {NULL, 0};
  Int128 v = Int128_fromU64(0);
  ConstValue cv;
  bool hasValue = false;
  bool wrapped = false;
  // As in Clang, a constant whose value has an error in it is 0, and the implicit increments after
  // it go on from there.
  bool ownError = Expr_hasFlag(value, EXPR_FLAG_HAS_ERROR);
  if (value && !ownError) {
    value = Sema_readIfAtomic(s, value);
    size_t guessedBefore = s->guessedConstantPs_;
    ConstStatus status = Sema_checkUnevaluatedOperand(s, value)
        ? Sema_checkConstant(s, value, CONST_ENUMERATOR, &cv)
        : CONST_STATUS_INVALID;
    hasValue = status == CONST_STATUS_ICE || status == CONST_STATUS_FOLDED;
    Decl *tag = TagType_decl(f->type);
    if (tag &&
        (hasValue ? s->guessedConstantPs_ != guessedBefore
                  : Sema_hasUnknownValue(s, value, FOLD_STRICT)))
      tag->u.tag.hasUnknownConst = true;
  }
  if (hasValue)
    v = valueOf(s, loc, &cv, headType, &type);
  else if (f->lastConst && !ownError)
    v = nextValue(s, loc, f->lastConst, fixed, &type, &wrapped);
  else
    type = fixed ? headType : TypeTable_builtin(s->types, TY_INT);

  Decl *d = Decl_create(s->alloc, DECL_ENUM_CONST, id, range, range, type);
  Decl_setEnumValue(d, s->types, type, v);
  d->u.enumConst.enumType = f->type;
  d->u.enumConst.wrapped = wrapped;
  d->u.enumConst.truncated = false;
  d->u.enumConst.negative = TypeTable_isSignedInteger(s->types, type) && Int128_isNegative(v);
  d->u.enumConst.hasError =
      ownError || (!hasValue && f->lastConst && f->lastConst->u.enumConst.hasError);
  d->u.enumConst.mayBeMissing = false;
  d->u.enumConst.hasUnknownAvailability = false;
  if (!Sema_declare(s, d)) {
    f->lastConst = NULL;
    return NULL;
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
      // On Linux it says nothing: it is about the systems it names, none of which is Linux.
      if (a->info && !strcmp(a->info->name, "availability") &&
          TypeTable_target(s->types)->os != TARGET_SYS_LINUX)
        d->u.enumConst.hasUnknownAvailability = true;
    }
    QualType t = type;
    DeclAttrs da;
    Sema_processDeclAttrs(s, DECL_ENUM_CONST, &ds, &dc, 0, &t, &da);
    Sema_applyDeclAttrs(s, d, &da, &dc);
    d->u.enumConst.mayBeMissing = d->deprecated || d->unavailable || d->unused;
  }
  GrowableBuffer_append(&s->tags_.enumConsts_, &d, sizeof(d));
  f->lastConst = d;
  return d;
}

/// \param s The state.
/// \param c A constant of a complete enumeration.
/// \param width Receives the width.
/// \return its value, unsigned, in the width it has in Clang 18: that of `int` if it fits there,
///   whatever the type of the constant is here, but for a fixed underlying type.
static Int128 constBits(const Sema *s, const Decl *c, unsigned *width) {
  Int128 value = c->u.enumConst.value;
  *width = Sema_integerWidth(s, c->type);
  if (!EnumType_isFixed(c->u.enumConst.enumType) &&
      Int128_fitsWidth(value, TypeTable_isSignedInteger(s->types, c->type), 32, true))
    *width = 32;
  return Int128_truncate(value, *width, false);
}

/// \param v A value.
/// \return whether it has one bit.
static bool isPowerOf2(Int128 v) {
  return !Int128_isZero(v) && Int128_isZero(Int128_and(v, Int128_sub(v, Int128_fromU64(1))));
}

bool Sema_isFlagEnum(const Decl *tag) {
  const Decl *first = tag->first;
  return (first->u.tag.attrBits & TAG_ATTR_FLAG_ENUM) && !first->u.tag.isOpenEnum;
}

Int128 Sema_flagEnumBits(const Sema *s, const Decl *tag) {
  Int128 bits = Int128_fromU64(0);
  for (size_t i = 0; i < tag->u.tag.childCount; ++i) {
    unsigned width;
    Int128 v = constBits(s, tag->u.tag.children[i], &width);
    if (isPowerOf2(v))
      bits = Int128_or(bits, v);
  }
  return bits;
}

/// Clang's warning about a constant of an enumeration with `flag_enum` that is no combination of
/// those with one bit, nor the complement of one: `enumeration value 'A' is out of range of flags
/// in enumeration type 'E'`.
///
/// \param s The state.
/// \param tag The declaration that defines it, complete.
static void warnFlagEnum(Sema *s, const Decl *tag) {
  Int128 others = Int128_not(Sema_flagEnumBits(s, tag));
  for (size_t i = 0; i < tag->u.tag.childCount; ++i) {
    const Decl *c = tag->u.tag.children[i];
    unsigned width;
    Int128 v = constBits(s, c, &width);
    if (Int128_isZero(Int128_and(v, others)) ||
        Int128_isZero(Int128_truncate(Int128_and(Int128_not(v), others), width, false)))
      continue;
    StringBuffer type;
    StringBuffer_init(&type);
    Sema_appendTagName(s, tag, false, &type);
    SourceMgr_reportWarning(
        s->sm,
        c->nameRange.start,
        WARN_FLAG_ENUM,
        "enumeration value '%s' is out of range of flags in enumeration type %s",
        Decl_name(c),
        type.data);
    StringBuffer_done(&type);
  }
}

void Sema_finishEnum(Sema *s, Decl *tag, const AttrList *attrs) {
  SemaTags *tags = &s->tags_;
  TagFrame *f = Sema_tagFrame(s);
  assert(f->tag == tag && "the enumeration being defined");
  Decl **consts = (Decl **)tags->enumConsts_.data + f->memberStart;
  size_t count = tags->enumConsts_.used / sizeof(Decl *) - f->memberStart;
  DeclAttrs after;
  Sema_processTagAttrs(s, attrs, tag->type, &after);
  Sema_applyTagAttrs(s, tag, &after);
  if (EnumType_isFixed(f->type)) {
    // A deviation from Clang, which fixes the alignment of an enumeration with a fixed underlying
    // type when it is first asked for: after `enum __attribute__((aligned(8))) K : char { A =
    // _Alignof(enum K) } __attribute__((aligned(16)));` Clang's `_Alignof(enum K)` is 8, subc's
    // 16, as the attribute after the brace still raises it here.
    if (after.alignedAttr)
      TypeTable_alignFixedEnum(s->types, f->type, after.alignedAttr);
  } else if (f->modeAtHead) {
    // `int` if all fit it, else the mode's type, as TypeTable_completeEnumWithType() does.
    QualType t = TypeTable_builtin(s->types, TY_INT);
    for (size_t i = 0; i < count; ++i) {
      const Decl *d = consts[i];
      bool isSigned = TypeTable_isSignedInteger(s->types, d->type);
      if (!representable(s, d->u.enumConst.value, isSigned, t)) {
        t = f->headType;
        break;
      }
    }
    for (size_t i = 0; i < count; ++i)
      Decl_setEnumValue(consts[i], s->types, t, consts[i]->u.enumConst.value);
  } else {
    bool packed = f->keywordAttrs.packed || after.packed;
    unsigned aligned = f->keywordAttrs.alignedAttr;
    if (after.alignedAttr)
      aligned = TypeTable_typeAligned(s->types, aligned, after.alignedAttr);
    const Attr *mode = after.mode ? after.mode : f->keywordAttrs.mode;
    EnumValue *values = count ? xmallocArray(count, sizeof(EnumValue)) : NULL;
    QualType *types = count ? xmallocArray(count, sizeof(QualType)) : NULL;
    EnumValue *converted = count ? xmallocArray(count, sizeof(EnumValue)) : NULL;
    // GCC's values are known only while implicit increments follow the first wrapped constant:
    // a value written after it may be computed from it (`K2 = K1`) and is Clang's. Then the
    // layout is counted with Clang's values throughout, as before wrapped constants were
    // marked. That can still give a size neither compiler gives: with a written
    // ULLONG_MAX after a wrapped constant, the Linux rules see Clang's negative value and
    // pick 128 bits, where GCC (whose value is not negative) and Clang both give 8 bytes.
    bool gccValues = true;
    for (size_t i = 0, wrapped = 0; i < count; ++i) {
      if (consts[i]->u.enumConst.wrapped)
        wrapped = 1;
      else if (wrapped)
        gccValues = false;
    }
    for (size_t i = 0; i < count; ++i) {
      Int128 v = consts[i]->u.enumConst.value;
      values[i].lo = v.lo;
      values[i].hi = v.hi;
      values[i].isUnsigned = !TypeTable_isSignedInteger(s->types, consts[i]->type);
      values[i].wrapped = gccValues && consts[i]->u.enumConst.wrapped;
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
      consts[i]->u.enumConst.truncated =
          converted[i].lo != values[i].lo || converted[i].hi != values[i].hi;
      Decl_setEnumValue(consts[i], s->types, types[i], (Int128){converted[i].lo, converted[i].hi});
    }
    free(values);
    free(types);
    free(converted);
  }
  if (f->invalid)
    tag->invalid = true;
  tag->packed = f->keywordAttrs.packed || after.packed;
  tag->alignedAttr = f->keywordAttrs.alignedAttr > after.alignedAttr ? f->keywordAttrs.alignedAttr
                                                                     : after.alignedAttr;
  // Ordinary constants from here on.
  for (size_t i = 0; i < count; ++i)
    consts[i]->u.enumConst.hasError = false;
  Sema_setTagChildren(s, tag, consts, count);
  Decl *first = TagType_decl(tag->type);
  if (first) {
    Sema_recordTagAttrs(first, &f->keywordAttrs);
    // As in Clang the first one counts: after the keyword, inherited, then after the brace.
    if (first->u.tag.attrBits & TAG_ATTR_ENUM_EXTENSIBILITY)
      after.enumExtensibility = false;
    Sema_recordTagAttrs(first, &after);
    first->u.tag.definition = tag;
  }
  if (Sema_isFlagEnum(tag) && !tag->first->u.tag.hasUnknownConst)
    warnFlagEnum(s, tag);
  Sema_giveEnumeratorUses(s, f->usesStart);
  tags->enumConsts_.used = f->memberStart * sizeof(Decl *);
  Sema_popTagFrame(s);
}
