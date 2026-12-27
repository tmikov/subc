/// \file SemaInitUnion.c
/// The member of a union that a brace-enclosed initializer initializes. A union holds one member:
/// when an item initializes another one than the last did, all that was in the union before is
/// gone, and a later item that goes back to the first member starts it from zero (C11 6.7.9p19,
/// and GCC); an item that goes into the member the union has goes on updating it.
///
/// This differs from Clang on purpose where the union was initialized whole by an expression.
/// Clang then keeps the bytes of the expression whichever members follow: `{[0] = (union U){{1, 2,
/// 3}}, [0].i = 4, [0].s.c = 5}` leaves the 1 and the 2 in `s`. Here `i` takes them away, and
/// `(union U){.i = 4}` followed by `[0].s.c = 5` has nothing in `s` but the 5. The diagnostics are
/// Clang's all the same.
///
/// The member the union has in the expression is known when the expression is a compound literal,
/// a constant object whose definition was seen, a part of one, or a selection of these by `,`,
/// `_Generic`, `__builtin_choose_expr` or a constant condition. When it is not (a call, a
/// variable), the first member designated is taken for it, so that the update keeps the rest of
/// the value, as that of a structure does (C11 6.7.9p19: what is not initialized explicitly does
/// not override what is); from there on, another member takes all away.

#include "SemaInitInternal.h"

#include "SemaConstInternal.h"

#include <string.h>

/// \param s The state.
/// \param e An expression of a structure, union or array type.
/// \param path The path of followPath(); receives the members that lead from the object of the
///   lvalue to the value.
/// \return the lvalue whose value it has, looked for through parentheses, `__extension__`,
///   conversions that change nothing, the operand that `,`, `_Generic`, `__builtin_choose_expr`
///   or a constant condition selects, and the members of a structure or union that is not itself
///   an lvalue; NULL if there is none, or if it depends on an error.
static const Expr *selectedLvalue(Sema *s, const Expr *e, GrowableBuffer *path) {
  for (;;) {
    // What it is made of is not known.
    if (Expr_isUnchecked(e))
      return NULL;
    const Expr *lvalue = SemaConst_copiedLvalue(e);
    if (lvalue)
      return lvalue;
    ConstValue cond;
    uint64_t member;
    switch (e->kind) {
    case EXPR_PAREN:
      e = e->u.paren.sub;
      continue;
    case EXPR_CAST:
    case EXPR_IMPLICIT_CAST:
      if (e->u.cast.castKind != CAST_NOOP && e->u.cast.castKind != CAST_ATOMIC_TO_NON_ATOMIC &&
          e->u.cast.castKind != CAST_NON_ATOMIC_TO_ATOMIC)
        return NULL;
      e = e->u.cast.operand;
      continue;
    case EXPR_UNARY:
      if (e->u.unary.op != EXPR_OP_EXTENSION)
        return NULL;
      e = e->u.unary.operand;
      continue;
    case EXPR_MEMBER:
      if (e->u.member.arrow)
        return NULL;
      member = e->u.member.memberIndex;
      GrowableBuffer_append(path, &member, sizeof(member));
      e = e->u.member.base;
      continue;
    case EXPR_GENERIC:
      e = e->u.generic.assocs[e->u.generic.selected].expr;
      continue;
    case EXPR_CHOOSE:
      e = e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs;
      continue;
    case EXPR_BINARY:
      if (e->u.binary.op != EXPR_OP_COMMA)
        return NULL;
      e = e->u.binary.rhs;
      continue;
    case EXPR_CONDITIONAL:
      if (!e->u.conditional.lhs || !Sema_foldConstant(s, e->u.conditional.cond, &cond))
        return NULL;
      e = Int128_isZero(ConstValue_int(&cond)) ? e->u.conditional.rhs : e->u.conditional.lhs;
      continue;
    default:
      return NULL;
    }
  }
}

/// \param a The address of an object, its path known.
/// \return the initializer that gives the object of its base its value: that of a compound
///   literal, or of a constant object whose definition was seen; NULL if there is none.
static const Init *baseInitializer(const ConstAddress *a) {
  if (a->baseKind == CONST_BASE_COMPOUND_LITERAL)
    return a->base.literal->expr->u.compound.init;
  if (a->baseKind != CONST_BASE_DECL || a->base.decl->kind != DECL_VAR ||
      !QualType_hasElementQual(a->baseType, QUAL_CONST) ||
      QualType_hasElementQual(a->baseType, QUAL_VOLATILE) || ConstAddress_isWeakDecl(a->base.decl))
    return NULL;
  const Decl *def = Decl_defs(a->base.decl)->lastValid;
  return def ? def->u.var.init : NULL;
}

/// Follow a path down an initializer, through the objects its expressions copy, off the machine
/// stack.
///
/// \param s The state.
/// \param init A node, or NULL.
/// \param path The path from the object of \p init to the subobject looked for (uint64_t
///   indexes, the outermost last); emptied.
/// \return the list or string that initializes the subobject; NULL for a hole, or if it is not
///   known.
static const Init *followPath(Sema *s, const Init *init, GrowableBuffer *path) {
  while (init) {
    init = Init_valueNode(init);
    switch (init->kind) {
    case INIT_UPDATE:
      // The updater goes on in the base where it has a hole (Init::u.list.prior).
      init = init->u.update.updater;
      break;
    case INIT_EXPR: {
      const Expr *lvalue = selectedLvalue(s, init->u.expr, path);
      ConstAddress a;
      if (!lvalue || !SemaConst_objectAddress(s, lvalue, &a) || a.onePastTheEnd ||
          ConstAddress_isOnePastTheEnd(&a))
        return NULL;
      for (const ConstPathEntry *e = a.path; e; e = e->parent)
        GrowableBuffer_append(path, &e->index, sizeof(e->index));
      init = baseInitializer(&a);
      break;
    }
    case INIT_STRING:
      return path->used ? NULL : init;
    default: {
      if (!path->used)
        return init;
      uint64_t index;
      memcpy(&index, path->data + path->used - sizeof(index), sizeof(index));
      if (QualType_kind(init->type) == TY_UNION && init->u.list.unionMember != index)
        return NULL;
      const Init *part = Init_slot(init, index);
      if (part)
        path->used -= sizeof(index);
      else
        part = init->keepHoles ? init->u.list.prior : NULL;
      init = part;
      break;
    }
    }
  }
  return NULL;
}

void InitChecker_findPrior(
    InitChecker *c,
    Init *list,
    const Init *existing,
    const Init *parent,
    uint64_t slot) {
  GrowableBuffer path;
  GrowableBuffer_init(&path, 16 * sizeof(uint64_t));
  const Init *from = existing;
  if (!existing) {
    GrowableBuffer_append(&path, &slot, sizeof(slot));
    from = parent->u.list.prior;
  }
  const Init *prior = followPath(c->s, from, &path);
  GrowableBuffer_done(&path);
  list->u.list.prior = prior;
  if (prior && prior->kind == INIT_LIST && QualType_kind(list->type) == TY_UNION)
    list->u.list.unionMember = prior->u.list.unionMember;
}

Init *InitChecker_priorStretch(const Init *list, uint64_t i, uint64_t *last) {
  if (!Sema_isAggregateType(ArrayType_element(list->type)))
    return NULL;
  while (list->keepHoles && list->u.list.prior && list->u.list.prior->kind == INIT_LIST) {
    list = list->u.list.prior;
    uint64_t end;
    Init *node = Init_stretch(list, i, &end);
    if (end < *last)
      *last = end;
    if (node)
      return node;
  }
  return NULL;
}

Init *InitChecker_selectMember(InitChecker *c, Init *list, size_t field) {
  size_t current = list->u.list.unionMember;
  Init *other = NULL;
  if (current != SIZE_MAX && current != field) {
    other = Init_retain(Init_slot(list, current));
    Init_setSlot(list, c->s->alloc, current, NULL);
    // Clang keeps the base of an update here (see the head of this file).
    list->keepHoles = false;
    list->u.list.prior = NULL;
  }
  list->u.list.unionMember = field;
  return other;
}

void InitChecker_dropBase(InitChecker *c, Init *parent, uint64_t slot) {
  Init *node = Init_slot(parent, slot), *update = Init_valueNode(node);
  if (!update || update->kind != INIT_UPDATE || update->u.update.updater->keepHoles)
    return;
  Init *list = Init_retain(update->u.update.updater);
  if (!update->u.update.elided)
    list->u.list.overridden = Init_retain(update->u.update.base);
  if (node->kind == INIT_ATOMIC) {
    node->u.atomic.value = Init_retain(list);
    Init_release(update);
  } else {
    Init_setSlot(parent, c->s->alloc, slot, list);
  }
  Init_release(list);
}
