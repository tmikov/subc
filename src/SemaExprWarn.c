/// \file SemaExprWarn.c
/// Clang's warnings on by default about the operators of expressions: precedence, `!` on the
/// left of a comparison, a constant operand of `&&` and `||`, `2 ^ N`, the condition of `?:`,
/// unused left operands of commas, and a signed `<<` of constants that loses bits; some of them
/// fold an operand (Sema_foldConstant()).

#include "SemaExprInternal.h"

#include "Init.h"
#include "StringBuffer.h"
#include "UintptrVoidTable.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// Report a warning with notes at the same location, all dropped together.
///
/// \param s The state.
/// \param id The warning.
/// \param loc Where.
/// \param message The warning's text.
/// \param note1 The first note's text, or NULL.
/// \param note2 The second note's text, or NULL.
static void warnWithNotes(
    Sema *s,
    WarningID id,
    SMLoc loc,
    const char *message,
    const char *note1,
    const char *note2) {
  DiagnosticInfo notes[2] = {
      {.kind = DIAG_KIND_NOTE, .message = note1, .primaryLoc = loc},
      {.kind = DIAG_KIND_NOTE, .message = note2, .primaryLoc = loc}};
  DiagnosticInfo info = {
      .kind = DIAG_KIND_WARNING, .warningId = id, .message = message, .primaryLoc = loc};
  if (note1)
    DiagnosticInfo_addNote(&info, &notes[0]);
  if (note2)
    DiagnosticInfo_addNote(&info, &notes[1]);
  SourceMgr_reportDiagnostic(s->sm, &info);
}

/// \param s The state.
/// \param loc A location.
/// \return whether \p loc is in a macro expansion (Clang's SourceLocation::isMacroID()).
static bool inMacro(Sema *s, SMLoc loc) {
  SourceExpansionInfo info;
  return SourceMgr_getExpansionInfo(s->sm, loc, &info);
}

/// \param s The state.
/// \param loc A location.
/// \return whether \p loc comes from the replacement list of a macro, not from one of its
///   arguments (Clang's isMacroBodyExpansion()).
static bool inMacroBody(Sema *s, SMLoc loc) {
  SourceExpansionInfo info;
  return SourceMgr_getExpansionInfo(s->sm, loc, &info) && !info.isArgument;
}

/// \param e An expression.
/// \return \p e with its parentheses and implicit conversions looked through.
static const Expr *ignoreParenImpCasts(const Expr *e) {
  for (;;) {
    if (e->kind == EXPR_PAREN)
      e = e->u.paren.sub;
    else if (e->kind == EXPR_IMPLICIT_CAST)
      e = e->u.cast.operand;
    else
      return e;
  }
}

/// \param e An expression.
/// \param op A binary operator.
/// \return whether \p e, as written (no parentheses looked through), is the binary operator
///   \p op.
static bool isBinary(const Expr *e, ExprOp op) {
  return e->kind == EXPR_BINARY && e->u.binary.op == op;
}

void Sema_warnPrecedence(Sema *s, ExprOp op, SMLoc opLoc, const Expr *lhs, const Expr *rhs) {
  StringBuffer msg, note1, note2;
  StringBuffer_init(&msg);
  StringBuffer_init(&note1);
  StringBuffer_init(&note2);
  if (op == EXPR_OP_AND || op == EXPR_OP_XOR || op == EXPR_OP_OR) {
    bool leftComp = lhs->kind == EXPR_BINARY && ExprOp_isComparison(lhs->u.binary.op);
    bool rightComp = rhs->kind == EXPR_BINARY && ExprOp_isComparison(rhs->u.binary.op);
    // Bitwise operators are sometimes used as eager logical ones: no warning then.
    bool bitwise = isBinary(lhs, EXPR_OP_AND) || isBinary(lhs, EXPR_OP_XOR) ||
        isBinary(lhs, EXPR_OP_OR) || isBinary(rhs, EXPR_OP_AND) || isBinary(rhs, EXPR_OP_XOR) ||
        isBinary(rhs, EXPR_OP_OR);
    if (leftComp != rightComp && !bitwise) {
      const char *bop = ExprOp_spelling(op);
      const char *cop = ExprOp_spelling(leftComp ? lhs->u.binary.op : rhs->u.binary.op);
      StringBuffer_appendSprintf(
          &msg, "%s has lower precedence than %s; %s will be evaluated first", bop, cop, cop);
      StringBuffer_appendSprintf(
          &note1, "place parentheses around the '%s' expression to silence this warning", cop);
      StringBuffer_appendSprintf(
          &note2, "place parentheses around the %s expression to evaluate it first", bop);
      warnWithNotes(s, WARN_PARENTHESES, opLoc, msg.data, note1.data, note2.data);
    }
  }
  bool shift = (op == EXPR_OP_SHL && QualType_isIntegerType(lhs->type)) || op == EXPR_OP_SHR;
  for (int side = 0; shift && side < 2; ++side) {
    const Expr *operand = side == 0 ? lhs : rhs;
    if (!isBinary(operand, EXPR_OP_ADD) && !isBinary(operand, EXPR_OP_SUB))
      continue;
    const char *aop = ExprOp_spelling(operand->u.binary.op);
    StringBuffer_clear(&msg);
    StringBuffer_clear(&note1);
    StringBuffer_appendSprintf(
        &msg,
        "operator '%s' has lower precedence than '%s'; '%s' will be evaluated first",
        ExprOp_spelling(op),
        aop,
        aop);
    StringBuffer_appendSprintf(
        &note1, "place parentheses around the '%s' expression to silence this warning", aop);
    warnWithNotes(s, WARN_SHIFT_OP_PARENTHESES, operand->loc, msg.data, note1.data, NULL);
  }
  StringBuffer_done(&msg);
  StringBuffer_done(&note1);
  StringBuffer_done(&note2);
}

void Sema_warnLogicalNot(Sema *s, ExprOp op, const Expr *lhs, const Expr *rhs) {
  const Expr *ln = lhs;
  while (ln->kind == EXPR_IMPLICIT_CAST)
    ln = ln->u.cast.operand;
  if (ln->kind != EXPR_UNARY || ln->u.unary.op != EXPR_OP_LNOT)
    return;
  if (Expr_hasFlag(rhs, EXPR_FLAG_BOOLEAN))
    return;
  const Expr *sub = ln->u.unary.operand;
  while (sub->kind == EXPR_IMPLICIT_CAST)
    sub = sub->u.cast.operand;
  if (Expr_hasFlag(sub, EXPR_FLAG_BOOLEAN))
    return;
  const char *what = op == EXPR_OP_AND ? "bitwise operator" : "comparison";
  StringBuffer msg, note;
  StringBuffer_init(&msg);
  StringBuffer_init(&note);
  StringBuffer_appendSprintf(
      &msg, "logical not is only applied to the left hand side of this %s", what);
  StringBuffer_appendSprintf(&note, "add parentheses after the '!' to evaluate the %s first", what);
  warnWithNotes(
      s,
      WARN_LOGICAL_NOT_PARENTHESES,
      ln->loc,
      msg.data,
      note.data,
      "add parentheses around left hand side expression to silence this warning");
  StringBuffer_done(&msg);
  StringBuffer_done(&note);
}

void Sema_warnConstantLogicalOperand(
    Sema *s,
    ExprOp op,
    SMLoc opLoc,
    const Expr *lhs,
    const Expr *rhs) {
  for (int side = 0; side < 2; ++side) {
    const Expr *e = side == 0 ? lhs : rhs;
    if (e->kind != EXPR_ENUM_CONST)
      continue;
    Int128 v = e->u.enumConst.value;
    if (!Int128_isZero(v) && Int128_scmp(v, Int128_fromS64(1)) != 0)
      return;
  }
  if (!QualType_isIntegerType(lhs->type) || QualType_kind(lhs->type) == TY_BOOL ||
      !QualType_isIntegerType(rhs->type) || inMacro(s, opLoc))
    return;
  ConstValue v;
  if (!Sema_foldConstant(s, rhs, &v))
    return;
  Int128 value = ConstValue_int(&v);
  if (Int128_isZero(value) || Int128_scmp(value, Int128_fromS64(1)) == 0)
    return;
  bool land = op == EXPR_OP_LAND;
  warnWithNotes(
      s,
      WARN_CONSTANT_LOGICAL_OPERAND,
      opLoc,
      land ? "use of logical '&&' with constant operand"
           : "use of logical '||' with constant operand",
      land ? "use '&' for a bitwise operation" : "use '|' for a bitwise operation",
      land ? "remove constant to silence this warning" : NULL);
}

/// Append the source text that \p range came from as Clang shows it in a message: the text the
/// user wrote, a macro invocation whole (`TWO`, `X(2)`) for a range that comes out of one.
///
/// \param s The state.
/// \param range The range of one or more tokens, in one file once resolved.
/// \param out Receives the text.
/// \return false if the text could not be found (the ends are in different buffers).
static bool appendWrittenText(Sema *s, SMRange range, StringBuffer *out) {
  SMLoc begin = SourceMgr_getExpansionLoc(s->sm, range.start);
  SMLoc end = range.end;
  if (inMacro(s, range.start) || inMacro(s, range.end - 1)) {
    // The end of the last token's macro invocation: the start of its `)` or of its name.
    end = SourceMgr_getExpansionEndLoc(s->sm, range.end - 1);
    if (*end == ')') {
      ++end;
    } else {
      while ((*end >= 'a' && *end <= 'z') || (*end >= 'A' && *end <= 'Z') ||
             (*end >= '0' && *end <= '9') || *end == '_')
        ++end;
    }
  }
  SourceBuffer *b1 = NULL, *b2 = NULL;
  SourceMgr_getExpansionLocAndBuffer(s->sm, begin, &b1);
  SourceMgr_getExpansionLocAndBuffer(s->sm, end, &b2);
  if (!b1 || b1 != b2 || end < begin)
    return false;
  StringBuffer_appendSprintf(out, "%.*s", (int)(end - begin), begin);
  return true;
}

void Sema_warnXorAsPow(Sema *s, SMLoc opLoc, const Expr *lhs, const Expr *rhs) {
  if (inMacro(s, opLoc) || (inMacro(s, lhs->loc) && inMacro(s, rhs->loc)))
    return;
  if (lhs->kind != EXPR_INT_LITERAL)
    return;
  const Expr *lit = rhs;
  const char *sign = "";
  if (rhs->kind == EXPR_UNARY &&
      (rhs->u.unary.op == EXPR_OP_MINUS || rhs->u.unary.op == EXPR_OP_PLUS)) {
    lit = rhs->u.unary.operand;
    sign = rhs->u.unary.op == EXPR_OP_MINUS ? "-" : "+";
  }
  if (lit->kind != EXPR_INT_LITERAL)
    return;
  uint64_t base = lhs->u.intLiteral.value.lo;
  unsigned width = TypeTable_intWidth(s->types, QualType_kind(lhs->type));
  if ((base != 2 && base != 10) || width != TypeTable_intWidth(s->types, QualType_kind(lit->type)))
    return;
  StringBuffer expr, lhsText, rhsText, msg, note;
  StringBuffer_init(&expr);
  StringBuffer_init(&lhsText);
  StringBuffer_init(&rhsText);
  StringBuffer_init(&msg);
  StringBuffer_init(&note);
  SMRange exprRange = {lhs->range.start, lit->range.end};
  StringBuffer_append(&rhsText, sign);
  bool ok = appendWrittenText(s, exprRange, &expr) && appendWrittenText(s, lhs->range, &lhsText) &&
      appendWrittenText(s, lit->range, &rhsText);
  // Not for literals in another radix.
  const char *l = lhsText.data, *r = rhsText.data;
  if (ok && (l[0] == '0' && lhsText.length > 1))
    ok = false;
  if (ok && (r[0] == '0' && rhsText.length > 1))
    ok = false;
  Int128 n = lit->u.intLiteral.value;
  if (*sign == '-')
    n = Int128_neg(n);
  n = Int128_truncate(n, width, true);
  int64_t count = (int64_t)n.lo;
  // The value of the `^`, signed in the literals' width.
  char value[INT128_DECIMAL_SIZE];
  Int128_toDecimal(Int128_truncate(Int128_xor(Int128_fromU64(base), n), width, true), true, value);
  if (ok && base == 2 && count >= 0) {
    if ((uint64_t)count < width - 1) {
      StringBuffer_appendSprintf(
          &msg,
          "result of '%s' is %s; did you mean '1 << %s' (%llu)?",
          expr.data,
          value,
          r,
          (unsigned long long)(UINT64_C(1) << count));
    } else if (count < 64) {
      StringBuffer_appendSprintf(
          &msg, "result of '%s' is %s; did you mean '1LL << %s'?", expr.data, value, r);
    } else if (count == 64) {
      StringBuffer_appendSprintf(
          &msg, "result of '%s' is %s; did you mean exponentiation?", expr.data, value);
    }
    StringBuffer_appendSprintf(
        &note, "replace expression with '0x2 ^ %s' to silence this warning", r);
  } else if (ok && base == 10) {
    StringBuffer_appendSprintf(
        &msg, "result of '%s' is %s; did you mean '1e%lld'?", expr.data, value, (long long)count);
    StringBuffer_appendSprintf(
        &note, "replace expression with '0xA ^ %s' to silence this warning", r);
  }
  if (msg.length)
    warnWithNotes(s, WARN_XOR_USED_AS_POW, opLoc, msg.data, note.data, NULL);
  StringBuffer_done(&expr);
  StringBuffer_done(&lhsText);
  StringBuffer_done(&rhsText);
  StringBuffer_done(&msg);
  StringBuffer_done(&note);
}

void Sema_warnCondition(Sema *s, const Expr *cond) {
  if (Expr_hasFlag(cond, EXPR_FLAG_VALUE_UNKNOWN))
    return;
  const Expr *e = ignoreParenImpCasts(cond);
  // A floating literal, or its negation, that is not 0 or 1 changes value as a boolean.
  const Expr *lit = e;
  bool negative = false;
  if (e->kind == EXPR_UNARY && e->u.unary.op == EXPR_OP_MINUS &&
      e->u.unary.operand->kind == EXPR_FLOAT_LITERAL) {
    lit = e->u.unary.operand;
    negative = true;
  }
  if (lit->kind == EXPR_FLOAT_LITERAL && ConstValue_isKnown(lit->u.floatLiteral.value)) {
    ConstFloat f = *ConstValue_float(lit->u.floatLiteral.value);
    if (negative)
      ConstFloat_neg(&f, &f);
    ConstValue one;
    ConstValue_initInt(&one, s->types, TypeTable_builtin(s->types, TY_INT), Int128_fromS64(1));
    ConstDetail detail;
    ConstValue oneF;
    ConstValue_convert(s->types, &one, lit->type, &oneF, &detail);
    if (ConstFloat_isZero(&f) ||
        ConstFloat_compare(&f, ConstValue_float(&oneF)) == CONST_FLOAT_EQUAL)
      return;
    unsigned precision = ConstFloat_precision(ConstValue_floatFormat(s->types, lit->type));
    StringBuffer type, value;
    StringBuffer_init(&type);
    StringBuffer_init(&value);
    QualType_print(e->type, &type);
    ConstFloat_format(&f, (precision * 59 + 195) / 196, &value);
    SourceMgr_reportWarning(
        s->sm,
        e->loc,
        WARN_LITERAL_CONVERSION,
        "implicit conversion from '%s' to '_Bool' changes value from %s to true",
        type.data,
        value.data);
    StringBuffer_done(&type);
    StringBuffer_done(&value);
    return;
  }
  if (e->kind == EXPR_BINARY && e->u.binary.op == EXPR_OP_SHL) {
    const Expr *l = ignoreParenImpCasts(e->u.binary.lhs);
    const Expr *r = ignoreParenImpCasts(e->u.binary.rhs);
    if (l->kind != EXPR_INT_LITERAL)
      return;
    if (Int128_isZero(l->u.intLiteral.value)) {
      SourceMgr_reportWarning(
          s->sm,
          e->loc,
          WARN_TAUTOLOGICAL_CONSTANT_COMPARE,
          "converting the result of '<<' to a boolean always evaluates to false");
      return;
    }
    ConstValue v;
    if (r->kind == EXPR_INT_LITERAL && !Int128_isNegative(r->u.intLiteral.value) &&
        Sema_foldConstant(s, e, &v)) {
      SourceMgr_reportWarning(
          s->sm,
          e->loc,
          WARN_TAUTOLOGICAL_CONSTANT_COMPARE,
          "converting the result of '<<' to a boolean always evaluates to %s",
          Int128_isZero(ConstValue_int(&v)) ? "false" : "true");
    }
    return;
  }
  if (e->kind != EXPR_CONDITIONAL || !e->u.conditional.lhs)
    return;
  const Expr *t = ignoreParenImpCasts(e->u.conditional.lhs);
  const Expr *f = ignoreParenImpCasts(e->u.conditional.rhs);
  if (t->kind != EXPR_INT_LITERAL || f->kind != EXPR_INT_LITERAL)
    return;
  Int128 tv = t->u.intLiteral.value, fv = f->u.intLiteral.value;
  Int128 one = Int128_fromS64(1);
  if ((Int128_isZero(tv) || Int128_scmp(tv, one) == 0) &&
      (Int128_isZero(fv) || Int128_scmp(fv, one) == 0))
    return;
  if (!Int128_isZero(tv) && !Int128_isZero(fv)) {
    SourceMgr_reportWarning(
        s->sm,
        e->range.start,
        WARN_TAUTOLOGICAL_CONSTANT_COMPARE,
        "converting the result of '?:' with integer constants to a boolean always evaluates to "
        "'true'");
  }
}

void Sema_warnUnusedLeft(Sema *s, const Expr *lhs) {
  if ((s->context.kind == EVAL_UNEVALUATED && !Sema_mayRun(s)) ||
      Expr_hasFlag(lhs, EXPR_FLAG_UNUSED_QUIET))
    return;
  if (lhs->kind == EXPR_BINARY && ExprOp_isComparison(lhs->u.binary.op) &&
      !inMacroBody(s, lhs->loc)) {
    ExprOp op = lhs->u.binary.op;
    Sema_warnWhenRun(
        s,
        NULL,
        lhs->loc,
        WARN_UNUSED_COMPARISON,
        "%s comparison result unused",
        op == EXPR_OP_EQ       ? "equality"
            : op == EXPR_OP_NE ? "inequality"
                               : "relational");
    return;
  }
  if (inMacroBody(s, ignoreParenImpCasts(lhs)->loc))
    return;
  const Expr *e = lhs;
  for (;;) {
    if (e->kind == EXPR_PAREN)
      e = e->u.paren.sub;
    else if (e->kind == EXPR_IMPLICIT_CAST)
      e = e->u.cast.operand;
    else if (e->kind == EXPR_UNARY && e->u.unary.op == EXPR_OP_EXTENSION)
      e = e->u.unary.operand;
    else if (e->kind == EXPR_BINARY && e->u.binary.op == EXPR_OP_COMMA)
      e = e->u.binary.rhs;
    else if (e->kind == EXPR_CONDITIONAL)
      e = e->u.conditional.rhs;
    else if (Sema_selectedExpr(e))
      e = Sema_selectedExpr(e);
    else
      break;
  }
  // Clang points at the `]` of a subscript.
  SMLoc loc = e->kind == EXPR_SUBSCRIPT ? e->u.subscript.rbracketLoc : e->loc;
  // An lvalue left as it is, `volatile` and not an array: a `volatile void` one, as `*p`.
  if (e->category == VALUE_LVALUE && (QualType_quals(e->type) & QUAL_VOLATILE) &&
      QualType_kind(e->type) != TY_ARRAY) {
    Sema_warnWhenRun(
        s,
        NULL,
        loc,
        WARN_UNUSED_VOLATILE_LVALUE,
        "expression result unused; assign into a variable to force a volatile load");
    return;
  }
  // Also in a constant expression, as in Clang.
  Sema_warnWhenRun(s, lhs, loc, WARN_UNUSED_VALUE, "left operand of comma operator has no effect");
}

void Sema_warnShiftOverflow(Sema *s, SMLoc opLoc, const Expr *lhs, const Expr *rhs) {
  ConstValue left, right, result;
  ConstDetail detail;
  if (!Sema_foldConstant(s, rhs, &right) || !Sema_foldConstant(s, lhs, &left))
    return;
  // The operation's own problem says whether bits beyond the sign bit are lost: only for a
  // count in range and a signed left operand that is not negative.
  if (ConstValue_binary(s->types, CONST_OP_SHL, &left, &right, &result, &detail) !=
      CONST_PROBLEM_SHIFT_DISCARDS_BITS)
    return;
  StringBuffer msg;
  StringBuffer_init(&msg);
  ConstProblem_formatShiftOverflowWarning(&detail, &msg);
  SourceMgr_reportWarning(s->sm, opLoc, WARN_SHIFT_OVERFLOW, "%s", msg.data);
  StringBuffer_done(&msg);
}

// ---------------------------------------------------------------------------------------------
// Side effects in unevaluated operands

/// The most nodes the search for side effects keeps waiting on its stack at once before it uses
/// the heap.
#define SIDE_EFFECT_STACK 64

/// What the search for side effects still has to look at.
typedef struct SideEffectItem {
  /// An expression; NULL for a node of an initializer.
  const Expr *e;
  /// The node of the initializer of a compound literal.
  const Init *init;
} SideEffectItem;

/// The state of the search for side effects.
typedef struct SideEffectSearch {
  /// What is left: \c local until it is full, then in the heap.
  SideEffectItem *stack;
  /// The number of items of \c stack, and its room.
  size_t count, capacity;
  /// Whether \c seen is initialized.
  bool anyShared;
  /// The nodes held by several places (Init_isShared()) seen, as keys.
  UintptrVoidTable seen;
  /// The room for a few items.
  SideEffectItem local[SIDE_EFFECT_STACK];
} SideEffectSearch;

/// \param st The search.
/// \param e An expression to look at, or NULL.
/// \param init A node to look at, or NULL. One held by several places is looked at once.
static void pushSideEffect(SideEffectSearch *st, const Expr *e, const Init *init) {
  if (!e && !init)
    return;
  if (init && Init_isShared(init)) {
    if (!st->anyShared)
      UintptrVoidTable_initWithCapacity(&st->seen, 8);
    st->anyShared = true;
    if (UintptrVoidTable_find(&st->seen, (uintptr_t)init))
      return;
    UintptrVoidTable_set(&st->seen, (uintptr_t)init, NULL);
  }
  if (st->count == st->capacity) {
    size_t capacity = st->capacity * 2;
    SideEffectItem *heap = xmalloc(capacity * sizeof(*heap));
    memcpy(heap, st->stack, st->count * sizeof(*heap));
    if (st->stack != st->local)
      free(st->stack);
    st->stack = heap;
    st->capacity = capacity;
  }
  st->stack[st->count++] = (SideEffectItem){e, init};
}

/// Look at the parts of a node of the initializer of a compound literal.
///
/// \param s The state.
/// \param st The search.
/// \param init The node.
static void pushInitSideEffects(Sema *s, SideEffectSearch *st, const Init *init) {
  switch (init->kind) {
  case INIT_EXPR:
    pushSideEffect(st, init->u.expr, NULL);
    break;
  case INIT_STRING:
    break;
  case INIT_ATOMIC:
    pushSideEffect(st, NULL, init->u.atomic.value);
    break;
  case INIT_UPDATE:
    if (!init->u.update.elided)
      pushSideEffect(st, NULL, init->u.update.base);
    pushSideEffect(st, NULL, init->u.update.updater);
    break;
  case INIT_LIST:
    if (inMacro(s, init->range.start))
      break;
    pushSideEffect(st, NULL, init->u.list.overridden);
    for (uint64_t i = 0; i < Init_entryCount(init); ++i)
      pushSideEffect(st, NULL, Init_entry(init, i, NULL, NULL));
    break;
  }
}

/// \param s The state.
/// \param e An expression.
/// \return whether it has side effects as Clang's HasSideEffects() decides it without the
///   possible ones: an assignment, `++`, `--`, `__builtin_va_arg` or an operation of
///   `__c11_atomic_*` or `__atomic_*` on an object reached through any operand (other calls are
///   not side effects), the selected association of `_Generic` and the chosen operand of
///   `__builtin_choose_expr` alone, not the operands of `sizeof` and `_Alignof`, nor the
///   initializer of a compound literal outside of a function (a constant expression for Clang); a
///   node from a macro expansion has none.
static bool hasSideEffects(Sema *s, const Expr *e) {
  SideEffectSearch st;
  st.stack = st.local;
  st.count = 0;
  st.capacity = SIDE_EFFECT_STACK;
  st.anyShared = false;
  bool found = false;
  pushSideEffect(&st, e, NULL);
  while (st.count && !found) {
    SideEffectItem item = st.stack[--st.count];
    if (item.init) {
      pushInitSideEffects(s, &st, item.init);
      continue;
    }
    e = item.e;
    if (inMacro(s, e->loc))
      continue;
    const Expr *kids[3] = {NULL, NULL, NULL};
    const Expr *const *more = NULL;
    unsigned moreCount = 0;
    switch (e->kind) {
    case EXPR_ASSIGN:
    case EXPR_VA_ARG:
      found = true;
      continue;
    case EXPR_UNARY:
      switch (e->u.unary.op) {
      case EXPR_OP_PRE_INC:
      case EXPR_OP_PRE_DEC:
      case EXPR_OP_POST_INC:
      case EXPR_OP_POST_DEC:
        found = true;
        continue;
      default:
        kids[0] = e->u.unary.operand;
        break;
      }
      break;
    case EXPR_PAREN:
      kids[0] = e->u.paren.sub;
      break;
    case EXPR_CAST:
    case EXPR_IMPLICIT_CAST:
      kids[0] = e->u.cast.operand;
      break;
    case EXPR_BINARY:
      kids[0] = e->u.binary.lhs;
      kids[1] = e->u.binary.rhs;
      break;
    case EXPR_CONDITIONAL:
      kids[0] = e->u.conditional.cond;
      kids[1] = e->u.conditional.lhs;
      kids[2] = e->u.conditional.rhs;
      break;
    case EXPR_SUBSCRIPT:
      kids[0] = e->u.subscript.lhs;
      kids[1] = e->u.subscript.rhs;
      break;
    case EXPR_MEMBER:
      kids[0] = e->u.member.base;
      break;
    case EXPR_CALL: {
      // Clang's AtomicExpr has side effects; the other atomic builtins are calls.
      const Decl *b = Expr_builtinCallee(e);
      if (b && Sema_isAtomicOperation(b)) {
        found = true;
        continue;
      }
      kids[0] = e->u.call.callee;
      more = (const Expr *const *)e->u.call.args;
      moreCount = e->u.call.argCount;
      break;
    }
    case EXPR_GENERIC:
      kids[0] = e->u.generic.assocs[e->u.generic.selected].expr;
      break;
    case EXPR_CHOOSE:
      kids[0] = e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs;
      break;
    case EXPR_TRANSPARENT_UNION:
      kids[0] = e->u.unionArg.operand;
      break;
    case EXPR_COMPOUND_LITERAL:
      if (!e->u.compound.object->isStatic)
        pushSideEffect(&st, NULL, e->u.compound.init);
      continue;
    default:
      continue;
    }
    for (unsigned i = 0; i < 3; ++i)
      pushSideEffect(&st, kids[i], NULL);
    for (unsigned i = 0; i < moreCount; ++i)
      pushSideEffect(&st, more[i], NULL);
  }
  if (st.stack != st.local)
    free(st.stack);
  if (st.anyShared)
    UintptrVoidTable_done(&st.seen);
  return found;
}

void Sema_warnUnevaluatedSideEffects(Sema *s, const Expr *e) {
  if (hasSideEffects(s, e)) {
    SourceMgr_reportWarning(
        s->sm,
        Sema_exprLoc(e),
        WARN_UNEVALUATED_EXPRESSION,
        "expression with side effects has no effect in an unevaluated context");
  }
}
