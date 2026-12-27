/// \file StmtDump.c
/// The text dump of statements. One walk writes it: a statement writes its line when it is entered,
/// and what belongs between its parts (an `else`, the condition of a `do`) is written when the walk
/// comes there.

#include "StmtDump.h"

#include "DeclDumpInternal.h"

#include <assert.h>

/// The state of the dump of a statement.
typedef struct StmtDump {
  /// The state the statement was made with.
  Sema *s;
  /// The text.
  StringBuffer *out;
} StmtDump;

/// Start a line.
///
/// \param d The dump.
/// \param depth The levels of indentation.
/// \param word Its first word.
static void startLine(StmtDump *d, unsigned depth, const char *word) {
  for (unsigned i = 0; i < depth; ++i)
    StringBuffer_append(d->out, "  ");
  StringBuffer_append(d->out, word);
}

/// Append an expression: as it is written, its type, and the implicit conversions around it from
/// the inside out.
///
/// \param d The dump.
/// \param e The expression.
static void appendExpr(StmtDump *d, const Expr *e) {
  const Expr *written = e;
  while (written->kind == EXPR_IMPLICIT_CAST)
    written = written->u.cast.operand;
  StringBuffer_pushBack(d->out, ' ');
  Expr_print(written, d->s->types, false, d->out);
  if (Expr_isUnchecked(written)) {
    StringBuffer_append(d->out, " unchecked");
  } else {
    StringBuffer_pushBack(d->out, ' ');
    QualType_printQuoted(written->type, d->out);
  }
  // Seldom more than three, so that finding each from the outside again costs nothing.
  for (const Expr *inner = written; inner != e;) {
    const Expr *cast = e;
    while (cast->u.cast.operand != inner)
      cast = cast->u.cast.operand;
    StringBuffer_appendSprintf(d->out, " <%s ", CastKind_name(cast->u.cast.castKind));
    QualType_printQuoted(cast->type, d->out);
    StringBuffer_pushBack(d->out, '>');
    inner = cast;
  }
}

/// Append a line with one expression.
///
/// \param d The dump.
/// \param depth The levels of indentation.
/// \param word Its first word.
/// \param e The expression, or NULL: there is no line then.
static void exprLine(StmtDump *d, unsigned depth, const char *word, const Expr *e) {
  if (!e)
    return;
  startLine(d, depth, word);
  appendExpr(d, e);
  StringBuffer_pushBack(d->out, '\n');
}

/// \param stmt A statement.
/// \return the first word of its line.
static const char *kindWord(const Stmt *stmt) {
  switch (stmt->kind) {
  case STMT_NULL:
    return "null";
  case STMT_COMPOUND:
    return "compound";
  case STMT_EXPR:
    return "expr";
  case STMT_IF:
    return "if";
  case STMT_WHILE:
    return "while";
  case STMT_DO:
    return "do";
  case STMT_FOR:
    return "for";
  case STMT_BREAK:
    return "break";
  case STMT_CONTINUE:
    return "continue";
  case STMT_RETURN:
    return "return";
  case STMT_DECL:
  case STMT_SWITCH:
  case STMT_CASE:
  case STMT_DEFAULT:
  case STMT_LABEL:
  case STMT_GOTO:
  case STMT_ATTRIBUTED:
    break;
  }
  assert(false && "the parser makes no such statement");
  return "";
}

/// Write what belongs before a statement that is a part of another one.
///
/// \param d The dump.
/// \param stmt The part.
/// \param parent The statement it is in.
/// \param depth The levels of indentation of \p parent.
static void beforePart(StmtDump *d, const Stmt *stmt, const Stmt *parent, unsigned depth) {
  if (parent->kind == STMT_IF && stmt == parent->u.ifElse.otherwise) {
    startLine(d, depth, "else\n");
  } else if (parent->kind == STMT_FOR && stmt == parent->u.forLoop.body) {
    exprLine(d, depth + 1, "cond", parent->u.forLoop.cond);
    exprLine(d, depth + 1, "step", parent->u.forLoop.step);
  }
}

/// Write the line of a statement.
///
/// \param d The dump.
/// \param stmt The statement.
/// \param parent The statement it is in, or NULL.
/// \param depth The levels of indentation.
static void stmtLine(StmtDump *d, const Stmt *stmt, const Stmt *parent, unsigned depth) {
  bool isInit = parent && parent->kind == STMT_FOR && stmt == parent->u.forLoop.init;
  startLine(d, depth, isInit ? "init" : kindWord(stmt));
  switch (stmt->kind) {
  case STMT_EXPR:
    appendExpr(d, stmt->u.expr.expr);
    break;
  case STMT_IF:
    appendExpr(d, stmt->u.ifElse.cond);
    break;
  case STMT_WHILE:
    appendExpr(d, stmt->u.loop.cond);
    break;
  case STMT_RETURN:
    if (stmt->u.ret.value)
      appendExpr(d, stmt->u.ret.value);
    break;
  case STMT_BREAK:
  case STMT_CONTINUE:
    StringBuffer_appendSprintf(d->out, " -> %s", kindWord(stmt->u.jump.target));
    Dump_appendPlace(d->s->sm, stmt->u.jump.target->range.start, d->out);
    break;
  default:
    break;
  }
  StringBuffer_append(d->out, stmt->hasError ? " error\n" : "\n");
}

void StmtDump_print(Sema *s, Stmt *stmt, unsigned depth, StringBuffer *out) {
  StmtDump d = {s, out};
  StmtWalk w;
  StmtWalk_init(&w, stmt);
  bool entering;
  while (StmtWalk_next(&w, &stmt, &entering)) {
    if (!entering) {
      --depth;
      if (stmt->kind == STMT_DO)
        exprLine(&d, depth, "while", stmt->u.loop.cond);
      continue;
    }
    const Stmt *parent = StmtWalk_parent(&w, stmt);
    if (parent)
      beforePart(&d, stmt, parent, depth - 1);
    stmtLine(&d, stmt, parent, depth);
    ++depth;
  }
  StmtWalk_done(&w);
}

void BodyDump_init(BodyDump *b, Sema *s) {
  b->s_ = s;
  StringBuffer_init(&b->text_);
  UintptrVoidTable_initWithCapacity(&b->starts_, 8);
}

void BodyDump_done(BodyDump *b) {
  UintptrVoidTable_done(&b->starts_);
  StringBuffer_done(&b->text_);
}

void BodyDump_add(void *context, const Decl *fn) {
  BodyDump *b = context;
  assert(fn->u.function.body && "the observer is told of a body");
  // The table has no integers for values.
  void *start = (void *)(uintptr_t)b->text_.length;
  UintptrVoidTable_set(&b->starts_, (uintptr_t)fn, start);
  StmtDump_print(b->s_, fn->u.function.body, 1, &b->text_);
  StringBuffer_pushBack(&b->text_, '\0');
}

const char *BodyDump_find(BodyDump *b, const Decl *fn) {
  const UintptrVoidTableEntry *entry = UintptrVoidTable_find(&b->starts_, (uintptr_t)fn);
  return entry ? b->text_.data + (uintptr_t)entry->value : NULL;
}
