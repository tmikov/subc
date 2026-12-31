/// \file SemaRecovery.c
/// The nodes of expressions with an error in them (Clang's recovery expressions): what stands for
/// an expression whose type its error leaves unknown, and what the operators make of an operand
/// that is not checked (see Expr_isUnchecked()): a node with the operands as written, none of
/// them converted, of which Clang reports only what the other operand says by itself. The
/// operators that go by the type such an operand shows are with those over any other operand. So is
/// what stands for an initializer that is not checked, or not converted because the type of its
/// object has an error in it.

#include "SemaExprInternal.h"

#include "GrowableBuffer.h"
#include "Init.h"
#include "xmalloc.h"

#include <stdlib.h>
#include <string.h>

/// \param s The state.
/// \param items Pointers to expressions; NULL if \p count is 0.
/// \param count Their number.
/// \return a copy of the array in the arena of expressions (Sema::cur); NULL if \p count is 0.
static Expr **copyExprs(Sema *s, Expr *const *items, size_t count) {
  if (!count)
    return NULL;
  Expr **copy = BumpAlloc_alloc(s->cur, count * sizeof(Expr *));
  memcpy(copy, items, count * sizeof(Expr *));
  return copy;
}

Expr *Sema_recoveryExpr(Sema *s, SMRange range, SMLoc loc, Expr *const *subs, size_t count) {
  Expr *e = Expr_create(s->cur, EXPR_RECOVERY, TypeTable_unknown(s->types), range, loc);
  e->category = VALUE_LVALUE;
  e->u.recovery.subs = copyExprs(s, subs, count);
  e->u.recovery.count = count;
  return Sema_finishExpr(e);
}

Expr *Sema_recoveryOver(Sema *s, Expr *const *operands, size_t count) {
  SMRange range = Sema_spanning(operands[0], operands[count - 1]);
  return Sema_recoveryExpr(s, range, range.start, operands, count);
}

Expr *Sema_typeRecovery(Expr *e, QualType type) {
  e->type = type;
  e->category = VALUE_RVALUE;
  return Sema_finishExpr(e);
}

Expr *Sema_recoveryCall(
    Sema *s,
    Expr *callee,
    Expr *const *args,
    unsigned count,
    SMRange rparen,
    QualType type) {
  Expr **subs = xmalloc((1 + (size_t)count) * sizeof(Expr *));
  subs[0] = callee;
  if (count)
    memcpy(subs + 1, args, count * sizeof(Expr *));
  SMRange range = {callee->range.start, rparen.end};
  Expr *e = Sema_recoveryExpr(s, range, range.start, subs, 1 + (size_t)count);
  free(subs);
  return type.type ? Sema_typeRecovery(e, type) : e;
}

// ---------------------------------------------------------------------------------------------
// Operators

/// \param t The type an operator over an operand that is not checked shows.
/// \return the category of its value.
static ValueCategory valueCategory(QualType t) {
  return QualType_kind(t) == TY_FUNCTION ? VALUE_FUNCTION : VALUE_RVALUE;
}

/// \param s The state.
/// \param e An expression.
/// \return false after the error for a builtin function that is not called; an overload set is
///   not reported.
static bool checkNotBuiltin(Sema *s, const Expr *e) {
  return Sema_overloadPlaceholder(e) || Sema_checkUnevaluatedOperand(s, e);
}

Expr *Sema_uncheckedUnary(Sema *s, ExprOp op, SMRange opRange, Expr *operand) {
  bool postfix = op == EXPR_OP_POST_INC || op == EXPR_OP_POST_DEC;
  SMRange range = postfix ? (SMRange){operand->range.start, opRange.end}
                          : (SMRange){opRange.start, operand->range.end};
  Expr *e = Expr_create(s->cur, EXPR_UNARY, TypeTable_unknown(s->types), range, opRange.start);
  if (op == EXPR_OP_DEREF)
    e->category = VALUE_LVALUE;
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
  Expr *e = Expr_create(s->cur, EXPR_BINARY, type, Sema_spanning(lhs, rhs), opLoc);
  e->category = valueCategory(type);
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
      Sema_warnAlwaysNonNull(s, cond, NULL_POINTER_NONE, false, questionLoc, true);
  }
  Expr *e = Expr_create(
      s->cur, EXPR_CONDITIONAL, TypeTable_unknown(s->types), Sema_spanning(cond, rhs), questionLoc);
  e->u.conditional.cond = cond;
  e->u.conditional.omitted = !lhs;
  e->u.conditional.lhs = lhs ? lhs : Sema_opaqueValue(s, cond);
  e->u.conditional.rhs = rhs;
  e->u.conditional.colonLoc = colonLoc;
  return Sema_finishExpr(e);
}

Expr *Sema_uncheckedAssign(Sema *s, ExprOp op, SMLoc opLoc, Expr *lhs, Expr *rhs) {
  if (!Sema_checkUnevaluatedOperand(s, lhs))
    return NULL;
  if (op == EXPR_OP_ASSIGN ? !checkNotBuiltin(s, rhs) : !Sema_checkUnevaluatedOperand(s, rhs))
    return NULL;
  QualType type = QualType_unqualified(lhs->type);
  Expr *e = Expr_create(s->cur, EXPR_ASSIGN, type, Sema_spanning(lhs, rhs), opLoc);
  e->category = valueCategory(type);
  e->u.assign.op = op;
  e->u.assign.lhs = lhs;
  e->u.assign.rhs = rhs;
  return Sema_finishExpr(e);
}

Expr *Sema_uncheckedMember(Sema *s, Expr *base, bool arrow, const Ident *name, SMRange nameRange) {
  SMRange range = {base->range.start, nameRange.end};
  Expr *e = Expr_create(s->cur, EXPR_MEMBER, TypeTable_unknown(s->types), range, nameRange.start);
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
  Expr *e = Expr_create(s->cur, EXPR_CALL, TypeTable_unknown(s->types), range, callee->range.start);
  e->u.call.callee = callee;
  e->u.call.args = args;
  e->u.call.argCount = count;
  return Sema_finishExpr(e);
}

Expr *Sema_uncheckedCast(Sema *s, SMLoc lparenLoc, QualType type, Expr *operand) {
  QualType to = QualType_valueType(type);
  SMRange range = {lparenLoc, operand->range.end};
  Expr *e = Expr_create(s->cur, EXPR_CAST, to, range, lparenLoc);
  e->category = valueCategory(to);
  e->u.cast.castKind = QualType_kind(to) == TY_VOID ? CAST_TO_VOID : CAST_NOOP;
  e->u.cast.operand = operand;
  e->u.cast.writtenType = type;
  return Sema_finishExpr(e);
}

// ---------------------------------------------------------------------------------------------
// Types

bool Sema_writtenTypeHasError(QualType t) {
  if (QualType_error(t) != TYPE_ERROR_NONE)
    return true;
  QualType whole = t;
  // A type derived from a variable length array has no error in it but in one of those.
  while (QualType_isVariablyModified(t) && !QualType_boundsChecked(t)) {
    switch (QualType_kind(t)) {
    case TY_ARRAY:
      if (Expr_hasFlag(ArrayType_sizeExpr(t), EXPR_FLAG_HAS_ERROR))
        return true;
      t = ArrayType_element(t);
      break;
    case TY_POINTER:
      t = PointerType_pointee(t);
      break;
    case TY_BLOCK_POINTER:
      t = BlockPointerType_pointee(t);
      break;
    case TY_FUNCTION:
      t = FunctionType_return(t);
      break;
    case TY_ATOMIC:
      t = AtomicType_value(t);
      break;
    default:
      return false;
    }
  }
  if (QualType_isVariablyModified(whole))
    QualType_setBoundsChecked(whole);
  return false;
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
  bool modifies = false;
  for (size_t i = 0; i < list->count; ++i) {
    const InitItem *item = &list->items[i];
    marks |= item->list ? item->list->errorMarks : item->expr->flags & EXPR_ERROR_MARKS;
    modifies |= item->list ? item->list->modifies : Expr_hasFlag(item->expr, EXPR_FLAG_MODIFIES);
    for (unsigned j = 0; j < item->desigCount; ++j)
      marks |=
          designatorMarks(item->desigs[j].firstExpr) | designatorMarks(item->desigs[j].lastExpr);
  }
  list->errorMarks = (unsigned char)marks;
  list->modifies = modifies;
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

/// Report an initializer that is not a constant, as Sema_checkStaticInitializer() does.
///
/// \param s The state.
/// \param loc Where it is.
static void errorNotConstant(Sema *s, SMLoc loc) {
  SourceMgr_reportError(s->sm, loc, "initializer element is not a compile-time constant");
}

Expr *Sema_unconvertedInit(Sema *s, const Decl *decl, Expr *init, const InitList *list) {
  if (decl->duration == STORAGE_AUTOMATIC)
    return list ? Sema_uncheckedInitList(s, list) : init;
  bool hasValue = !((list ? list->errorMarks : init->flags) & EXPR_FLAG_VALUE_UNKNOWN);
  if (list) {
    if (hasValue)
      errorNotConstant(s, list->lbrace);
    return Sema_uncheckedInitList(s, list);
  }
  const Expr *e = Expr_ignoreParens(init);
  // An array or a function is read, not taken for its address, unless it is a literal.
  bool readsArray = QualType_kind(e->type) == TY_ARRAY && e->kind != EXPR_STRING_LITERAL &&
      e->kind != EXPR_COMPOUND_LITERAL;
  if (!hasValue)
    return init;
  if (e->category == VALUE_FUNCTION ||
      (readsArray && !QualType_hasElementQual(e->type, QUAL_CONST)))
    errorNotConstant(s, init->range.start);
  else if (!readsArray)
    Sema_checkStaticInitializer(s, init);
  return init;
}
