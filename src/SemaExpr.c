/// \file SemaExpr.c
/// The typed expression trees: literals and their types, the unary, binary and conditional
/// operators with C's conversions as nodes of their own (arithmetic and pointer operands), and
/// `sizeof` and `_Alignof`, with Clang 18's diagnostics. References, postfix operators and
/// assignments are SemaExprRef.c's, casts and conversions SemaConvert.c's, builtins
/// SemaBuiltin.c's; their evaluation is SemaConst.c's.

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
  case EXPR_ASSIGN:
    return e->u.assign.op == EXPR_OP_ASSIGN && Expr_hasFlag(e->u.assign.rhs, EXPR_FLAG_BOOLEAN);
  case EXPR_CONDITIONAL:
    return Expr_hasFlag(e->u.conditional.lhs, EXPR_FLAG_BOOLEAN) &&
        Expr_hasFlag(e->u.conditional.rhs, EXPR_FLAG_BOOLEAN);
  case EXPR_GENERIC:
    return Expr_hasFlag(e->u.generic.assocs[e->u.generic.selected].expr, EXPR_FLAG_BOOLEAN);
  case EXPR_CHOOSE:
    return Expr_hasFlag(
        e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs, EXPR_FLAG_BOOLEAN);
  default:
    return false;
  }
}

/// \param e A node whose children are complete.
/// \return whether an unused value of it draws no warning (see EXPR_FLAG_UNUSED_QUIET).
static bool isUnusedQuiet(const Expr *e) {
  // A volatile object is read.
  if (e->category == VALUE_LVALUE && (QualType_quals(e->type) & QUAL_VOLATILE))
    return true;
  switch (e->kind) {
  case EXPR_PAREN:
    return Expr_hasFlag(e->u.paren.sub, EXPR_FLAG_UNUSED_QUIET);
  case EXPR_IMPLICIT_CAST:
    return Expr_hasFlag(e->u.cast.operand, EXPR_FLAG_UNUSED_QUIET);
  case EXPR_CAST:
    // A cast to void says that the value is discarded.
    return e->u.cast.castKind == CAST_TO_VOID;
  case EXPR_UNARY:
    switch (e->u.unary.op) {
    case EXPR_OP_PRE_INC:
    case EXPR_OP_PRE_DEC:
    case EXPR_OP_POST_INC:
    case EXPR_OP_POST_DEC:
      return true;
    case EXPR_OP_EXTENSION:
      return Expr_hasFlag(e->u.unary.operand, EXPR_FLAG_UNUSED_QUIET);
    default:
      return false;
    }
  case EXPR_ASSIGN:
  case EXPR_CALL:
    return true;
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
  case EXPR_GENERIC:
    return Expr_hasFlag(e->u.generic.assocs[e->u.generic.selected].expr, EXPR_FLAG_UNUSED_QUIET);
  case EXPR_CHOOSE:
    return Expr_hasFlag(
        e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs, EXPR_FLAG_UNUSED_QUIET);
  default:
    return false;
  }
}

/// \param e A node whose children are complete.
/// \return whether it is never a constant (see EXPR_FLAG_NEVER_CONSTANT).
static bool isNeverConstant(const Expr *e) {
  const unsigned never = EXPR_FLAG_NEVER_CONSTANT;
  switch (e->kind) {
  case EXPR_PAREN:
    return Expr_hasFlag(e->u.paren.sub, never);
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    return !QualType_isArithmeticType(e->type) ||
        !QualType_isArithmeticType(e->u.cast.operand->type) ||
        Expr_hasFlag(e->u.cast.operand, never);
  case EXPR_UNARY:
    switch (e->u.unary.op) {
    case EXPR_OP_ADDR:
    case EXPR_OP_DEREF:
    case EXPR_OP_PRE_INC:
    case EXPR_OP_PRE_DEC:
    case EXPR_OP_POST_INC:
    case EXPR_OP_POST_DEC:
      return true;
    default:
      return Expr_hasFlag(e->u.unary.operand, never);
    }
  case EXPR_BINARY:
    if (e->u.binary.op == EXPR_OP_LAND || e->u.binary.op == EXPR_OP_LOR)
      return Expr_hasFlag(e->u.binary.lhs, never);
    return Expr_hasFlag(e->u.binary.lhs, never) || Expr_hasFlag(e->u.binary.rhs, never);
  case EXPR_CONDITIONAL:
    return Expr_hasFlag(e->u.conditional.cond, never);
  case EXPR_DECL_REF:
  case EXPR_OVERLOAD_REF:
  case EXPR_STRING_LITERAL:
  case EXPR_SUBSCRIPT:
  case EXPR_MEMBER:
  case EXPR_ASSIGN:
  case EXPR_VA_ARG:
  case EXPR_PREDEFINED:
    return true;
  case EXPR_CALL:
    return !Expr_builtinCallee(e);
  case EXPR_GENERIC:
    return Expr_hasFlag(e->u.generic.assocs[e->u.generic.selected].expr, never);
  case EXPR_CHOOSE:
    return Expr_hasFlag(e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs, never);
  case EXPR_OFFSETOF:
    for (unsigned i = 0; i < e->u.offsetOf.count; ++i) {
      if (e->u.offsetOf.comps[i].kind == OFFSETOF_ARRAY &&
          Expr_hasFlag(e->u.offsetOf.comps[i].index, never))
        return true;
    }
    return false;
  default:
    return false;
  }
}

Expr *Sema_finishExpr(Expr *e) {
  e->flags = (unsigned char)((isBooleanValued(e) ? EXPR_FLAG_BOOLEAN : 0) |
                             (isUnusedQuiet(e) ? EXPR_FLAG_UNUSED_QUIET : 0) |
                             (isNeverConstant(e) ? EXPR_FLAG_NEVER_CONSTANT : 0));
  return e;
}

/// Set the flags of a node whose children are complete (see Sema_finishExpr()).
///
/// \param e The node.
/// \return \p e.
static Expr *finish(Expr *e) {
  return Sema_finishExpr(e);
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
    ConstValue v;
    ConstValue_initInt(&v, tt, t, Int128_fromU64(hostmax_to_uintmax_t(tok->u.intConst.value)));
    e->u.intLiteral.value = ConstValue_int(&v);
    return finish(e);
  }
  case CTOK_FLOAT_CONST: {
    char suffix = tok->u.floatConst.suffix;
    QualType t = builtin(
        s,
        suffix == 'f'       ? TY_FLOAT
            : suffix == 'L' ? TY_LDOUBLE
            : suffix == 'h' ? TY_FLOAT16
                            : TY_DOUBLE);
    e = Expr_create(s->alloc, EXPR_FLOAT_LITERAL, t, tok->range, tok->range.start);
    ConstValue *v = BumpAlloc_alloc(s->alloc, sizeof(ConstValue));
    ConstValue_fromFloatLiteral(tt, tok->range, t, v);
    e->u.floatLiteral.value = v;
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
    e->u.intLiteral.encoding = (unsigned char)encoding;
    ConstValue cv;
    ConstValue_initInt(&cv, tt, t, value);
    e->u.intLiteral.value = ConstValue_int(&cv);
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
  *value = e->u.intLiteral.value.lo;
  return true;
}

// ---------------------------------------------------------------------------------------------
// Parentheses

void Sema_reportUnsupportedExpr(Sema *s, SMLoc loc) {
  SourceMgr_reportError(s->sm, loc, "expressions of this kind are not supported yet");
}

Expr *Sema_actOnParen(Sema *s, Expr *sub, SMRange range) {
  if (!sub)
    return NULL;
  Expr *e = Expr_create(s->alloc, EXPR_PAREN, sub->type, range, range.start);
  e->category = sub->category;
  e->u.paren.sub = sub;
  return finish(e);
}

Expr *Sema_convertToBool(Sema *s, Expr *e) {
  QualType b = builtin(s, TY_BOOL);
  if (QualType_isSame(e->type, b))
    return e;
  CastKind kind = Sema_prepareScalarCast(s, &e, b);
  return Sema_implicitCast(s, e, b, kind);
}

// ---------------------------------------------------------------------------------------------
// Operators

/// \param t A type.
/// \return whether it is a pointer type.
static bool isPointer(QualType t) {
  return QualType_kind(t) == TY_POINTER;
}

Expr *Sema_actOnUnary(Sema *s, ExprOp op, SMLoc opLoc, Expr *operand) {
  if (!operand)
    return NULL;
  QualType type;
  ValueCategory category = VALUE_RVALUE;
  switch (op) {
  case EXPR_OP_ADDR:
    return Sema_actOnAddressOf(s, opLoc, operand);
  case EXPR_OP_DEREF:
    return Sema_actOnDeref(s, opLoc, operand);
  case EXPR_OP_PRE_INC:
  case EXPR_OP_PRE_DEC:
    return Sema_actOnIncDec(s, op, (SMRange){opLoc, opLoc}, operand);
  case EXPR_OP_PLUS:
  case EXPR_OP_MINUS:
    operand = Sema_usualUnaryConversion(s, operand);
    if (operand && !QualType_isArithmeticType(operand->type)) {
      Sema_error(s, opLoc, "invalid argument type %T to unary expression", operand->type);
      return NULL;
    }
    break;
  case EXPR_OP_NOT:
    operand = Sema_usualUnaryConversion(s, operand);
    if (operand && !QualType_isIntegerType(operand->type) &&
        QualType_kind(operand->type) != TY_COMPLEX) {
      Sema_error(s, opLoc, "invalid argument type %T to unary expression", operand->type);
      return NULL;
    }
    break;
  case EXPR_OP_LNOT:
    operand = Sema_defaultConversion(s, operand);
    if (operand && !Sema_isScalarType(operand->type)) {
      Sema_error(s, opLoc, "invalid argument type %T to unary expression", operand->type);
      return NULL;
    }
    break;
  case EXPR_OP_EXTENSION:
    category = operand->category;
    break;
  default:
    assert(false && "not a unary operator");
    return NULL;
  }
  if (!operand)
    return NULL;
  type = op == EXPR_OP_LNOT ? builtin(s, TY_INT) : operand->type;
  SMRange range = {opLoc, operand->range.end};
  Expr *e = Expr_create(s->alloc, EXPR_UNARY, type, range, opLoc);
  e->category = category;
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
  Sema_error(s, loc, "invalid operands to binary expression (%T and %T)", lhs->type, rhs->type);
}

/// The operands of a comparison of which one is a pointer, as Clang converts them: a null
/// pointer constant, or an integer, to the pointer's type; of two pointers to different types,
/// the right one to the type of the left one, unless the left one is a null pointer constant.
///
/// \param s The state.
/// \param lhs The left operand, converted, replaced by its conversion.
/// \param rhs The right operand, converted, replaced by its conversion.
/// \return false if the operands cannot be compared.
static bool convertComparedPointers(Sema *s, Expr **lhs, Expr **rhs) {
  bool lp = isPointer((*lhs)->type), rp = isPointer((*rhs)->type);
  if (lp && rp) {
    if (QualType_isSame((*lhs)->type, (*rhs)->type))
      return true;
    if (Sema_isNullPointerConstant(s, *lhs) && !Sema_isNullPointerConstant(s, *rhs))
      *lhs = Sema_implicitCast(s, *lhs, (*rhs)->type, CAST_BITCAST);
    else
      *rhs = Sema_implicitCast(s, *rhs, (*lhs)->type, CAST_BITCAST);
    return true;
  }
  Expr **ptr = lp ? lhs : rhs, **other = lp ? rhs : lhs;
  if (!QualType_isIntegerType((*other)->type))
    return false;
  CastKind kind =
      Sema_isNullPointerConstant(s, *other) ? CAST_NULL_TO_POINTER : CAST_INTEGRAL_TO_POINTER;
  *other = Sema_implicitCast(s, *other, (*ptr)->type, kind);
  return true;
}

/// The type of an additive operator with a pointer operand (C11 6.5.6): a pointer plus or minus
/// an integer is of the pointer's type; the difference of two pointers is ptrdiff_t.
///
/// \param s The state.
/// \param op EXPR_OP_ADD or EXPR_OP_SUB.
/// \param lhs The left operand, converted.
/// \param rhs The right operand, converted.
/// \param type Receives the type.
/// \return false if the operands are not of these forms.
static bool
pointerArithmetic(Sema *s, ExprOp op, const Expr *lhs, const Expr *rhs, QualType *type) {
  bool lp = isPointer(lhs->type), rp = isPointer(rhs->type);
  if (lp && QualType_isIntegerType(rhs->type)) {
    *type = lhs->type;
    return true;
  }
  if (op == EXPR_OP_ADD && rp && QualType_isIntegerType(lhs->type)) {
    *type = rhs->type;
    return true;
  }
  if (op == EXPR_OP_SUB && lp && rp) {
    *type = Sema_targetIntType(s, TypeTable_target(s->types)->ptrdiffType);
    return true;
  }
  return false;
}

/// Make a binary operator node.
///
/// \param s The state.
/// \param op The operator.
/// \param opLoc Where it is.
/// \param type Its type.
/// \param lhs The left operand, converted.
/// \param rhs The right operand, converted.
/// \return the node.
static Expr *makeBinary(Sema *s, ExprOp op, SMLoc opLoc, QualType type, Expr *lhs, Expr *rhs) {
  Expr *e = Expr_create(s->alloc, EXPR_BINARY, type, Sema_spanning(lhs, rhs), opLoc);
  e->u.binary.op = op;
  e->u.binary.lhs = lhs;
  e->u.binary.rhs = rhs;
  return finish(e);
}

/// The operands of a binary operator other than the comma (C11 6.5.5-6.5.14), converted by
/// Sema_usualUnaryConversion(): checks their types (arithmetic, integer, scalar, or the pointer
/// forms of the additive, relational and equality operators), converts them as the operator
/// does, and gives the type of the result, with Clang's warnings about the operands (but for a
/// compound assignment those about the forms of the operands, `2 ^ 3` and `!x & y`). An operand
/// of the wrong type is Clang's `invalid operands to binary expression ('T1' and 'T2')` at the
/// operator.
///
/// \param s The state.
/// \param op The operator, from EXPR_OP_MUL to EXPR_OP_LOR.
/// \param opLoc Where it is.
/// \param lhsp The left operand, replaced by its conversion.
/// \param rhsp The right operand, replaced by its conversion.
/// \param compound Whether it is the operation of a compound assignment.
/// \return the type of the result; a NULL type after the error.
static QualType
checkOperands(Sema *s, ExprOp op, SMLoc opLoc, Expr **lhsp, Expr **rhsp, bool compound) {
  Expr *lhs = *lhsp, *rhs = *rhsp;
  QualType none = {NULL, 0};
  QualType type = none;
  bool arith = QualType_isArithmeticType(lhs->type) && QualType_isArithmeticType(rhs->type);
  bool integers = QualType_isIntegerType(lhs->type) && QualType_isIntegerType(rhs->type);
  switch (op) {
  case EXPR_OP_MUL:
  case EXPR_OP_DIV:
    if (!arith)
      break;
    type = Sema_usualArithmetic(s, &lhs, &rhs);
    break;
  case EXPR_OP_ADD:
  case EXPR_OP_SUB:
    if (arith)
      type = Sema_usualArithmetic(s, &lhs, &rhs);
    else
      pointerArithmetic(s, op, lhs, rhs, &type);
    break;
  case EXPR_OP_REM:
  case EXPR_OP_AND:
  case EXPR_OP_XOR:
  case EXPR_OP_OR:
    if (op == EXPR_OP_AND && !compound)
      Sema_warnLogicalNot(s, op, lhs, rhs);
    if (!integers)
      break;
    type = Sema_usualArithmetic(s, &lhs, &rhs);
    if (op == EXPR_OP_XOR && !compound)
      Sema_warnXorAsPow(s, opLoc, lhs, rhs);
    break;
  case EXPR_OP_SHL:
  case EXPR_OP_SHR:
    if (!integers)
      break;
    type = lhs->type;
    if (op == EXPR_OP_SHL)
      Sema_warnShiftOverflow(s, opLoc, lhs, rhs);
    break;
  case EXPR_OP_LT:
  case EXPR_OP_GT:
  case EXPR_OP_LE:
  case EXPR_OP_GE:
  case EXPR_OP_EQ:
  case EXPR_OP_NE:
    Sema_warnLogicalNot(s, op, lhs, rhs);
    if (arith)
      Sema_usualArithmetic(s, &lhs, &rhs);
    else if (
        !(isPointer(lhs->type) || isPointer(rhs->type)) || !convertComparedPointers(s, &lhs, &rhs))
      break;
    type = builtin(s, TY_INT);
    break;
  case EXPR_OP_LAND:
  case EXPR_OP_LOR:
    if (!Sema_isScalarType(lhs->type) || !Sema_isScalarType(rhs->type))
      break;
    type = builtin(s, TY_INT);
    break;
  default:
    assert(false && "not an arithmetic binary operator");
    break;
  }
  *lhsp = lhs;
  *rhsp = rhs;
  if (!type.type)
    invalidOperands(s, opLoc, lhs, rhs);
  return type;
}

QualType Sema_checkCompoundOperands(Sema *s, ExprOp op, SMLoc opLoc, Expr **lhs, Expr **rhs) {
  return checkOperands(s, op, opLoc, lhs, rhs, true);
}

Expr *Sema_actOnBinary(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs) {
  if (!lhs || !rhs)
    return NULL;
  Sema_warnPrecedence(s, op, opLoc, lhs, rhs);
  if (op == EXPR_OP_COMMA) {
    lhs = Sema_defaultConversion(s, lhs);
    rhs = Sema_defaultConversion(s, rhs);
    if (!lhs || !rhs)
      return NULL;
    Sema_warnUnusedLeft(s, lhs);
    return makeBinary(s, op, opLoc, rhs->type, lhs, rhs);
  }
  if (op == EXPR_OP_LAND || op == EXPR_OP_LOR)
    Sema_warnConstantLogicalOperand(s, op, opLoc, lhs, rhs);
  lhs = Sema_usualUnaryConversion(s, lhs);
  rhs = Sema_usualUnaryConversion(s, rhs);
  if (!lhs || !rhs)
    return NULL;
  QualType type = checkOperands(s, op, opLoc, &lhs, &rhs, false);
  if (!type.type)
    return NULL;
  return makeBinary(s, op, opLoc, type, lhs, rhs);
}

/// \param t A pointer type.
/// \return whether it points to `void`.
static bool isVoidPointer(QualType t) {
  return QualType_kind(PointerType_pointee(t)) == TY_VOID;
}

/// The type of the conditional operator on two operands converted by
/// Sema_usualUnaryConversion() (C11 6.5.15p3-6, as Clang decides it), converting them to it.
///
/// \param s The state.
/// \param questionLoc The `?`.
/// \param lhs The second operand, replaced by its conversion.
/// \param rhs The third operand, replaced by its conversion.
/// \param type Receives the type.
/// \return false after an error.
static bool conditionalType(Sema *s, SMLoc questionLoc, Expr **lhs, Expr **rhs, QualType *type) {
  QualType lt = (*lhs)->type, rt = (*rhs)->type;
  TypeKind lk = QualType_kind(lt), rk = QualType_kind(rt);
  if (QualType_isArithmeticType(lt) && QualType_isArithmeticType(rt)) {
    *type = Sema_usualArithmetic(s, lhs, rhs);
    return true;
  }
  if ((lk == TY_STRUCT || lk == TY_UNION) &&
      QualType_isSame(QualType_unqualified(lt), QualType_unqualified(rt))) {
    *type = QualType_unqualified(lt);
    return true;
  }
  if (lk == TY_VOID || rk == TY_VOID) {
    *type = builtin(s, TY_VOID);
    if (lk != TY_VOID)
      *lhs = Sema_implicitCast(s, *lhs, *type, CAST_TO_VOID);
    if (rk != TY_VOID)
      *rhs = Sema_implicitCast(s, *rhs, *type, CAST_TO_VOID);
    return true;
  }
  // C11 6.5.15p6: with a null pointer constant, the type of the other operand.
  if (lk == TY_POINTER && Sema_isNullPointerConstant(s, *rhs)) {
    *type = lt;
    *rhs = Sema_implicitCast(s, *rhs, lt, CAST_NULL_TO_POINTER);
    return true;
  }
  if (rk == TY_POINTER && Sema_isNullPointerConstant(s, *lhs)) {
    *type = rt;
    *lhs = Sema_implicitCast(s, *lhs, rt, CAST_NULL_TO_POINTER);
    return true;
  }
  if (lk == TY_POINTER && rk == TY_POINTER) {
    QualType lp = PointerType_pointee(lt), rp = PointerType_pointee(rt);
    unsigned quals = QualType_quals(lp) | QualType_quals(rp);
    QualType pointee;
    if (isVoidPointer(lt) || isVoidPointer(rt))
      pointee = builtin(s, TY_VOID);
    else if (QualType_compatible(QualType_unqualified(lp), QualType_unqualified(rp)))
      pointee = TypeTable_composite(s->types, QualType_unqualified(lp), QualType_unqualified(rp));
    else
      pointee = builtin(s, TY_VOID);
    QualType common = Sema_pointerTo(s, QualType_withQuals(pointee, quals));
    if (QualType_isSame(lt, common) && QualType_isSame(rt, common)) {
      *type = lt;
      return true;
    }
    *type = common;
    *lhs = Sema_implicitCast(s, *lhs, common, CAST_BITCAST);
    *rhs = Sema_implicitCast(s, *rhs, common, CAST_BITCAST);
    return true;
  }
  if (lk == TY_POINTER || rk == TY_POINTER) {
    Expr **ptr = lk == TY_POINTER ? lhs : rhs, **other = lk == TY_POINTER ? rhs : lhs;
    if (QualType_isIntegerType((*other)->type)) {
      *type = (*ptr)->type;
      CastKind kind =
          Sema_isNullPointerConstant(s, *other) ? CAST_NULL_TO_POINTER : CAST_INTEGRAL_TO_POINTER;
      *other = Sema_implicitCast(s, *other, *type, kind);
      return true;
    }
  }
  Sema_error(s, questionLoc, "incompatible operand types (%T and %T)", lt, rt);
  return false;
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
  Sema_warnCondition(s, cond);
  cond = Sema_usualUnaryConversion(s, cond);
  lhs = Sema_usualUnaryConversion(s, lhs);
  rhs = Sema_usualUnaryConversion(s, rhs);
  if (!cond || !lhs || !rhs)
    return NULL;
  if (!Sema_isScalarType(cond->type)) {
    Sema_error(
        s, questionLoc, "used type %T where arithmetic or pointer type is required", cond->type);
    return NULL;
  }
  QualType type;
  if (!conditionalType(s, questionLoc, &lhs, &rhs, &type))
    return NULL;
  Expr *e = Expr_create(s->alloc, EXPR_CONDITIONAL, type, Sema_spanning(cond, rhs), questionLoc);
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
  // The condition's value, converted, is the second operand: only the third is converted here.
  cond = Sema_usualUnaryConversion(s, cond);
  rhs = Sema_usualUnaryConversion(s, rhs);
  if (!cond || !rhs)
    return NULL;
  if (!Sema_isScalarType(cond->type)) {
    Sema_error(
        s, questionLoc, "used type %T where arithmetic or pointer type is required", cond->type);
    return NULL;
  }
  Expr *middle = cond;
  QualType type;
  if (!conditionalType(s, questionLoc, &middle, &rhs, &type))
    return NULL;
  Expr *e = Expr_create(s->alloc, EXPR_CONDITIONAL, type, Sema_spanning(cond, rhs), questionLoc);
  e->u.conditional.cond = cond;
  e->u.conditional.lhs = NULL;
  e->u.conditional.rhs = rhs;
  e->u.conditional.colonLoc = colonLoc;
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
    Sema_error(
        s, loc, "invalid application of '%s' to an incomplete type %T", traitName(spelling), t);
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
  if (!operand || !Sema_checkUnevaluatedOperand(s, operand))
    return NULL;
  if (Expr_bitField(operand)) {
    SourceMgr_reportError(
        s->sm,
        operand->range.start,
        "invalid application of '%s' to bit-field",
        traitName(spelling));
    return NULL;
  }
  if (!checkTraitOperand(s, spelling, operand->range.start, operand->type))
    return NULL;
  SMRange range = {kwLoc, operand->range.end};
  Expr *e = Expr_create(s->alloc, traitKind(spelling), sizeType(s), range, kwLoc);
  e->u.trait.spelling = spelling;
  e->u.trait.isType = false;
  e->u.trait.argType = operand->type;
  e->u.trait.argExpr = operand;
  return finish(e);
}
