/// \file SemaFallthrough.c
/// The annotations `__attribute__((fallthrough));` of a function body: whether each one is right
/// before a label of a `switch`, as Clang 18 finds it (its FallthroughMapper).
///
/// Clang goes back from each `case` and `default` through the blocks of its graph that hold
/// nothing, and an annotation that it never comes to is an error. Here the walk goes over the
/// statements in the order of the source, with the annotations that are *open*: nothing has run
/// since them on the way that comes here. A `case` or a `default` accepts all of them. Whatever
/// runs closes them, conditions, jumps and another annotation too, and so does a label with a name
/// that is right on a `case` or a `default` (`L: case 1:`). `;`, `{ }`, `do`, the end of a block,
/// of an `if` or of a `switch`, any other label with a name and what declares nothing that exists
/// when the program runs leave them open. What conditions are known to be does not matter:
/// `if (0) x++;` closes them.
///
/// The statements alone are walked: without statement expressions there is none in an expression.

#include "GrowableBuffer.h"
#include "SemaExprInternal.h"
#include "SemaFlow.h"
#include "SemaStmt.h"
#include "UintptrVoidTable.h"

#include <assert.h>
#include <stdint.h>

/// The index of no annotation.
#define NO_ANNOTATION SIZE_MAX

/// An annotation of the body.
typedef struct Annotation {
  /// The statement, STMT_ATTRIBUTED.
  const Stmt *stmt;
  /// The next one in the OpenList it is in, or NO_ANNOTATION.
  size_t next;
  /// Whether a label of a `switch` has accepted it.
  bool isAccepted;
} Annotation;

/// The annotations that are open on one way, by their indices in FallthroughCheck::annotations; an
/// annotation is in one list at most.
typedef struct OpenList {
  /// The first one and the last one; NO_ANNOTATION for none.
  size_t first, last;
} OpenList;

/// The empty list.
static const OpenList kNoneOpen = {NO_ANNOTATION, NO_ANNOTATION};

/// The state of the walk over a body.
typedef struct FallthroughCheck {
  /// Annotation[]: those met so far, in the order of the source.
  GrowableBuffer annotations;
  /// OpenList[]: for each `if` whose `else` the walk is in, those open at the end of its first
  /// statement, the innermost last.
  GrowableBuffer afterThen;
  /// Those open where the walk is.
  OpenList open;
} FallthroughCheck;

/// \param c The check.
/// \param i The index of an annotation.
/// \return the annotation, valid until the next one is added.
static Annotation *annotationAt(FallthroughCheck *c, size_t i) {
  return (Annotation *)(void *)c->annotations.data + i;
}

/// \param st A statement.
/// \return whether it is an annotation.
static bool isAnnotation(const Stmt *st) {
  if (st->kind != STMT_ATTRIBUTED)
    return false;
  for (const Attr *a = st->u.attributed.attrs; a; a = a->next) {
    if (a->kind == ATTR_FALLTHROUGH)
      return true;
  }
  return false;
}

/// \param st A declaration in a block.
/// \return whether something of it is there when the program runs, as Clang's graph has it: an
///   object, with an initializer or not, or a typedef name whose type has bounds to evaluate (not
///   one whose bounds may be constants that subc does not compute).
static bool declaresAtRunTime(const Stmt *st) {
  for (size_t i = 0; i < st->u.decl.count; ++i) {
    const Decl *d = st->u.decl.decls[i];
    if (d->kind == DECL_VAR ||
        (d->kind == DECL_TYPEDEF && QualType_isVariablyModified(d->type) &&
         !QualType_areBoundsNotComputed(d->type)))
      return true;
  }
  return false;
}

/// Come to an annotation.
///
/// \param c The check.
/// \param st The annotation.
static void addAnnotation(FallthroughCheck *c, const Stmt *st) {
  size_t i = c->annotations.used / sizeof(Annotation);
  Annotation a = {st, NO_ANNOTATION, false};
  GrowableBuffer_append(&c->annotations, &a, sizeof(a));
  c->open = (OpenList){i, i};
}

/// Come to a label of a `switch`.
///
/// \param c The check.
static void acceptOpen(FallthroughCheck *c) {
  for (size_t i = c->open.first; i != NO_ANNOTATION; i = annotationAt(c, i)->next)
    annotationAt(c, i)->isAccepted = true;
  c->open = kNoneOpen;
}

/// Come to the end of an `if` with an `else`: what is open after either statement is open.
///
/// \param c The check, at the end of the second statement.
static void joinArms(FallthroughCheck *c) {
  c->afterThen.used -= sizeof(OpenList);
  OpenList then = *(const OpenList *)(const void *)(c->afterThen.data + c->afterThen.used);
  if (then.first == NO_ANNOTATION)
    return;
  if (c->open.first != NO_ANNOTATION) {
    annotationAt(c, then.last)->next = c->open.first;
    then.last = c->open.last;
  }
  c->open = then;
}

/// Come to a statement, before what is in it.
///
/// \param c The check.
/// \param st The statement.
static void enterStmt(FallthroughCheck *c, const Stmt *st) {
  switch (st->kind) {
  case STMT_NULL:
  case STMT_COMPOUND:
  // What is in it runs first.
  case STMT_DO:
    break;
  case STMT_DECL:
    if (declaresAtRunTime(st))
      c->open = kNoneOpen;
    break;
  case STMT_LABEL: {
    // Clang does not look at what is before a label that is right on a `case`.
    StmtKind on = st->u.label.body->kind;
    if (on == STMT_CASE || on == STMT_DEFAULT)
      c->open = kNoneOpen;
    break;
  }
  case STMT_CASE:
  case STMT_DEFAULT:
    acceptOpen(c);
    break;
  case STMT_ATTRIBUTED:
    if (isAnnotation(st))
      addAnnotation(c, st);
    break;
  case STMT_EXPR:
  case STMT_IF:
  case STMT_SWITCH:
  case STMT_WHILE:
  case STMT_FOR:
  case STMT_GOTO:
  case STMT_BREAK:
  case STMT_CONTINUE:
  case STMT_RETURN:
    c->open = kNoneOpen;
    break;
  }
}

/// Leave a statement, after what is in it.
///
/// \param c The check.
/// \param st The statement.
static void leaveStmt(FallthroughCheck *c, const Stmt *st) {
  switch (st->kind) {
  case STMT_IF:
    if (st->u.ifElse.otherwise)
      joinArms(c);
    break;
  case STMT_WHILE:
  case STMT_DO:
  case STMT_FOR:
    // The end of the body goes back to the condition.
    c->open = kNoneOpen;
    break;
  case STMT_NULL:
  case STMT_COMPOUND:
  case STMT_DECL:
  case STMT_EXPR:
  case STMT_SWITCH:
  case STMT_CASE:
  case STMT_DEFAULT:
  case STMT_LABEL:
  case STMT_GOTO:
  case STMT_BREAK:
  case STMT_CONTINUE:
  case STMT_RETURN:
  case STMT_ATTRIBUTED:
    break;
  }
}

/// Find the annotations of a body, and which of them a label accepts.
///
/// \param c The check, empty.
/// \param body The body.
static void findAnnotations(FallthroughCheck *c, const Stmt *body) {
  StmtWalk w;
  // It is read only.
  StmtWalk_init(&w, (Stmt *)body);
  Stmt *st;
  bool entering;
  while (StmtWalk_next(&w, &st, &entering)) {
    if (!entering) {
      leaveStmt(c, st);
      continue;
    }
    const Stmt *parent = StmtWalk_parent(&w, st);
    if (parent && parent->kind == STMT_IF && st == parent->u.ifElse.otherwise) {
      GrowableBuffer_append(&c->afterThen, &c->open, sizeof(c->open));
      c->open = kNoneOpen;
    }
    enterStmt(c, st);
  }
  StmtWalk_done(&w);
}

/// Report the annotations that no label has accepted, but for those that control never comes to.
///
/// \param s The state.
/// \param c The check, after findAnnotations().
/// \param body The body.
static void reportMisplaced(Sema *s, FallthroughCheck *c, const Stmt *body) {
  size_t count = c->annotations.used / sizeof(Annotation);
  UintptrVoidTable marks;
  UintptrVoidTable_init(&marks);
  for (size_t i = 0; i < count; ++i) {
    if (!annotationAt(c, i)->isAccepted)
      UintptrVoidTable_insertKey(&marks, (uintptr_t)annotationAt(c, i)->stmt, NULL);
  }
  if (!UintptrVoidTable_isEmpty(&marks)) {
    FlowResult flow;
    Sema_analyzeFlow(s, body, true, &marks, &flow);
  }
  for (size_t i = 0; i < count; ++i) {
    const Stmt *st = annotationAt(c, i)->stmt;
    const UintptrVoidTableEntry *entry = UintptrVoidTable_find(&marks, (uintptr_t)st);
    if (entry && (uintptr_t)entry->value == FLOW_REACHED) {
      SourceMgr_reportError(
          s->sm, st->range.start, "fallthrough annotation does not directly precede switch label");
    }
  }
  UintptrVoidTable_done(&marks);
}

void Sema_checkFallthrough(Sema *s, const Stmt *body) {
  FallthroughCheck c = {.open = kNoneOpen};
  GrowableBuffer_init(&c.annotations, 8 * sizeof(Annotation));
  GrowableBuffer_init(&c.afterThen, 8 * sizeof(OpenList));
  findAnnotations(&c, body);
  assert(!c.afterThen.used && "each `if` was left");
  reportMisplaced(s, &c, body);
  GrowableBuffer_done(&c.annotations);
  GrowableBuffer_done(&c.afterThen);
}
