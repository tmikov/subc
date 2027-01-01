/// \file test_sema_arena.c
/// Unit tests for the arena sema makes expressions in (Sema_setArena()): what goes to it, what goes
/// to the compilation's all the same, and the arena the parser resets after each external
/// declaration.

#include "ParserFixture.h"
#include "ParserInternal.h"
#include "SemaExpr.h"
#include "test_common.h"

#include <stddef.h>
#include <string.h>

/// A fixture whose sema makes expressions in an arena of the test's, of one segment.
typedef struct ArenaFixture {
  /// The parser.
  ParserFixture f;
  /// The arena.
  BumpAlloc arena;
  /// Its first byte.
  const char *start;
} ArenaFixture;

/// \param a The fixture to initialize.
/// \param src The source.
static void initFixture(ArenaFixture *a, const char *src) {
  ParserFixture_init(&a->f, "x86_64-linux-gnu", src);
  BumpAlloc_init(&a->arena, 1 << 16, 1 << 16, 1 << 16);
  a->start = a->arena.current_;
  BumpAlloc *old = Sema_setArena(&a->f.sema, &a->arena);
  TEST_ASSERT(old == a->f.sema.alloc, "until now, the compilation's arena");
  TEST_ASSERT(a->f.sema.cur == &a->arena, "the arena is set");
}

/// \param a The fixture.
static void doneFixture(ArenaFixture *a) {
  TEST_ASSERT(a->arena.segments_.size == 1, "the arena is of one segment");
  TEST_ASSERT(Sema_setArena(&a->f.sema, a->f.sema.alloc) == &a->arena, "the arena is still set");
  ParserFixture_done(&a->f);
  BumpAlloc_done(&a->arena);
}

/// \param a The fixture.
/// \param p A pointer.
/// \return whether it points to something allocated in the arena of the test.
static bool isInArena(const ArenaFixture *a, const void *p) {
  return (const char *)p >= a->start && (const char *)p < a->arena.current_;
}

/// An expression is in the arena set, but the structure defined in it, its type and its members,
/// and the bound of the array.
static void testExpression(void) {
  ArenaFixture a;
  initFixture(&a, "sizeof(struct S { int m[1 + 2]; }) + 1");
  Expr *e = ParserFixture_parseExpr(&a.f);
  ParserFixture_expectDiags(&a.f, "");
  ParserFixture_expectTree(e, false, "(+ (sizeof struct S) 1)");
  const Expr *trait = Expr_ignoreParenImpCasts(e->u.binary.lhs);
  TEST_ASSERT(isInArena(&a, e) && isInArena(&a, trait), "the nodes are in the arena");
  QualType t = trait->u.trait.argType;
  TEST_ASSERT(QualType_kind(t) == TY_STRUCT, "the operand is the structure");
  TEST_ASSERT(!isInArena(&a, e->type.type) && !isInArena(&a, t.type), "no type is in it");
  const Decl *tag = TagType_decl(t);
  TEST_ASSERT(tag->u.tag.childCount == 1, "it has a member");
  TEST_ASSERT(!isInArena(&a, tag) && !isInArena(&a, tag->u.tag.children), "nor the tag");
  TEST_ASSERT(!isInArena(&a, tag->u.tag.children[0]), "nor its member");
  doneFixture(&a);
}

/// A type name with an expression in it.
typedef struct TypeRow {
  /// The type name.
  const char *src;
  /// Whether a type, a declaration or an attribute keeps the expression, and nothing goes to the
  /// arena set but the list of \c names.
  bool kept;
  /// How many names the parameters of the function in it declare, one or none: they are listed in
  /// the arena set for the body of a definition (see Parser_keepVisible()).
  size_t names;
} TypeRow;

/// The expressions in types: those that something keeps are not in the arena set.
static void testTypes(void) {
  static const TypeRow rows[] = {
      {"int", true, 0},
      // The bound of an array, and the conversion made of it once the declarator is a type.
      {"int[1 + 2]", true, 0},
      {"int (*)(int n, int (*)[n + 1])", true, 1},
      {"int (*)(_Atomic(int) n, int (*)[n])", true, 1},
      {"int[sizeof(struct { int a : 1 + 2; }) + sizeof(int){1}]", true, 0},
      // The operand of typeof, a compound literal without parentheses of its own too.
      {"__typeof__(1 + 2)", true, 0},
      {"__typeof__((struct { int a; }){1 + 2})", true, 0},
      {"__typeof__(struct { int a; }){1 + 2}", true, 0},
      // The operands of _Alignas and of an attribute.
      {"struct { _Alignas(8 * 2) int a; }", true, 0},
      {"struct { int a __attribute__((aligned(4 * 2))); }", true, 0},
      // The width of a bit-field and the value of an enumerator are taken at once.
      {"struct { int a : 1 + 2; }", false, 0},
      {"enum { A = 1 + 2 } *", false, 0},
  };
  for (size_t i = 0; i < COUNT_OF(rows); ++i) {
    printf("  row: %s\n", rows[i].src);
    ArenaFixture a;
    initFixture(&a, rows[i].src);
    QualType t;
    TEST_ASSERT(Parser_parseTypeName(&a.f.parser, &t), "a type name");
    TEST_ASSERT(Parser_atEnd(&a.f.parser), "the whole source");
    ParserFixture_expectDiags(&a.f, "");
    TEST_ASSERT(!isInArena(&a, t.type), "the type is not in the arena");
    size_t used = (size_t)(a.arena.current_ - a.start);
    TEST_ASSERT(
        (used == rows[i].names * _Alignof(max_align_t)) == rows[i].kept,
        "what is kept is not in the arena");
    doneFixture(&a);
  }
}

/// What an attribute keeps: itself, its arguments and their strings are not in the arena set, nor
/// the expression of `aligned`; the other expressions are.
static void testAttributes(void) {
  ArenaFixture a;
  initFixture(
      &a,
      "__attribute__((aligned(4 + 4), nonnull(1, 2), deprecated(\"m\", \"n\"), "
      "annotate(\"a\", 1 + 2)))");
  AttrList list;
  AttrList_init(&list);
  Parser_parseAttributes(&a.f.parser, &list, 0);
  ParserFixture_expectDiags(&a.f, "");
  size_t strings = 0, expressions = 0;
  for (const Attr *attr = list.first; attr; attr = attr->next) {
    TEST_ASSERT(!isInArena(&a, attr) && !isInArena(&a, attr->args), "kept with its arguments");
    for (unsigned i = 0; i < attr->argCount; ++i) {
      const AttrArg *arg = &attr->args[i];
      if (arg->string.data) {
        TEST_ASSERT(!isInArena(&a, arg->string.data), "a string is kept");
        ++strings;
      } else {
        TEST_ASSERT(
            isInArena(&a, arg->expr) == (attr->kind != ATTR_ALIGNED),
            "an expression is not, but for that of `aligned`");
        ++expressions;
      }
    }
  }
  TEST_ASSERT(strings == 3 && expressions == 4, "seven arguments");
  doneFixture(&a);
}

/// The parser gives its arena back after each external declaration, and leaves sema the one it
/// had; what the declarations keep can be read, the condition of `_Static_assert` too.
static void testTranslationUnit(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "_Static_assert(1 + 2 == 3, \"\");\n"
      "enum { A = 4 + 5 + 6 + 7, B = sizeof((int[]){1, 2, 3}) };\n"
      "const int c = A + B;\n"
      "struct S { int b : 1 + 1; int a[c]; };\n"
      "enum { C = 8 + 9 + 10 + 11 };\n");
  BumpAlloc *before = f.sema.cur;
  ParserFixture_parse(&f);
  // The bound is read from the initializer of c.
  ParserFixture_expectDiags(
      &f, "warning 4:31 variable length array folded to constant array as an extension");
  TEST_ASSERT(f.sema.cur == before, "sema has the arena it had");
  const BumpAlloc *arena = &f.parser.declArena_;
  TEST_ASSERT(
      arena->segments_.size == 1 && arena->current_ == arena->segments_.data[0],
      "the parser's arena is empty");
  const Decl *d = NULL;
  for (size_t i = 0; i < Scope_fileDeclCount(&f.sema.scopes) && !d; ++i) {
    if (Scope_fileDecl(&f.sema.scopes, i)->kind == DECL_STATIC_ASSERT)
      d = Scope_fileDecl(&f.sema.scopes, i);
  }
  TEST_ASSERT(d, "the assertion is recorded");
  ParserFixture_expectTree(
      d->u.staticAssert.cond, true, "(implicit _Bool IntegralToBoolean (== (+ 1 2) 3))");
  const Decl *c = ParserFixture_lookup(&f, "c");
  ParserFixture_expectTree(c->u.var.init->u.expr, false, "(+ A B)");
  TEST_ASSERT(c->u.var.constStatus == VAR_CONST_VALUE, "c has a value");
  TEST_ASSERT(ConstValue_int(c->u.var.constValue).lo == 34, "its value is kept");
  ParserFixture_done(&f);
}

/// What is open when the arena must not be reset.
static void testBetweenDeclarations(void) {
  ParserFixture f;
  // Whatever the memory held.
  memset(&f, 0xA5, sizeof(f));
  ParserFixture_init(&f, "x86_64-linux-gnu", "");
  Sema *s = &f.sema;
  TEST_ASSERT(Sema_isBetweenDeclarations(s), "nothing is open at first");
  Sema_pushScope(s, SCOPE_PROTOTYPE);
  TEST_ASSERT(!Sema_isBetweenDeclarations(s), "a scope is open");
  Sema_popScope(s);
  EvalContext around = Sema_enterContext(s, EVAL_PLACE_OPERAND);
  TEST_ASSERT(!Sema_isBetweenDeclarations(s), "an operand is parsed");
  Sema_leaveContext(s, around);
  around = Sema_enterContext(s, EVAL_PLACE_INITIALIZER);
  TEST_ASSERT(!Sema_isBetweenDeclarations(s), "an initializer is parsed");
  Sema_leaveContext(s, around);
  around = Sema_enterContext(s, EVAL_PLACE_OPERAND);
  Sema_enterContext(s, EVAL_PLACE_BOUND);
  Sema_startBound(s);
  Sema_leaveContext(s, around);
  TEST_ASSERT(!Sema_isBetweenDeclarations(s), "something of an operand is left");
  Sema_finishOperand(s, 0, false);
  DiagRecorder_begin(&s->recorder, s->cur);
  TEST_ASSERT(!Sema_isBetweenDeclarations(s), "a record is open");
  DiagRecorder_end(&s->recorder);
  TEST_ASSERT(Sema_isBetweenDeclarations(s), "nothing is open any more");
  ParserFixture_done(&f);
}

int test_sema_arena_main(void) {
  testExpression();
  testTypes();
  testAttributes();
  testTranslationUnit();
  testBetweenDeclarations();
  return 0;
}
