/// \file SemaSwitch.c
/// The `switch` statement and its labels (C11 6.8.1, 6.8.4.2), as Clang 18 checks them: what it
/// selects by, the constants of the `case`s converted to that type, and once the body is parsed the
/// labels that are there twice, the constants that do not go with what the `switch` selects by, and
/// those of an enumeration that have no `case`.

#include "SemaExpr.h"
#include "SemaExprInternal.h"
#include "SemaStmt.h"
#include "SemaTag.h"
#include "StringBuffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------------------------------------
// What a switch selects by

Expr *Sema_lostSwitchCondition(Sema *s, SMRange range) {
  Expr *e = Sema_recoveryExpr(s, range, range.start, NULL, 0);
  return Sema_typeRecovery(e, Sema_builtinType(s, TY_INT));
}

Expr *Sema_actOnSwitchCondition(Sema *s, SMLoc kwLoc, UndeclaredMark open, Expr *e) {
  if (!Expr_isUnchecked(e)) {
    bool array = QualType_kind(e->type) == TY_ARRAY;
    Expr *value = array ? e : Sema_usualUnaryConversion(s, e);
    if (value && !QualType_isIntegerType(value->type)) {
      // As in Clang, an array or a function has not decayed yet.
      QualType type = e->category == VALUE_FUNCTION ? e->type : value->type;
      Sema_error(s, kwLoc, "statement requires expression of integer type (%T invalid)", type);
      value = NULL;
    }
    e = value ? value : Sema_typeRecovery(Sema_recoveryOver(s, &e, 1), Sema_builtinType(s, TY_INT));
  }
  e = Sema_finishFullExpr(s, open, e, kwLoc);
  assert(e && "a value, or a recovery expression");
  return e;
}

// ---------------------------------------------------------------------------------------------
// The constants

/// Convert a value to the type of what a `switch` selects by.
///
/// \param s The state.
/// \param v The value, an integer.
/// \param type The type.
/// \return the converted value, in the arena of the statement.
static const ConstValue *convertValue(Sema *s, const ConstValue *v, QualType type) {
  ConstValue *converted = BumpAlloc_alloc(s->cur, sizeof(ConstValue));
  ConstDetail detail;
  ConstValue_convert(s->types, v, type, converted, &detail);
  return converted;
}

void Sema_checkCaseValue(Sema *s, const Stmt *target, Expr *e, CaseValue *value) {
  *value = (CaseValue){e, NULL};
  const Expr *cond = target ? target->u.switchOn.cond : NULL;
  if (cond && (Expr_isUnchecked(cond) || Expr_isUnchecked(e)))
    return;
  EvalContext around = Sema_enterContext(s, EVAL_PLACE_CONSTANT);
  if (cond) {
    ConstValue v;
    ConstStatus status = Sema_checkConstant(s, e, CONST_CASE, &v);
    bool known = status == CONST_STATUS_ICE || status == CONST_STATUS_FOLDED;
    e = known || status == CONST_STATUS_UNKNOWN ? Sema_defaultConversion(s, e) : NULL;
    if (e)
      e = Sema_implicitCast(s, e, cond->type, CAST_INTEGRAL);
    if (e && known)
      value->constant = convertValue(s, &v, cond->type);
  }
  if (e)
    e = Sema_finishFullExpr(s, Sema_openUndeclared(s), e, e->loc);
  Sema_leaveContext(s, around);
  value->expr = e;
}

bool Sema_isCaseValue(Sema *s, const Expr *e) {
  if (Expr_isUnchecked(e))
    return true;
  if (!QualType_isIntegerType(e->type))
    return false;
  return Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN) || Sema_isIntegerConstantExpr(s, e, NULL);
}

void Sema_takeCaseValue(Sema *s, const Stmt *target, Expr *e, CaseValue *value) {
  SourceMgr_reportError(s->sm, e->range.start, "expected 'case' keyword before expression");
  *value = (CaseValue){e, NULL};
  const Expr *cond = target->u.switchOn.cond;
  if (Expr_isUnchecked(cond) || Expr_isUnchecked(e))
    return;
  ConstValue v;
  bool known = !Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN) && Sema_foldWrapped(s, e, &v);
  value->expr = Sema_implicitCast(s, e, cond->type, CAST_INTEGRAL);
  if (known)
    value->constant = convertValue(s, &v, cond->type);
}

// ---------------------------------------------------------------------------------------------
// The labels

/// Add a label to a `switch`.
///
/// \param target The `switch`.
/// \param label The label.
static void addLabel(Stmt *target, Stmt *label) {
  Stmt *last = target->u.switchOn.lastLabel;
  if (last)
    last->u.caseLabel.next = label;
  else
    target->u.switchOn.firstLabel = label;
  target->u.switchOn.lastLabel = label;
  label->u.caseLabel.target = target;
}

Stmt *Sema_actOnCase(Sema *s, SMRange range, Stmt *target, const CaseValue *value) {
  if (!target) {
    SourceMgr_reportError(s->sm, range.start, "'case' statement not in switch statement");
    return NULL;
  }
  if (!value->expr) {
    target->u.switchOn.lacksCase = true;
    return NULL;
  }
  Stmt *label = Stmt_create(s->cur, STMT_CASE, range);
  label->u.caseLabel.value = value->expr;
  label->u.caseLabel.constant = value->constant;
  addLabel(target, label);
  return label;
}

bool Sema_actOnDefault(Sema *s, Stmt *label, Stmt *target) {
  if (!target) {
    SourceMgr_reportError(s->sm, label->range.start, "'default' statement not in switch statement");
    return false;
  }
  addLabel(target, label);
  target->u.switchOn.defaultLabel = label;
  return true;
}

// ---------------------------------------------------------------------------------------------
// The end of a switch

/// A `case` among those of its `switch`.
typedef struct SortedCase {
  /// Its value.
  Int128 value;
  /// Whether the values are of an unsigned type.
  bool isUnsigned;
  /// The place of its `case`.
  SourceOrder place;
  /// The statement.
  const Stmt *label;
} SortedCase;

/// \param a A value.
/// \param b Another one.
/// \param isUnsigned Whether they are of an unsigned type.
/// \return how they compare, for qsort().
static int compareValues(Int128 a, Int128 b, bool isUnsigned) {
  return isUnsigned ? Int128_ucmp(a, b) : Int128_scmp(a, b);
}

/// Compare two cases by their values, then by their places as Clang orders them, for qsort().
static int compareCases(const void *a, const void *b) {
  const SortedCase *x = a;
  const SortedCase *y = b;
  int order = compareValues(x->value, y->value, x->isUnsigned);
  return order ? order : SourceOrder_compare(&x->place, &y->place);
}

/// \param label A `case`.
/// \return what its constant is named by: the name of a constant or an object that is all of it,
///   under parentheses and casts, as Clang's IgnoreParenCasts() finds it; NULL for none.
static const char *caseName(const Stmt *label) {
  const Expr *e = label->u.caseLabel.value;
  for (;;) {
    e = Expr_ignoreParensAndSelections(e);
    if (e->kind != EXPR_IMPLICIT_CAST && e->kind != EXPR_CAST)
      break;
    e = e->u.cast.operand;
  }
  if (e->kind == EXPR_ENUM_CONST)
    return Decl_name(e->u.enumConst.decl);
  return e->kind == EXPR_DECL_REF ? Decl_name(e->u.declRef.decl) : NULL;
}

/// Report a `case` whose value another one has.
///
/// \param s The state.
/// \param label The `case`.
/// \param previous The one before it.
static void reportDuplicate(Sema *s, const Stmt *label, const Stmt *previous) {
  const char *name = caseName(label);
  const char *other = caseName(previous);
  StringBuffer value;
  StringBuffer_init(&value);
  ConstValue_format(s->types, label->u.caseLabel.constant, &value);
  SMLoc loc = label->u.caseLabel.value->range.start;
  if (name == other || (name && other && !strcmp(name, other))) {
    SourceMgr_reportError(s->sm, loc, "duplicate case value '%s'", name ? name : value.data);
  } else {
    SourceMgr_reportError(
        s->sm,
        loc,
        "duplicate case value: '%s' and '%s' both equal '%s'",
        other ? other : value.data,
        name ? name : value.data,
        value.data);
  }
  SourceMgr_reportNote(
      s->sm, previous->u.caseLabel.value->range.start, "previous case defined here");
  StringBuffer_done(&value);
}

/// Clang's GetTypeBeforeIntegralPromotion().
///
/// \param e What a `switch` selects by, or the constant of a `case`, converted.
/// \return what it was before it was promoted or converted to another integer type.
static const Expr *beforeConversion(const Expr *e) {
  while (e->kind == EXPR_IMPLICIT_CAST && e->u.cast.castKind == CAST_INTEGRAL)
    e = e->u.cast.operand;
  return e;
}

/// Clang's checkCaseValue(): warn of a constant of a `case` that what the `switch` selects by
/// cannot have before it is promoted.
///
/// \param s The state.
/// \param cond What the `switch` selects by, not promoted.
/// \param e The constant, not converted.
static void warnCaseOverflow(Sema *s, const Expr *cond, const Expr *e) {
  unsigned width = Sema_integerWidth(s, cond->type), own = Sema_integerWidth(s, e->type);
  ConstValue v;
  if (width >= own || !Sema_foldForWarning(s, e, FOLD_SIDE_EFFECTS, &v))
    return;
  Int128 value = ConstValue_int(&v);
  bool isSigned = TypeTable_isSignedInteger(s->types, e->type);
  // In Clang 18 a constant of an enumeration is an `int` if it fits, whatever the others are.
  if (Expr_ignoreParens(e)->kind == EXPR_ENUM_CONST &&
      Int128_fitsWidth(value, isSigned, 32, true)) {
    own = 32;
    isSigned = true;
    if (width >= own)
      return;
  }
  bool toSigned = TypeTable_isSignedInteger(s->types, cond->type);
  Int128 converted = Int128_truncate(Int128_truncate(value, width, toSigned), own, isSigned);
  if (!Int128_ucmp(value, converted))
    return;
  char from[INT128_DECIMAL_SIZE], to[INT128_DECIMAL_SIZE];
  Int128_toDecimal(value, isSigned, from);
  Int128_toDecimal(converted, isSigned, to);
  SourceMgr_reportWarning(
      s->sm,
      e->range.start,
      WARN_SWITCH,
      "overflow converting case value to switch condition type (%s to %s)",
      from,
      to);
}

/// Clang's checkEnumTypesInSwitchStmt(): warn of a constant of a `case` whose type is another
/// enumeration than that of what the `switch` selects by.
///
/// \param s The state.
/// \param cond What the `switch` selects by, not promoted.
/// \param e The constant, not converted.
static void warnOtherEnum(Sema *s, const Expr *cond, const Expr *e) {
  if (QualType_kind(cond->type) != TY_ENUM || QualType_kind(e->type) != TY_ENUM ||
      QualType_isSameUnqualified(cond->type, e->type) || !Sema_enumHasName(cond->type) ||
      !Sema_enumHasName(e->type))
    return;
  Sema_warning(
      s,
      Sema_exprLoc(e),
      WARN_ENUM_COMPARE_SWITCH,
      "comparison of different enumeration types in switch statement (%T and %T)",
      cond->type,
      e->type);
}

/// Look at each label alone, from the last one back to the first `case` whose value is not known:
/// warn of what the constants are, and report each `default` but the last one.
///
/// \param s The state.
/// \param stmt The `switch`.
/// \param labels The labels.
/// \param count Their number.
/// \param ok Set to false after an error.
/// \return whether the value of each `case` is known.
static bool
checkLabels(Sema *s, const Stmt *stmt, const Stmt *const *labels, size_t count, bool *ok) {
  const Expr *cond = beforeConversion(stmt->u.switchOn.cond);
  const Stmt *later = NULL;
  for (size_t i = count; i-- > 0;) {
    const Stmt *label = labels[i];
    if (label->kind == STMT_CASE) {
      if (!label->u.caseLabel.constant)
        return false;
      const Expr *e = beforeConversion(label->u.caseLabel.value);
      warnCaseOverflow(s, cond, e);
      warnOtherEnum(s, cond, e);
      continue;
    }
    if (later) {
      SourceMgr_reportError(s->sm, label->range.start, "multiple default labels in one switch");
      SourceMgr_reportNote(s->sm, later->range.start, "previous case defined here");
      *ok = false;
    }
    later = label;
  }
  return true;
}

// ---------------------------------------------------------------------------------------------
// A `switch` over an enumeration

/// A constant of an enumeration, as a `switch` over it compares it.
typedef struct SortedConst {
  /// Its value, converted to the type the `switch` selects by.
  Int128 value;
  /// Whether that type is unsigned.
  bool isUnsigned;
  /// Its place among those of the enumeration.
  size_t place;
  /// The constant.
  const Decl *decl;
} SortedConst;

/// Compare two constants by their values, then by their places, for qsort().
static int compareConsts(const void *a, const void *b) {
  const SortedConst *x = a;
  const SortedConst *y = b;
  int order = compareValues(x->value, y->value, x->isUnsigned);
  return order ? order : (x->place > y->place) - (x->place < y->place);
}

/// Sort the constants of an enumeration by value, of equal ones the first alone.
///
/// \param s The state.
/// \param tag The declaration that defines the enumeration, with a constant.
/// \param type The type the `switch` selects by, promoted.
/// \param count Receives their number.
/// \return the constants; the caller frees them.
static SortedConst *sortConsts(const Sema *s, const Decl *tag, QualType type, size_t *count) {
  unsigned width = Sema_integerWidth(s, type);
  bool isUnsigned = !TypeTable_isSignedInteger(s->types, type), isSorted = true;
  size_t n = tag->u.tag.childCount;
  SortedConst *consts = xmallocArray(n, sizeof(*consts));
  for (size_t i = 0; i < n; ++i) {
    const Decl *c = tag->u.tag.children[i];
    Int128 value = Int128_truncate(c->u.enumConst.value, width, !isUnsigned);
    consts[i] = (SortedConst){value, isUnsigned, i, c};
    // Most are declared in this order.
    isSorted = isSorted && (!i || compareConsts(&consts[i - 1], &consts[i]) < 0);
  }
  if (!isSorted)
    qsort(consts, n, sizeof(*consts), compareConsts);
  size_t kept = 1;
  for (size_t i = 1; i < n; ++i) {
    if (Int128_ucmp(consts[i].value, consts[kept - 1].value))
      consts[kept++] = consts[i];
  }
  *count = kept;
  return consts;
}

/// \param e The constant of a `case`.
/// \param type An enumeration type.
/// \return whether it is the name of an object of that type that is `const` and there for the whole
///   program: a value that Clang takes for one of the enumeration.
static bool isNamedValue(const Expr *e, QualType type) {
  e = Sema_ignoreParenImpCasts(e);
  if (e->kind != EXPR_DECL_REF)
    return false;
  const Decl *d = e->u.declRef.decl;
  return d->kind == DECL_VAR && d->duration != STORAGE_AUTOMATIC &&
      (QualType_quals(d->type) & QUAL_CONST) && QualType_isSameUnqualified(d->type, type);
}

/// Warn of the constants of the `case`s that are no value of the enumeration, by value.
///
/// \param s The state.
/// \param cond What the `switch` selects by, not promoted.
/// \param tag The declaration that defines the enumeration.
/// \param consts Its constants, sorted.
/// \param constCount Their number.
/// \param cases The `case`s, sorted.
/// \param caseCount Their number.
static void warnNotInEnum(
    Sema *s,
    const Expr *cond,
    const Decl *tag,
    const SortedConst *consts,
    size_t constCount,
    const SortedCase *cases,
    size_t caseCount) {
  if (tag->first->u.tag.isOpenEnum)
    return;
  bool isFlag = Sema_isFlagEnum(tag);
  Int128 others = Int128_fromU64(0);
  if (isFlag && caseCount) {
    unsigned width = Sema_integerWidth(s, cases->label->u.caseLabel.value->type);
    others = Int128_truncate(Int128_not(Sema_flagEnumBits(s, tag)), width, false);
  }
  size_t at = 0;
  for (size_t i = 0; i < caseCount; ++i) {
    Int128 value = cases[i].value;
    if (isFlag) {
      if (Int128_isZero(Int128_and(value, others)))
        continue;
    } else {
      while (at < constCount && compareValues(consts[at].value, value, cases[i].isUnsigned) < 0)
        ++at;
      if (at < constCount && !Int128_ucmp(consts[at].value, value))
        continue;
    }
    const Expr *e = beforeConversion(cases[i].label->u.caseLabel.value);
    if (!isNamedValue(e, cond->type))
      Sema_warning(
          s,
          e->range.start,
          WARN_SWITCH,
          "case value not in enumerated type %T",
          QualType_unqualified(cond->type));
  }
}

/// Warn of the constants of an enumeration that a `switch` without a `default` leaves out.
///
/// \param s The state.
/// \param loc What it selects by.
/// \param first The first three of them, or as many as there are.
/// \param count Their number, not 0.
static void warnLeftOut(Sema *s, SMLoc loc, const Decl *const first[3], size_t count) {
  const char *names[3];
  for (size_t i = 0; i < 3; ++i)
    names[i] = i < count ? Decl_name(first[i]) : NULL;
  if (count == 1) {
    SourceMgr_reportWarning(
        s->sm, loc, WARN_SWITCH, "enumeration value '%s' not handled in switch", names[0]);
  } else if (count == 2) {
    SourceMgr_reportWarning(
        s->sm,
        loc,
        WARN_SWITCH,
        "enumeration values '%s' and '%s' not handled in switch",
        names[0],
        names[1]);
  } else if (count == 3) {
    SourceMgr_reportWarning(
        s->sm,
        loc,
        WARN_SWITCH,
        "enumeration values '%s', '%s', and '%s' not handled in switch",
        names[0],
        names[1],
        names[2]);
  } else {
    SourceMgr_reportWarning(
        s->sm,
        loc,
        WARN_SWITCH,
        "%zu enumeration values not handled in switch: '%s', '%s', '%s'...",
        count,
        names[0],
        names[1],
        names[2]);
  }
}

/// Compare the `case`s of a `switch` over an enumeration with its constants, and warn of what is on
/// one side alone.
///
/// \param s The state.
/// \param stmt The `switch`; what it selects by is no constant, or it has a `default`.
/// \param cases Its `case`s, sorted.
/// \param caseCount Their number.
/// \return whether each constant that needs a `case` has one; false for no enumeration, or one
///   without constants or with one whose value is not known.
static bool checkEnum(Sema *s, const Stmt *stmt, const SortedCase *cases, size_t caseCount) {
  const Expr *promoted = stmt->u.switchOn.cond;
  const Expr *cond = beforeConversion(promoted);
  if (QualType_kind(cond->type) != TY_ENUM || !QualType_isComplete(cond->type))
    return false;
  const Decl *tag = TagType_decl(cond->type);
  tag = tag ? tag->u.tag.definition : NULL;
  if (!tag || !tag->u.tag.childCount || tag->first->u.tag.hasUnknownConst)
    return false;
  size_t constCount;
  SortedConst *consts = sortConsts(s, tag, promoted->type, &constCount);
  warnNotInEnum(s, cond, tag, consts, constCount, cases, caseCount);
  const Decl *leftOut[3];
  size_t count = 0, at = 0;
  bool isKnown = true;
  // As in Clang the first of the constants of one value says whether that one needs a `case`.
  for (size_t i = 0; i < constCount; ++i) {
    const Decl *c = consts[i].decl;
    if (c->u.enumConst.mayBeMissing)
      continue;
    while (at < caseCount &&
           compareValues(cases[at].value, consts[i].value, cases[at].isUnsigned) < 0)
      ++at;
    if (at < caseCount && !Int128_ucmp(cases[at].value, consts[i].value))
      continue;
    if (c->u.enumConst.hasUnknownAvailability) {
      isKnown = false;
      continue;
    }
    if (count < 3)
      leftOut[count] = c;
    ++count;
  }
  free(consts);
  // One that may not need a `case` would change the list.
  if (count && isKnown && !stmt->u.switchOn.defaultLabel)
    warnLeftOut(s, Sema_exprLoc(promoted), leftOut, count);
  return !count;
}

// ---------------------------------------------------------------------------------------------
// The whole `switch`

/// Compare the `case`s of a `switch`, whose values are known, with what it selects by, and warn of
/// a constant or an enumeration they do not go with.
///
/// \param s The state.
/// \param stmt The `switch`, no value there twice, no `case` lost.
/// \param cases Its `case`s, sorted.
/// \param count Their number.
/// \return Stmt::u.switchOn.coversEnum.
static bool checkSelection(Sema *s, const Stmt *stmt, const SortedCase *cases, size_t count) {
  const Expr *cond = stmt->u.switchOn.cond;
  ConstValue v;
  if (stmt->u.switchOn.defaultLabel)
    return checkEnum(s, stmt, cases, count);
  if (!Sema_foldForWarning(s, cond, FOLD_SIDE_EFFECTS, &v)) {
    // If it may be a constant, any `case` may have its value, or none.
    return !Sema_hasUnknownValue(s, cond, FOLD_SIDE_EFFECTS) && checkEnum(s, stmt, cases, count);
  }
  for (size_t i = 0; i < count; ++i) {
    if (!Int128_ucmp(cases[i].value, ConstValue_int(&v)))
      return false;
  }
  StringBuffer value;
  StringBuffer_init(&value);
  ConstValue_format(s->types, &v, &value);
  SourceMgr_reportWarning(
      s->sm,
      Sema_exprLoc(cond),
      WARN_NO_MATCHING_CASE,
      "no case matching constant switch condition '%s'",
      value.data);
  StringBuffer_done(&value);
  return false;
}

bool Sema_finishSwitch(Sema *s, Stmt *stmt) {
  s->function->hasJump = true;
  const Expr *cond = stmt->u.switchOn.cond;
  if (Expr_isUnchecked(cond) || Expr_hasFlag(cond, EXPR_FLAG_VALUE_UNKNOWN))
    return true;
  size_t count = 0;
  for (const Stmt *l = stmt->u.switchOn.firstLabel; l; l = l->u.caseLabel.next)
    ++count;
  const Stmt **labels = count ? xmallocArray(count, sizeof(*labels)) : NULL;
  count = 0;
  for (const Stmt *l = stmt->u.switchOn.firstLabel; l; l = l->u.caseLabel.next)
    labels[count++] = l;
  bool ok = true;
  if (checkLabels(s, stmt, labels, count, &ok)) {
    SortedCase *cases = count ? xmallocArray(count, sizeof(*cases)) : NULL;
    bool isUnsigned = !TypeTable_isSignedInteger(s->types, cond->type);
    size_t n = 0;
    for (size_t i = 0; i < count; ++i) {
      if (labels[i]->kind == STMT_CASE) {
        Int128 value = ConstValue_int(labels[i]->u.caseLabel.constant);
        SourceOrder place = SourceMgr_getOrder(s->sm, labels[i]->range.start);
        cases[n++] = (SortedCase){value, isUnsigned, place, labels[i]};
      }
    }
    if (n)
      qsort(cases, n, sizeof(*cases), compareCases);
    for (size_t i = 1; i < n; ++i) {
      if (!Int128_ucmp(cases[i].value, cases[i - 1].value)) {
        reportDuplicate(s, cases[i].label, cases[i - 1].label);
        ok = false;
      }
    }
    if (ok && !stmt->u.switchOn.lacksCase)
      stmt->u.switchOn.coversEnum = checkSelection(s, stmt, cases, n);
    free(cases);
  }
  free((void *)labels);
  return ok;
}
