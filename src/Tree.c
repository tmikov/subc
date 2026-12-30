/// \file Tree.c
/// The children of each kind of node, and the walk over them.

#include "Tree.h"

#include "Decl.h"
#include "Expr.h"
#include "Init.h"
#include "Stmt.h"

#include <assert.h>
#include <stdint.h>

// ---------------------------------------------------------------------------------------------
// The children of a node
//
// Each function returns how many children a node has and gives one of them. The number and the
// children of a kind are in one place, so that they agree, and a step of a walk asks once.

/// \param role What it is to its parent.
/// \param e An expression, or NULL.
/// \return the reference to it.
static TreeRef exprAs(TreeRole role, const Expr *e) {
  return (TreeRef){TREE_EXPR, role, e, 0, 0};
}

/// \param e An expression, or NULL.
/// \return the reference to it as a part.
static TreeRef exprPart(const Expr *e) {
  return exprAs(TREE_PART, e);
}

/// \param s A statement, or NULL.
/// \return the reference to it as a part.
static TreeRef stmtPart(const Stmt *s) {
  return (TreeRef){TREE_STMT, TREE_PART, s, 0, 0};
}

/// \param init A node of an initializer, or NULL.
/// \return the reference to it as a part.
static TreeRef initPart(const Init *init) {
  return (TreeRef){TREE_INIT, TREE_PART, init, 0, 0};
}

/// \param d A declaration.
/// \return the reference to it as a part.
static TreeRef declPart(const Decl *d) {
  return (TreeRef){TREE_DECL, TREE_PART, d, 0, 0};
}

/// \param e An expression.
/// \param i The index of a child.
/// \param child Receives it; anything if there are no more than \p i.
/// \return the number of children.
static size_t exprChild(const Expr *e, size_t i, TreeRef *child) {
  switch (e->kind) {
  case EXPR_INT_LITERAL:
  case EXPR_FLOAT_LITERAL:
  case EXPR_CHAR_LITERAL:
  case EXPR_STRING_LITERAL:
  case EXPR_ENUM_CONST:
  case EXPR_DECL_REF:
  case EXPR_OVERLOAD_REF:
  case EXPR_TYPES_COMPATIBLE:
  case EXPR_OPAQUE_VALUE:
    return 0;
  case EXPR_PAREN:
    *child = exprPart(e->u.paren.sub);
    return 1;
  case EXPR_UNARY:
    *child = exprPart(e->u.unary.operand);
    return 1;
  case EXPR_BINARY:
    *child = exprPart(i ? e->u.binary.rhs : e->u.binary.lhs);
    return 2;
  case EXPR_ASSIGN:
    *child = exprPart(i ? e->u.assign.rhs : e->u.assign.lhs);
    return 2;
  case EXPR_CONDITIONAL:
    *child = exprPart(
        i == 0       ? e->u.conditional.cond
            : i == 1 ? e->u.conditional.lhs
                     : e->u.conditional.rhs);
    return 3;
  case EXPR_CAST:
  case EXPR_IMPLICIT_CAST:
    *child = exprPart(e->u.cast.operand);
    return 1;
  case EXPR_SIZEOF:
  case EXPR_ALIGNOF: {
    bool evaluated = e->kind == EXPR_SIZEOF && QualType_isVariableArray(e->u.trait.argType);
    *child = exprAs(evaluated ? TREE_PART : TREE_UNEVALUATED, e->u.trait.argExpr);
    return 1;
  }
  case EXPR_SUBSCRIPT:
    *child = exprPart(i ? e->u.subscript.rhs : e->u.subscript.lhs);
    return 2;
  case EXPR_CALL: {
    size_t count = (size_t)e->u.call.argCount + 1;
    if (i < count)
      *child = exprPart(i ? e->u.call.args[i - 1] : e->u.call.callee);
    return count;
  }
  case EXPR_MEMBER:
    *child = exprPart(e->u.member.base);
    return 1;
  case EXPR_GENERIC: {
    size_t count = (size_t)e->u.generic.assocCount + 1;
    if (i == 0)
      *child = exprAs(TREE_UNEVALUATED, e->u.generic.control);
    else if (i < count)
      *child = exprAs(
          i - 1 == e->u.generic.selected ? TREE_PART : TREE_NOT_CHOSEN,
          e->u.generic.assocs[i - 1].expr);
    return count;
  }
  case EXPR_CHOOSE:
    if (i == 0)
      *child = exprPart(e->u.choose.cond);
    else
      *child = exprAs(
          (i == 1) == e->u.choose.chooseLhs ? TREE_PART : TREE_NOT_CHOSEN,
          i == 1 ? e->u.choose.lhs : e->u.choose.rhs);
    return 3;
  case EXPR_OFFSETOF:
    if (i < e->u.offsetOf.count) {
      const OffsetOfComponent *c = &e->u.offsetOf.comps[i];
      *child = exprPart(c->kind == OFFSETOF_ARRAY ? c->index : NULL);
    }
    return e->u.offsetOf.count;
  case EXPR_VA_ARG:
    *child = exprPart(e->u.vaArg.list);
    return 1;
  case EXPR_PREDEFINED:
    *child = exprPart(e->u.predefined.string);
    return 1;
  case EXPR_TRANSPARENT_UNION:
    *child = exprPart(e->u.unionArg.operand);
    return 1;
  case EXPR_COMPOUND_LITERAL:
    *child = initPart(e->u.compound.init);
    return 1;
  case EXPR_RECOVERY:
    if (i < e->u.recovery.count)
      *child = exprPart(e->u.recovery.subs[i]);
    return e->u.recovery.count;
  }
  assert(false && "unknown expression kind");
  return 0;
}

/// \param s A statement.
/// \param i The index of a child.
/// \param child Receives it; anything if there are no more than \p i.
/// \return the number of children.
static size_t stmtChild(const Stmt *s, size_t i, TreeRef *child) {
  switch (s->kind) {
  case STMT_NULL:
  case STMT_GOTO:
  case STMT_BREAK:
  case STMT_CONTINUE:
    return 0;
  case STMT_COMPOUND:
    if (i < s->u.compound.count)
      *child = stmtPart(s->u.compound.items[i]);
    return s->u.compound.count;
  case STMT_DECL:
    if (i < s->u.decl.count)
      *child = declPart(s->u.decl.decls[i]);
    return s->u.decl.count;
  case STMT_EXPR:
    *child = exprPart(s->u.expr.expr);
    return 1;
  case STMT_IF:
    *child = i == 0 ? exprPart(s->u.ifElse.cond)
                    : stmtPart(i == 1 ? s->u.ifElse.then : s->u.ifElse.otherwise);
    return 3;
  case STMT_SWITCH:
    *child = i == 0 ? exprPart(s->u.switchOn.cond) : stmtPart(s->u.switchOn.body);
    return 2;
  case STMT_CASE:
    *child = i == 2 ? stmtPart(s->u.caseLabel.body)
                    : exprPart(i ? s->u.caseLabel.last : s->u.caseLabel.value);
    return 3;
  case STMT_DEFAULT:
    *child = stmtPart(s->u.caseLabel.body);
    return 1;
  case STMT_WHILE:
    *child = i == 0 ? exprPart(s->u.loop.cond) : stmtPart(s->u.loop.body);
    return 2;
  case STMT_DO:
    *child = i == 0 ? stmtPart(s->u.loop.body) : exprPart(s->u.loop.cond);
    return 2;
  case STMT_FOR:
    if (i == 0 || i == 3)
      *child = stmtPart(i ? s->u.forLoop.body : s->u.forLoop.init);
    else
      *child = exprPart(i == 1 ? s->u.forLoop.cond : s->u.forLoop.step);
    return 4;
  case STMT_LABEL:
    *child = stmtPart(s->u.label.body);
    return 1;
  case STMT_RETURN:
    *child = exprPart(s->u.ret.value);
    return 1;
  case STMT_ATTRIBUTED:
    *child = stmtPart(s->u.attributed.body);
    return 1;
  }
  assert(false && "unknown statement kind");
  return 0;
}

/// \param init A node of an initializer.
/// \param i The index of a child.
/// \param child Receives it; anything if there are no more than \p i.
/// \return the number of children.
static size_t initChild(const Init *init, size_t i, TreeRef *child) {
  switch (init->kind) {
  case INIT_EXPR:
    *child = exprPart(init->u.expr);
    return 1;
  case INIT_STRING:
    *child = exprPart(init->u.string.literal);
    return 1;
  case INIT_LIST: {
    size_t count = (size_t)Init_entryCount(init);
    if (i < count) {
      *child = initPart(NULL);
      child->node = Init_entry(init, i, &child->first, &child->last);
    }
    return count;
  }
  case INIT_UPDATE:
    *child = initPart(i ? init->u.update.updater : init->u.update.base);
    return 2;
  case INIT_ATOMIC:
    *child = initPart(init->u.atomic.value);
    return 1;
  }
  assert(false && "unknown initializer kind");
  return 0;
}

/// \param d A declaration.
/// \param i The index of a child.
/// \param child Receives it; anything if there are no more than \p i.
/// \return the number of children.
static size_t declChild(const Decl *d, size_t i, TreeRef *child) {
  switch (d->kind) {
  case DECL_PARAM:
  case DECL_TYPEDEF:
  case DECL_ENUM_CONST:
  case DECL_FIELD:
  case DECL_LABEL:
    return 0;
  case DECL_VAR:
    *child = initPart(d->u.var.init);
    return 1;
  case DECL_FUNCTION: {
    size_t params = d->u.function.paramCount;
    *child = i < params ? declPart(d->u.function.params[i]) : stmtPart(d->u.function.body);
    return params + 1;
  }
  case DECL_TAG:
    if (i < d->u.tag.childCount)
      *child = declPart(d->u.tag.children[i]);
    return d->u.tag.childCount;
  case DECL_STATIC_ASSERT:
    *child = exprPart(d->u.staticAssert.cond);
    return 1;
  }
  assert(false && "unknown declaration kind");
  return 0;
}

/// \param parent A node.
/// \param i The index of a child.
/// \param child Receives it; anything if there are no more than \p i.
/// \return the number of children.
static size_t childOf(TreeRef parent, size_t i, TreeRef *child) {
  switch (parent.sort) {
  case TREE_STMT:
    return stmtChild(parent.node, i, child);
  case TREE_EXPR:
    return exprChild(parent.node, i, child);
  case TREE_INIT:
    return initChild(parent.node, i, child);
  case TREE_DECL:
    return declChild(parent.node, i, child);
  }
  assert(false && "unknown sort of node");
  return 0;
}

size_t Tree_childCount(TreeRef parent) {
  TreeRef first;
  return childOf(parent, 0, &first);
}

TreeRef Tree_childAt(TreeRef parent, size_t i) {
  TreeRef child = {TREE_EXPR, TREE_PART, NULL, 0, 0};
  size_t count = childOf(parent, i, &child);
  assert(i < count && "a child of the node");
  (void)count;
  return child;
}

// ---------------------------------------------------------------------------------------------
// The walk

/// A node being walked.
typedef struct WalkFrame {
  /// The node.
  TreeRef ref;
  /// The index of its child to visit next; SIZE_MAX for no more.
  size_t next;
} WalkFrame;

/// \param w A walk.
/// \return the number of nodes entered and not left.
static size_t frameCount(const TreeWalk *w) {
  return w->frames_.used / sizeof(WalkFrame);
}

/// \param w A walk.
/// \param depth A level.
/// \return the frame of the node at that level.
static WalkFrame *frameAt(const TreeWalk *w, size_t depth) {
  return (WalkFrame *)w->frames_.data + depth;
}

/// Enter a node, unless it is a child that is not there.
///
/// \param w The walk.
/// \param ref The node.
static void enter(TreeWalk *w, TreeRef ref) {
  w->depth_ = (unsigned)frameCount(w);
  if (!ref.node)
    return;
  WalkFrame f = {ref, 0};
  GrowableBuffer_append(&w->frames_, &f, sizeof(f));
}

void TreeWalk_init(TreeWalk *w, TreeRef root) {
  GrowableBuffer_init(&w->frames_, 16 * sizeof(WalkFrame));
  w->root_ = root;
  w->depth_ = 0;
}

bool TreeWalk_next(TreeWalk *w, TreeStep *step) {
  if (w->root_.node) {
    enter(w, w->root_);
    *step = (TreeStep){w->root_, 0, 0, true};
    w->root_.node = NULL;
    return true;
  }
  size_t count = frameCount(w);
  if (!count)
    return false;
  WalkFrame *top = frameAt(w, count - 1);
  TreeRef child;
  if (top->next != SIZE_MAX && top->next < childOf(top->ref, top->next, &child)) {
    size_t index = top->next++;
    enter(w, child);
    *step = (TreeStep){child, w->depth_, index, true};
    return true;
  }
  w->depth_ = (unsigned)(count - 1);
  *step = (TreeStep){top->ref, w->depth_, count > 1 ? top[-1].next - 1 : 0, false};
  w->frames_.used -= sizeof(WalkFrame);
  return true;
}

void TreeWalk_skip(TreeWalk *w) {
  // Only after a node was entered is it the innermost.
  if (frameCount(w) == (size_t)w->depth_ + 1)
    frameAt(w, w->depth_)->next = SIZE_MAX;
}

TreeRef TreeWalk_ancestor(const TreeWalk *w, unsigned up) {
  assert(up && up <= w->depth_ && "a node above that of the last step");
  return frameAt(w, w->depth_ - up)->ref;
}

void TreeWalk_done(TreeWalk *w) {
  GrowableBuffer_done(&w->frames_);
  w->root_.node = NULL;
}

// ---------------------------------------------------------------------------------------------
// The bounds in a type

const Expr *Tree_nextBound(QualType *type) {
  QualType t = *type;
  const Expr *bound = NULL;
  bool more = true;
  while (more && !bound && QualType_isVariablyModified(t)) {
    switch (QualType_typeKind(t)) {
    case TY_ARRAY:
      // Of a constant bound too, if the elements are of variable length.
      if (ArrayType_bound(t) != ARRAY_BOUND_ERROR)
        bound = ArrayType_sizeExpr(t);
      t = ArrayType_elementAsWritten(t);
      break;
    case TY_POINTER:
      t = PointerType_pointeeAsWritten(t);
      break;
    case TY_BLOCK_POINTER:
      t = BlockPointerType_pointeeAsWritten(t);
      break;
    case TY_FUNCTION:
      t = FunctionType_returnAsWritten(t);
      break;
    case TY_ATOMIC:
      t = AtomicType_valueAsWritten(t);
      break;
    default:
      // A typedef name or a `typeof`.
      more = false;
      break;
    }
  }
  *type = t;
  return bound;
}
