/// \file Expr.c
/// The allocation of expression nodes and the names of their operators and conversions.

#include "Expr.h"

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
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    return sizeof(e->u.cast);
  case EXPR_SIZEOF:
  case EXPR_ALIGNOF:
    return sizeof(e->u.trait);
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
  }
  assert(false && "unknown operator");
  return "?";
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
  }
  assert(false && "unknown cast kind");
  return "?";
}

const Expr *Expr_ignoreParens(const Expr *e) {
  while (e->kind == EXPR_PAREN)
    e = e->u.paren.sub;
  return e;
}
