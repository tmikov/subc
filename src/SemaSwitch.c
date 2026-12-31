/// \file SemaSwitch.c
/// The `switch` statement and its labels (C11 6.8.1, 6.8.4.2), as Clang 18 checks them: what it
/// selects by, the constants of the `case`s converted to that type, and once the body is parsed the
/// labels that are there twice.

#include "SemaExpr.h"
#include "SemaExprInternal.h"
#include "SemaStmt.h"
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
  if (!value->expr)
    return NULL;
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

/// Compare two cases by their values, then by their places as Clang orders them, for qsort().
static int compareCases(const void *a, const void *b) {
  const SortedCase *x = a;
  const SortedCase *y = b;
  int order = x->isUnsigned ? Int128_ucmp(x->value, y->value) : Int128_scmp(x->value, y->value);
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

/// Report each `default` but the last one, from the last one back to the first `case` whose value
/// is not known.
///
/// \param s The state.
/// \param labels The labels.
/// \param count Their number.
/// \param ok Set to false after an error.
/// \return whether the value of each `case` is known.
static bool checkDefaults(Sema *s, const Stmt *const *labels, size_t count, bool *ok) {
  const Stmt *later = NULL;
  for (size_t i = count; i-- > 0;) {
    const Stmt *label = labels[i];
    if (label->kind == STMT_CASE) {
      if (!label->u.caseLabel.constant)
        return false;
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

/// The value of a `case` or of an enumeration constant.
typedef struct SwitchValue {
  /// The value, of the type the `switch` selects by.
  Int128 value;
  /// 0 for a `case`; for a constant, its place among those of its enumeration, from 1.
  size_t place;
  /// Of a constant, Decl::u.enumConst.mayBeMissing.
  bool mayBeMissing;
} SwitchValue;

/// Compare two values, then their places, for qsort().
static int compareSwitchValues(const void *a, const void *b) {
  const SwitchValue *x = a;
  const SwitchValue *y = b;
  int order = Int128_ucmp(x->value, y->value);
  return order ? order : (x->place > y->place) - (x->place < y->place);
}

/// Find whether a `switch` over an enumeration has a `case` for each of its constants (see
/// Stmt::u.switchOn.coversEnum).
///
/// \param s The state.
/// \param stmt The `switch`.
/// \param cases Its `case`s.
/// \param count Their number.
/// \return whether it has.
static bool coversEnum(Sema *s, const Stmt *stmt, const SortedCase *cases, size_t count) {
  // The type before the promotion.
  const Expr *e = stmt->u.switchOn.cond;
  while (e->kind == EXPR_IMPLICIT_CAST && e->u.cast.castKind == CAST_INTEGRAL)
    e = e->u.cast.operand;
  if (QualType_kind(e->type) != TY_ENUM || !QualType_isComplete(e->type))
    return false;
  const Decl *tag = TagType_decl(e->type);
  tag = tag ? tag->u.tag.definition : NULL;
  if (!tag || !tag->u.tag.childCount)
    return false;
  ConstValue constant;
  if (!stmt->u.switchOn.defaultLabel &&
      Sema_foldForWarning(s, stmt->u.switchOn.cond, FOLD_SIDE_EFFECTS, &constant))
    return false;
  // As in Clang that of the promoted type: `case 256` of a packed enumeration is not its 0.
  unsigned width = TypeTable_intWidth(s->types, QualType_kind(stmt->u.switchOn.cond->type));
  SwitchValue *values = xmallocArray(count + tag->u.tag.childCount, sizeof(*values));
  size_t n = 0;
  for (size_t i = 0; i < count; ++i)
    values[n++] = (SwitchValue){Int128_truncate(cases[i].value, width, false), 0, false};
  for (size_t i = 0; i < tag->u.tag.childCount; ++i) {
    const Decl *c = tag->u.tag.children[i];
    Int128 value = Int128_truncate(c->u.enumConst.value, width, false);
    values[n++] = (SwitchValue){value, i + 1, c->u.enumConst.mayBeMissing};
  }
  qsort(values, n, sizeof(*values), compareSwitchValues);
  // The first of the entries with one value decides: a `case`, or as in Clang the first constant.
  bool covers = true;
  for (size_t i = 0; i < n && covers; ++i) {
    if (!i || Int128_ucmp(values[i].value, values[i - 1].value))
      covers = !values[i].place || values[i].mayBeMissing;
  }
  free(values);
  return covers;
}

bool Sema_finishSwitch(Sema *s, Stmt *stmt) {
  s->function->hasJump = true;
  const Expr *cond = stmt->u.switchOn.cond;
  if (Expr_isUnchecked(cond) || Expr_hasFlag(cond, EXPR_FLAG_VALUE_UNKNOWN))
    return true;
  size_t count = 0;
  for (const Stmt *l = stmt->u.switchOn.firstLabel; l; l = l->u.caseLabel.next)
    ++count;
  if (!count)
    return true;
  const Stmt **labels = xmallocArray(count, sizeof(*labels));
  count = 0;
  for (const Stmt *l = stmt->u.switchOn.firstLabel; l; l = l->u.caseLabel.next)
    labels[count++] = l;
  bool ok = true;
  if (checkDefaults(s, labels, count, &ok)) {
    SortedCase *cases = xmallocArray(count, sizeof(*cases));
    bool isUnsigned = !TypeTable_isSignedInteger(s->types, cond->type);
    size_t n = 0;
    for (size_t i = 0; i < count; ++i) {
      if (labels[i]->kind == STMT_CASE) {
        Int128 value = ConstValue_int(labels[i]->u.caseLabel.constant);
        SourceOrder place = SourceMgr_getOrder(s->sm, labels[i]->range.start);
        cases[n++] = (SortedCase){value, isUnsigned, place, labels[i]};
      }
    }
    qsort(cases, n, sizeof(*cases), compareCases);
    for (size_t i = 1; i < n; ++i) {
      if (!Int128_ucmp(cases[i].value, cases[i - 1].value)) {
        reportDuplicate(s, cases[i].label, cases[i - 1].label);
        ok = false;
      }
    }
    stmt->u.switchOn.coversEnum = ok && coversEnum(s, stmt, cases, n);
    free(cases);
  }
  free((void *)labels);
  return ok;
}
