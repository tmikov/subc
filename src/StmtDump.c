/// \file StmtDump.c
/// The text dump of statements. One walk writes it: a statement writes its line when it is entered,
/// and what belongs between its parts (an `else`, the condition of a `do`) is written when the walk
/// comes there.

#include "StmtDump.h"

#include "DeclDumpInternal.h"

#include <assert.h>

/// Start a line.
///
/// \param d The dump.
/// \param depth The levels of indentation.
/// \param word Its first word.
static void startLine(Dump *d, unsigned depth, const char *word) {
  Dump_indent(d, depth);
  StringBuffer_append(d->out_, word);
}

/// Append an expression: as it is written, its type, and the implicit conversions around it from
/// the inside out.
///
/// \param d The dump.
/// \param e The expression.
static void appendExpr(Dump *d, const Expr *e) {
  const Expr *written = e;
  while (written->kind == EXPR_IMPLICIT_CAST)
    written = written->u.cast.operand;
  StringBuffer_pushBack(d->out_, ' ');
  Expr_print(written, d->s_->types, false, d->out_);
  if (Expr_isUnchecked(written)) {
    StringBuffer_append(d->out_, " unchecked");
  } else {
    StringBuffer_pushBack(d->out_, ' ');
    QualType_printQuoted(written->type, d->out_);
  }
  // Seldom more than three, so that finding each from the outside again costs nothing.
  for (const Expr *inner = written; inner != e;) {
    const Expr *cast = e;
    while (cast->u.cast.operand != inner)
      cast = cast->u.cast.operand;
    StringBuffer_appendSprintf(d->out_, " <%s ", CastKind_name(cast->u.cast.castKind));
    QualType_printQuoted(cast->type, d->out_);
    StringBuffer_pushBack(d->out_, '>');
    inner = cast;
  }
}

/// Append a line with one expression.
///
/// \param d The dump.
/// \param depth The levels of indentation.
/// \param word Its first word.
/// \param e The expression, or NULL: there is no line then.
static void exprLine(Dump *d, unsigned depth, const char *word, const Expr *e) {
  if (!e)
    return;
  startLine(d, depth, word);
  appendExpr(d, e);
  StringBuffer_pushBack(d->out_, '\n');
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
    return "decl";
  case STMT_SWITCH:
    return "switch";
  case STMT_CASE:
    return "case";
  case STMT_DEFAULT:
    return "default";
  case STMT_LABEL:
    return "label";
  case STMT_GOTO:
    return "goto";
  case STMT_ATTRIBUTED:
    return "attributed";
  }
  assert(false && "unknown statement kind");
  return "";
}

/// \param stmt A statement.
/// \return the levels of indentation it adds for what is in it: none if it is a label or
///   attributes, of which any number may be on one statement.
static unsigned addedDepth(const Stmt *stmt) {
  return stmt->kind != STMT_CASE && stmt->kind != STMT_DEFAULT && stmt->kind != STMT_LABEL &&
      stmt->kind != STMT_ATTRIBUTED;
}

/// Write what belongs before a statement that is a part of another one.
///
/// \param d The dump.
/// \param stmt The part.
/// \param parent The statement it is in.
/// \param depth The levels of indentation of \p parent, if it is not a label.
static void beforePart(Dump *d, const Stmt *stmt, const Stmt *parent, unsigned depth) {
  if (parent->kind == STMT_IF && stmt == parent->u.ifElse.otherwise) {
    startLine(d, depth, "else\n");
  } else if (parent->kind == STMT_FOR && stmt == parent->u.forLoop.body) {
    exprLine(d, depth + 1, "cond", parent->u.forLoop.cond);
    exprLine(d, depth + 1, "step", parent->u.forLoop.step);
  }
}

/// Append what a statement refers to: ` -> `, its kind and its place.
///
/// \param d The dump.
/// \param target The statement.
static void appendTarget(Dump *d, const Stmt *target) {
  StringBuffer_appendSprintf(d->out_, " -> %s", kindWord(target));
  Dump_appendPlace(d->s_->sm, target->range.start, d->out_);
}

/// Append the constant of a `case`: the expression and its value.
///
/// \param d The dump.
/// \param stmt The `case`.
static void appendCase(Dump *d, const Stmt *stmt) {
  appendExpr(d, stmt->u.caseLabel.value);
  if (stmt->u.caseLabel.constant) {
    StringBuffer_append(d->out_, " = ");
    ConstValue_format(d->s_->types, stmt->u.caseLabel.constant, d->out_);
  }
}

/// Write the line of a statement, with the declarations of a declaration under it.
///
/// \param d The dump.
/// \param stmt The statement.
/// \param parent The statement it is in, or NULL.
/// \param depth The levels of indentation.
static void stmtLine(Dump *d, const Stmt *stmt, const Stmt *parent, unsigned depth) {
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
  case STMT_SWITCH:
    appendExpr(d, stmt->u.switchOn.cond);
    break;
  case STMT_CASE:
    appendCase(d, stmt);
    appendTarget(d, stmt->u.caseLabel.target);
    break;
  case STMT_DEFAULT:
    appendTarget(d, stmt->u.caseLabel.target);
    break;
  case STMT_LABEL:
    StringBuffer_appendSprintf(d->out_, " %s", Decl_name(stmt->u.label.decl));
    break;
  case STMT_GOTO:
    StringBuffer_appendSprintf(d->out_, " %s", Decl_name(stmt->u.label.decl));
    if (stmt->u.label.decl->u.label.stmt)
      appendTarget(d, stmt->u.label.decl->u.label.stmt);
    break;
  case STMT_RETURN:
    if (stmt->u.ret.value)
      appendExpr(d, stmt->u.ret.value);
    break;
  case STMT_BREAK:
  case STMT_CONTINUE:
    appendTarget(d, stmt->u.jump.target);
    break;
  case STMT_ATTRIBUTED:
    for (const Attr *a = stmt->u.attributed.attrs; a; a = a->next)
      StringBuffer_appendSprintf(d->out_, " %s", a->info->name);
    break;
  default:
    break;
  }
  StringBuffer_append(d->out_, stmt->hasError ? " error\n" : "\n");
  if (stmt->kind == STMT_DECL) {
    for (size_t i = 0; i < stmt->u.decl.count; ++i)
      Dump_appendDecl(d, stmt->u.decl.decls[i], depth + 1);
  }
}

void StmtDump_print(Sema *s, Stmt *stmt, unsigned depth, StringBuffer *out) {
  Dump d;
  Dump_init(&d, s, NULL, out);
  StmtWalk w;
  StmtWalk_init(&w, stmt);
  bool entering;
  while (StmtWalk_next(&w, &stmt, &entering)) {
    if (!entering) {
      depth -= addedDepth(stmt);
      if (stmt->kind == STMT_DO)
        exprLine(&d, depth, "while", stmt->u.loop.cond);
      continue;
    }
    const Stmt *parent = StmtWalk_parent(&w, stmt);
    if (parent)
      beforePart(&d, stmt, parent, depth - 1);
    stmtLine(&d, stmt, parent, depth);
    depth += addedDepth(stmt);
  }
  StmtWalk_done(&w);
  Dump_done(&d);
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
