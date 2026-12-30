/// \file SemaSideEffects.c
/// The search for side effects in an expression or an initializer (Clang's HasSideEffects()): for
/// the warnings about operands that are not evaluated and about initializers that are overridden,
/// for an array that a compound literal initializes, and for `__builtin_constant_p`.

#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"

#include "Init.h"
#include "UintptrVoidTable.h"

#include <string.h>

/// The state of a search.
typedef struct Search {
  /// The state of sema.
  Sema *s;
  /// What counts.
  SideEffects which;
  /// The walk.
  TreeWalk walk;
  /// The nodes held by several places (Init_isShared()) seen, as keys, once \c anyShared.
  UintptrVoidTable seen;
  /// Whether \c seen is initialized.
  bool anyShared;
  /// The bases still to be searched that Clang has in an initializer and the tree has not
  /// (Init::u.list.overridden): const Init *.
  GrowableBuffer bases;
} Search;

/// What a search makes of a node.
typedef enum Verdict {
  /// It has a side effect.
  VERDICT_EFFECT,
  /// Its children decide.
  VERDICT_LOOK_IN,
  /// It has none, whatever is in it.
  VERDICT_NONE,
} Verdict;

/// \param call A call.
/// \return whether the function it names, maybe by `*f` or `&f`, has the attribute `const` or
///   `pure`, or is a builtin with one: the call itself has no side effect.
static bool callsPureFunction(const Expr *call) {
  const Expr *callee = Expr_ignoreParenImpCasts(call->u.call.callee);
  if (callee->kind == EXPR_UNARY &&
      (callee->u.unary.op == EXPR_OP_DEREF || callee->u.unary.op == EXPR_OP_ADDR))
    callee = Expr_ignoreParenImpCasts(callee->u.unary.operand);
  if (callee->kind != EXPR_DECL_REF)
    return false;
  const Decl *fn = callee->u.declRef.decl;
  return fn->kind == DECL_FUNCTION && (fn->isConst || fn->isPure);
}

/// \param st The search.
/// \param e An expression.
/// \return what the search makes of it.
static Verdict lookAtExpr(const Search *st, const Expr *e) {
  bool possible = st->which == SIDE_EFFECTS_POSSIBLE;
  if (!possible && Sema_isInMacro(st->s, e->loc))
    return VERDICT_NONE;
  switch (e->kind) {
  case EXPR_ASSIGN:
  case EXPR_VA_ARG:
    return VERDICT_EFFECT;
  case EXPR_UNARY:
    return e->u.unary.op >= EXPR_OP_PRE_INC && e->u.unary.op <= EXPR_OP_POST_DEC ? VERDICT_EFFECT
                                                                                 : VERDICT_LOOK_IN;
  case EXPR_CALL: {
    // Clang's AtomicExpr has side effects. The other atomic builtins are calls, which Clang's table
    // marks neither `const` nor `pure`, not even the lock-free ones.
    const Decl *b = Expr_builtinCallee(e);
    bool effect = possible ? !callsPureFunction(e) : b && Sema_isAtomicOperation(b);
    return effect ? VERDICT_EFFECT : VERDICT_LOOK_IN;
  }
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    return possible && e->u.cast.castKind == CAST_LVALUE_TO_RVALUE &&
            (QualType_quals(e->u.cast.operand->type) & QUAL_VOLATILE)
        ? VERDICT_EFFECT
        : VERDICT_LOOK_IN;
  case EXPR_RECOVERY:
    return possible ? VERDICT_EFFECT : VERDICT_NONE;
  case EXPR_SIZEOF:
  case EXPR_ALIGNOF:
  case EXPR_OFFSETOF:
    return VERDICT_NONE;
  default:
    return VERDICT_LOOK_IN;
  }
}

/// \param st The search; receives the base an overridden list is an update of in Clang.
/// \param init A node of an initializer.
/// \return what the search makes of it.
static Verdict lookAtInit(Search *st, const Init *init) {
  if (Init_isShared(init)) {
    if (!st->anyShared)
      UintptrVoidTable_initWithCapacity(&st->seen, 8);
    st->anyShared = true;
    bool inserted;
    UintptrVoidTable_insertKey(&st->seen, (uintptr_t)init, &inserted);
    if (!inserted)
      return VERDICT_NONE;
  }
  if (init->kind != INIT_LIST)
    return VERDICT_LOOK_IN;
  if (st->which == SIDE_EFFECTS_CERTAIN && Sema_isInMacro(st->s, init->range.start))
    return VERDICT_NONE;
  const Init *base = init->u.list.overridden;
  if (base)
    GrowableBuffer_append(&st->bases, &base, sizeof(base));
  return VERDICT_LOOK_IN;
}

/// \param st The search.
/// \param step A step that entered a node.
/// \return whether its place in its parent leaves it out.
static bool isLeftOut(const Search *st, const TreeStep *step) {
  if (step->ref.role != TREE_PART)
    return true;
  if (!step->depth || step->index)
    return false;
  TreeRef parent = TreeWalk_ancestor(&st->walk, 1);
  if (parent.sort == TREE_EXPR) {
    // The condition is a constant.
    return ((const Expr *)parent.node)->kind == EXPR_CHOOSE;
  }
  if (parent.sort != TREE_INIT)
    return false;
  // The base is not in Clang's initializer.
  const Init *init = parent.node;
  return init->kind == INIT_UPDATE && init->u.update.elided;
}

/// \param st The search.
/// \param root Where to look.
/// \return whether there is a side effect.
static bool searchTree(Search *st, TreeRef root) {
  TreeStep step;
  Verdict verdict = VERDICT_NONE;
  TreeWalk_init(&st->walk, root);
  while (verdict != VERDICT_EFFECT && TreeWalk_next(&st->walk, &step)) {
    if (!step.entering || !step.ref.node)
      continue;
    if (isLeftOut(st, &step))
      verdict = VERDICT_NONE;
    else if (step.ref.sort == TREE_EXPR)
      verdict = lookAtExpr(st, step.ref.node);
    else if (step.ref.sort == TREE_INIT)
      verdict = lookAtInit(st, step.ref.node);
    else
      verdict = VERDICT_LOOK_IN;
    if (verdict == VERDICT_NONE)
      TreeWalk_skip(&st->walk);
  }
  TreeWalk_done(&st->walk);
  return verdict == VERDICT_EFFECT;
}

bool Sema_hasSideEffects(Sema *s, TreeRef root, SideEffects which) {
  Search st = {.s = s, .which = which};
  bool found = searchTree(&st, root);
  while (!found && st.bases.used) {
    const Init *base;
    st.bases.used -= sizeof(base);
    memcpy(&base, st.bases.data + st.bases.used, sizeof(base));
    found = searchTree(&st, (TreeRef){.sort = TREE_INIT, .node = base});
  }
  GrowableBuffer_done(&st.bases);
  if (st.anyShared)
    UintptrVoidTable_done(&st.seen);
  return found;
}
