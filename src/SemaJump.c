/// \file SemaJump.c
/// The jumps of a function body into the scope of an identifier of variably modified type (C11
/// 6.8.6.1p1, 6.8.4.2p2), or of an object with the attribute `cleanup`, as Clang 18 reports them
/// (its JumpScopeChecker).
///
/// A *jump scope* is the part of a body in which such a declaration is visible: from its end to the
/// end of the block or of the `for` it is in. So of two in one block the later one is inside of the
/// earlier one, and a block without such a declaration makes none. Jump scope 0 is the whole body.
/// They are numbered as they begin, so that those inside of one have the numbers that follow it: a
/// jump is right if the number of its label's jump scope is that of one around it, and whether it
/// is takes two comparisons.
///
/// The statements alone are walked: without statement expressions no expression has a jump, a label
/// or a declaration in it.

#include "GrowableBuffer.h"
#include "SemaExprInternal.h"
#include "SemaStmt.h"
#include "UintptrVoidTable.h"

#include <assert.h>
#include <limits.h>
#include <stdint.h>

/// A jump scope.
typedef struct JumpScope {
  /// The declaration that makes it; NULL for the whole body.
  const Decl *decl;
  /// The number of the innermost one around it; 0 for the whole body too.
  unsigned parent;
  /// The number of the last one inside of it, its own if there is none; UINT_MAX while it is open.
  unsigned last;
} JumpScope;

/// A statement that jumps.
typedef struct Jump {
  /// The statement: STMT_GOTO or STMT_SWITCH.
  const Stmt *stmt;
  /// The number of the innermost jump scope it is in.
  unsigned scope;
} Jump;

/// The jump scopes and the jumps of a body.
typedef struct JumpCheck {
  /// The state.
  Sema *s;
  /// JumpScope[]: the jump scopes, by their numbers.
  GrowableBuffer scopes;
  /// Jump[]: the jumps, in the order of the source.
  GrowableBuffer jumps;
  /// const Stmt * (STMT_LABEL, STMT_CASE, STMT_DEFAULT) -> the number of the innermost jump scope
  /// it is in. One that is not there is in the whole body alone, or not in the body at all: in a
  /// statement that an error left nothing of.
  UintptrVoidTable labels;
  /// unsigned[]: for each statement the walk is in, the jump scope before it.
  GrowableBuffer around;
  /// The jump scope the walk is in.
  unsigned current;
} JumpCheck;

/// \param d A declaration in a body.
/// \return the note about a jump into its scope, Clang's; NULL if any jump may enter it.
static const char *scopeNote(const Decl *d) {
  if (d->kind == DECL_VAR && Decl_extra(d)->cleanup)
    return "jump bypasses initialization of variable with __attribute__((cleanup))";
  if (d->kind == DECL_VAR && QualType_isVariablyModified(d->type))
    return "jump bypasses initialization of variable length array";
  if (d->kind == DECL_TYPEDEF && QualType_isVariablyModified(d->type))
    return "jump bypasses initialization of VLA typedef";
  return NULL;
}

bool Sema_makesJumpScope(const Decl *d) {
  return scopeNote(d) != NULL;
}

// ---------------------------------------------------------------------------------------------
// The walk

/// \param c The check.
/// \param i The number of a jump scope.
/// \return it, valid until the next one begins.
static JumpScope *scopeAt(const JumpCheck *c, unsigned i) {
  assert(i < c->scopes.used / sizeof(JumpScope) && "a jump scope that has begun");
  return (JumpScope *)c->scopes.data + i;
}

/// Begin a jump scope in the current one.
///
/// \param c The check.
/// \param decl The declaration that makes it, or NULL for the whole body.
static void beginScope(JumpCheck *c, const Decl *decl) {
  JumpScope scope = {decl, c->current, UINT_MAX};
  c->current = (unsigned)(c->scopes.used / sizeof(JumpScope));
  GrowableBuffer_append(&c->scopes, &scope, sizeof(scope));
}

/// End the jump scopes that are inside of another one.
///
/// \param c The check.
/// \param outer The number of the other one, which the current one is or is inside of.
static void endScopes(JumpCheck *c, unsigned outer) {
  unsigned last = (unsigned)(c->scopes.used / sizeof(JumpScope)) - 1;
  while (c->current != outer) {
    JumpScope *scope = scopeAt(c, c->current);
    scope->last = last;
    c->current = scope->parent;
  }
}

/// Take what a statement is to the check, before what is in it.
///
/// \param c The check.
/// \param st The statement.
static void enterStmt(JumpCheck *c, const Stmt *st) {
  switch (st->kind) {
  case STMT_DECL:
    for (size_t i = 0; i < st->u.decl.count; ++i) {
      if (scopeNote(st->u.decl.decls[i]))
        beginScope(c, st->u.decl.decls[i]);
    }
    return;
  case STMT_LABEL:
  case STMT_CASE:
  case STMT_DEFAULT:
    if (c->current)
      UintptrVoidTable_set(&c->labels, (uintptr_t)st, (void *)(uintptr_t)c->current);
    return;
  case STMT_GOTO:
  case STMT_SWITCH: {
    Jump jump = {st, c->current};
    GrowableBuffer_append(&c->jumps, &jump, sizeof(jump));
    return;
  }
  case STMT_NULL:
  case STMT_COMPOUND:
  case STMT_EXPR:
  case STMT_IF:
  case STMT_WHILE:
  case STMT_DO:
  case STMT_FOR:
  case STMT_BREAK:
  case STMT_CONTINUE:
  case STMT_RETURN:
  case STMT_ATTRIBUTED:
    return;
  }
}

/// \param kind The kind of a statement.
/// \return whether the jump scopes that begin in it go on after it: in a declaration, and in one
///   after a label (C23) or an attribute, which is among the statements of the block all the same.
///   (Clang 18 ends them with a statement that has attributes, Clang 23 does not.)
static bool scopesOutlive(StmtKind kind) {
  switch (kind) {
  case STMT_DECL:
  case STMT_LABEL:
  case STMT_CASE:
  case STMT_DEFAULT:
  case STMT_ATTRIBUTED:
    return true;
  case STMT_NULL:
  case STMT_COMPOUND:
  case STMT_EXPR:
  case STMT_IF:
  case STMT_SWITCH:
  case STMT_WHILE:
  case STMT_DO:
  case STMT_FOR:
  case STMT_GOTO:
  case STMT_BREAK:
  case STMT_CONTINUE:
  case STMT_RETURN:
    return false;
  }
  assert(false && "unknown statement kind");
  return false;
}

/// Find the jump scopes, the jumps and the labels of a body.
///
/// \param c The check.
/// \param body The body.
static void walkBody(JumpCheck *c, const Stmt *body) {
  StmtWalk w;
  // It is only read.
  StmtWalk_init(&w, (Stmt *)body);
  Stmt *st;
  bool entering;
  while (StmtWalk_next(&w, &st, &entering)) {
    if (entering) {
      GrowableBuffer_append(&c->around, &c->current, sizeof(c->current));
      enterStmt(c, st);
      continue;
    }
    c->around.used -= sizeof(unsigned);
    if (!scopesOutlive(st->kind))
      endScopes(c, *(const unsigned *)(c->around.data + c->around.used));
  }
  StmtWalk_done(&w);
}

// ---------------------------------------------------------------------------------------------
// The jumps

/// \param c The check.
/// \param outer The number of a jump scope.
/// \param inner Another one, or the same.
/// \return whether the second is the first or inside of it.
static bool isAround(const JumpCheck *c, unsigned outer, unsigned inner) {
  return outer <= inner && inner <= scopeAt(c, outer)->last;
}

/// Check a jump to a label.
///
/// \param c The check.
/// \param from The number of the innermost jump scope the jump is in.
/// \param label The statement of the label.
/// \param loc Where an error is.
/// \param message The error; a note for each jump scope it enters follows, the innermost first.
static void
checkJump(JumpCheck *c, unsigned from, const Stmt *label, SMLoc loc, const char *message) {
  const UintptrVoidTableEntry *entry = UintptrVoidTable_find(&c->labels, (uintptr_t)label);
  unsigned to = entry ? (unsigned)(uintptr_t)entry->value : 0;
  if (isAround(c, to, from))
    return;
  SourceMgr *sm = c->s->sm;
  SourceMgr_reportError(sm, loc, "%s", message);
  // Once nothing is shown any more the notes, of which there may be many, are not even made.
  for (; !isAround(c, to, from) && !SourceMgr_isSilenced(sm); to = scopeAt(c, to)->parent) {
    const Decl *decl = scopeAt(c, to)->decl;
    SourceMgr_reportNote(sm, decl->nameRange.start, "%s", scopeNote(decl));
  }
}

/// \param label A `case` or a `default`.
/// \return where Clang has it: its keyword, or for a `case` whose keyword was forgotten, and which
///   starts with its constant, the operator of that.
static SMLoc labelLoc(const Stmt *label) {
  const Expr *value = label->u.caseLabel.value;
  return value && value->range.start == label->range.start ? value->loc : label->range.start;
}

/// Check the jumps of a `switch`, the last one of its labels first.
///
/// \param c The check.
/// \param jump The `switch`.
/// \param labels const Stmt *[]: a buffer for its labels.
static void checkSwitch(JumpCheck *c, const Jump *jump, GrowableBuffer *labels) {
  labels->used = 0;
  for (const Stmt *l = jump->stmt->u.switchOn.firstLabel; l; l = l->u.caseLabel.next)
    GrowableBuffer_append(labels, &l, sizeof(l));
  for (size_t i = labels->used / sizeof(const Stmt *); i-- > 0;) {
    const Stmt *label = ((const Stmt *const *)labels->data)[i];
    checkJump(
        c,
        jump->scope,
        label,
        labelLoc(label),
        "cannot jump from switch statement to this case label");
  }
}

void Sema_checkJumps(Sema *s, const Stmt *body) {
  JumpCheck c = {.s = s};
  UintptrVoidTable_initWithCapacity(&c.labels, 8);
  beginScope(&c, NULL);
  walkBody(&c, body);
  assert(!c.current && "every jump scope has ended but the whole body");
  GrowableBuffer labels = {0};
  // As in Clang, the last one first.
  for (size_t i = c.jumps.used / sizeof(Jump); i-- > 0;) {
    const Jump *jump = (const Jump *)c.jumps.data + i;
    if (jump->stmt->kind == STMT_SWITCH) {
      checkSwitch(&c, jump, &labels);
      continue;
    }
    const Stmt *label = jump->stmt->u.label.decl->u.label.stmt;
    // Without a statement it was reported (see Sema_finishLabels()).
    if (label)
      checkJump(
          &c,
          jump->scope,
          label,
          jump->stmt->range.start,
          "cannot jump from this goto statement to its label");
  }
  GrowableBuffer_done(&labels);
  GrowableBuffer_done(&c.around);
  UintptrVoidTable_done(&c.labels);
  GrowableBuffer_done(&c.jumps);
  GrowableBuffer_done(&c.scopes);
}
