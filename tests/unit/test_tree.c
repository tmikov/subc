/// \file test_tree.c
/// Unit tests for the enumeration of the children of a node (Tree.h): those of each kind of
/// expression, statement, initializer and declaration, the order against that of ExprPrint.c, the
/// walk, trees of any depth on a small stack, and the bounds in a type.

#include "Tree.h"

#include "BodyReader.h"
#include "Init.h"
#include "test_common.h"
#include "xmalloc.h"

#include <pthread.h>

/// \param sort The sort of a node.
/// \param node The node.
/// \return the reference to start from it.
static TreeRef refTo(TreeSort sort, const void *node) {
  return (TreeRef){.sort = sort, .node = node};
}

// ---------------------------------------------------------------------------------------------
// The children as text

/// The names of the kinds of statements, by StmtKind.
static const char *const kStmtNames[] = {
    [STMT_NULL] = "null",
    [STMT_COMPOUND] = "compound",
    [STMT_DECL] = "decl",
    [STMT_EXPR] = "expr",
    [STMT_IF] = "if",
    [STMT_SWITCH] = "switch",
    [STMT_CASE] = "case",
    [STMT_DEFAULT] = "default",
    [STMT_WHILE] = "while",
    [STMT_DO] = "do",
    [STMT_FOR] = "for",
    [STMT_LABEL] = "label",
    [STMT_GOTO] = "goto",
    [STMT_BREAK] = "break",
    [STMT_CONTINUE] = "continue",
    [STMT_RETURN] = "return",
    [STMT_ATTRIBUTED] = "attributed",
};

/// The names of the kinds of declarations, by DeclKind.
static const char *const kDeclNames[] = {
    [DECL_VAR] = "var",
    [DECL_FUNCTION] = "function",
    [DECL_PARAM] = "param",
    [DECL_TYPEDEF] = "typedef",
    [DECL_ENUM_CONST] = "enumerator",
    [DECL_TAG] = "tag",
    [DECL_FIELD] = "field",
    [DECL_STATIC_ASSERT] = "assert",
    [DECL_LABEL] = "label",
};

/// The number of kinds of each sort, by TreeSort: the last kind and one.
static const unsigned kKindCounts[] = {
    [TREE_STMT] = STMT_ATTRIBUTED + 1,
    [TREE_EXPR] = EXPR_RECOVERY + 1,
    [TREE_INIT] = INIT_ATOMIC + 1,
    [TREE_DECL] = DECL_LABEL + 1,
};

/// \param ref A node.
/// \return its kind, as the enumeration of its sort has it.
static unsigned kindOf(TreeRef ref) {
  switch (ref.sort) {
  case TREE_STMT:
    return ((const Stmt *)ref.node)->kind;
  case TREE_EXPR:
    return ((const Expr *)ref.node)->kind;
  case TREE_INIT:
    return ((const Init *)ref.node)->kind;
  case TREE_DECL:
    return ((const Decl *)ref.node)->kind;
  }
  TEST_FAIL("not a sort");
}

/// Append the text of a node: `_` for one that is not there, an expression as Expr_print() writes
/// it (`<opaque>` for an EXPR_OPAQUE_VALUE, under its conversions), an initializer as
/// ParserFixture_describeInit() does, a declaration as its kind and name (`-` without one), a
/// statement as its kind, with the text of an expression statement.
///
/// \param tt The types.
/// \param ref The node.
/// \param out Receives the text.
static void appendNode(TypeTable *tt, TreeRef ref, StringBuffer *out) {
  if (!ref.node) {
    StringBuffer_append(out, "_");
    return;
  }
  switch (ref.sort) {
  case TREE_STMT: {
    const Stmt *s = ref.node;
    StringBuffer_append(out, kStmtNames[s->kind]);
    if (s->kind != STMT_EXPR)
      return;
    StringBuffer_append(out, "(");
    Expr_print(s->u.expr.expr, tt, false, out);
    StringBuffer_append(out, ")");
    return;
  }
  case TREE_EXPR: {
    const Expr *e = ref.node;
    if (Expr_ignoreParenImpCasts(e)->kind == EXPR_OPAQUE_VALUE)
      StringBuffer_append(out, "<opaque>");
    else
      Expr_print(e, tt, false, out);
    return;
  }
  case TREE_INIT:
    ParserFixture_describeInit(ref.node, out);
    return;
  case TREE_DECL: {
    const Decl *d = ref.node;
    StringBuffer_appendSprintf(out, "%s %s", kDeclNames[d->kind], d->ident ? Decl_name(d) : "-");
    return;
  }
  }
}

/// Append the children of a node, separated by `, `, each after its role if that is not TREE_PART,
/// and an entry of an initializer list after its elements, `[first]` or `[first...last]`.
///
/// \param tt The types.
/// \param parent The node.
/// \param out Receives the text.
static void appendChildren(TypeTable *tt, TreeRef parent, StringBuffer *out) {
  bool isList = parent.sort == TREE_INIT && ((const Init *)parent.node)->kind == INIT_LIST;
  size_t count = Tree_childCount(parent);
  for (size_t i = 0; i < count; ++i) {
    TreeRef child = Tree_childAt(parent, i);
    if (i)
      StringBuffer_append(out, ", ");
    if (child.role == TREE_UNEVALUATED)
      StringBuffer_append(out, "unevaluated ");
    else if (child.role == TREE_NOT_CHOSEN)
      StringBuffer_append(out, "not-chosen ");
    if (!isList)
      TEST_ASSERT(!child.first && !child.last, "only the entries of a list have elements");
    else if (child.first == child.last)
      StringBuffer_appendSprintf(out, "[%llu] ", (unsigned long long)child.first);
    else
      StringBuffer_appendSprintf(
          out, "[%llu...%llu] ", (unsigned long long)child.first, (unsigned long long)child.last);
    appendNode(tt, child, out);
  }
}

// ---------------------------------------------------------------------------------------------
// The children of each kind

/// The first node of a kind in the body of a function, and its children.
typedef struct ChildRow {
  /// The sort of the node.
  TreeSort sort;
  /// Its kind: a StmtKind, an ExprKind, an InitKind or a DeclKind.
  unsigned kind;
  /// What is in the body: see kDecls and kFunction for what it can name.
  const char *src;
  /// The children, as appendChildren() writes them.
  const char *children;
  /// Whether it is no valid C, or not without a warning.
  bool hasDiags;
} ChildRow;

/// What the bodies can name.
static const char kDecls[] =
    "struct S { int m, n; struct { int in; }; } s, *ps; struct P { int x, y; };"
    "struct O { int k[4]; struct { int j[3]; } m[4]; };"
    "enum E { K }; int g(int, ...); int arr[4];"
    "typedef union { int i; float f; } U __attribute__((transparent_union)); void tu(U);"
    "__attribute__((overloadable)) int ov(int); __attribute__((overloadable)) int ov(int *);\n";

/// The start of the function; the bodies are on a line of their own, after it.
static const char kFunction[] = "void fn(int e1, int e2, int e3, __builtin_va_list ap) {\n";

static const ChildRow kRows[] = {
    // Expressions.
    {TREE_EXPR, EXPR_INT_LITERAL, "1;", "", false},
    {TREE_EXPR, EXPR_FLOAT_LITERAL, "1.5;", "", false},
    {TREE_EXPR, EXPR_CHAR_LITERAL, "'a';", "", false},
    {TREE_EXPR, EXPR_ENUM_CONST, "K;", "", false},
    {TREE_EXPR, EXPR_PAREN, "(e1);", "e1", false},
    {TREE_EXPR, EXPR_UNARY, "-e1;", "e1", false},
    {TREE_EXPR, EXPR_UNARY, "e1++;", "e1", false},
    {TREE_EXPR, EXPR_BINARY, "e1 + e2;", "e1, e2", false},
    {TREE_EXPR, EXPR_BINARY, "e1, e2;", "e1, e2", true},
    // The evaluator takes the right operand first.
    {TREE_EXPR, EXPR_BINARY, "1.5 < 2.5;", "1.5, 2.5", false},
    {TREE_EXPR, EXPR_CONDITIONAL, "e1 ? e2 : e3;", "e1, e2, e3", false},
    {TREE_EXPR, EXPR_CONDITIONAL, "e1 ?: e2;", "e1, <opaque>, e2", false},
    {TREE_EXPR, EXPR_CONDITIONAL, "e1 ?: 2.5;", "e1, <opaque>, 2.5", false},
    {TREE_EXPR, EXPR_OPAQUE_VALUE, "e1 ?: e2;", "", false},
    {TREE_EXPR, EXPR_CAST, "(long)e1;", "e1", false},
    {TREE_EXPR, EXPR_IMPLICIT_CAST, "e1;", "e1", false},
    {TREE_EXPR, EXPR_SIZEOF, "sizeof e1;", "unevaluated e1", false},
    {TREE_EXPR, EXPR_SIZEOF, "sizeof(int);", "unevaluated _", false},
    {TREE_EXPR, EXPR_SIZEOF, "int v[e1]; sizeof v;", "v", false},
    {TREE_EXPR, EXPR_SIZEOF, "int v[2][e1]; sizeof v;", "v", false},
    {TREE_EXPR, EXPR_SIZEOF, "int (*q)[e1]; sizeof q;", "unevaluated q", false},
    {TREE_EXPR, EXPR_SIZEOF, "sizeof(int[e1]);", "_", false},
    {TREE_EXPR, EXPR_ALIGNOF, "__alignof__(e1);", "unevaluated (e1)", false},
    {TREE_EXPR, EXPR_ALIGNOF, "int v[e1]; __alignof__(v);", "unevaluated (v)", false},
    {TREE_EXPR, EXPR_ALIGNOF, "_Alignof(int);", "unevaluated _", false},
    {TREE_EXPR, EXPR_DECL_REF, "e1;", "", false},
    {TREE_EXPR, EXPR_OVERLOAD_REF, "ov.x;", "", true},
    {TREE_EXPR, EXPR_STRING_LITERAL, "\"abc\";", "", false},
    {TREE_EXPR, EXPR_SUBSCRIPT, "arr[e1];", "arr, e1", false},
    {TREE_EXPR, EXPR_SUBSCRIPT, "e1[arr];", "e1, arr", false},
    {TREE_EXPR, EXPR_CALL, "g(e1, e2, e3);", "g, e1, e2, e3", false},
    {TREE_EXPR, EXPR_CALL, "__builtin_expect(e1, 1);", "__builtin_expect, e1, 1", false},
    {TREE_EXPR, EXPR_MEMBER, "s.m;", "s", false},
    {TREE_EXPR, EXPR_MEMBER, "ps->in;", "ps->", false},
    {TREE_EXPR, EXPR_ASSIGN, "e1 = e2;", "e1, e2", false},
    {TREE_EXPR, EXPR_ASSIGN, "e1 += e2;", "e1, e2", false},
    {TREE_EXPR,
     EXPR_GENERIC,
     "_Generic(e1, long: e2, int: e3, default: 4);",
     "unevaluated e1, not-chosen e2, e3, not-chosen 4",
     false},
    {TREE_EXPR,
     EXPR_GENERIC,
     "_Generic(e1, default: e2, long: e3);",
     "unevaluated e1, e2, not-chosen e3",
     false},
    {TREE_EXPR, EXPR_GENERIC, "_Generic(int, int: e2);", "unevaluated _, e2", false},
    {TREE_EXPR, EXPR_CHOOSE, "__builtin_choose_expr(1, e2, e3);", "1, e2, not-chosen e3", false},
    {TREE_EXPR, EXPR_CHOOSE, "__builtin_choose_expr(0, e2, e3);", "0, not-chosen e2, e3", false},
    {TREE_EXPR, EXPR_OFFSETOF, "__builtin_offsetof(struct O, m[e1].j[e2]);", "_, e1, _, e2", false},
    {TREE_EXPR, EXPR_TYPES_COMPATIBLE, "__builtin_types_compatible_p(int, long);", "", false},
    {TREE_EXPR, EXPR_VA_ARG, "__builtin_va_arg(ap, int);", "ap", false},
    {TREE_EXPR, EXPR_PREDEFINED, "__func__;", "\"fn\"", false},
    {TREE_EXPR, EXPR_TRANSPARENT_UNION, "tu(e1);", "e1", false},
    {TREE_EXPR, EXPR_COMPOUND_LITERAL, "(struct P){e1, e2};", "{e1, e2}", false},
    {TREE_EXPR, EXPR_COMPOUND_LITERAL, "(int){e1};", "{e1}", false},
    {TREE_EXPR, EXPR_RECOVERY, "e1 + s;", "e1, s", true},
    {TREE_EXPR, EXPR_RECOVERY, "g();", "g", true},

    // Statements.
    {TREE_STMT, STMT_NULL, ";", "", false},
    {TREE_STMT, STMT_COMPOUND, "e1; ; e2;", "expr(e1), null, expr(e2)", false},
    {TREE_STMT, STMT_COMPOUND, "", "", false},
    {TREE_STMT, STMT_DECL, "struct T { int m; } t, *u;", "tag T, var t, var u", false},
    {TREE_STMT, STMT_EXPR, "e1;", "e1", false},
    {TREE_STMT, STMT_IF, "if (e1) e2; else ;", "e1, expr(e2), null", false},
    {TREE_STMT, STMT_IF, "if (e1) e2;", "e1, expr(e2), _", false},
    {TREE_STMT, STMT_SWITCH, "switch (e1) case 1: ;", "e1, case", false},
    {TREE_STMT, STMT_CASE, "switch (e1) case 1: e2;", "1, _, expr(e2)", false},
    {TREE_STMT, STMT_DEFAULT, "switch (e1) default: e2;", "expr(e2)", false},
    {TREE_STMT, STMT_WHILE, "while (e1) e2;", "e1, expr(e2)", false},
    {TREE_STMT, STMT_DO, "do e1; while (e2);", "expr(e1), e2", false},
    {TREE_STMT, STMT_FOR, "for (e1; e2; e3) ;", "expr(e1), e2, e3, null", false},
    {TREE_STMT, STMT_FOR, "for (int i = 0;;) e1;", "decl, _, _, expr(e1)", false},
    {TREE_STMT, STMT_FOR, "for (;;) e1;", "_, _, _, expr(e1)", false},
    {TREE_STMT, STMT_LABEL, "L: e1;", "expr(e1)", false},
    {TREE_STMT, STMT_GOTO, "goto L; L: ;", "", false},
    {TREE_STMT, STMT_BREAK, "while (e1) break;", "", false},
    {TREE_STMT, STMT_CONTINUE, "while (e1) continue;", "", false},
    {TREE_STMT, STMT_RETURN, "return (void)e1;", "(void)e1", false},
    {TREE_STMT, STMT_RETURN, "return;", "_", false},
    {TREE_STMT, STMT_ATTRIBUTED, "__attribute__((nomerge)) g(e1);", "expr(g(e1))", false},

    // Initializers.
    {TREE_INIT, INIT_EXPR, "int i = e1;", "e1", false},
    {TREE_INIT, INIT_STRING, "char t[4] = (\"ab\");", "(\"ab\")", false},
    {TREE_INIT, INIT_LIST, "int v[3] = {[2] = e1, [0] = e2};", "[0] e2, [1] _, [2] e1", false},
    {TREE_INIT,
     INIT_LIST,
     "struct { int a, : 3, b; } v = {e1, e2};",
     "[0] e1, [1] _, [2] e2",
     false},
    {TREE_INIT, INIT_LIST, "union { int a, b; } v = {.b = e1};", "[0] _, [1] e1", false},
    {TREE_INIT, INIT_LIST, "int v = {e1};", "[0] e1", false},
    {TREE_INIT, INIT_LIST, "int v[2] = {[0 ... 1] = e1};", "[0] *e1, [1] *e1", false},
    // A sparse list: a run is one child (sema sets the first two elements of a range on their own),
    // a hole is none.
    {TREE_INIT,
     INIT_LIST,
     "int v[9000] = {[5 ... 8999] = e1, [1] = e2, [7000] = e3};",
     "[1] e2, [5] *e1, [6] *e1, [7...6999] *e1, [7000] e3, [7001...8999] *e1",
     true},
    {TREE_INIT,
     INIT_UPDATE,
     "struct { struct P p; } v = {.p = (struct P){1}, .p.y = e1};",
     "(compound struct P {1, _}), {~_, e1}",
     true},
    {TREE_INIT,
     INIT_UPDATE,
     "struct { struct P p; } v = {.p = (struct P){1}, .p = e1};",
     "(compound struct P {1, _}), {~e1, _}",
     true},
    {TREE_INIT, INIT_ATOMIC, "_Atomic(struct P) v = {e1, e2};", "{e1, e2}", false},

    // Declarations.
    {TREE_DECL, DECL_VAR, "int i = e1;", "e1", false},
    {TREE_DECL, DECL_VAR, "extern int i;", "_", false},
    {TREE_DECL, DECL_FUNCTION, "", "param e1, param e2, param e3, param ap, compound", false},
    {TREE_DECL, DECL_PARAM, "", "", false},
    {TREE_DECL, DECL_TYPEDEF, "typedef int T[e1];", "", false},
    {TREE_DECL,
     DECL_TAG,
     "struct T { int m; int : 3; struct N { int o; } n; union { int p; }; "
     "_Static_assert(1, \"\"); };",
     "field m, field -, tag N, field n, tag -, field -, assert -",
     false},
    {TREE_DECL, DECL_TAG, "union T { int m, n; };", "field m, field n", false},
    {TREE_DECL, DECL_TAG, "enum { A, B = 5 };", "enumerator A, enumerator B", false},
    {TREE_DECL, DECL_TAG, "struct Later;", "", false},
    {TREE_DECL, DECL_FIELD, "struct T { int m : 3; };", "", false},
    {TREE_DECL, DECL_ENUM_CONST, "enum { A = 1 };", "", false},
    {TREE_DECL, DECL_STATIC_ASSERT, "_Static_assert(1 + 1, \"\");", "1 + 1", false},
};

/// The state of an observer of bodies.
typedef struct Reading {
  /// The fixture.
  ParserFixture *f;
  /// What is done with the function while its body is there.
  void (*read)(struct Reading *r, const Decl *fn);
  /// What the test expects: a ChildRow, a WalkTest; NULL for one that needs none.
  const void *row;
  /// The number of bodies read.
  unsigned bodies;
} Reading;

/// A ParserBodyObserver.
///
/// \param context The Reading.
/// \param fn The function.
static void observe(void *context, const Decl *fn) {
  Reading *r = context;
  ++r->bodies;
  r->read(r, fn);
}

/// Parse a body and read it.
///
/// \param src What is in the body.
/// \param row What the test expects (see Reading::row), or NULL.
/// \param read What is done with the function.
/// \param diags The diagnostics, but for those about a value that nothing uses, as that of most of
///   the expressions here; NULL for any.
static void readBody(
    const char *src,
    const void *row,
    void (*read)(Reading *, const Decl *),
    const char *diags) {
  StringBuffer text;
  StringBuffer_init(&text);
  StringBuffer_appendSprintf(&text, "%s%s%s\n}\n", kDecls, kFunction, src);
  ParserFixture *f = xmalloc(sizeof(ParserFixture));
  ParserFixture_init(f, "x86_64-linux-gnu", text.data);
  SourceMgr_setWarningState(&f->pp.tsm.sm, WARN_UNUSED_VALUE, WARN_STATE_DISABLED);
  SourceMgr_setWarningState(&f->pp.tsm.sm, WARN_UNUSED_COMPARISON, WARN_STATE_DISABLED);
  Reading r = {.f = f, .read = read, .row = row};
  Parser_setBodyObserver(&f->parser, observe, &r);
  ParserFixture_parse(f);
  TEST_ASSERT(r.bodies == 1, "one body");
  if (diags)
    ParserFixture_expectDiags(f, diags);
  ParserFixture_done(f);
  free(f);
  StringBuffer_done(&text);
}

/// Look for a node.
///
/// \param root Where to start.
/// \param sort The sort.
/// \param kind The kind.
/// \return the first one; one that is NULL if there is none.
static TreeRef findNode(TreeRef root, TreeSort sort, unsigned kind) {
  TreeRef found = {.sort = sort};
  TreeWalk w;
  TreeWalk_init(&w, root);
  TreeStep step;
  while (!found.node && TreeWalk_next(&w, &step)) {
    if (step.entering && step.ref.node && step.ref.sort == sort && kindOf(step.ref) == kind)
      found = step.ref;
  }
  TreeWalk_done(&w);
  return found;
}

/// Compare the children of the node of the row with those expected.
///
/// \param r The state.
/// \param fn The function.
static void checkRow(Reading *r, const Decl *fn) {
  const ChildRow *row = r->row;
  TreeRef node = findNode(refTo(TREE_DECL, fn), row->sort, row->kind);
  StringBuffer text;
  StringBuffer_init(&text);
  if (node.node)
    appendChildren(&r->f->types, node, &text);
  const char *expected = row->children;
  if (!node.node || strcmp(text.data, expected) != 0)
    printf("  %s\n    got:      %s\n    expected: %s\n", row->src, text.data, expected);
  TEST_ASSERT(node.node, "a node of the kind");
  TEST_ASSERT(strcmp(text.data, expected) == 0, "its children");
  StringBuffer_done(&text);
}

/// The rows, and that each kind has one.
static void testKinds(void) {
  bool seen[4][EXPR_RECOVERY + 1] = {{false}};
  for (size_t i = 0; i < sizeof(kRows) / sizeof(kRows[0]); ++i) {
    const ChildRow *row = &kRows[i];
    readBody(row->src, row, checkRow, row->hasDiags ? NULL : "");
    seen[row->sort][row->kind] = true;
  }
  // A label is no part of the statements that name it.
  seen[TREE_DECL][DECL_LABEL] = true;
  for (unsigned sort = 0; sort < 4; ++sort) {
    for (unsigned kind = 0; kind < kKindCounts[sort]; ++kind) {
      if (!seen[sort][kind])
        printf("  sort %u, kind %u\n", sort, kind);
      TEST_ASSERT(seen[sort][kind], "each kind has a row");
    }
  }
  TEST_PASS();
}

/// Declarations that are in no body: a prototype, a parameter of an array type (whose bound is no
/// child), an object without an initializer, one with, a label.
static void testFileScope(void) {
  static const struct {
    /// The name of a declaration of kDecls or of the source.
    const char *name;
    /// The children, as appendChildren() writes them.
    const char *children;
  } kDeclRows[] = {
      {"proto", "param v, param -, _"},
      {"none", "_"},
      {"obj", "_"},
      {"init", "{[0]=1, [100000]=2}"},
      {"Def", ""},
  };
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "int proto(int v[2], int); int none(); int obj; typedef int Def;"
      "int init[] = {1, [100000] = 2};");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  for (size_t i = 0; i < sizeof(kDeclRows) / sizeof(kDeclRows[0]); ++i) {
    StringBuffer text;
    StringBuffer_init(&text);
    const Decl *d = ParserFixture_lookup(&f, kDeclRows[i].name);
    appendChildren(&f.types, refTo(TREE_DECL, d), &text);
    if (strcmp(text.data, kDeclRows[i].children) != 0)
      printf("  %s: %s\n", kDeclRows[i].name, text.data);
    TEST_ASSERT(strcmp(text.data, kDeclRows[i].children) == 0, "its children");
    StringBuffer_done(&text);
  }
  ParserFixture_done(&f);
  TEST_PASS();
}

/// A label has none: the statement it is on is that of the STMT_LABEL.
static void readLabel(Reading *r, const Decl *fn) {
  (void)r;
  TreeRef s = findNode(refTo(TREE_DECL, fn), TREE_STMT, STMT_LABEL);
  const Decl *label = ((const Stmt *)s.node)->u.label.decl;
  TEST_ASSERT(label->u.label.stmt == s.node, "the label leads to its statement");
  TEST_ASSERT(!Tree_childCount(refTo(TREE_DECL, label)), "which is no child of it");
}

static void testLabel(void) {
  readBody("L: e1; goto L;", NULL, readLabel, "");
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// The order of ExprPrint.c

/// What the text of an expression has of its children.
typedef struct Printed {
  /// The types.
  TypeTable *tt;
  /// The text of the expression, from after the last child found.
  const char *rest;
} Printed;

/// Look for the text of a child after that of the one before it.
///
/// \param p The text.
/// \param child The child, an expression.
static void expectPrinted(Printed *p, const Expr *child) {
  StringBuffer text;
  StringBuffer_init(&text);
  Expr_print(child, p->tt, false, &text);
  const char *at = strstr(p->rest, text.data);
  if (!at)
    printf("    no '%s' in '%s'\n", text.data, p->rest);
  TEST_ASSERT(at, "ExprPrint.c writes the children in the order of the enumeration");
  p->rest = at + text.length;
  StringBuffer_done(&text);
}

/// Look for the texts of the expressions in the initializer of a compound literal, which
/// ExprPrint.c writes as the source does: the rows have them in the order of the elements.
///
/// \param p The text.
/// \param init The initializer.
static void expectPrintedInit(Printed *p, TreeRef init) {
  TreeWalk w;
  TreeWalk_init(&w, init);
  TreeStep step;
  while (TreeWalk_next(&w, &step)) {
    if (!step.entering || !step.ref.node || step.ref.sort != TREE_EXPR)
      continue;
    expectPrinted(p, step.ref.node);
    TreeWalk_skip(&w);
  }
  TreeWalk_done(&w);
}

/// \param text A text.
/// \return the number of times it names a parameter, `e1`, `e2` or `e3`.
static unsigned countNames(const char *text) {
  unsigned n = 0;
  for (; (text = strchr(text, 'e')); ++text)
    n += text[1] >= '1' && text[1] <= '3';
  return n;
}

/// \param root An expression.
/// \return the number of references to a parameter `e1`, `e2` or `e3` in it.
static unsigned countReferences(TreeRef root) {
  unsigned n = 0;
  TreeWalk w;
  TreeWalk_init(&w, root);
  TreeStep step;
  while (TreeWalk_next(&w, &step)) {
    if (!step.entering || !step.ref.node || step.ref.sort != TREE_EXPR)
      continue;
    const Expr *e = step.ref.node;
    n += e->kind == EXPR_DECL_REF && countNames(Decl_name(e->u.declRef.decl));
  }
  TreeWalk_done(&w);
  return n;
}

/// Compare the enumeration with ExprPrint.c for each expression of a body.
///
/// \param r The state.
/// \param fn The function.
static void checkPrintOrder(Reading *r, const Decl *fn) {
  TreeWalk w;
  TreeWalk_init(&w, refTo(TREE_DECL, fn));
  TreeStep step;
  while (TreeWalk_next(&w, &step)) {
    if (!step.entering || !step.ref.node || step.ref.sort != TREE_EXPR)
      continue;
    const Expr *e = step.ref.node;
    StringBuffer text;
    StringBuffer_init(&text);
    Expr_print(e, &r->f->types, false, &text);
    Printed p = {&r->f->types, text.data};
    size_t count = Tree_childCount(step.ref);
    for (size_t i = 0; i < count; ++i) {
      TreeRef child = Tree_childAt(step.ref, i);
      // What ExprPrint.c does not write: a child that is not there, the second operand of `a ?: b`
      // and the string `__func__` stands for.
      if (!child.node || e->kind == EXPR_PREDEFINED ||
          (e->kind == EXPR_CONDITIONAL && e->u.conditional.omitted && i == 1))
        continue;
      if (child.sort == TREE_INIT)
        expectPrintedInit(&p, child);
      else
        expectPrinted(&p, child.node);
    }
    // The value of the condition is written as the condition, which is no child of it.
    if (Expr_ignoreParenImpCasts(e)->kind != EXPR_OPAQUE_VALUE)
      TEST_ASSERT_INT_EQ(
          countReferences(step.ref), countNames(text.data), "each name written is in a child");
    StringBuffer_done(&text);
  }
  TreeWalk_done(&w);
}

static void testPrintOrder(void) {
  for (size_t i = 0; i < sizeof(kRows) / sizeof(kRows[0]); ++i) {
    // The bound in a type is written and is no child.
    if (kRows[i].sort == TREE_EXPR && !strstr(kRows[i].src, "sizeof(int[e1])"))
      readBody(kRows[i].src, NULL, checkPrintOrder, NULL);
  }
  readBody(
      "int *q = e1 ? &arr[e2] : &(int[]){e1 ?: e3, g(e2, _Generic(e3, int: e1, long: e2))}[e3];",
      NULL,
      checkPrintOrder,
      "");
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// The walk

/// What a test of the walk leaves out.
typedef struct WalkTest {
  /// What is in the body.
  const char *src;
  /// The sort and the kind of the nodes whose children are left out; those of one that is not there
  /// for none.
  TreeSort skipSort;
  unsigned skipKind;
  /// The steps: a node as `depth.index` and its text (a statement or an initializer its kind
  /// alone), ` {` after one entered, `}` for one left, `_` for a child that is not there.
  const char *steps;
} WalkTest;

/// The names of the kinds of nodes of initializers, by InitKind.
static const char *const kInitNames[] = {
    [INIT_EXPR] = "init",
    [INIT_STRING] = "string",
    [INIT_LIST] = "list",
    [INIT_UPDATE] = "update",
    [INIT_ATOMIC] = "atomic",
};

/// Compare the steps of a walk over a body, and the node above each at every level.
///
/// \param r The state.
/// \param fn The function.
static void checkWalk(Reading *r, const Decl *fn) {
  const WalkTest *test = r->row;
  StringBuffer text;
  StringBuffer_init(&text);
  TreeRef path[64];
  size_t indexes[64];
  TreeWalk w;
  TreeWalk_init(&w, refTo(TREE_STMT, fn->u.function.body));
  TreeStep step;
  while (TreeWalk_next(&w, &step)) {
    TEST_ASSERT(step.depth < 64, "a small tree");
    for (unsigned up = 1; up <= step.depth; ++up) {
      TreeRef above = TreeWalk_ancestor(&w, up);
      TEST_ASSERT(
          above.node == path[step.depth - up].node && above.sort == path[step.depth - up].sort,
          "the nodes above");
    }
    if (!step.entering) {
      TEST_ASSERT(
          step.ref.node == path[step.depth].node && step.index == indexes[step.depth],
          "the node entered is left");
      StringBuffer_append(&text, "}");
      // Nothing is left out after a node is left.
      TreeWalk_skip(&w);
      continue;
    }
    path[step.depth] = step.ref;
    indexes[step.depth] = step.index;
    StringBuffer_appendSprintf(&text, " %u.%zu ", step.depth, step.index);
    if (!step.ref.node) {
      StringBuffer_append(&text, "_");
      TreeWalk_skip(&w);
      continue;
    }
    if (step.ref.sort == TREE_STMT)
      StringBuffer_append(&text, kStmtNames[kindOf(step.ref)]);
    else if (step.ref.sort == TREE_INIT)
      StringBuffer_append(&text, kInitNames[kindOf(step.ref)]);
    else
      appendNode(&r->f->types, step.ref, &text);
    StringBuffer_append(&text, " {");
    if (step.ref.sort == test->skipSort && kindOf(step.ref) == test->skipKind)
      TreeWalk_skip(&w);
  }
  TEST_ASSERT(!TreeWalk_next(&w, &step), "the walk stays at its end");
  TreeWalk_done(&w);
  if (strcmp(text.data, test->steps) != 0)
    printf("    got:      %s\n    expected: %s\n", text.data, test->steps);
  TEST_ASSERT(strcmp(text.data, test->steps) == 0, "the steps");
  StringBuffer_done(&text);
}

static void testWalk(void) {
  static const WalkTest kTests[] = {
      // From a statement into a declaration, its initializer, an expression and one in that.
      {"struct P v = {.y = (int){3}};",
       TREE_DECL,
       DECL_LABEL,
       " 0.0 compound { 1.0 decl { 2.0 var v { 3.0 list { 4.0 _ 4.1 init { 5.0 (int){3} {"
       " 6.0 (int){3} { 7.0 list { 8.0 init { 9.0 3 {}}}}}}}}}}"},
      {"for (;;) -1; 2;",
       TREE_DECL,
       DECL_LABEL,
       " 0.0 compound { 1.0 for { 2.0 _ 2.1 _ 2.2 _ 2.3 expr { 3.0 -1 { 4.0 1 {}}}}"
       " 1.1 expr { 2.0 2 {}}}"},
      {"for (;;) -1; -2;",
       TREE_EXPR,
       EXPR_UNARY,
       " 0.0 compound { 1.0 for { 2.0 _ 2.1 _ 2.2 _ 2.3 expr { 3.0 -1 {}}}"
       " 1.1 expr { 2.0 -2 {}}}"},
      {"for (;;) 1; 2;", TREE_STMT, STMT_FOR, " 0.0 compound { 1.0 for {} 1.1 expr { 2.0 2 {}}}"},
      {"1;", TREE_STMT, STMT_COMPOUND, " 0.0 compound {}"},
  };
  for (size_t i = 0; i < sizeof(kTests) / sizeof(kTests[0]); ++i)
    readBody(kTests[i].src, &kTests[i], checkWalk, "");
  // No node to start from.
  TreeWalk w;
  TreeStep step;
  TreeWalk_init(&w, refTo(TREE_STMT, NULL));
  TEST_ASSERT(!TreeWalk_next(&w, &step), "nothing is visited");
  TreeWalk_done(&w);
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// Large trees

/// How many nodes are in each other, or beside each other.
enum { LARGE = 200000 };

/// Walk a tree whose nodes were made by hand.
///
/// \param what What it is.
/// \param root The root.
/// \param nodes The number of nodes expected.
/// \param depth The deepest level expected.
static void walkLarge(const char *what, TreeRef root, size_t nodes, unsigned depth) {
  TreeWalk w;
  TreeWalk_init(&w, root);
  TreeStep step;
  size_t entered = 0, left = 0;
  unsigned deepest = 0;
  while (TreeWalk_next(&w, &step)) {
    if (!step.ref.node)
      continue;
    if (!step.entering) {
      ++left;
      continue;
    }
    ++entered;
    if (step.depth > deepest)
      deepest = step.depth;
  }
  TreeWalk_done(&w);
  printf("  %s: %zu nodes, %u deep\n", what, entered, deepest);
  TEST_ASSERT(entered == nodes, "each node once");
  TEST_ASSERT(left == nodes, "each is left");
  TEST_ASSERT(deepest == depth, "each is in the one before");
}

/// Walk trees of LARGE nodes in each other: the start of the thread.
///
/// \param context The type of the initializers, an array (a QualType).
/// \return NULL.
static void *walkDeep(void *context) {
  QualType array = *(const QualType *)context;
  static const SMRange kNowhere = {NULL, NULL};
  static const QualType kNoType = {NULL, 0};
  BumpAlloc a;
  BumpAlloc_init(&a, 65536, 1048576, 1024);
#define NEW_EXPR(kind) Expr_create(&a, kind, kNoType, kNowhere, NULL)
  Expr *unary = NEW_EXPR(EXPR_INT_LITERAL), *member = unary, *lhs = unary, *rhs = unary;
  Stmt *elseIf = Stmt_create(&a, STMT_NULL, kNowhere), *null = elseIf;
  Init *init = Init_create(&a, INIT_EXPR, kNoType, kNowhere);
  init->u.expr = unary;
  Expr *one = unary;
  for (int i = 0; i < LARGE; ++i) {
    Expr *e = NEW_EXPR(EXPR_UNARY);
    e->u.unary.op = EXPR_OP_MINUS;
    e->u.unary.operand = unary;
    unary = e;
    e = NEW_EXPR(EXPR_MEMBER);
    e->u.member.base = member;
    member = e;
    e = NEW_EXPR(EXPR_BINARY);
    e->u.binary.op = EXPR_OP_ADD;
    e->u.binary.lhs = lhs;
    e->u.binary.rhs = one;
    lhs = e;
    e = NEW_EXPR(EXPR_BINARY);
    e->u.binary.op = EXPR_OP_ADD;
    e->u.binary.lhs = one;
    e->u.binary.rhs = rhs;
    rhs = e;
    Stmt *s = Stmt_create(&a, STMT_IF, kNowhere);
    s->u.ifElse.cond = one;
    s->u.ifElse.then = null;
    s->u.ifElse.otherwise = elseIf;
    elseIf = s;
    Init *list = Init_create(&a, INIT_LIST, array, kNowhere);
    Init_setSlot(list, &a, 1, init);
    init = list;
  }
  walkLarge("unary", refTo(TREE_EXPR, unary), LARGE + 1, LARGE);
  walkLarge("member", refTo(TREE_EXPR, member), LARGE + 1, LARGE);
  walkLarge("binary, on the left", refTo(TREE_EXPR, lhs), 2 * LARGE + 1, LARGE);
  walkLarge("binary, on the right", refTo(TREE_EXPR, rhs), 2 * LARGE + 1, LARGE);
  walkLarge("else if", refTo(TREE_STMT, elseIf), 3 * LARGE + 1, LARGE);
  walkLarge("initializers", refTo(TREE_INIT, init), LARGE + 2, LARGE + 1);
#undef NEW_EXPR
  BumpAlloc_done(&a);
  return NULL;
}

/// Get a long array type.
///
/// \param f The fixture to initialize; the caller frees it once the type is not needed.
/// \return the type.
static QualType longArray(ParserFixture *f) {
  ParserFixture_init(f, "x86_64-linux-gnu", "extern int a[1l << 40];");
  ParserFixture_parse(f);
  return ParserFixture_lookup(f, "a")->type;
}

/// The deep trees on a stack of 256 KB: a level takes none of it.
static void testDeep(void) {
  ParserFixture f;
  QualType array = longArray(&f);
  pthread_attr_t attr;
  pthread_t thread;
  TEST_ASSERT(!pthread_attr_init(&attr), "the attributes of a thread");
  TEST_ASSERT(!pthread_attr_setstacksize(&attr, 256 * 1024), "a small stack");
  TEST_ASSERT(!pthread_create(&thread, &attr, walkDeep, &array), "a thread");
  TEST_ASSERT(!pthread_join(thread, NULL), "its end");
  pthread_attr_destroy(&attr);
  ParserFixture_done(&f);
  TEST_PASS();
}

/// Nodes with LARGE children, each found in constant time: a block, a call, `__builtin_offsetof`
/// and a sparse list.
static void testWide(void) {
  ParserFixture f;
  QualType array = longArray(&f);
  static const SMRange kNowhere = {NULL, NULL};
  static const QualType kNoType = {NULL, 0};
  BumpAlloc a;
  BumpAlloc_init(&a, 65536, 1048576, 1024);
  Expr *one = Expr_create(&a, EXPR_INT_LITERAL, kNoType, kNowhere, NULL);
  Stmt *null = Stmt_create(&a, STMT_NULL, kNowhere);
  Init *leaf = Init_create(&a, INIT_EXPR, kNoType, kNowhere);
  leaf->u.expr = one;
  Stmt *block = Stmt_create(&a, STMT_COMPOUND, kNowhere);
  block->u.compound.items = BumpAlloc_alloc(&a, LARGE * sizeof(Stmt *));
  block->u.compound.count = LARGE;
  Expr *call = Expr_create(&a, EXPR_CALL, kNoType, kNowhere, NULL);
  call->u.call.callee = one;
  call->u.call.args = BumpAlloc_alloc(&a, LARGE * sizeof(Expr *));
  call->u.call.argCount = LARGE;
  Expr *offset = Expr_create(&a, EXPR_OFFSETOF, kNoType, kNowhere, NULL);
  offset->u.offsetOf.comps = BumpAlloc_alloc(&a, LARGE * sizeof(OffsetOfComponent));
  offset->u.offsetOf.count = LARGE;
  Init *list = Init_create(&a, INIT_LIST, array, kNowhere);
  for (unsigned i = 0; i < LARGE; ++i) {
    block->u.compound.items[i] = null;
    call->u.call.args[i] = one;
    offset->u.offsetOf.comps[i] = (OffsetOfComponent){.kind = OFFSETOF_ARRAY, .index = one};
    Init_setSlot(list, &a, (uint64_t)i * 5000, leaf);
  }
  TEST_ASSERT(list->sparse, "a sparse list");
  walkLarge("block", refTo(TREE_STMT, block), LARGE + 1, 1);
  walkLarge("call", refTo(TREE_EXPR, call), LARGE + 2, 1);
  walkLarge("offsetof", refTo(TREE_EXPR, offset), LARGE + 1, 1);
  walkLarge("sparse list", refTo(TREE_INIT, list), 2 * LARGE + 1, 2);
  TEST_ASSERT(Tree_childAt(refTo(TREE_INIT, list), 3).last == 15000, "the elements of an entry");
  // An entry set later is there.
  Init_setSlot(list, &a, 1, leaf);
  TEST_ASSERT(Tree_childAt(refTo(TREE_INIT, list), 1).first == 1, "the entry after a change");
  BumpAlloc_done(&a);
  ParserFixture_done(&f);
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// The bounds in a type

/// A declaration of `x` in a body, and the bounds in its type.
typedef struct BoundRow {
  /// The declaration, after the typedefs of kBoundTypes.
  const char *src;
  /// The bounds, separated by `, `, then ` | ` and what is left of the type.
  const char *bounds;
} BoundRow;

/// What precedes the declaration.
static const char kBoundTypes[] = "typedef int T[e3]; extern int (*pv)[]; ";

static const BoundRow kBounds[] = {
    {"int x;", " | int"},
    {"int x[3];", " | int[3]"},
    {"int x[e1];", "e1 | int"},
    {"int x[e1 + 1][3][e2];", "e1 + 1, 3, e2 | int"},
    {"int x[2][e1];", "2, e1 | int"},
    {"int (*x[2])[e1];", "e1 | int"},
    {"int (*x)[e1];", "e1 | int"},
    {"int *(*x[e1])[e2];", "e1, e2 | int *"},
    {"int (*(*x)(void))[e1];", "e1 | int"},
    {"int (*(*x)(int))(int);", " | int (*(*)(int))(int)"},
    {"_Atomic(int (*)[e1]) x;", "e1 | int"},
    {"T x;", " | T"},
    {"T *x;", " | T"},
    {"T x[e1];", "e1 | T"},
    {"int v[e1]; __typeof__(v) x;", " | typeof (v)"},
    {"int v[e1]; __typeof__(v) x[e2];", "e2 | typeof (v)"},
    {"__typeof__(int[e1]) x[e2];", "e2 | typeof(int[e1])"},
};

/// Compare the bounds in the type of `x`.
///
/// \param r The state; its row has the bounds.
/// \param fn The function.
static void checkBounds(Reading *r, const Decl *fn) {
  const ChildRow *row = r->row;
  const Stmt *body = fn->u.function.body;
  const Stmt *last = body->u.compound.items[body->u.compound.count - 1];
  QualType type = last->u.decl.decls[0]->type;
  StringBuffer text;
  StringBuffer_init(&text);
  const char *separator = "";
  for (const Expr *e; (e = Tree_nextBound(&type)); separator = ", ") {
    StringBuffer_append(&text, separator);
    Expr_print(e, &r->f->types, false, &text);
  }
  StringBuffer_append(&text, " | ");
  QualType_print(type, &text);
  if (strcmp(text.data, row->children) != 0)
    printf("  %s\n    got:      %s\n    expected: %s\n", row->src, text.data, row->children);
  TEST_ASSERT(strcmp(text.data, row->children) == 0, "the bounds");
  StringBuffer_done(&text);
}

static void testBounds(void) {
  for (size_t i = 0; i < sizeof(kBounds) / sizeof(kBounds[0]); ++i) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "%s%s", kBoundTypes, kBounds[i].src);
    ChildRow row = {.src = kBounds[i].src, .children = kBounds[i].bounds};
    readBody(src.data, &row, checkBounds, "");
    StringBuffer_done(&src);
  }
  // A parameter as it is written; `[*]` is no bound.
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", "void fn(int n, int x[n][*][n]);");
  ParserFixture_parse(&f);
  QualType type = ParserFixture_lookup(&f, "fn")->u.function.params[1]->u.param.writtenType;
  unsigned count = 0;
  while (Tree_nextBound(&type))
    ++count;
  TEST_ASSERT_INT_EQ(count, 2, "the two bounds of a parameter");
  ParserFixture_done(&f);
  TEST_PASS();
}

/// A bound, and the conversions over it.
typedef struct BoundValueRow {
  /// The bound, in the function of kValueFunction.
  const char *bound;
  /// The conversions, from the outermost, each with its type, then the expression under them.
  const char *value;
} BoundValueRow;

/// The function in which the bounds are written, up to its parameter `x`.
static const char kValueFunction[] =
    "enum E { E1 }; typedef int N; struct S { int m, bits : 3; const short h; };\n"
    "void fn(int n, short h, enum E e, const int c, volatile N v, _Atomic(int) at, int *p,\n"
    "        struct S s, struct S *q, int a[2], int x[";

/// The conversions Clang shows for the bound in the dump of `sizeof(int[bound])`: every lvalue is
/// read, and nothing else is.
static const BoundValueRow kBoundValues[] = {
    {"n", "LValueToRValue int, n"},
    {"static n", "LValueToRValue int, n"},
    {"const n", "LValueToRValue int, n"},
    {"(n)", "LValueToRValue int, (n)"},
    {"h", "LValueToRValue short, h"},
    {"e", "LValueToRValue enum E, e"},
    {"c", "LValueToRValue int, c"},
    {"v", "LValueToRValue N, v"},
    {"at", "AtomicToNonAtomic int, LValueToRValue _Atomic(int), at"},
    {"*p", "LValueToRValue int, *p"},
    {"s.m", "LValueToRValue int, s.m"},
    {"s.bits", "LValueToRValue int, s.bits"},
    {"q->h", "LValueToRValue short, q->h"},
    {"a[1]", "LValueToRValue int, a[1]"},
    {"(int){2}", "LValueToRValue int, (int){2}"},
    {"n + 1", "n + 1"},
    {"n = 2", "n = 2"},
    {"++n", "++n"},
    {"(short)n", "(short)n"},
};

/// A bound is a value: that of a parameter `x[bound]`, in its type as written.
static void testBoundValues(void) {
  StringBuffer text;
  StringBuffer_init(&text);
  for (size_t i = 0; i < sizeof(kBoundValues) / sizeof(kBoundValues[0]); ++i) {
    const BoundValueRow *row = &kBoundValues[i];
    StringBuffer_sprintf(&text, "%s%s]);", kValueFunction, row->bound);
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", text.data);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(&f, "");
    const Decl *fn = ParserFixture_lookup(&f, "fn");
    QualType type = fn->u.function.params[fn->u.function.paramCount - 1]->u.param.writtenType;
    const Expr *e = Tree_nextBound(&type);
    TEST_ASSERT(e, "a bound");
    StringBuffer_clear(&text);
    for (; e->kind == EXPR_IMPLICIT_CAST; e = e->u.cast.operand) {
      StringBuffer_appendSprintf(&text, "%s ", CastKind_name(e->u.cast.castKind));
      QualType_print(e->type, &text);
      StringBuffer_append(&text, ", ");
    }
    Expr_print(e, &f.types, false, &text);
    if (strcmp(text.data, row->value) != 0)
      printf("  %s\n    got:      %s\n    expected: %s\n", row->bound, text.data, row->value);
    TEST_ASSERT(strcmp(text.data, row->value) == 0, "the value of the bound");
    TEST_ASSERT(!Tree_nextBound(&type), "no other bound");
    ParserFixture_done(&f);
  }
  StringBuffer_done(&text);
  TEST_PASS();
}

int test_tree_main(void) {
  testKinds();
  testFileScope();
  testLabel();
  testPrintOrder();
  testWalk();
  testDeep();
  testWide();
  testBounds();
  testBoundValues();
  return 0;
}
