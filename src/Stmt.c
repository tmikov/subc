/// \file Stmt.c
/// The statements of a function body: their nodes, and the walk over them.

#include "Stmt.h"

#include "Tree.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

/// \param kind The kind of a statement.
/// \return the size of the member of Stmt::u it needs.
static size_t payloadSize(StmtKind kind) {
  const Stmt *s = NULL;
  switch (kind) {
  case STMT_NULL:
    return 0;
  case STMT_COMPOUND:
    return sizeof(s->u.compound);
  case STMT_DECL:
    return sizeof(s->u.decl);
  case STMT_EXPR:
    return sizeof(s->u.expr);
  case STMT_IF:
    return sizeof(s->u.ifElse);
  case STMT_SWITCH:
    return sizeof(s->u.switchOn);
  case STMT_WHILE:
    return offsetof(Stmt, u.loop.whileLoc) - offsetof(Stmt, u);
  case STMT_DO:
    return sizeof(s->u.loop);
  case STMT_CASE:
  case STMT_DEFAULT:
    return sizeof(s->u.caseLabel);
  case STMT_FOR:
    return sizeof(s->u.forLoop);
  case STMT_LABEL:
  case STMT_GOTO:
    return sizeof(s->u.label);
  case STMT_BREAK:
  case STMT_CONTINUE:
    return sizeof(s->u.jump);
  case STMT_RETURN:
    return sizeof(s->u.ret);
  case STMT_ATTRIBUTED:
    return sizeof(s->u.attributed);
  }
  assert(false && "unknown statement kind");
  return sizeof(s->u);
}

Stmt *Stmt_create(BumpAlloc *alloc, StmtKind kind, SMRange range) {
  size_t size = offsetof(Stmt, u) + payloadSize(kind);
  Stmt *s = BumpAlloc_alloc(alloc, size);
  memset(s, 0, size);
  s->kind = kind;
  s->range = range;
  return s;
}

Stmt *Stmt_whileOrForBody(const Stmt *s) {
  return s->kind == STMT_WHILE ? s->u.loop.body : s->kind == STMT_FOR ? s->u.forLoop.body : NULL;
}

void Stmt_noteErrors(Stmt *s) {
  TreeRef ref = {.sort = TREE_STMT, .node = s};
  size_t count = Tree_childCount(ref);
  for (size_t i = 0; !s->hasError && i < count; ++i) {
    TreeRef part = Tree_childAt(ref, i);
    if (!part.node)
      continue;
    // What a declaration declares says nothing: the statement was marked when it was made.
    if (part.sort == TREE_EXPR)
      s->hasError = Expr_hasFlag(part.node, EXPR_FLAG_HAS_ERROR);
    else if (part.sort == TREE_STMT)
      s->hasError = ((const Stmt *)part.node)->hasError;
  }
}

/// A statement being walked.
typedef struct WalkFrame {
  /// The statement.
  Stmt *stmt;
  /// The index of its child to visit next (see Tree_childAt()); SIZE_MAX for no more.
  size_t next;
} WalkFrame;

/// \param w A walk.
/// \return the number of statements entered and not left.
static size_t depth(const StmtWalk *w) {
  return w->frames_.used / sizeof(WalkFrame);
}

/// \param w A walk.
/// \param i An index below depth().
/// \return the statement entered at that depth.
static WalkFrame *frameAt(const StmtWalk *w, size_t i) {
  return (WalkFrame *)w->frames_.data + i;
}

/// Enter a statement.
///
/// \param w The walk.
/// \param s The statement.
static void enter(StmtWalk *w, Stmt *s) {
  WalkFrame f = {s, 0};
  GrowableBuffer_append(&w->frames_, &f, sizeof(f));
}

void StmtWalk_init(StmtWalk *w, Stmt *root) {
  GrowableBuffer_init(&w->frames_, 32 * sizeof(WalkFrame));
  w->root_ = root;
}

bool StmtWalk_next(StmtWalk *w, Stmt **stmt, bool *entering) {
  if (w->root_) {
    *stmt = w->root_;
    *entering = true;
    enter(w, w->root_);
    w->root_ = NULL;
    return true;
  }
  if (!depth(w))
    return false;
  WalkFrame *top = frameAt(w, depth(w) - 1);
  TreeRef parent = {.sort = TREE_STMT, .node = top->stmt};
  size_t count = Tree_childCount(parent);
  while (top->next < count) {
    TreeRef part = Tree_childAt(parent, top->next++);
    if (part.sort != TREE_STMT || !part.node)
      continue;
    *stmt = (Stmt *)part.node;
    *entering = true;
    enter(w, *stmt);
    return true;
  }
  *stmt = top->stmt;
  *entering = false;
  w->frames_.used -= sizeof(WalkFrame);
  return true;
}

void StmtWalk_skip(StmtWalk *w) {
  assert(depth(w) && "after an entering event");
  frameAt(w, depth(w) - 1)->next = SIZE_MAX;
}

Stmt *StmtWalk_parent(const StmtWalk *w, const Stmt *stmt) {
  size_t n = depth(w);
  // Entered, the statement is the last one itself; left, it is there no more.
  if (n && frameAt(w, n - 1)->stmt == stmt)
    --n;
  return n ? frameAt(w, n - 1)->stmt : NULL;
}

void StmtWalk_done(StmtWalk *w) {
  GrowableBuffer_done(&w->frames_);
  w->root_ = NULL;
}
