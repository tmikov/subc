/// \file SemaExpr.c
/// The typed expression trees: literals and their types, references to enumeration constants,
/// the unary, binary and conditional operators with C's conversions as nodes of their own,
/// casts to integer types, and `sizeof` and `_Alignof`, with Clang 18's diagnostics. Their
/// evaluation is SemaConst.c's.

#include "SemaTag.h"

#include "HostTypes.h"
#include "SemaExprInternal.h"
#include "StringBuffer.h"

#include <assert.h>
#include <string.h>

/// \param s The state.
/// \param kind A kind from TY_VOID to TY_LDOUBLE.
/// \return that built-in type.
static QualType builtin(Sema *s, TypeKind kind) {
  return TypeTable_builtin(s->types, kind);
}

/// \param t An integer type of the target's table.
/// \return its kind.
static TypeKind targetIntKind(TargetIntType t) {
  switch (t) {
  case TARGET_INT_SCHAR:
    return TY_SCHAR;
  case TARGET_INT_UCHAR:
    return TY_UCHAR;
  case TARGET_INT_SHORT:
    return TY_SHORT;
  case TARGET_INT_USHORT:
    return TY_USHORT;
  case TARGET_INT_INT:
    return TY_INT;
  case TARGET_INT_UINT:
    return TY_UINT;
  case TARGET_INT_LONG:
    return TY_LONG;
  case TARGET_INT_ULONG:
    return TY_ULONG;
  case TARGET_INT_LLONG:
    return TY_LLONG;
  case TARGET_INT_ULLONG:
    return TY_ULLONG;
  }
  assert(false && "unknown integer type");
  return TY_INT;
}

/// \param s The state.
/// \return the type of `sizeof`: the target's size_t, without its typedef, as in Clang.
static QualType sizeType(Sema *s) {
  return builtin(s, targetIntKind(TypeTable_target(s->types)->sizeType));
}

// ---------------------------------------------------------------------------------------------
// Flags of nodes

/// \param e A node whose children are complete.
/// \return whether its value is known to be 0 or 1 (see EXPR_FLAG_BOOLEAN).
static bool isBooleanValued(const Expr *e) {
  if (QualType_kind(e->type) == TY_BOOL)
    return true;
  if (!QualType_isIntegerType(e->type))
    return false;
  switch (e->kind) {
  case EXPR_PAREN:
    return Expr_hasFlag(e->u.paren.sub, EXPR_FLAG_BOOLEAN);
  case EXPR_IMPLICIT_CAST:
    return Expr_hasFlag(e->u.cast.operand, EXPR_FLAG_BOOLEAN);
  case EXPR_UNARY:
    return e->u.unary.op == EXPR_OP_LNOT ||
        (e->u.unary.op == EXPR_OP_PLUS && Expr_hasFlag(e->u.unary.operand, EXPR_FLAG_BOOLEAN));
  case EXPR_BINARY:
    switch (e->u.binary.op) {
    case EXPR_OP_LAND:
    case EXPR_OP_LOR:
      return true;
    case EXPR_OP_AND:
    case EXPR_OP_XOR:
    case EXPR_OP_OR:
      return Expr_hasFlag(e->u.binary.lhs, EXPR_FLAG_BOOLEAN) &&
          Expr_hasFlag(e->u.binary.rhs, EXPR_FLAG_BOOLEAN);
    case EXPR_OP_COMMA:
      return Expr_hasFlag(e->u.binary.rhs, EXPR_FLAG_BOOLEAN);
    default:
      return ExprOp_isComparison(e->u.binary.op);
    }
  case EXPR_CONDITIONAL:
    return Expr_hasFlag(e->u.conditional.lhs, EXPR_FLAG_BOOLEAN) &&
        Expr_hasFlag(e->u.conditional.rhs, EXPR_FLAG_BOOLEAN);
  default:
    return false;
  }
}

/// \param e A node whose children are complete.
/// \return whether an unused value of it draws no warning (see EXPR_FLAG_UNUSED_QUIET).
static bool isUnusedQuiet(const Expr *e) {
  switch (e->kind) {
  case EXPR_PAREN:
    return Expr_hasFlag(e->u.paren.sub, EXPR_FLAG_UNUSED_QUIET);
  case EXPR_IMPLICIT_CAST:
    return Expr_hasFlag(e->u.cast.operand, EXPR_FLAG_UNUSED_QUIET);
  case EXPR_UNARY:
    return e->u.unary.op == EXPR_OP_EXTENSION &&
        Expr_hasFlag(e->u.unary.operand, EXPR_FLAG_UNUSED_QUIET);
  case EXPR_BINARY:
    if (e->u.binary.op == EXPR_OP_COMMA) {
      // `(e, 0)` hides the value of e.
      const Expr *r = Expr_ignoreParens(e->u.binary.rhs);
      uint64_t value = 0;
      if (Sema_literalValue(r, &value) && value == 0)
        return true;
      return Expr_hasFlag(e->u.binary.rhs, EXPR_FLAG_UNUSED_QUIET);
    }
    if (e->u.binary.op == EXPR_OP_LAND || e->u.binary.op == EXPR_OP_LOR)
      return Expr_hasFlag(e->u.binary.lhs, EXPR_FLAG_UNUSED_QUIET) ||
          Expr_hasFlag(e->u.binary.rhs, EXPR_FLAG_UNUSED_QUIET);
    return false;
  case EXPR_CONDITIONAL:
    return Expr_hasFlag(e->u.conditional.lhs, EXPR_FLAG_UNUSED_QUIET) ||
        Expr_hasFlag(e->u.conditional.rhs, EXPR_FLAG_UNUSED_QUIET);
  default:
    return false;
  }
}

/// Set the flags of a node whose children are complete.
///
/// \param e The node.
/// \return \p e.
static Expr *finish(Expr *e) {
  e->flags = (unsigned char)((isBooleanValued(e) ? EXPR_FLAG_BOOLEAN : 0) |
                             (isUnusedQuiet(e) ? EXPR_FLAG_UNUSED_QUIET : 0));
  return e;
}

// ---------------------------------------------------------------------------------------------
// Literals

/// \param s The state.
/// \param kind An integer kind no wider than 64 bits.
/// \param value A value.
/// \return whether the type of \p kind can represent \p value.
static bool fitsKind(Sema *s, TypeKind kind, uint64_t value) {
  unsigned width = TypeTable_intWidth(s->types, kind);
  if (!TypeTable_isUnsignedKind(s->types, kind))
    --width;
  return width >= 64 || value <= (UINT64_C(1) << width) - 1;
}

/// The type of an integer constant (C11 6.4.4.1p5): the first of the list for its suffix and
/// radix that can represent its value; for a decimal constant without `u` too large for each,
/// and for one too large for every type, `unsigned long long`, as Clang takes it.
///
/// \param s The state.
/// \param tok The constant.
/// \return its type.
static QualType intLiteralType(Sema *s, const CToken *tok) {
  // Clang's type after its error for a constant too large for every type.
  if (tok->u.intConst.tooLarge)
    return builtin(s, TY_ULLONG);
  static const TypeKind decimal[] = {TY_INT, TY_LONG, TY_LLONG};
  static const TypeKind other[] = {TY_INT, TY_UINT, TY_LONG, TY_ULONG, TY_LLONG, TY_ULLONG};
  uint64_t value = hostmax_to_uintmax_t(tok->u.intConst.value);
  bool isDecimal = tok->u.intConst.radix == 10;
  const TypeKind *list = isDecimal ? decimal : other;
  size_t count = isDecimal ? 3 : 6;
  // `l` and `ll` skip the types of lower rank; each type takes its place in the list.
  unsigned minRank = tok->u.intConst.lc;
  for (size_t i = 0; i < count; ++i) {
    TypeKind k = list[i];
    unsigned rank = k == TY_INT || k == TY_UINT ? 0 : k == TY_LONG || k == TY_ULONG ? 1 : 2;
    if (rank < minRank)
      continue;
    if (tok->u.intConst.u && !TypeTable_isUnsignedKind(s->types, k))
      k = (TypeKind)(k + 1);
    if (fitsKind(s, k, value))
      return builtin(s, k);
  }
  return builtin(s, TY_ULLONG);
}

/// \param s The state.
/// \param encoding The encoding of a character constant's prefix.
/// \return the type of a character constant with that prefix: `int` for none, else the
///   target's wchar_t, char16_t or char32_t, and for `u8` (C23) `unsigned char`.
static QualType charLiteralType(Sema *s, LiteralEncoding encoding) {
  const Target *target = TypeTable_target(s->types);
  switch (encoding) {
  case LITERAL_ENCODING_ORDINARY:
    return builtin(s, TY_INT);
  case LITERAL_ENCODING_UTF8:
    return builtin(s, TY_UCHAR);
  case LITERAL_ENCODING_WIDE:
    return builtin(s, targetIntKind(target->wcharType));
  case LITERAL_ENCODING_UTF16:
    return builtin(s, targetIntKind(target->char16Type));
  case LITERAL_ENCODING_UTF32:
    return builtin(s, targetIntKind(target->char32Type));
  }
  return builtin(s, TY_INT);
}

Expr *Sema_actOnLiteral(Sema *s, const CToken *tok) {
  TypeTable *tt = s->types;
  Expr *e;
  switch (tok->kind) {
  case CTOK_INT_CONST: {
    QualType t = intLiteralType(s, tok);
    e = Expr_create(s->alloc, EXPR_INT_LITERAL, t, tok->range, tok->range.start);
    ConstValue_initInt(
        &e->u.literal.value, tt, t, Int128_fromU64(hostmax_to_uintmax_t(tok->u.intConst.value)));
    return finish(e);
  }
  case CTOK_FLOAT_CONST: {
    char suffix = tok->u.floatConst.suffix;
    QualType t = builtin(s, suffix == 'f' ? TY_FLOAT : suffix == 'L' ? TY_LDOUBLE : TY_DOUBLE);
    e = Expr_create(s->alloc, EXPR_FLOAT_LITERAL, t, tok->range, tok->range.start);
    ConstValue_fromFloatLiteral(tt, tok->range, t, &e->u.literal.value);
    return finish(e);
  }
  case TOK_CHAR_CONST: {
    LiteralEncoding encoding = tok->u.charConst.encoding;
    QualType t = charLiteralType(s, encoding);
    uint32_t v = tok->u.charConst.value;
    // An ordinary constant holds the 32 bits of an int; a prefixed one its code unit.
    Int128 value =
        encoding == LITERAL_ENCODING_ORDINARY ? Int128_fromS64((int32_t)v) : Int128_fromU64(v);
    e = Expr_create(s->alloc, EXPR_CHAR_LITERAL, t, tok->range, tok->range.start);
    ConstValue_initInt(&e->u.literal.value, tt, t, value);
    return finish(e);
  }
  default:
    assert(false && "not a literal");
    return NULL;
  }
}

bool Sema_literalValue(const Expr *e, uint64_t *value) {
  e = Expr_ignoreParens(e);
  if (e->kind != EXPR_INT_LITERAL)
    return false;
  *value = ConstValue_int(&e->u.literal.value).lo;
  return true;
}

// ---------------------------------------------------------------------------------------------
// Identifiers and parentheses

void Sema_reportUnsupportedExpr(Sema *s, SMLoc loc) {
  SourceMgr_reportError(s->sm, loc, "expressions of this kind are not supported yet");
}

Expr *Sema_actOnIdentifier(Sema *s, Ident *id, SMRange range, bool called, bool *unsupported) {
  Decl *d = Scope_lookup(id, NS_ORDINARY);
  *unsupported = false;
  if (!d && !called && strncmp(id->name->str.data, "__builtin_", 10) != 0) {
    SourceMgr_reportError(
        s->sm, range.start, "use of undeclared identifier '%s'", id->name->str.data);
    return NULL;
  }
  // A call (to an undeclared function too, which Clang declares), a builtin, an object or a
  // function.
  if (!d || d->kind != DECL_ENUM_CONST) {
    *unsupported = true;
    return NULL;
  }
  Expr *e = Expr_create(s->alloc, EXPR_ENUM_CONST, d->type, range, range.start);
  e->u.enumConst.decl = d;
  e->u.enumConst.value = d->u.enumConst.value;
  return finish(e);
}

Expr *Sema_actOnParen(Sema *s, Expr *sub, SMRange range) {
  if (!sub)
    return NULL;
  Expr *e = Expr_create(s->alloc, EXPR_PAREN, sub->type, range, range.start);
  e->category = sub->category;
  e->u.paren.sub = sub;
  return finish(e);
}

// ---------------------------------------------------------------------------------------------
// Conversions

/// \param from The type of a value.
/// \param to An arithmetic type, not the same type as \p from.
/// \return what converting the value to \p to does.
static CastKind castKind(QualType from, QualType to) {
  bool fromFloat = QualType_isRealFloatingType(from);
  if (QualType_kind(to) == TY_BOOL)
    return fromFloat ? CAST_FLOATING_TO_BOOLEAN : CAST_INTEGRAL_TO_BOOLEAN;
  if (QualType_isRealFloatingType(to))
    return fromFloat ? CAST_FLOATING : CAST_INTEGRAL_TO_FLOATING;
  return fromFloat ? CAST_FLOATING_TO_INTEGRAL : CAST_INTEGRAL;
}

/// Convert \p e to \p to with an implicit conversion node, unless it has that type already
/// (typedefs aside): Clang's ImpCastExprToType().
///
/// \param s The state.
/// \param e An expression of arithmetic type.
/// \param to An arithmetic type.
/// \return \p e, or the conversion of \p e.
static Expr *implicitCast(Sema *s, Expr *e, QualType to) {
  if (QualType_isSame(e->type, to))
    return e;
  Expr *c = Expr_create(s->alloc, EXPR_IMPLICIT_CAST, to, e->range, e->range.start);
  c->u.cast.castKind = castKind(e->type, to);
  c->u.cast.operand = e;
  return finish(c);
}

Expr *Sema_convertToBool(Sema *s, Expr *e) {
  return implicitCast(s, e, builtin(s, TY_BOOL));
}

/// The integer promotions of an operand (Clang's UsualUnaryConversions() on an arithmetic
/// value): a floating value is left as it is.
///
/// \param s The state.
/// \param e An expression of arithmetic type.
/// \return \p e, or its conversion to the promoted type.
static Expr *promote(Sema *s, Expr *e) {
  return implicitCast(s, e, TypeTable_promote(s->types, QualType_unqualified(e->type)));
}

/// The usual arithmetic conversions of two operands (C11 6.3.1.8): each promoted, then
/// converted to the common type.
///
/// \param s The state.
/// \param lhs The left operand, replaced by its conversion.
/// \param rhs The right operand, replaced by its conversion.
/// \return the common type.
static QualType usualArithmetic(Sema *s, Expr **lhs, Expr **rhs) {
  *lhs = promote(s, *lhs);
  *rhs = promote(s, *rhs);
  QualType common = TypeTable_usualArithmetic(s->types, (*lhs)->type, (*rhs)->type);
  *lhs = implicitCast(s, *lhs, common);
  *rhs = implicitCast(s, *rhs, common);
  return common;
}

// ---------------------------------------------------------------------------------------------
// Operators

/// \param a The first expression.
/// \param b The last expression.
/// \return the range from the start of \p a to the end of \p b.
static SMRange spanning(const Expr *a, const Expr *b) {
  SMRange r = {a->range.start, b->range.end};
  return r;
}

Expr *Sema_actOnUnary(Sema *s, ExprOp op, SMLoc opLoc, Expr *operand) {
  if (!operand)
    return NULL;
  // Every expression of the supported forms has an arithmetic type.
  assert(QualType_isArithmeticType(operand->type) && "an arithmetic operand");
  QualType type;
  switch (op) {
  case EXPR_OP_PLUS:
  case EXPR_OP_MINUS:
    operand = promote(s, operand);
    type = operand->type;
    break;
  case EXPR_OP_NOT:
    if (!QualType_isIntegerType(operand->type)) {
      StringBuffer sb;
      StringBuffer_init(&sb);
      QualType_printQuoted(operand->type, &sb);
      SourceMgr_reportError(s->sm, opLoc, "invalid argument type %s to unary expression", sb.data);
      StringBuffer_done(&sb);
      return NULL;
    }
    operand = promote(s, operand);
    type = operand->type;
    break;
  case EXPR_OP_LNOT:
    type = builtin(s, TY_INT);
    break;
  case EXPR_OP_EXTENSION:
    type = operand->type;
    break;
  default:
    assert(false && "not a unary operator");
    return NULL;
  }
  SMRange range = {opLoc, operand->range.end};
  Expr *e = Expr_create(s->alloc, EXPR_UNARY, type, range, opLoc);
  if (op == EXPR_OP_EXTENSION)
    e->category = operand->category;
  e->u.unary.op = op;
  e->u.unary.operand = operand;
  return finish(e);
}

/// Report operands of the wrong types for a binary operator: Clang's `invalid operands to
/// binary expression ('T1' and 'T2')`.
///
/// \param s The state.
/// \param loc The operator.
/// \param lhs The left operand.
/// \param rhs The right operand.
static void invalidOperands(Sema *s, SMLoc loc, const Expr *lhs, const Expr *rhs) {
  StringBuffer a, b;
  StringBuffer_init(&a);
  StringBuffer_init(&b);
  QualType_printQuoted(lhs->type, &a);
  QualType_printQuoted(rhs->type, &b);
  SourceMgr_reportError(
      s->sm, loc, "invalid operands to binary expression (%s and %s)", a.data, b.data);
  StringBuffer_done(&a);
  StringBuffer_done(&b);
}

Expr *Sema_actOnBinary(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs) {
  if (!lhs || !rhs)
    return NULL;
  assert(
      QualType_isArithmeticType(lhs->type) && QualType_isArithmeticType(rhs->type) &&
      "arithmetic operands");
  SMRange range = spanning(lhs, rhs);
  QualType type;
  SemaExprWarn_precedence(s, op, opLoc, lhs, rhs);
  switch (op) {
  case EXPR_OP_MUL:
  case EXPR_OP_DIV:
  case EXPR_OP_ADD:
  case EXPR_OP_SUB:
    type = usualArithmetic(s, &lhs, &rhs);
    break;
  case EXPR_OP_REM:
  case EXPR_OP_AND:
  case EXPR_OP_XOR:
  case EXPR_OP_OR:
    if (op == EXPR_OP_AND)
      SemaExprWarn_logicalNot(s, op, lhs, rhs);
    if (!QualType_isIntegerType(lhs->type) || !QualType_isIntegerType(rhs->type)) {
      invalidOperands(s, opLoc, lhs, rhs);
      return NULL;
    }
    type = usualArithmetic(s, &lhs, &rhs);
    if (op == EXPR_OP_XOR)
      SemaExprWarn_xorAsPow(s, opLoc, lhs, rhs);
    break;
  case EXPR_OP_SHL:
  case EXPR_OP_SHR:
    if (!QualType_isIntegerType(lhs->type) || !QualType_isIntegerType(rhs->type)) {
      invalidOperands(s, opLoc, lhs, rhs);
      return NULL;
    }
    lhs = promote(s, lhs);
    rhs = promote(s, rhs);
    type = lhs->type;
    if (op == EXPR_OP_SHL)
      SemaExprWarn_shiftOverflow(s, opLoc, lhs, rhs);
    break;
  case EXPR_OP_LT:
  case EXPR_OP_GT:
  case EXPR_OP_LE:
  case EXPR_OP_GE:
  case EXPR_OP_EQ:
  case EXPR_OP_NE:
    SemaExprWarn_logicalNot(s, op, lhs, rhs);
    usualArithmetic(s, &lhs, &rhs);
    type = builtin(s, TY_INT);
    break;
  case EXPR_OP_LAND:
  case EXPR_OP_LOR:
    SemaExprWarn_constantLogicalOperand(s, op, opLoc, lhs, rhs);
    lhs = promote(s, lhs);
    rhs = promote(s, rhs);
    type = builtin(s, TY_INT);
    break;
  case EXPR_OP_COMMA:
    SemaExprWarn_unusedLeft(s, lhs);
    type = rhs->type;
    break;
  default:
    assert(false && "not a binary operator");
    return NULL;
  }
  Expr *e = Expr_create(s->alloc, EXPR_BINARY, type, range, opLoc);
  e->u.binary.op = op;
  e->u.binary.lhs = lhs;
  e->u.binary.rhs = rhs;
  return finish(e);
}

Expr *Sema_actOnConditional(
    Sema *s,
    Expr *cond,
    SMLoc questionLoc,
    Expr *lhs,
    SMLoc colonLoc,
    Expr *rhs) {
  if (!cond || !lhs || !rhs)
    return NULL;
  assert(
      QualType_isArithmeticType(cond->type) && QualType_isArithmeticType(lhs->type) &&
      QualType_isArithmeticType(rhs->type) && "arithmetic operands");
  SemaExprWarn_condition(s, cond);
  cond = promote(s, cond);
  QualType type = usualArithmetic(s, &lhs, &rhs);
  Expr *e = Expr_create(s->alloc, EXPR_CONDITIONAL, type, spanning(cond, rhs), questionLoc);
  e->u.conditional.cond = cond;
  e->u.conditional.lhs = lhs;
  e->u.conditional.rhs = rhs;
  e->u.conditional.colonLoc = colonLoc;
  return finish(e);
}

Expr *Sema_actOnGnuConditional(Sema *s, Expr *cond, SMLoc questionLoc, SMLoc colonLoc, Expr *rhs) {
  SourceMgr_reportWarning(
      s->sm,
      colonLoc,
      WARN_GNU_CONDITIONAL_OMITTED,
      "use of GNU ?: conditional expression extension, omitting middle operand");
  if (!cond || !rhs)
    return NULL;
  assert(
      QualType_isArithmeticType(cond->type) && QualType_isArithmeticType(rhs->type) &&
      "arithmetic operands");
  // The condition's value, promoted, is the second operand: only the third is converted here.
  cond = promote(s, cond);
  rhs = promote(s, rhs);
  QualType type = TypeTable_usualArithmetic(s->types, cond->type, rhs->type);
  rhs = implicitCast(s, rhs, type);
  Expr *e = Expr_create(s->alloc, EXPR_CONDITIONAL, type, spanning(cond, rhs), questionLoc);
  e->u.conditional.cond = cond;
  e->u.conditional.lhs = NULL;
  e->u.conditional.rhs = rhs;
  e->u.conditional.colonLoc = colonLoc;
  return finish(e);
}

bool Sema_isUnsupportedCast(QualType type) {
  return !QualType_isIntegerType(type);
}

Expr *Sema_actOnCast(Sema *s, SMLoc lparenLoc, QualType type, Expr *operand) {
  assert(!Sema_isUnsupportedCast(type) && "a cast to an integer type");
  if (!operand)
    return NULL;
  assert(QualType_isArithmeticType(operand->type) && "an arithmetic operand");
  QualType to = QualType_unqualified(type);
  SMRange range = {lparenLoc, operand->range.end};
  Expr *e = Expr_create(s->alloc, EXPR_CAST, to, range, lparenLoc);
  e->u.cast.castKind = QualType_isSame(operand->type, to) ? CAST_NOOP : castKind(operand->type, to);
  e->u.cast.operand = operand;
  return finish(e);
}

// ---------------------------------------------------------------------------------------------
// sizeof and _Alignof

/// \param spelling The keyword of the operator.
/// \return its name in Clang's diagnostics: `sizeof`, `alignof` for `_Alignof`, `__alignof` for
///   the GNU spellings.
static const char *traitName(Keyword spelling) {
  switch (spelling) {
  case KW_sizeof:
    return "sizeof";
  case KW__Alignof:
    return "alignof";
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
  TypeKind k = QualType_kind(t);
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
  if (!QualType_isComplete(t)) {
    StringBuffer sb;
    StringBuffer_init(&sb);
    QualType_printQuoted(t, &sb);
    SourceMgr_reportError(
        s->sm,
        loc,
        "invalid application of '%s' to an incomplete type %s",
        traitName(spelling),
        sb.data);
    StringBuffer_done(&sb);
    Sema_noteIncompleteType(s, t);
    return false;
  }
  return true;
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
  Expr *e = Expr_create(s->alloc, traitKind(spelling), sizeType(s), range, kwLoc);
  e->u.trait.spelling = spelling;
  e->u.trait.isType = true;
  e->u.trait.argType = type;
  return finish(e);
}

Expr *Sema_actOnTraitExpr(Sema *s, Keyword spelling, SMLoc kwLoc, Expr *operand) {
  if (spelling == KW__Alignof) {
    SourceMgr_reportWarning(
        s->sm, kwLoc, WARN_ALIGNOF_EXPR, "'_Alignof' applied to an expression is a GNU extension");
  }
  if (!operand)
    return NULL;
  if (!checkTraitOperand(s, spelling, kwLoc, operand->type))
    return NULL;
  SMRange range = {kwLoc, operand->range.end};
  Expr *e = Expr_create(s->alloc, traitKind(spelling), sizeType(s), range, kwLoc);
  e->u.trait.spelling = spelling;
  e->u.trait.isType = false;
  e->u.trait.argType = operand->type;
  e->u.trait.argExpr = operand;
  return finish(e);
}
