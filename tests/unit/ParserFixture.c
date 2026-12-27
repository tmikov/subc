/// \file ParserFixture.c
/// A source string through the preprocessor, the token stream, sema and the parser.

#include "ParserFixture.h"

#include "test_common.h"

#include <inttypes.h>
#include <stdint.h>
#include <string.h>

void ParserFixture_init(ParserFixture *f, const char *targetName, const char *src) {
  ParserFixture_initWith(f, targetName, src, 0);
}

void ParserFixture_initWith(
    ParserFixture *f,
    const char *targetName,
    const char *src,
    unsigned flags) {
  ParserFixture_initFiles(f, targetName, src, flags, NULL, NULL);
}

void ParserFixture_initFiles(
    ParserFixture *f,
    const char *targetName,
    const char *src,
    unsigned flags,
    const PPTestFile *files,
    const PPIncludeObserver *observer) {
  const Target *target = Target_find(StringRef_fromCString(targetName));
  TEST_ASSERT(target, "the target is known");
  PPFixture_initUnstarted(&f->pp);
  if (files) {
    size_t count = 0;
    while (files[count].name)
      ++count;
    PPFixture_setFiles(&f->pp, files, count);
  }
  PP_setIncludeObserver(&f->pp.pp, observer);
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

void ParserFixture_describeInit(const Init *init, StringBuffer *out) {
  if (!init) {
    StringBuffer_append(out, "_");
    return;
  }
  if (Init_isShared(init))
    StringBuffer_append(out, "*");
  switch (init->kind) {
  case INIT_EXPR:
    ParserFixture_describeExpr(init->u.expr, false, out);
    return;
  case INIT_STRING:
    appendRange(init->u.string.literal->range, out);
    StringBuffer_appendSprintf(out, "#%llu", (unsigned long long)init->u.string.length);
    return;
  case INIT_UPDATE:
    StringBuffer_append(out, init->u.update.elided ? "elided(" : "update(");
    ParserFixture_describeInit(init->u.update.base, out);
    StringBuffer_append(out, ", ");
    ParserFixture_describeInit(init->u.update.updater, out);
    StringBuffer_append(out, ")");
    return;
  case INIT_ATOMIC:
    StringBuffer_append(out, "atomic(");
    ParserFixture_describeInit(init->u.atomic.value, out);
    StringBuffer_append(out, ")");
    return;
  case INIT_LIST:
    StringBuffer_append(out, init->keepHoles ? "{~" : "{");
    for (uint64_t k = 0; k < Init_entryCount(init); ++k) {
      uint64_t i, last;
      const Init *slot = Init_entry(init, k, &i, &last);
      if (QualType_kind(init->type) == TY_UNION) {
        if (i != init->u.list.unionMember)
          continue;
        StringBuffer_appendSprintf(out, ".%llu=", (unsigned long long)i);
      } else if (k) {
        StringBuffer_append(out, ", ");
      }
      if (init->sparse && i == last)
        StringBuffer_appendSprintf(out, "[%llu]=", (unsigned long long)i);
      else if (init->sparse)
        StringBuffer_appendSprintf(
            out, "[%llu ... %llu]=", (unsigned long long)i, (unsigned long long)last);
      ParserFixture_describeInit(slot, out);
    }
    StringBuffer_append(out, "}");
    return;
  }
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
    StringBuffer_appendSprintf(
        out,
        "(%s%s ",
        e->u.unary.op == EXPR_OP_POST_INC || e->u.unary.op == EXPR_OP_POST_DEC ? "post" : "",
        ExprOp_spelling(e->u.unary.op));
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
  case EXPR_DECL_REF:
  case EXPR_OVERLOAD_REF:
  case EXPR_STRING_LITERAL:
  case EXPR_PREDEFINED:
    appendRange(e->range, out);
    return;
  case EXPR_COMPOUND_LITERAL:
    StringBuffer_append(out, "(compound ");
    QualType_print(e->type, out);
    StringBuffer_append(out, " ");
    ParserFixture_describeInit(e->u.compound.init, out);
    StringBuffer_append(out, ")");
    return;
  case EXPR_TRANSPARENT_UNION:
    StringBuffer_append(out, "(union ");
    QualType_print(e->type, out);
    StringBuffer_appendSprintf(out, " #%zu ", e->u.unionArg.memberIndex);
    ParserFixture_describeExpr(e->u.unionArg.operand, implicit, out);
    StringBuffer_append(out, ")");
    return;
  case EXPR_SUBSCRIPT:
    StringBuffer_append(out, "([] ");
    ParserFixture_describeExpr(e->u.subscript.lhs, implicit, out);
    StringBuffer_append(out, " ");
    ParserFixture_describeExpr(e->u.subscript.rhs, implicit, out);
    StringBuffer_append(out, ")");
    return;
  case EXPR_CALL:
    StringBuffer_append(out, "(call ");
    ParserFixture_describeExpr(e->u.call.callee, implicit, out);
    for (unsigned i = 0; i < e->u.call.argCount; ++i) {
      StringBuffer_append(out, " ");
      ParserFixture_describeExpr(e->u.call.args[i], implicit, out);
    }
    StringBuffer_append(out, ")");
    return;
  case EXPR_RECOVERY:
    StringBuffer_append(out, "(recovery");
    for (size_t i = 0; i < e->u.recovery.count; ++i) {
      StringBuffer_append(out, " ");
      ParserFixture_describeExpr(e->u.recovery.subs[i], implicit, out);
    }
    StringBuffer_append(out, ")");
    return;
  case EXPR_MEMBER: {
    if (!e->u.member.record.type) {
      StringBuffer_appendSprintf(out, "(%s ", e->u.member.arrow ? "->" : ".");
      ParserFixture_describeExpr(e->u.member.base, implicit, out);
      StringBuffer_appendSprintf(out, " %s)", e->u.member.name->data);
      return;
    }
    const RecordMember *m = RecordType_member(e->u.member.record, e->u.member.memberIndex);
    StringBuffer_appendSprintf(out, "(%s ", e->u.member.arrow ? "->" : ".");
    ParserFixture_describeExpr(e->u.member.base, implicit, out);
    StringBuffer_appendSprintf(out, " %s)", m->name ? m->name->data : "<anonymous>");
    return;
  }
  case EXPR_ASSIGN:
    StringBuffer_appendSprintf(out, "(%s ", ExprOp_spelling(e->u.assign.op));
    ParserFixture_describeExpr(e->u.assign.lhs, implicit, out);
    StringBuffer_append(out, " ");
    ParserFixture_describeExpr(e->u.assign.rhs, implicit, out);
    StringBuffer_append(out, ")");
    return;
  case EXPR_GENERIC:
    StringBuffer_append(out, "(_Generic ");
    if (e->u.generic.control)
      ParserFixture_describeExpr(e->u.generic.control, implicit, out);
    else
      QualType_print(e->u.generic.controlType, out);
    StringBuffer_appendSprintf(out, " #%u ", e->u.generic.selected);
    ParserFixture_describeExpr(e->u.generic.assocs[e->u.generic.selected].expr, implicit, out);
    StringBuffer_append(out, ")");
    return;
  case EXPR_CHOOSE:
    StringBuffer_append(out, "(choose ");
    ParserFixture_describeExpr(e->u.choose.cond, implicit, out);
    StringBuffer_append(out, e->u.choose.chooseLhs ? " [" : " ");
    ParserFixture_describeExpr(e->u.choose.lhs, implicit, out);
    StringBuffer_append(out, e->u.choose.chooseLhs ? "] " : " [");
    ParserFixture_describeExpr(e->u.choose.rhs, implicit, out);
    StringBuffer_append(out, e->u.choose.chooseLhs ? ")" : "])");
    return;
  case EXPR_OFFSETOF:
    StringBuffer_append(out, "(offsetof ");
    QualType_print(e->u.offsetOf.type, out);
    for (unsigned i = 0; i < e->u.offsetOf.count; ++i) {
      const OffsetOfComponent *c = &e->u.offsetOf.comps[i];
      if (c->kind == OFFSETOF_ARRAY) {
        StringBuffer_append(out, " [");
        ParserFixture_describeExpr(c->index, implicit, out);
        StringBuffer_append(out, "]");
      } else {
        StringBuffer_appendSprintf(out, " .%s", c->name ? c->name->data : "<anonymous>");
      }
    }
    StringBuffer_append(out, ")");
    return;
  case EXPR_TYPES_COMPATIBLE:
    StringBuffer_append(out, "(types_compatible_p ");
    QualType_print(e->u.typesCompatible.a, out);
    StringBuffer_append(out, ", ");
    QualType_print(e->u.typesCompatible.b, out);
    StringBuffer_append(out, ")");
    return;
  case EXPR_VA_ARG:
    StringBuffer_append(out, "(va_arg ");
    ParserFixture_describeExpr(e->u.vaArg.list, implicit, out);
    StringBuffer_append(out, " ");
    QualType_print(e->type, out);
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

// ---------------------------------------------------------------------------------------------
// The stack per level of recursion

/// Store the address of a local variable of this function, as a number: where the stack is.
///
/// \param position Receives the address.
static COMPILER_NEVER_INLINE void stackPosition(uintptr_t *position) {
  volatile char here = 0;
  *position = (uintptr_t)&here;
}

/// What stackProbeHandler() records.
typedef struct StackProbe {
  /// Whether a limit was reached.
  bool reported;
  /// The stack position of the handler when it was.
  uintptr_t position;
} StackProbe;

/// A diagnostic handler that records where the stack is when a limit of the parser is reached
/// (its fatal error): at the deepest level of the recursion.
///
/// \param info The diagnostic.
/// \param context The StackProbe.
static void stackProbeHandler(const DiagnosticInfo *info, void *context) {
  StackProbe *probe = context;
  if (!probe->reported && info->kind == DIAG_KIND_FATAL) {
    probe->reported = true;
    stackPosition(&probe->position);
  }
}

/// The most stack, in bytes, that one level of the parser's recursion may use in an optimized
/// build: PARSER_MAX_BRACKET_DEPTH levels of it, of one kind of bracket, fit the 384 KB the
/// preprocessor's nesting gets (see test_pp_locations.c), a small thread stack. Each kind of
/// bracket, `(`, `[` and `{`, has its own limit, and each may be nested without the others
/// (`a[a[...]]`, the braces of an initializer, compound literals), so a translation unit that
/// takes all three to their limit recurses three times as deep: about 1 MB at this budget.
#define MAX_STACK_PER_LEVEL 1400u

/// Whether the build is held to MAX_STACK_PER_LEVEL: only one that the compiler optimizes and
/// that has no address sanitizer (see test_pp_locations.c).
#if defined(__OPTIMIZE__) && !defined(__SANITIZE_ADDRESS__)
#define CHECK_PARSER_STACK 1
#else
#define CHECK_PARSER_STACK 0
#endif
#if defined(__has_feature)
#if __has_feature(address_sanitizer)
#undef CHECK_PARSER_STACK
#define CHECK_PARSER_STACK 0
#endif
#endif

/// Check the stack per level of a recursion (see ParserFixture_checkStackPerLevel()).
///
/// \param what The recursion.
/// \param src The source.
/// \param unit Whether it is a translation unit.
/// \param bodies Whether the bodies of its functions are parsed.
/// \param levels The number of levels.
static void checkStack(const char *what, const char *src, bool unit, bool bodies, unsigned levels) {
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src);
  Parser_setParseBodies(&f.parser, bodies);
  StackProbe probe = {false, 0};
  SourceMgr_setDiagnosticHandler(&f.pp.tsm.sm, stackProbeHandler, &probe);
  uintptr_t top;
  stackPosition(&top);
  if (unit)
    ParserFixture_parse(&f);
  else
    Parser_parseExpression(&f.parser);
  TEST_ASSERT(probe.reported, "the limit was reached");
  size_t used = (size_t)(top > probe.position ? top - probe.position : probe.position - top);
  printf(
      "  %s: %zu bytes per level (%zu bytes for %u levels)\n", what, used / levels, used, levels);
  if (CHECK_PARSER_STACK)
    TEST_ASSERT(used / levels <= MAX_STACK_PER_LEVEL, "a level of recursion fits its budget");
  ParserFixture_done(&f);
}

void ParserFixture_checkStackPerLevel(
    const char *what,
    const char *src,
    bool unit,
    unsigned levels) {
  checkStack(what, src, unit, false, levels);
}

void ParserFixture_checkBodyStackPerLevel(const char *what, const char *src, unsigned levels) {
  checkStack(what, src, true, true, levels);
}
