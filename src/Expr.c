/// \file Expr.c
/// The allocation of expression nodes, the names of their operators and conversions, and the
/// questions about a tree that do not need sema.

#include "Expr.h"

#include "Decl.h"

#include <assert.h>
#include <string.h>

/// \param kind A node kind.
/// \return the size of the member of Expr::u that a node of that kind uses.
static size_t payloadSize(ExprKind kind) {
  Expr *e = NULL;
  switch (kind) {
  case EXPR_INT_LITERAL:
  case EXPR_CHAR_LITERAL:
    return sizeof(e->u.intLiteral);
  case EXPR_FLOAT_LITERAL:
    return sizeof(e->u.floatLiteral);
  case EXPR_ENUM_CONST:
    return sizeof(e->u.enumConst);
  case EXPR_PAREN:
    return sizeof(e->u.paren);
  case EXPR_UNARY:
    return sizeof(e->u.unary);
  case EXPR_BINARY:
    return sizeof(e->u.binary);
  case EXPR_CONDITIONAL:
    return sizeof(e->u.conditional);
  case EXPR_OPAQUE_VALUE:
    return sizeof(e->u.opaque);
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    return sizeof(e->u.cast);
  case EXPR_SIZEOF:
  case EXPR_ALIGNOF:
    return sizeof(e->u.trait);
  case EXPR_DECL_REF:
  case EXPR_OVERLOAD_REF:
    return sizeof(e->u.declRef);
  case EXPR_STRING_LITERAL:
    return sizeof(e->u.string);
  case EXPR_SUBSCRIPT:
    return sizeof(e->u.subscript);
  case EXPR_CALL:
    return sizeof(e->u.call);
  case EXPR_MEMBER:
    return sizeof(e->u.member);
  case EXPR_ASSIGN:
    return sizeof(e->u.assign);
  case EXPR_GENERIC:
    return sizeof(e->u.generic);
  case EXPR_CHOOSE:
    return sizeof(e->u.choose);
  case EXPR_OFFSETOF:
    return sizeof(e->u.offsetOf);
  case EXPR_TYPES_COMPATIBLE:
    return sizeof(e->u.typesCompatible);
  case EXPR_VA_ARG:
    return sizeof(e->u.vaArg);
  case EXPR_PREDEFINED:
    return sizeof(e->u.predefined);
  case EXPR_TRANSPARENT_UNION:
    return sizeof(e->u.unionArg);
  case EXPR_COMPOUND_LITERAL:
    return sizeof(e->u.compound);
  case EXPR_RECOVERY:
    return sizeof(e->u.recovery);
  }
  assert(false && "unknown expression kind");
  return sizeof(e->u);
}

Expr *Expr_create(BumpAlloc *alloc, ExprKind kind, QualType type, SMRange range, SMLoc loc) {
  size_t size = offsetof(Expr, u) + payloadSize(kind);
  Expr *e = BumpAlloc_alloc(alloc, size);
  memset(e, 0, size);
  e->kind = kind;
  e->category = VALUE_RVALUE;
  e->type = type;
  e->range = range;
  e->loc = loc;
  return e;
}

void Expr_constValue(const Expr *e, TypeTable *tt, ConstValue *out) {
  if (e->kind == EXPR_FLOAT_LITERAL) {
    *out = *e->u.floatLiteral.value;
    return;
  }
  assert(
      (e->kind == EXPR_INT_LITERAL || e->kind == EXPR_CHAR_LITERAL || e->kind == EXPR_ENUM_CONST) &&
      "not a literal");
  ConstValue_initInt(out, tt, e->type, Expr_intValue(e));
}

const char *ExprOp_spelling(ExprOp op) {
  switch (op) {
  case EXPR_OP_PLUS:
  case EXPR_OP_ADD:
    return "+";
  case EXPR_OP_MINUS:
  case EXPR_OP_SUB:
    return "-";
  case EXPR_OP_NOT:
    return "~";
  case EXPR_OP_LNOT:
    return "!";
  case EXPR_OP_EXTENSION:
    return "__extension__";
  case EXPR_OP_ADDR:
    return "&";
  case EXPR_OP_DEREF:
    return "*";
  case EXPR_OP_PRE_INC:
  case EXPR_OP_POST_INC:
    return "++";
  case EXPR_OP_PRE_DEC:
  case EXPR_OP_POST_DEC:
    return "--";
  case EXPR_OP_MUL:
    return "*";
  case EXPR_OP_DIV:
    return "/";
  case EXPR_OP_REM:
    return "%";
  case EXPR_OP_SHL:
    return "<<";
  case EXPR_OP_SHR:
    return ">>";
  case EXPR_OP_LT:
    return "<";
  case EXPR_OP_GT:
    return ">";
  case EXPR_OP_LE:
    return "<=";
  case EXPR_OP_GE:
    return ">=";
  case EXPR_OP_EQ:
    return "==";
  case EXPR_OP_NE:
    return "!=";
  case EXPR_OP_AND:
    return "&";
  case EXPR_OP_XOR:
    return "^";
  case EXPR_OP_OR:
    return "|";
  case EXPR_OP_LAND:
    return "&&";
  case EXPR_OP_LOR:
    return "||";
  case EXPR_OP_COMMA:
    return ",";
  case EXPR_OP_ASSIGN:
    return "=";
  case EXPR_OP_MUL_ASSIGN:
    return "*=";
  case EXPR_OP_DIV_ASSIGN:
    return "/=";
  case EXPR_OP_REM_ASSIGN:
    return "%=";
  case EXPR_OP_ADD_ASSIGN:
    return "+=";
  case EXPR_OP_SUB_ASSIGN:
    return "-=";
  case EXPR_OP_SHL_ASSIGN:
    return "<<=";
  case EXPR_OP_SHR_ASSIGN:
    return ">>=";
  case EXPR_OP_AND_ASSIGN:
    return "&=";
  case EXPR_OP_XOR_ASSIGN:
    return "^=";
  case EXPR_OP_OR_ASSIGN:
    return "|=";
  }
  assert(false && "unknown operator");
  return "?";
}

const char *PredefinedKind_name(PredefinedKind kind) {
  switch (kind) {
  case PREDEFINED_FUNC:
    return "__func__";
  case PREDEFINED_FUNCTION:
    return "__FUNCTION__";
  case PREDEFINED_PRETTY_FUNCTION:
    return "__PRETTY_FUNCTION__";
  }
  return "?";
}

ExprOp ExprOp_compoundBinary(ExprOp op) {
  switch (op) {
  case EXPR_OP_MUL_ASSIGN:
    return EXPR_OP_MUL;
  case EXPR_OP_DIV_ASSIGN:
    return EXPR_OP_DIV;
  case EXPR_OP_REM_ASSIGN:
    return EXPR_OP_REM;
  case EXPR_OP_ADD_ASSIGN:
    return EXPR_OP_ADD;
  case EXPR_OP_SUB_ASSIGN:
    return EXPR_OP_SUB;
  case EXPR_OP_SHL_ASSIGN:
    return EXPR_OP_SHL;
  case EXPR_OP_SHR_ASSIGN:
    return EXPR_OP_SHR;
  case EXPR_OP_AND_ASSIGN:
    return EXPR_OP_AND;
  case EXPR_OP_XOR_ASSIGN:
    return EXPR_OP_XOR;
  case EXPR_OP_OR_ASSIGN:
    return EXPR_OP_OR;
  default:
    assert(false && "not a compound assignment");
    return EXPR_OP_ADD;
  }
}

const char *CastKind_name(CastKind kind) {
  switch (kind) {
  case CAST_NOOP:
    return "NoOp";
  case CAST_INTEGRAL:
    return "IntegralCast";
  case CAST_INTEGRAL_TO_BOOLEAN:
    return "IntegralToBoolean";
  case CAST_INTEGRAL_TO_FLOATING:
    return "IntegralToFloating";
  case CAST_FLOATING_TO_INTEGRAL:
    return "FloatingToIntegral";
  case CAST_FLOATING_TO_BOOLEAN:
    return "FloatingToBoolean";
  case CAST_FLOATING:
    return "FloatingCast";
  case CAST_LVALUE_TO_RVALUE:
    return "LValueToRValue";
  case CAST_ATOMIC_TO_NON_ATOMIC:
    return "AtomicToNonAtomic";
  case CAST_NON_ATOMIC_TO_ATOMIC:
    return "NonAtomicToAtomic";
  case CAST_ARRAY_TO_POINTER_DECAY:
    return "ArrayToPointerDecay";
  case CAST_FUNCTION_TO_POINTER_DECAY:
    return "FunctionToPointerDecay";
  case CAST_BUILTIN_FN_TO_FN_PTR:
    return "BuiltinFnToFnPtr";
  case CAST_NULL_TO_POINTER:
    return "NullToPointer";
  case CAST_BITCAST:
    return "BitCast";
  case CAST_POINTER_TO_BOOLEAN:
    return "PointerToBoolean";
  case CAST_POINTER_TO_INTEGRAL:
    return "PointerToIntegral";
  case CAST_INTEGRAL_TO_POINTER:
    return "IntegralToPointer";
  case CAST_TO_VOID:
    return "ToVoid";
  case CAST_TO_UNION:
    return "ToUnion";
  case CAST_FLOATING_REAL_TO_COMPLEX:
    return "FloatingRealToComplex";
  case CAST_FLOATING_COMPLEX_TO_REAL:
    return "FloatingComplexToReal";
  case CAST_FLOATING_COMPLEX_TO_BOOLEAN:
    return "FloatingComplexToBoolean";
  case CAST_FLOATING_COMPLEX:
    return "FloatingComplexCast";
  case CAST_FLOATING_COMPLEX_TO_INTEGRAL_COMPLEX:
    return "FloatingComplexToIntegralComplex";
  case CAST_INTEGRAL_REAL_TO_COMPLEX:
    return "IntegralRealToComplex";
  case CAST_INTEGRAL_COMPLEX_TO_REAL:
    return "IntegralComplexToReal";
  case CAST_INTEGRAL_COMPLEX_TO_BOOLEAN:
    return "IntegralComplexToBoolean";
  case CAST_INTEGRAL_COMPLEX:
    return "IntegralComplexCast";
  case CAST_INTEGRAL_COMPLEX_TO_FLOATING_COMPLEX:
    return "IntegralComplexToFloatingComplex";
  }
  assert(false && "unknown cast kind");
  return "?";
}

const Expr *Expr_ignoreParens(const Expr *e) {
  while (e->kind == EXPR_PAREN)
    e = e->u.paren.sub;
  return e;
}

const Expr *Expr_ignoreImpCasts(const Expr *e) {
  while (e->kind == EXPR_IMPLICIT_CAST)
    e = e->u.cast.operand;
  return e;
}

const Expr *Expr_ignoreParenImpCasts(const Expr *e) {
  for (;;) {
    if (e->kind == EXPR_PAREN)
      e = e->u.paren.sub;
    else if (e->kind == EXPR_IMPLICIT_CAST)
      e = e->u.cast.operand;
    else
      return e;
  }
}

const Decl *Expr_calleeDecl(const Expr *call) {
  const Expr *e = call->u.call.callee;
  for (;;) {
    e = Expr_ignoreParensAndSelections(e);
    if (e->kind == EXPR_IMPLICIT_CAST)
      e = e->u.cast.operand;
    else if (
        e->kind == EXPR_UNARY && (e->u.unary.op == EXPR_OP_DEREF || e->u.unary.op == EXPR_OP_ADDR))
      e = e->u.unary.operand;
    else
      break;
  }
  if (e->kind == EXPR_DECL_REF)
    return e->u.declRef.decl;
  if (e->kind == EXPR_MEMBER && e->u.member.record.type)
    return RecordType_member(e->u.member.record, e->u.member.memberIndex)->decl;
  return NULL;
}

Decl *Expr_builtinCallee(const Expr *e) {
  if (e->kind != EXPR_CALL)
    return NULL;
  const Expr *callee = e->u.call.callee;
  if (callee->kind != EXPR_IMPLICIT_CAST || callee->u.cast.castKind != CAST_BUILTIN_FN_TO_FN_PTR)
    return NULL;
  callee = Expr_ignoreParensAndSelections(callee->u.cast.operand);
  return callee->kind == EXPR_DECL_REF ? callee->u.declRef.decl : NULL;
}

const Expr *Expr_ignoreParensAndSelections(const Expr *e) {
  for (;;) {
    if (e->kind == EXPR_PAREN)
      e = e->u.paren.sub;
    else if (e->kind == EXPR_UNARY && e->u.unary.op == EXPR_OP_EXTENSION)
      e = e->u.unary.operand;
    else if (e->kind == EXPR_GENERIC)
      e = e->u.generic.assocs[e->u.generic.selected].expr;
    else if (e->kind == EXPR_CHOOSE)
      e = e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs;
    else
      return e;
  }
}

/// \param e An expression.
/// \return the member \p e accesses if it is a member access whose member is a bit-field; NULL
///   otherwise, also if it is unchecked.
static const RecordMember *accessedBitField(const Expr *e) {
  if (e->kind != EXPR_MEMBER || !e->u.member.record.type)
    return NULL;
  const RecordMember *m = RecordType_member(e->u.member.record, e->u.member.memberIndex);
  return m->bitWidth >= 0 ? m : NULL;
}

bool Expr_refersToBitField(const Expr *e) {
  e = Expr_ignoreParensAndSelections(e);
  return e->category == VALUE_LVALUE && accessedBitField(e);
}

const RecordMember *Expr_sourceBitField(const Expr *e) {
  for (;;) {
    e = Expr_ignoreParensAndSelections(e);
    if (e->kind == EXPR_IMPLICIT_CAST &&
        (e->u.cast.castKind == CAST_LVALUE_TO_RVALUE ||
         (e->u.cast.castKind == CAST_NOOP && e->category == VALUE_LVALUE)))
      e = e->u.cast.operand;
    else if (e->kind == EXPR_ASSIGN)
      e = e->u.assign.lhs;
    else if (e->kind == EXPR_BINARY && e->u.binary.op == EXPR_OP_COMMA)
      e = e->u.binary.rhs;
    else if (
        e->kind == EXPR_UNARY &&
        (e->u.unary.op == EXPR_OP_PRE_INC || e->u.unary.op == EXPR_OP_PRE_DEC))
      e = e->u.unary.operand;
    else
      return accessedBitField(e);
  }
}
