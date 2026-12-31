/// \file SemaStaticAssert.c
/// `_Static_assert` (C11 6.7.10): its condition checked as a constant, and the diagnostic of a
/// failed assertion as Clang 18 gives it, with the condition that failed printed as Clang's
/// printPretty() prints it (see Expr_print()) and, for a comparison, the values of its
/// operands.

#include "SemaExprInternal.h"
#include "SemaTag.h"

#include "GrowableBuffer.h"
#include "StringBuffer.h"

#include <string.h>

/// \param c A byte.
/// \return the escape sequence Clang prints for it in a character constant (its
///   escapeCStyle<Single>()), or NULL.
static const char *escapeChar(unsigned c) {
  switch (c) {
  case '\\':
    return "\\\\";
  case '\a':
    return "\\a";
  case '\b':
    return "\\b";
  case '\f':
    return "\\f";
  case '\n':
    return "\\n";
  case '\r':
    return "\\r";
  case '\t':
    return "\\t";
  case '\v':
    return "\\v";
  case '\'':
    return "\\'";
  default:
    return NULL;
  }
}

// ---------------------------------------------------------------------------------------------
// The failed condition

/// \param e An expression.
/// \return whether \p e is a literal: an integer, floating or character constant.
static bool isLiteral(const Expr *e) {
  return e->kind == EXPR_INT_LITERAL || e->kind == EXPR_FLOAT_LITERAL ||
      e->kind == EXPR_CHAR_LITERAL;
}

/// \param s The state.
/// \param e An expression.
/// \param result Receives its value as a condition.
/// \return whether it has a value.
static bool evaluateCondition(Sema *s, const Expr *e, bool *result) {
  ConstValue v;
  ConstDetail detail;
  return Sema_evaluateConstant(s, e, &v) &&
      ConstValue_isTrue(&v, result, &detail) == CONST_PROBLEM_NONE;
}

/// The part of the condition of a failed assertion to report, as Clang's
/// findFailedBooleanCondition() finds it: of the operands of a chain of `&&` (at any depth, left
/// to right), the first that is not an integer constant and evaluates to false; else the whole
/// condition. Parentheses, implicit conversions and `__extension__` around it are looked
/// through.
///
/// \param s The state.
/// \param cond The condition.
/// \return the part.
static const Expr *failedCondition(Sema *s, const Expr *cond) {
  GrowableBuffer stack;
  GrowableBuffer_init(&stack, 16 * sizeof(const Expr *));
  GrowableBuffer_append(&stack, &cond, sizeof(cond));
  const Expr *failed = NULL;
  while (stack.used && !failed) {
    stack.used -= sizeof(const Expr *);
    const Expr *term = *(const Expr *const *)(stack.data + stack.used);
    const Expr *written = Sema_ignoreParenImpCasts(term);
    if (written->kind == EXPR_BINARY && written->u.binary.op == EXPR_OP_LAND) {
      GrowableBuffer_append(&stack, &written->u.binary.rhs, sizeof(const Expr *));
      GrowableBuffer_append(&stack, &written->u.binary.lhs, sizeof(const Expr *));
      continue;
    }
    bool value;
    if (written->kind != EXPR_INT_LITERAL && evaluateCondition(s, term, &value) && !value)
      failed = written;
  }
  GrowableBuffer_done(&stack);
  return failed ? failed : Sema_ignoreParenImpCasts(cond);
}

/// \param e An operand of a comparison.
/// \return whether Clang prints its value in the note of a failed assertion (its
///   UsefulToPrintExpr()): not a literal, nor a unary operator on one, nor a binary operator
///   other than a shift, an additive, a multiplicative or a bitwise one.
static bool usefulToPrint(const Expr *e) {
  for (;;) {
    e = Sema_ignoreParenImpCasts(e);
    if (isLiteral(e))
      return false;
    if (e->kind == EXPR_UNARY) {
      e = e->u.unary.operand;
      continue;
    }
    if (e->kind != EXPR_BINARY)
      return true;
    switch (e->u.binary.op) {
    case EXPR_OP_MUL:
    case EXPR_OP_DIV:
    case EXPR_OP_REM:
    case EXPR_OP_ADD:
    case EXPR_OP_SUB:
    case EXPR_OP_SHL:
    case EXPR_OP_SHR:
    case EXPR_OP_AND:
    case EXPR_OP_XOR:
    case EXPR_OP_OR:
      return true;
    default:
      return false;
    }
  }
}

/// Append the value of an operand as Clang's ConvertAPValueToString() does: `true` or `false`
/// for a `_Bool`; for a plain `char`, the character, its code unit in hexadecimal and its value
/// (`'a' (0x61, 97)`, `'\n' (0x0A, 10)`, `'<U+0001>' (0x01, 1)`, `'<FF>' (0xFF, -1)`); a
/// floating value as `APFloat::toString` gives it; any other integer in decimal.
///
/// \param s The state.
/// \param side The operand.
/// \param v Its value.
/// \param out Receives the text.
static void formatSideValue(Sema *s, const Expr *side, const ConstValue *v, StringBuffer *out) {
  if (v->kind == CONST_VALUE_FLOAT) {
    ConstFloat_format(&v->u.f, 0, out);
    return;
  }
  TypeKind kind = QualType_kind(side->type);
  if (kind == TY_BOOL) {
    StringBuffer_append(out, Int128_isZero(ConstValue_int(v)) ? "false" : "true");
    return;
  }
  if (kind != TY_CHAR) {
    ConstValue_format(s->types, v, out);
    return;
  }
  unsigned unit = (unsigned)(ConstValue_int(v).lo & 0xFF);
  StringBuffer_pushBack(out, '\'');
  const char *escaped = escapeChar(unit);
  if (escaped)
    StringBuffer_append(out, escaped);
  else if (unit >= 0x20 && unit < 0x7F)
    StringBuffer_pushBack(out, (char)unit);
  else if (unit < 0x80)
    StringBuffer_appendSprintf(out, "<U+%04X>", unit);
  else
    StringBuffer_appendSprintf(out, "<%02X>", unit);
  StringBuffer_appendSprintf(out, "' (0x%02X, ", unit);
  ConstValue_format(s->types, v, out);
  StringBuffer_pushBack(out, ')');
}

/// The note Clang gives after a failed assertion whose condition (or the part of it that
/// failed) is a binary operator other than `||` (its DiagnoseStaticAssertDetails()): when one of
/// the operands is worth printing (see usefulToPrint()) and both have a value, `expression
/// evaluates to '4 == 8'` at the operator.
///
/// \param s The state.
/// \param e The condition, or the part of it that failed.
static void noteDetails(Sema *s, const Expr *e) {
  if (e->kind != EXPR_BINARY || e->u.binary.op == EXPR_OP_LOR)
    return;
  const Expr *lhs = Sema_ignoreParenImpCasts(e->u.binary.lhs);
  const Expr *rhs = Sema_ignoreParenImpCasts(e->u.binary.rhs);
  if (!usefulToPrint(lhs) && !usefulToPrint(rhs))
    return;
  ConstValue lv, rv;
  if (!Sema_evaluateConstant(s, lhs, &lv) || !Sema_evaluateConstant(s, rhs, &rv) ||
      (lv.kind != CONST_VALUE_INT && lv.kind != CONST_VALUE_FLOAT) ||
      (rv.kind != CONST_VALUE_INT && rv.kind != CONST_VALUE_FLOAT))
    return;
  StringBuffer sb;
  StringBuffer_init(&sb);
  formatSideValue(s, lhs, &lv, &sb);
  StringBuffer_appendSprintf(&sb, " %s ", ExprOp_spelling(e->u.binary.op));
  formatSideValue(s, rhs, &rv, &sb);
  SourceMgr_reportNote(s->sm, e->loc, "expression evaluates to '%s'", sb.data);
  StringBuffer_done(&sb);
}

// ---------------------------------------------------------------------------------------------
// The declaration

/// \param s A string.
/// \param end Its end.
/// \return the length of the UTF-8 sequence of one code point at \p s, or 0 if there is none.
static size_t utf8Length(const unsigned char *s, const unsigned char *end) {
  size_t n = s[0] >= 0xF0 && s[0] < 0xF5 ? 4 : s[0] >= 0xE0 ? 3 : s[0] >= 0xC2 ? 2 : 0;
  if (!n || (size_t)(end - s) < n)
    return 0;
  for (size_t i = 1; i < n; ++i) {
    if ((s[i] & 0xC0) != 0x80)
      return 0;
  }
  return n;
}

/// Append a message as Clang's diagnostics print a string argument (its
/// EscapeStringForDiagnostic()): printable characters, white space and printable UTF-8 as they
/// are; another code point as `<U+0007>`; a byte that is not UTF-8 as `<FF>`.
///
/// \param msg The message.
/// \param out Receives the text.
static void appendEscaped(const StringBuffer *msg, StringBuffer *out) {
  const unsigned char *c = (const unsigned char *)msg->data;
  const unsigned char *end = c + msg->length;
  while (c < end) {
    if ((*c >= 0x20 && *c < 0x7F) || *c == ' ' || (*c >= '\t' && *c <= '\r')) {
      StringBuffer_pushBack(out, (char)*c++);
      continue;
    }
    size_t n = c[0] >= 0x80 ? utf8Length(c, end) : 0;
    if (!n) {
      if (*c < 0x80)
        StringBuffer_appendSprintf(out, "<U+%04X>", (unsigned)*c);
      else
        StringBuffer_appendSprintf(out, "<%02X>", (unsigned)*c);
      ++c;
      continue;
    }
    uint32_t cp = n == 2 ? (c[0] & 0x1Fu) : n == 3 ? (c[0] & 0x0Fu) : (c[0] & 0x07u);
    for (size_t i = 1; i < n; ++i)
      cp = (cp << 6) | (c[i] & 0x3Fu);
    // The C1 controls are not printable.
    if (cp < 0xA0)
      StringBuffer_appendSprintf(out, "<U+%04X>", (unsigned)cp);
    else
      StringBuffer_appendSequence(out, (const char *)c, (const char *)c + n);
    c += n;
  }
}

/// Report the name of a function or of a set of overloads as a condition.
///
/// \param s The state.
/// \param cond The condition.
static void reportNotCondition(Sema *s, const Expr *cond) {
  static const char kFormat[] = "value of type %s is not contextually convertible to 'bool'";
  if (Sema_overloadPlaceholder(cond)) {
    SourceMgr_reportError(s->sm, cond->range.start, kFormat, "'<overloaded function type>'");
    return;
  }
  Sema_error(
      s,
      cond->range.start,
      "value of type %T is not contextually convertible to 'bool'",
      cond->type);
}

Decl *Sema_actOnStaticAssert(Sema *s, SMLoc kwLoc, Expr *cond, const StringBuffer *message) {
  SMRange name = {kwLoc, kwLoc};
  SMRange range = {kwLoc, cond->range.end};
  Decl *d = Decl_create(
      s->alloc, DECL_STATIC_ASSERT, NULL, name, range, TypeTable_builtin(s->types, TY_VOID));
  Scope_recordHidden(&s->scopes, d);
  Sema_addTagChild(s, d);

  // Neither the name of a function nor a set of overloads converts to `_Bool` here. As in Clang,
  // nothing is said of a type that depends on an error.
  if (cond->category == VALUE_FUNCTION || Sema_overloadPlaceholder(cond)) {
    if (Sema_checkNotBuiltinName(s, cond) && !QualType_hasError(cond->type))
      reportNotCondition(s, cond);
    d->u.staticAssert.cond = cond;
    d->invalid = true;
    return d;
  }

  ConstValue v;
  // The condition is a complete expression: Clang's warnings about its conversions come first.
  // Its value is converted to `_Bool`: an array decays, an lvalue is read.
  BumpAlloc *saved = Sema_setArena(s, s->alloc);
  Expr *value = Sema_defaultConversion(s, cond);
  Expr *truth = Sema_convertToBool(s, value ? value : cond);
  Sema_setArena(s, saved);
  d->u.staticAssert.cond = truth;
  Sema_checkCompletedExpr(s, truth, kwLoc);
  ConstStatus status = Sema_checkConstant(s, truth, CONST_STATIC_ASSERT, &v);
  if (status != CONST_STATUS_ICE && status != CONST_STATUS_FOLDED) {
    d->invalid = true;
    return d;
  }
  if (!Int128_isZero(ConstValue_int(&v)))
    return d;
  const char *sep = message ? ": " : "";
  StringBuffer escaped;
  StringBuffer_init(&escaped);
  if (message)
    appendEscaped(message, &escaped);
  const char *text = escaped.data;
  const Expr *failed = failedCondition(s, cond);
  if (failed->kind == EXPR_INT_LITERAL) {
    SourceMgr_reportError(s->sm, cond->range.start, "static assertion failed%s%s", sep, text);
    StringBuffer_done(&escaped);
    return d;
  }
  StringBuffer requirement;
  StringBuffer_init(&requirement);
  Expr_print(failed, s->types, true, &requirement);
  SourceMgr_reportError(
      s->sm,
      failed->range.start,
      "static assertion failed due to requirement '%s'%s%s",
      requirement.data,
      sep,
      text);
  StringBuffer_done(&requirement);
  StringBuffer_done(&escaped);
  noteDetails(s, failed);
  return d;
}
