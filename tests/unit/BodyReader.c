/// \file BodyReader.c
/// Implementation of BodyReader.h.

#include "BodyReader.h"

#include "ParserInternal.h"
#include "StmtDump.h"
#include "test_common.h"

/// A ParserBodyObserver.
///
/// \param context The BodyReader.
/// \param fn The function, with its body.
static void observe(void *context, const Decl *fn) {
  BodyReader *r = context;
  ++r->bodies;
  TEST_ASSERT(fn->u.function.body, "the observer has the body");
  TEST_ASSERT(!r->sema->function, "the function is not current any more");
  if (r->read)
    r->read(r, fn->u.function.body);
}

void BodyReader_parse(
    ParserFixture *f,
    const char *src,
    BodyReader *r,
    void (*read)(BodyReader *r, Stmt *body)) {
  BodyReader_parseFor(f, "x86_64-linux-gnu", src, r, read);
}

void BodyReader_parseFor(
    ParserFixture *f,
    const char *target,
    const char *src,
    BodyReader *r,
    void (*read)(BodyReader *r, Stmt *body)) {
  ParserFixture_init(f, target, src);
  *r = (BodyReader){.read = read, .sema = &f->sema};
  StringBuffer_init(&r->text);
  Parser_setBodyObserver(&f->parser, observe, r);
  ParserFixture_parse(f);
}

void BodyReader_expectClosed(ParserFixture *f) {
  TEST_ASSERT(Parser_atEnd(&f->parser), "the parse goes to the end of the file");
  TEST_ASSERT(Scope_currentKind(&f->sema.scopes) == SCOPE_FILE, "no scope is open");
  TEST_ASSERT(!f->sema.function, "no function is current");
  // After too many brackets the parser stops where it is.
  if (f->parser.cutOff_)
    return;
  BracketDepths depths = Parser_bracketDepths(&f->parser);
  TEST_ASSERT(!depths.parens && !depths.squares && !depths.braces, "no bracket is open");
}

void BodyReader_countAndDump(BodyReader *r, Stmt *body) {
  StmtWalk w;
  StmtWalk_init(&w, body);
  Stmt *s;
  bool entering;
  size_t depth = 0;
  while (StmtWalk_next(&w, &s, &entering)) {
    if (!entering) {
      --depth;
      continue;
    }
    ++r->statements;
    if (++depth > r->depth)
      r->depth = depth;
  }
  StmtWalk_done(&w);
  StmtDump_print(r->sema, body, 0, &r->text);
}

/// Append the shape of a statement (see BodyReader_describe()).
///
/// \param s The statement.
/// \param out Receives the text.
static void describe(const Stmt *s, StringBuffer *out) {
  switch (s->kind) {
  case STMT_NULL:
    StringBuffer_append(out, ";");
    return;
  case STMT_EXPR:
    StringBuffer_append(out, "e");
    return;
  case STMT_BREAK:
    StringBuffer_append(out, "break");
    return;
  case STMT_COMPOUND:
    StringBuffer_append(out, "{");
    for (size_t k = 0; k < s->u.compound.count; ++k) {
      if (k)
        StringBuffer_append(out, " ");
      describe(s->u.compound.items[k], out);
    }
    StringBuffer_append(out, "}");
    return;
  case STMT_IF:
    StringBuffer_append(out, "if(");
    describe(s->u.ifElse.then, out);
    if (s->u.ifElse.otherwise) {
      StringBuffer_append(out, ", ");
      describe(s->u.ifElse.otherwise, out);
    }
    break;
  case STMT_SWITCH:
    StringBuffer_append(out, "switch(");
    describe(s->u.switchOn.body, out);
    break;
  case STMT_CASE:
  case STMT_DEFAULT:
    StringBuffer_append(out, s->kind == STMT_CASE ? "case(" : "default(");
    describe(s->u.caseLabel.body, out);
    break;
  case STMT_LABEL:
    StringBuffer_appendSprintf(out, "%s(", Decl_name(s->u.label.decl));
    describe(s->u.label.body, out);
    break;
  case STMT_WHILE:
  case STMT_DO:
    StringBuffer_append(out, s->kind == STMT_DO ? "do(" : "while(");
    describe(s->u.loop.body, out);
    break;
  case STMT_FOR:
    StringBuffer_append(out, "for(");
    describe(s->u.forLoop.body, out);
    break;
  default:
    TEST_FAIL("not in the table");
  }
  StringBuffer_append(out, ")");
}

void BodyReader_describe(BodyReader *r, Stmt *body) {
  describe(body, &r->text);
}
