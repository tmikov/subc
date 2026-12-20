/// \file ParserFixture.c
/// A source string through the preprocessor, the token stream, sema and the parser.

#include "ParserFixture.h"

#include "test_common.h"

#include <inttypes.h>
#include <string.h>

void ParserFixture_init(ParserFixture *f, const char *targetName, const char *src) {
  ParserFixture_initWith(f, targetName, src, 0);
}

void ParserFixture_initWith(
    ParserFixture *f,
    const char *targetName,
    const char *src,
    unsigned flags) {
  const Target *target = Target_find(StringRef_fromCString(targetName));
  TEST_ASSERT(target, "the target is known");
  PPFixture_initUnstarted(&f->pp);
  SourceMgr_setPedantic(&f->pp.tsm.sm, (flags & PARSER_FIXTURE_PEDANTIC) != 0, false);
  PP_setTarget(&f->pp.pp, target);
  TokenStream_registerPragmas(&f->pp.pp);
  PPFixture_startBuffer(&f->pp, src, strlen(src), "test.c");
  IdentTable_init(&f->idents, &f->pp.idents, &f->pp.alloc);
  TokenStream_init(&f->ts, &f->pp.pp, &f->idents, target);
  TypeTable_init(&f->types, target, &f->pp.alloc, &f->pp.idents);
  Sema_init(&f->sema, &f->pp.tsm.sm, &f->types, &f->idents, &f->pp.idents, &f->pp.alloc);
  Parser_init(&f->parser, &f->ts, &f->sema);
}

void ParserFixture_done(ParserFixture *f) {
  Parser_done(&f->parser);
  Sema_done(&f->sema);
  TypeTable_done(&f->types);
  TokenStream_done(&f->ts);
  IdentTable_done(&f->idents);
  PPFixture_done(&f->pp);
}

void ParserFixture_parse(ParserFixture *f) {
  Parser_parseTranslationUnit(&f->parser);
}

Expr *ParserFixture_parseExpr(ParserFixture *f) {
  Expr *e = Parser_parseExpression(&f->parser);
  TEST_ASSERT(Parser_atEnd(&f->parser), "the expression is the whole source");
  return e;
}

Decl *ParserFixture_lookup(ParserFixture *f, const char *name) {
  const UniqString *s = StringTable_getString(&f->pp.idents, StringRef_fromCString(name));
  return Scope_lookup(IdentTable_get(&f->idents, s), NS_ORDINARY);
}

void ParserFixture_spellType(QualType t, StringBuffer *out) {
  QualType_print(t, out);
}

/// Append the source text of \p range.
///
/// \param range A range in one buffer.
/// \param out Receives the text.
static void appendRange(SMRange range, StringBuffer *out) {
  StringBuffer_appendSprintf(out, "%.*s", (int)(range.end - range.start), range.start);
}

void ParserFixture_describeExpr(const Expr *e, bool implicit, StringBuffer *out) {
  if (!e) {
    StringBuffer_append(out, "<null>");
    return;
  }
  switch (e->kind) {
  case EXPR_INT_LITERAL:
  case EXPR_FLOAT_LITERAL:
  case EXPR_CHAR_LITERAL:
  case EXPR_ENUM_CONST:
    appendRange(e->range, out);
    return;
  case EXPR_PAREN:
    StringBuffer_append(out, "paren(");
    ParserFixture_describeExpr(e->u.paren.sub, implicit, out);
    StringBuffer_append(out, ")");
    return;
  case EXPR_UNARY:
    StringBuffer_appendSprintf(out, "(%s ", ExprOp_spelling(e->u.unary.op));
    ParserFixture_describeExpr(e->u.unary.operand, implicit, out);
    StringBuffer_append(out, ")");
    return;
  case EXPR_BINARY:
    StringBuffer_appendSprintf(out, "(%s ", ExprOp_spelling(e->u.binary.op));
    ParserFixture_describeExpr(e->u.binary.lhs, implicit, out);
    StringBuffer_append(out, " ");
    ParserFixture_describeExpr(e->u.binary.rhs, implicit, out);
    StringBuffer_append(out, ")");
    return;
  case EXPR_CONDITIONAL:
    StringBuffer_append(out, "(?: ");
    ParserFixture_describeExpr(e->u.conditional.cond, implicit, out);
    StringBuffer_append(out, " ");
    if (e->u.conditional.lhs)
      ParserFixture_describeExpr(e->u.conditional.lhs, implicit, out);
    else
      StringBuffer_append(out, "<omitted>");
    StringBuffer_append(out, " ");
    ParserFixture_describeExpr(e->u.conditional.rhs, implicit, out);
    StringBuffer_append(out, ")");
    return;
  case EXPR_CAST:
    StringBuffer_append(out, "(cast ");
    QualType_print(e->type, out);
    StringBuffer_append(out, " ");
    ParserFixture_describeExpr(e->u.cast.operand, implicit, out);
    StringBuffer_append(out, ")");
    return;
  case EXPR_IMPLICIT_CAST:
    if (!implicit) {
      ParserFixture_describeExpr(e->u.cast.operand, implicit, out);
      return;
    }
    StringBuffer_append(out, "(implicit ");
    QualType_print(e->type, out);
    StringBuffer_appendSprintf(out, " %s ", CastKind_name(e->u.cast.castKind));
    ParserFixture_describeExpr(e->u.cast.operand, implicit, out);
    StringBuffer_append(out, ")");
    return;
  case EXPR_SIZEOF:
  case EXPR_ALIGNOF:
    StringBuffer_appendSprintf(out, "(%s ", Keyword_spelling(e->u.trait.spelling));
    if (e->u.trait.isType)
      QualType_print(e->u.trait.argType, out);
    else
      ParserFixture_describeExpr(e->u.trait.argExpr, implicit, out);
    StringBuffer_append(out, ")");
    return;
  }
  StringBuffer_append(out, "<?>");
}

void ParserFixture_expectDiags(ParserFixture *f, const char *expected) {
  StringBuffer sb;
  StringBuffer_init(&sb);
  PPFixture_describeDiags(&f->pp, false, &sb);
  bool same = strcmp(sb.data, expected) == 0;
  if (!same)
    printf("  diagnostics:\n    got:      %s\n    expected: %s\n", sb.data, expected);
  StringBuffer_done(&sb);
  TestSourceMgr_clearDiagnostics(&f->pp.tsm);
  TEST_ASSERT(same, "the diagnostics are Clang's");
}

void ParserFixture_expectType(ParserFixture *f, const char *name, const char *type) {
  Decl *d = ParserFixture_lookup(f, name);
  if (!d)
    printf("  %s is not declared\n", name);
  TEST_ASSERT(d, "the name is declared");
  StringBuffer sb;
  StringBuffer_init(&sb);
  // A typedef name has a typedef type; Clang's AST shows the type it stands for.
  QualType_print(d->kind == DECL_TYPEDEF ? TypedefType_underlying(d->type) : d->type, &sb);
  bool same = strcmp(sb.data, type) == 0;
  if (!same)
    printf("  %s: type '%s', expected '%s'\n", name, sb.data, type);
  StringBuffer_done(&sb);
  TEST_ASSERT(same, "the type is Clang's");
}

Expr *ParserFixture_parseExprIn(
    ParserFixture *f,
    const char *target,
    const char *src,
    unsigned flags,
    const char *diags) {
  ParserFixture_initWith(f, target, src, flags);
  Expr *e = ParserFixture_parseExpr(f);
  printf("  row: %s\n", src);
  ParserFixture_expectDiags(f, diags);
  return e;
}

void ParserFixture_expectTree(const Expr *e, bool implicit, const char *expected) {
  StringBuffer sb;
  StringBuffer_init(&sb);
  ParserFixture_describeExpr(e, implicit, &sb);
  bool same = strcmp(sb.data, expected) == 0;
  if (!same)
    printf("  tree '%s', expected '%s'\n", sb.data, expected);
  StringBuffer_done(&sb);
  TEST_ASSERT(same, "the tree is Clang's");
}

void ParserFixture_expectTypeSpelled(QualType t, const char *expected) {
  StringBuffer sb;
  StringBuffer_init(&sb);
  QualType_print(t, &sb);
  bool same = strcmp(sb.data, expected) == 0;
  if (!same)
    printf("  type '%s', expected '%s'\n", sb.data, expected);
  StringBuffer_done(&sb);
  TEST_ASSERT(same, "the type is Clang's");
}
