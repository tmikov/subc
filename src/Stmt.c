/// \file Stmt.c
/// The statements of a function body: their nodes, and the walk over them.

#include "Stmt.h"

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

/// Get a part of a statement that is a statement.
///
/// \param s The statement.
/// \param i The index of the part, in the order of the source.
/// \param part Receives it; NULL for one the source leaves out.
/// \return false if there are no more than \p i.
static bool partAt(const Stmt *s, size_t i, Stmt **part) {
  *part = NULL;
  switch (s->kind) {
  case STMT_NULL:
  case STMT_DECL:
  case STMT_EXPR:
  case STMT_GOTO:
  case STMT_BREAK:
  case STMT_CONTINUE:
  case STMT_RETURN:
    return false;
  case STMT_COMPOUND:
    if (i >= s->u.compound.count)
      return false;
    *part = s->u.compound.items[i];
    return true;
  case STMT_IF:
    *part = i ? s->u.ifElse.otherwise : s->u.ifElse.then;
    return i < 2;
  case STMT_SWITCH:
    *part = s->u.switchOn.body;
    return i < 1;
  case STMT_WHILE:
  case STMT_DO:
    *part = s->u.loop.body;
    return i < 1;
  case STMT_CASE:
  case STMT_DEFAULT:
    *part = s->u.caseLabel.body;
    return i < 1;
  case STMT_FOR:
    *part = i ? s->u.forLoop.body : s->u.forLoop.init;
    return i < 2;
  case STMT_LABEL:
    *part = s->u.label.body;
    return i < 1;
  case STMT_ATTRIBUTED:
    *part = s->u.attributed.body;
    return i < 1;
  }
  assert(false && "unknown statement kind");
  return false;
}

/// \param e An expression of a statement, or NULL.
/// \return whether it contains an error.
static bool exprHasError(const Expr *e) {
  return e && Expr_hasFlag(e, EXPR_FLAG_HAS_ERROR);
}

/// \param s A statement.
/// \return whether one of the expressions that are its parts contains an error.
static bool hasBadExpr(const Stmt *s) {
  switch (s->kind) {
  case STMT_NULL:
  case STMT_COMPOUND:
  case STMT_DECL:
  case STMT_LABEL:
  case STMT_GOTO:
  case STMT_BREAK:
  case STMT_CONTINUE:
  case STMT_ATTRIBUTED:
    return false;
  case STMT_EXPR:
    return exprHasError(s->u.expr.expr);
  case STMT_IF:
    return exprHasError(s->u.ifElse.cond);
  case STMT_SWITCH:
    return exprHasError(s->u.switchOn.cond);
  case STMT_WHILE:
  case STMT_DO:
    return exprHasError(s->u.loop.cond);
  case STMT_CASE:
  case STMT_DEFAULT:
    return exprHasError(s->u.caseLabel.value) || exprHasError(s->u.caseLabel.last);
  case STMT_FOR:
    return exprHasError(s->u.forLoop.cond) || exprHasError(s->u.forLoop.step);
  case STMT_RETURN:
    return exprHasError(s->u.ret.value);
  }
  assert(false && "unknown statement kind");
  return false;
}

void Stmt_noteErrors(Stmt *s) {
  if (s->hasError)
    return;
  s->hasError = hasBadExpr(s);
  Stmt *part;
  for (size_t i = 0; !s->hasError && partAt(s, i, &part); ++i)
    s->hasError = part && part->hasError;
}

/// A statement being walked.
typedef struct WalkFrame {
  /// The statement.
  Stmt *stmt;
  /// The index of its part to visit next (see partAt()); SIZE_MAX for no more.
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
  Stmt *part;
  while (top->next != SIZE_MAX && partAt(top->stmt, top->next, &part)) {
    ++top->next;
    if (!part)
      continue;
    *stmt = part;
    *entering = true;
    enter(w, part);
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
