/// \file SemaRecovery.c
/// The nodes of expressions with an error in them (Clang's recovery expressions): what stands for
/// an expression whose type its error leaves unknown, and what the operators make of an operand
/// that is not checked (see Expr_isUnchecked()): a node with the operands as written, none of
/// them converted, of which Clang reports only what the other operand says by itself.

#include "SemaExprInternal.h"

#include "GrowableBuffer.h"
#include "Init.h"

#include <string.h>

/// \param s The state.
/// \param items Pointers to expressions; NULL if \p count is 0.
/// \param count Their number.
/// \return a copy of the array in the compilation's arena; NULL if \p count is 0.
static Expr **copyExprs(Sema *s, Expr *const *items, size_t count) {
  if (!count)
    return NULL;
  Expr **copy = BumpAlloc_alloc(s->alloc, count * sizeof(Expr *));
  memcpy(copy, items, count * sizeof(Expr *));
  return copy;
}

Expr *Sema_recoveryExpr(Sema *s, SMRange range, SMLoc loc, Expr *const *subs, size_t count) {
  Expr *e = Expr_create(s->alloc, EXPR_RECOVERY, TypeTable_unknown(s->types), range, loc);
  e->category = VALUE_LVALUE;
  e->u.recovery.subs = copyExprs(s, subs, count);
  e->u.recovery.count = count;
  return Sema_finishExpr(e);
}

// ---------------------------------------------------------------------------------------------
// Operators

/// \param s The state.
/// \param e An expression.
/// \return false after the error for a builtin function that is not called; an overload set is
///   not reported.
static bool checkNotBuiltin(Sema *s, const Expr *e) {
  return Sema_overloadPlaceholder(e) || Sema_checkUnevaluatedOperand(s, e);
}

Expr *Sema_uncheckedUnary(Sema *s, ExprOp op, SMRange opRange, Expr *operand) {
  bool postfix = op == EXPR_OP_POST_INC || op == EXPR_OP_POST_DEC;
  QualType type = TypeTable_unknown(s->types);
  ValueCategory category = VALUE_RVALUE;
  if (op == EXPR_OP_LNOT) {
    type = Sema_builtinType(s, TY_INT);
  } else if (op == EXPR_OP_EXTENSION) {
    type = operand->type;
    category = operand->category;
  } else if (op == EXPR_OP_DEREF) {
    category = VALUE_LVALUE;
  }
  SMRange range = postfix ? (SMRange){operand->range.start, opRange.end}
                          : (SMRange){opRange.start, operand->range.end};
  Expr *e = Expr_create(s->alloc, EXPR_UNARY, type, range, opRange.start);
  e->category = category;
  e->u.unary.op = op;
  e->u.unary.operand = operand;
  return Sema_finishExpr(e);
}

Expr *Sema_uncheckedBinary(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs) {
  if (!Sema_checkUnevaluatedOperand(s, lhs) || !Sema_checkUnevaluatedOperand(s, rhs))
    return NULL;
  QualType type = TypeTable_unknown(s->types);
  if (op == EXPR_OP_COMMA)
    type = rhs->type;
  else if (op == EXPR_OP_LAND || op == EXPR_OP_LOR || ExprOp_isComparison(op))
    type = Sema_builtinType(s, TY_INT);
  Expr *e = Expr_create(s->alloc, EXPR_BINARY, type, Sema_spanning(lhs, rhs), opLoc);
  e->u.binary.op = op;
  e->u.binary.lhs = lhs;
  e->u.binary.rhs = rhs;
  return Sema_finishExpr(e);
}

Expr *Sema_uncheckedConditional(
    Sema *s,
    Expr *cond,
    SMLoc questionLoc,
    Expr *lhs,
    SMLoc colonLoc,
    Expr *rhs) {
  // What Clang checks of the operands first; an overload set is no error as the condition.
  if (!Sema_checkUnevaluatedOperand(s, lhs ? lhs : cond) || !Sema_checkUnevaluatedOperand(s, rhs))
    return NULL;
  if (lhs && !Expr_isUnchecked(cond) && !Sema_overloadPlaceholder(cond)) {
    Sema_warnCondition(s, cond);
    TypeKind k = QualType_kind(cond->type);
    if (k == TY_POINTER || k == TY_ARRAY || k == TY_FUNCTION)
      Sema_warnAlwaysNonNull(s, cond, -1, questionLoc);
  }
  Expr *e = Expr_create(
      s->alloc,
      EXPR_CONDITIONAL,
      TypeTable_unknown(s->types),
      Sema_spanning(cond, rhs),
      questionLoc);
  e->u.conditional.cond = cond;
  e->u.conditional.lhs = lhs;
  e->u.conditional.rhs = rhs;
  e->u.conditional.colonLoc = colonLoc;
  return Sema_finishExpr(e);
}

Expr *Sema_uncheckedAssign(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs) {
  if (!Sema_checkUnevaluatedOperand(s, lhs))
    return NULL;
  if (op == EXPR_OP_ASSIGN ? !checkNotBuiltin(s, rhs) : !Sema_checkUnevaluatedOperand(s, rhs))
    return NULL;
  QualType type = QualType_valueType(lhs->type);
  Expr *e = Expr_create(s->alloc, EXPR_ASSIGN, type, Sema_spanning(lhs, rhs), opLoc);
  e->u.assign.op = op;
  e->u.assign.lhs = lhs;
  e->u.assign.rhs = rhs;
  return Sema_finishExpr(e);
}

Expr *Sema_uncheckedSubscript(Sema *s, Expr *lhs, SMLoc lbracketLoc, Expr *rhs, SMRange rbracket) {
  lhs = Sema_defaultConversion(s, lhs);
  rhs = Sema_defaultConversion(s, rhs);
  if (!lhs || !rhs)
    return NULL;
  // Whatever the base is, a pointer or an integer, a checked index must be an integer.
  if (!Expr_isUnchecked(rhs) && !QualType_isIntegerType(rhs->type)) {
    SourceMgr_reportError(s->sm, lbracketLoc, "array subscript is not an integer");
    return NULL;
  }
  SMRange range = {lhs->range.start, rbracket.end};
  Expr *e =
      Expr_create(s->alloc, EXPR_SUBSCRIPT, TypeTable_unknown(s->types), range, lhs->range.start);
  e->category = VALUE_LVALUE;
  e->u.subscript.lhs = lhs;
  e->u.subscript.rhs = rhs;
  e->u.subscript.rbracketLoc = rbracket.start;
  return Sema_finishExpr(e);
}

Expr *Sema_uncheckedMember(Sema *s, Expr *base, bool arrow, const Ident *name, SMRange nameRange) {
  SMRange range = {base->range.start, nameRange.end};
  Expr *e = Expr_create(s->alloc, EXPR_MEMBER, TypeTable_unknown(s->types), range, nameRange.start);
  e->category = VALUE_LVALUE;
  e->u.member.base = base;
  e->u.member.name = name->name;
  e->u.member.arrow = arrow;
  return Sema_finishExpr(e);
}

bool Sema_hasUnchecked(Expr *const *items, unsigned count) {
  for (unsigned i = 0; i < count; ++i) {
    if (Expr_isUnchecked(items[i]))
      return true;
  }
  return false;
}

Expr *Sema_uncheckedCall(Sema *s, Expr *callee, Expr **args, unsigned count, SMRange rparen) {
  // Each one is reported.
  bool ok = true;
  for (unsigned i = 0; i < count; ++i)
    ok = checkNotBuiltin(s, args[i]) && ok;
  if (!ok)
    return NULL;
  SMRange range = {callee->range.start, rparen.end};
  Expr *e =
      Expr_create(s->alloc, EXPR_CALL, TypeTable_unknown(s->types), range, callee->range.start);
  e->u.call.callee = callee;
  e->u.call.args = copyExprs(s, args, count);
  e->u.call.argCount = count;
  return Sema_finishExpr(e);
}

Expr *Sema_uncheckedCast(Sema *s, SMLoc lparenLoc, QualType type, Expr *operand) {
  QualType to = QualType_valueType(type);
  SMRange range = {lparenLoc, operand->range.end};
  Expr *e = Expr_create(s->alloc, EXPR_CAST, to, range, lparenLoc);
  if (QualType_kind(to) == TY_FUNCTION)
    e->category = VALUE_FUNCTION;
  e->u.cast.castKind = QualType_kind(to) == TY_VOID ? CAST_TO_VOID : CAST_NOOP;
  e->u.cast.operand = operand;
  e->u.cast.writtenType = type;
  return Sema_finishExpr(e);
}

// ---------------------------------------------------------------------------------------------
// Initializer lists

/// \param index The expression of an index of a designator, or NULL.
/// \return the marks it gives the list: without its value, what the list initializes is not known.
static unsigned designatorMarks(const Expr *index) {
  if (Expr_hasFlag(index, EXPR_FLAG_VALUE_UNKNOWN))
    return EXPR_ERROR_MARKS;
  return index ? index->flags & EXPR_ERROR_MARKS : 0;
}

void Sema_finishInitList(InitList *list) {
  unsigned marks = 0;
  for (size_t i = 0; i < list->count; ++i) {
    const InitItem *item = &list->items[i];
    marks |= item->list ? item->list->errorMarks : item->expr->flags & EXPR_ERROR_MARKS;
    for (unsigned j = 0; j < item->desigCount; ++j)
      marks |=
          designatorMarks(item->desigs[j].firstExpr) | designatorMarks(item->desigs[j].lastExpr);
  }
  list->errorMarks = (unsigned char)marks;
}

Expr *Sema_uncheckedInitList(Sema *s, const InitList *list) {
  /// A list being walked.
  typedef struct Level {
    /// The list.
    const InitList *list;
    /// Its next item.
    size_t next;
  } Level;
  GrowableBuffer levels, subs;
  GrowableBuffer_init(&levels, 4 * sizeof(Level));
  GrowableBuffer_init(&subs, 8 * sizeof(Expr *));
  Level first = {list, 0};
  GrowableBuffer_append(&levels, &first, sizeof(first));
  while (levels.used) {
    Level *top = (Level *)(levels.data + levels.used) - 1;
    if (top->next == top->list->count) {
      levels.used -= sizeof(Level);
      continue;
    }
    const InitItem *item = &top->list->items[top->next++];
    if (item->list) {
      Level nested = {item->list, 0};
      GrowableBuffer_append(&levels, &nested, sizeof(nested));
    } else {
      GrowableBuffer_append(&subs, &item->expr, sizeof(item->expr));
    }
  }
  SMRange range = {list->lbrace, list->rbrace};
  Expr *e = Sema_recoveryExpr(
      s, range, list->lbrace, (Expr *const *)subs.data, subs.used / sizeof(Expr *));
  GrowableBuffer_done(&subs);
  GrowableBuffer_done(&levels);
  return e;
}
