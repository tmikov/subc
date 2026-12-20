/// \file SemaStaticAssert.c
/// `_Static_assert` (C11 6.7.10): its condition checked as a constant, and the diagnostic of a
/// failed assertion as Clang 18 gives it, with the condition that failed printed as Clang's
/// printPretty() prints it and, for a comparison, the values of its operands.

#include "SemaExprInternal.h"
#include "SemaTag.h"

#include "GrowableBuffer.h"
#include "StringBuffer.h"

#include <string.h>

// ---------------------------------------------------------------------------------------------
// Printing expressions

/// \param e An expression.
/// \return \p e without the parentheses, implicit conversions and `__extension__` around it
///   (Clang's IgnoreParenImpCasts()).
static const Expr *ignoreParenImpCasts(const Expr *e) {
  for (;;) {
    if (e->kind == EXPR_PAREN)
      e = e->u.paren.sub;
    else if (e->kind == EXPR_IMPLICIT_CAST)
      e = e->u.cast.operand;
    else if (e->kind == EXPR_UNARY && e->u.unary.op == EXPR_OP_EXTENSION)
      e = e->u.unary.operand;
    else
      return e;
  }
}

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

/// Append a character constant as Clang's CharacterLiteral::print() does: its prefix, then an
/// escape sequence, the character if it is printable, or `\xHH`, `\uHHHH`, `\UHHHHHHHH`.
///
/// \param e The literal.
/// \param out Receives the text.
static void printCharLiteral(const Expr *e, StringBuffer *out) {
  // The prefix is not in the type: `L'a'` and `'a'` may both be `int`.
  char first = *e->range.start;
  bool ordinary = first == '\'';
  if (!ordinary)
    StringBuffer_pushBack(out, first);
  uint32_t value = (uint32_t)e->u.intLiteral.value.lo;
  // A sign-extended ordinary constant.
  if (ordinary && (value & ~0xFFu) == ~0xFFu)
    value &= 0xFFu;
  const char *escaped = escapeChar(value);
  if (escaped)
    StringBuffer_appendSprintf(out, "'%s'", escaped);
  else if (value >= 0x20 && value < 0x7F)
    StringBuffer_appendSprintf(out, "'%c'", (char)value);
  else if (value < 0x100)
    StringBuffer_appendSprintf(out, "'\\x%02x'", (unsigned)value);
  else if (value <= 0xFFFF)
    StringBuffer_appendSprintf(out, "'\\u%04x'", (unsigned)value);
  else
    StringBuffer_appendSprintf(out, "'\\U%08x'", (unsigned)value);
}

/// Append an integer constant as Clang prints it: its value in decimal and the suffix of its
/// type (`U`, `L`, `UL`, `LL`, `ULL`).
///
/// \param s The state.
/// \param e The literal.
/// \param out Receives the text.
static void printIntLiteral(Sema *s, const Expr *e, StringBuffer *out) {
  ConstValue v;
  Expr_constValue(e, s->types, &v);
  ConstValue_format(s->types, &v, out);
  switch (QualType_kind(e->type)) {
  case TY_UINT:
    StringBuffer_append(out, "U");
    break;
  case TY_LONG:
    StringBuffer_append(out, "L");
    break;
  case TY_ULONG:
    StringBuffer_append(out, "UL");
    break;
  case TY_LLONG:
    StringBuffer_append(out, "LL");
    break;
  case TY_ULLONG:
    StringBuffer_append(out, "ULL");
    break;
  default:
    break;
  }
}

/// Append a floating constant as Clang prints it: its value as `APFloat::toString` gives it, a
/// `.` if that looks like an integer, and the suffix of its type (`F`, `L`). A value this host
/// cannot compute is printed as written.
///
/// \param e The literal.
/// \param out Receives the text.
static void printFloatLiteral(const Expr *e, StringBuffer *out) {
  const ConstValue *v = e->u.floatLiteral.value;
  if (!ConstValue_isKnown(v)) {
    StringBuffer_appendSequence(out, e->range.start, e->range.end);
    return;
  }
  size_t start = out->length;
  ConstFloat_format(&v->u.f, 0, out);
  if (strspn(out->data + start, "-0123456789") == out->length - start)
    StringBuffer_pushBack(out, '.');
  TypeKind kind = QualType_kind(e->type);
  if (kind == TY_FLOAT)
    StringBuffer_pushBack(out, 'F');
  else if (kind == TY_LDOUBLE)
    StringBuffer_pushBack(out, 'L');
}

/// An item of the iterative printer: an expression to print, or a text.
typedef struct PrintItem {
  /// The expression, or NULL.
  const Expr *e;
  /// The text, if \c e is NULL.
  const char *text;
} PrintItem;

/// Push an item on the printer's stack.
///
/// \param stack The stack.
/// \param e The expression, or NULL.
/// \param text The text, if \p e is NULL.
static void pushItem(GrowableBuffer *stack, const Expr *e, const char *text) {
  PrintItem item = {e, text};
  GrowableBuffer_append(stack, &item, sizeof(item));
}

/// Append the name of a type in an expression: canonical, as Clang prints the condition of a
/// failed assertion (PrintingPolicy::PrintCanonicalTypes).
///
/// \param t The type.
/// \param out Receives the text.
static void printTypeName(QualType t, StringBuffer *out) {
  QualType_print(QualType_canonical(t), out);
}

/// Append \p root as Clang's printPretty() prints it: implicit conversions are not shown, the
/// parentheses written are, binary operators have a space on each side, casts and the type of
/// `sizeof` are canonical. Iterative: a tree of any depth costs no recursion.
///
/// \param s The state.
/// \param root The expression.
/// \param out Receives the text.
static void printExpr(Sema *s, const Expr *root, StringBuffer *out) {
  GrowableBuffer stack;
  GrowableBuffer_init(&stack, 32 * sizeof(PrintItem));
  pushItem(&stack, root, NULL);
  while (stack.used) {
    stack.used -= sizeof(PrintItem);
    PrintItem item = *(const PrintItem *)(stack.data + stack.used);
    const Expr *e = item.e;
    if (!e) {
      StringBuffer_append(out, item.text);
      continue;
    }
    // Pushed last first: the parts are printed in the order they are pushed backwards.
    switch (e->kind) {
    case EXPR_INT_LITERAL:
      printIntLiteral(s, e, out);
      break;
    case EXPR_FLOAT_LITERAL:
      printFloatLiteral(e, out);
      break;
    case EXPR_CHAR_LITERAL:
      printCharLiteral(e, out);
      break;
    case EXPR_ENUM_CONST:
      StringBuffer_append(out, Decl_name(e->u.enumConst.decl));
      break;
    case EXPR_PAREN:
      pushItem(&stack, NULL, ")");
      pushItem(&stack, e->u.paren.sub, NULL);
      StringBuffer_pushBack(out, '(');
      break;
    case EXPR_UNARY: {
      pushItem(&stack, e->u.unary.operand, NULL);
      ExprOp op = e->u.unary.op;
      if (op == EXPR_OP_EXTENSION) {
        StringBuffer_append(out, "__extension__ ");
      } else {
        StringBuffer_append(out, ExprOp_spelling(op));
        // `- -1`, not `--1`.
        if ((op == EXPR_OP_PLUS || op == EXPR_OP_MINUS) && e->u.unary.operand->kind == EXPR_UNARY)
          StringBuffer_pushBack(out, ' ');
      }
      break;
    }
    case EXPR_BINARY:
      pushItem(&stack, e->u.binary.rhs, NULL);
      pushItem(&stack, NULL, " ");
      pushItem(&stack, NULL, ExprOp_spelling(e->u.binary.op));
      pushItem(&stack, NULL, " ");
      pushItem(&stack, e->u.binary.lhs, NULL);
      break;
    case EXPR_CONDITIONAL:
      pushItem(&stack, e->u.conditional.rhs, NULL);
      if (e->u.conditional.lhs) {
        pushItem(&stack, NULL, " : ");
        pushItem(&stack, e->u.conditional.lhs, NULL);
        pushItem(&stack, NULL, " ? ");
      } else {
        pushItem(&stack, NULL, " ?: ");
      }
      pushItem(&stack, e->u.conditional.cond, NULL);
      break;
    case EXPR_CAST:
      pushItem(&stack, e->u.cast.operand, NULL);
      StringBuffer_pushBack(out, '(');
      printTypeName(e->type, out);
      StringBuffer_pushBack(out, ')');
      break;
    case EXPR_IMPLICIT_CAST:
      pushItem(&stack, e->u.cast.operand, NULL);
      break;
    case EXPR_SIZEOF:
    case EXPR_ALIGNOF: {
      Keyword spelling = e->u.trait.spelling;
      StringBuffer_append(
          out,
          spelling == KW_sizeof         ? "sizeof"
              : spelling == KW__Alignof ? "_Alignof"
                                        : "__alignof");
      if (e->u.trait.isType) {
        StringBuffer_pushBack(out, '(');
        printTypeName(e->u.trait.argType, out);
        StringBuffer_pushBack(out, ')');
      } else {
        StringBuffer_pushBack(out, ' ');
        pushItem(&stack, e->u.trait.argExpr, NULL);
      }
      break;
    }
    }
  }
  GrowableBuffer_done(&stack);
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
    const Expr *written = ignoreParenImpCasts(term);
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
  return failed ? failed : ignoreParenImpCasts(cond);
}

/// \param e An operand of a comparison.
/// \return whether Clang prints its value in the note of a failed assertion (its
///   UsefulToPrintExpr()): not a literal, nor a unary operator on one, nor a binary operator
///   other than a shift, an additive, a multiplicative or a bitwise one.
static bool usefulToPrint(const Expr *e) {
  for (;;) {
    e = ignoreParenImpCasts(e);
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
  const Expr *lhs = ignoreParenImpCasts(e->u.binary.lhs);
  const Expr *rhs = ignoreParenImpCasts(e->u.binary.rhs);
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

void Sema_actOnStaticAssert(Sema *s, SMLoc kwLoc, Expr *cond, const StringBuffer *message) {
  SMRange name = {kwLoc, kwLoc};
  SMRange range = {kwLoc, cond->range.end};
  Decl *d = Decl_create(
      s->alloc, DECL_STATIC_ASSERT, NULL, name, range, TypeTable_builtin(s->types, TY_VOID));
  d->u.staticAssert.cond = cond;
  Scope_recordHidden(&s->scopes, d);
  Sema_addTagChild(s, d);

  ConstValue v;
  ConstStatus status = Sema_checkConstant(s, Sema_convertToBool(s, cond), CONST_STATIC_ASSERT, &v);
  if (status != CONST_STATUS_ICE && status != CONST_STATUS_FOLDED) {
    d->invalid = true;
    return;
  }
  if (!Int128_isZero(ConstValue_int(&v)))
    return;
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
    return;
  }
  StringBuffer requirement;
  StringBuffer_init(&requirement);
  printExpr(s, failed, &requirement);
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
}
