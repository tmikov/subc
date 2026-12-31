/// \file test_tree_dump.c
/// Unit tests for the dump of the trees (TreeDump.h) and the spelling of types it needs
/// (QualType_printDesugared()), on x86_64-linux-gnu. What the lines of each kind of node are is in
/// the FileCheck tests `tree-dump*`.

#include "ParserFixture.h"
#include "Stmt.h"
#include "TreeDump.h"
#include "test_common.h"

#include <pthread.h>
#include <stdlib.h>
#include <string.h>

/// A declaration of `x` and how its type is spelled.
typedef struct DesugarRow {
  /// The source, after kSugar.
  const char *src;
  /// The type as written.
  const char *written;
  /// The type without its outermost sugar.
  const char *desugared;
} DesugarRow;

/// What the rows use.
static const char kSugar[] =
    "typedef int I; typedef I A2[2]; typedef const I CI; typedef CI CA[2]; typedef I *P;\n"
    "typedef P const CP; typedef const A2 KA; typedef A2 AA[3]; typedef int F(P);\n"
    "typedef F *PF; typedef _Atomic(int) AI; typedef _Atomic(P) AP; typedef struct S T;\n"
    "typedef struct { int m; } U; typedef U V; typedef enum { E1 } E;\n"
    "typedef I AL __attribute__((aligned(8))); typedef P AS __attribute__((aligned(16)));\n"
    "typedef V AV __attribute__((aligned(16))); I i; volatile A2 a2; P p;\n";

/// What `clang -Xclang -ast-dump=json` gives for `qualType` and `desugaredQualType`.
static const DesugarRow kDesugared[] = {
    {"int x;", "int", "int"},
    {"I x;", "I", "int"},
    {"const I x;", "const I", "const int"},
    {"volatile CI x;", "volatile CI", "const volatile int"},
    {"A2 x;", "A2", "I[2]"},
    {"volatile A2 x;", "volatile A2", "volatile I[2]"},
    {"volatile CA x;", "volatile CA", "volatile CI[2]"},
    {"volatile KA x;", "volatile KA", "const volatile I[2]"},
    {"const AA x;", "const AA", "const A2[3]"},
    {"P x;", "P", "I *"},
    {"P *x;", "P *", "P *"},
    {"volatile CP x;", "volatile CP", "I *const volatile"},
    {"P x[2];", "P[2]", "P[2]"},
    {"AI x;", "AI", "_Atomic(int)"},
    {"const AI x;", "const AI", "const _Atomic(int)"},
    {"AP x;", "AP", "_Atomic(P)"},
    {"_Atomic(P) x;", "_Atomic(P)", "_Atomic(P)"},
    {"F x;", "F", "int (P)"},
    {"F *x;", "F *", "F *"},
    {"PF x;", "PF", "F *"},
    {"__typeof__(i) x;", "typeof (i)", "int"},
    {"const __typeof__(a2) x;", "const typeof (a2)", "const volatile I[2]"},
    {"__typeof__(P) x;", "typeof(P)", "I *"},
    {"__typeof__(__typeof__(p)) x;", "typeof(typeof (p))", "I *"},
    {"T *x;", "T *", "T *"},
    {"extern T x;", "T", "struct S"},
    {"U x;", "U", "U"},
    {"V x;", "V", "U"},
    {"const V x;", "const V", "const U"},
    {"E x;", "E", "E"},
    {"struct { int m; } x;",
     "struct (unnamed struct at test.c:7:1)",
     "struct (unnamed at test.c:7:1)"},
    {"__builtin_va_list x;", "__builtin_va_list", "struct __va_list_tag[1]"},
    {"AL x;", "AL", "int"},
    {"AS x;", "AS", "I *"},
    {"AV x;", "AV", "U"},
};

static void testDesugared(void) {
  StringBuffer src, written, desugared;
  StringBuffer_init(&src);
  StringBuffer_init(&written);
  StringBuffer_init(&desugared);
  for (size_t i = 0; i < sizeof(kDesugared) / sizeof(kDesugared[0]); ++i) {
    const DesugarRow *row = &kDesugared[i];
    StringBuffer_sprintf(&src, "%s%s", kSugar, row->src);
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(&f, "");
    QualType type = ParserFixture_lookup(&f, "x")->type;
    StringBuffer_clear(&written);
    QualType_print(type, &written);
    StringBuffer_clear(&desugared);
    QualType_printDesugared(type, &desugared);
    bool same =
        strcmp(written.data, row->written) == 0 && strcmp(desugared.data, row->desugared) == 0;
    if (!same)
      printf(
          "  %s\n    got:      %s | %s\n    expected: %s | %s\n",
          row->src,
          written.data,
          desugared.data,
          row->written,
          row->desugared);
    TEST_ASSERT(same, "the two spellings");
    if (strcmp(row->written, "AV") == 0) {
      // Not by its name, the type is one with an alignment of its own, which is not spelled.
      StringBuffer_clear(&desugared);
      QualType_printDesugared(QualType_canonical(type), &desugared);
      TEST_ASSERT(strcmp(desugared.data, "U") == 0, "the spelling of the canonical type");
    }
    ParserFixture_done(&f);
  }
  StringBuffer_done(&desugared);
  StringBuffer_done(&written);
  StringBuffer_done(&src);
  TEST_PASS();
}

/// Check the dump of a source.
///
/// \param src The translation unit.
/// \param diags The expected diagnostics (see ParserFixture_expectDiags()).
/// \param expected The expected text, a `|` for each tab.
static void checkDump(const char *src, const char *diags, const char *expected) {
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src);
  TreeDump d;
  TreeDump_init(&d, &f.sema);
  Parser_setBodyObserver(&f.parser, TreeDump_addBody, &d);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, diags);
  StringBuffer out;
  StringBuffer_init(&out);
  TreeDump_print(&d, &out);
  for (size_t i = 0; i < out.length; ++i) {
    if (out.data[i] == '\t')
      out.data[i] = '|';
  }
  bool same = strcmp(out.data, expected) == 0;
  if (!same)
    printf("%s\n--- dump:\n%s--- expected:\n%s---\n", src, out.data, expected);
  TEST_ASSERT(same, "the dump");
  StringBuffer_done(&out);
  TreeDump_done(&d);
  ParserFixture_done(&f);
}

/// The declarations are in the order of the source, the bodies in their functions; the tags and
/// the enumerators in the braces of another tag, in a function and in a prototype have no line of
/// depth 0.
static void testOrder(void) {
  checkDump("", "", "trees\nend|functions=0|declarations=0|nodes=0\n");
  checkDump(
      "int a; void f(void) {} int b; void f(void); void g(void) { ; } int c;",
      "",
      "trees\n"
      "0|VarDecl|name=a|file=test.c|type=int|decl=1\n"
      "1|null\n"
      "0|FunctionDecl|name=f|file=test.c|type=void (void)|decl=2\n"
      "1|CompoundStmt\n"
      "0|VarDecl|name=b|file=test.c|type=int|decl=3\n"
      "1|null\n"
      "0|FunctionDecl|name=f|file=test.c|type=void (void)|decl=2|previous=1\n"
      "1|null\n"
      "0|FunctionDecl|name=g|file=test.c|type=void (void)|decl=4\n"
      "1|CompoundStmt\n"
      "2|NullStmt\n"
      "0|VarDecl|name=c|file=test.c|type=int|decl=5\n"
      "1|null\n"
      "end|functions=2|declarations=6|nodes=13\n");
  checkDump(
      "struct S { struct T { enum E { A } e; } t; } s;\n"
      "void f(struct P { enum { B } b; } *);\n"
      "void g(void) { struct L { enum { C } c; }; }",
      "warning 2:15 declaration of 'struct P' will not be visible outside of this function / "
      "warning 2:19 declaration of 'enum (unnamed at test.c:2:19)' will not be visible outside of "
      "this function",
      "trees\n"
      "0|RecordDecl|name=S|file=test.c|decl=5|tag=struct|complete=1\n"
      "1|RecordDecl|name=T|decl=6|tag=struct|complete=1\n"
      "2|EnumDecl|name=E|decl=7|complete=1\n"
      "3|EnumConstantDecl|name=A|type=int|decl=8|value=0\n"
      "2|FieldDecl|name=e|type=enum E|decl=9\n"
      "1|FieldDecl|name=t|type=struct T|decl=10\n"
      "0|VarDecl|name=s|file=test.c|type=struct S|decl=11\n"
      "1|null\n"
      "0|FunctionDecl|name=f|file=test.c|type=void (struct P *)|decl=12\n"
      "1|ParmVarDecl|type=struct P *|decl=13\n"
      "1|null\n"
      "0|FunctionDecl|name=g|file=test.c|type=void (void)|decl=14\n"
      "1|CompoundStmt\n"
      "2|DeclStmt\n"
      "3|RecordDecl|name=L|decl=1|tag=struct|complete=1\n"
      "4|EnumDecl|type=enum (unnamed enum at test.c:3:27)|decl=2|complete=1\n"
      "5|EnumConstantDecl|name=C|type=int|decl=3|value=0\n"
      "4|FieldDecl|name=c|type=enum (unnamed enum at test.c:3:27)"
      "|desugared=enum (unnamed at test.c:3:27)|decl=4\n"
      "end|functions=1|declarations=4|nodes=18\n");
  TEST_PASS();
}

/// The file is the presumed one of the place where the name is written, or the macro that gives it.
static void testFile(void) {
  checkDump(
      "#define DECLARE int y\n"
      "DECLARE;\n"
      "# 7 \"dir/h.h\"\n"
      "DECLARE;\n"
      "_Static_assert(1, \"\");",
      "",
      "trees\n"
      "0|VarDecl|name=y|file=test.c|type=int|decl=1\n"
      "1|null\n"
      "0|VarDecl|name=y|file=dir/h.h|type=int|decl=1|previous=1\n"
      "1|null\n"
      "0|StaticAssertDecl|file=dir/h.h\n"
      "1|ImplicitCastExpr|type=_Bool|category=prvalue|cast=IntegralToBoolean\n"
      "2|IntegerLiteral|type=int|category=prvalue|value=1\n"
      "end|functions=0|declarations=3|nodes=7\n");
  TEST_PASS();
}

/// The deepest list checkForm() reads.
#define MAX_DEPTH 16

/// An initializer list of a dump whose children are being read.
typedef struct ListForm {
  /// How many subobjects it must have lines for: elements, parts or members; -1 for a union, a
  /// scalar and what is no list.
  long count;
  /// The number of those it had lines for.
  long seen;
  /// Whether its children have `first` and `last`.
  bool numbered;
} ListForm;

/// \param line A line of a dump, ended by a NUL.
/// \param key A key with its tab and `=`.
/// \param end Receives the end of the value.
/// \return the value, NULL if the line does not have the key.
static const char *valueOf(const char *line, const char *key, const char **end) {
  const char *value = strstr(line, key);
  if (!value)
    return NULL;
  value += strlen(key);
  *end = value + strcspn(value, "\t");
  return value;
}

/// \param line The line of an `InitListExpr`.
/// \return what its children must be. A structure of the tests has its number of members with a
///   line at the end of its name.
static ListForm formOf(const char *line) {
  ListForm form = {.count = -1};
  const char *end;
  const char *type = valueOf(line, "\tdesugared=", &end);
  if (!type)
    type = valueOf(line, "\ttype=", &end);
  TEST_ASSERT(type, "the type of a list");
  const char *bracket = memchr(type, '[', (size_t)(end - type));
  if (bracket || strncmp(type, "_Complex", 8) == 0) {
    form.numbered = true;
    form.count = bracket ? strtol(bracket + 1, NULL, 10) : 2;
  } else if (strncmp(type, "struct ", 7) == 0) {
    form.count = strtol(type + strcspn(type, "0123456789"), NULL, 10);
  }
  return form;
}

/// Check in a dump that the lines of the children of each list are for all its subobjects, each
/// once and in order.
///
/// \param text The dump; its lines are ended by NULs.
/// \return whether it is so.
static bool checkForm(char *text) {
  ListForm lists[MAX_DEPTH];
  long open = 0;
  bool good = true;
  for (char *line = strtok(text, "\n"); line; line = strtok(NULL, "\n")) {
    long depth = *line >= '0' && *line <= '9' ? strtol(line, NULL, 10) : 0;
    TEST_ASSERT(depth < MAX_DEPTH, "a depth that is read");
    for (; open > depth; --open)
      good = good && (lists[open - 1].count < 0 || lists[open - 1].seen == lists[open - 1].count);
    if (depth > 0) {
      ListForm *parent = &lists[depth - 1];
      const char *end;
      const char *first = valueOf(line, "\tfirst=", &end);
      const char *last = valueOf(line, "\tlast=", &end);
      good = good && (first != NULL) == parent->numbered && (last != NULL) == parent->numbered;
      if (first && last) {
        good = good && strtol(first, NULL, 10) == parent->seen;
        parent->seen = strtol(last, NULL, 10);
      }
      ++parent->seen;
    }
    bool isList = strstr(line, "\tInitListExpr\t") != NULL;
    lists[depth] = isList ? formOf(line) : (ListForm){.count = -1};
    open = depth + 1;
  }
  return good;
}

/// Lists of every sort, with holes at each end, in ranges, dense and sparse, in each other.
static void testListForm(void) {
  static const char *const kRows[] = {
      "int x[6] = {[2] = 1, 2};",
      "int x[6] = {[2 ... 3] = 1};",
      "int x[900] = {1, [500 ... 600] = 2};",
      "struct P2 x[3] = {[0 ... 2] = {1}};",
      "struct P2 x[3] = {[0 ... 2] = {}};",
      "struct P2 x[3] = {[0 ... 2] = {.b = 1}, [1].a = 2};",
      "struct P2 x[900] = {[100 ... 899] = {1}};",
      "int x[3][2] = {[0 ... 2] = {}};",
      "int x[2][3] = {[0 ... 1] = {[0 ... 1] = 7}};",
      "int x[2][3][4] = {[0 ... 1] = {[1 ... 2] = {[1 ... 2] = 7}}};",
      "struct Q4 x = {1};",
      "struct Q4 x = {.y = {1}};",
      "struct Q4 x[2] = {[0 ... 1] = {.y[0 ... 1] = {1}, .v = 2}};",
      "struct Q4 x[2] = {[0 ... 1].y[0 ... 1].b = 3, [0].u.p = {1}};",
      "_Complex double x[3] = {[0 ... 1] = {1, 2}};",
      "union U x[3] = {[0 ... 1] = {}, {.p = {1}}};",
      "typedef int T[3]; T x[2] = {[0 ... 1] = {1}};",
      "void f(struct P2 p) { struct R2 x[4] = {[1 ... 2] = {p, .p.b = 1}}; }",
  };
  for (size_t i = 0; i < sizeof(kRows) / sizeof(kRows[0]); ++i) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(
        &src,
        "struct P2 { int a, b; }; union U { int i; struct P2 p; };\n"
        "struct Q4 { int x, : 3; struct P2 y[3]; union U u; int v; };\n"
        "struct R2 { struct P2 p; int z; };\n%s",
        kRows[i]);
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
    TreeDump d;
    TreeDump_init(&d, &f.sema);
    Parser_setBodyObserver(&f.parser, TreeDump_addBody, &d);
    ParserFixture_parse(&f);
    TEST_ASSERT(!SourceMgr_hasErrors(f.sema.sm), kRows[i]);
    StringBuffer out, copy;
    StringBuffer_init(&out);
    StringBuffer_init(&copy);
    TreeDump_print(&d, &out);
    TEST_ASSERT(strstr(out.data, "\tInitListExpr\t"), "a list");
    StringBuffer_appendStringBuffer(&copy, &out);
    bool good = checkForm(copy.data);
    if (!good)
      printf("  %s\n%s", kRows[i], out.data);
    TEST_ASSERT(good, "each subobject once and in order");
    StringBuffer_done(&copy);
    StringBuffer_done(&out);
    TreeDump_done(&d);
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
  TEST_PASS();
}

/// Nothing is written after an error, wherever it is.
static void testErrors(void) {
  static const char kUndeclared[] = "error 1:1 unknown type name 'bad'";
  checkDump("bad x;", kUndeclared, "");
  checkDump("bad x; void f(void) {}", kUndeclared, "");
  checkDump("void f(void) {} bad x;", "error 1:17 unknown type name 'bad'", "");
  checkDump(
      "void f(void) {} void g(void) { y; } void h(void) {}",
      "error 1:32 use of undeclared identifier 'y'",
      "");
  TEST_PASS();
}

/// The encoding of a floating literal has all the digits of its format; of one that this host
/// cannot compute it is `unknown`. That of the other formats is in `tree-dump.check.c`.
static void testBits(void) {
  static const struct {
    /// The target.
    const char *target;
    /// The initializer of `x`.
    const char *literal;
    /// The format of its type.
    TargetFloatFormat format;
    /// Its encoding.
    const char *bits;
  } kRows[] = {
      {"x86_64-linux-gnu", "_Float16 x = 0x1p-24f16;", TARGET_FLOAT_IEEE_HALF, "0001"},
      {"x86_64-linux-gnu", "float x = 0x1p-149f;", TARGET_FLOAT_IEEE_SINGLE, "00000001"},
      {"aarch64-linux-gnu",
       "long double x = 1.5L;",
       TARGET_FLOAT_IEEE_QUAD,
       "3fff8000000000000000000000000000"},
      {"x86_64-linux-gnu",
       "long double x = 0.0L;",
       TARGET_FLOAT_X87_EXTENDED,
       "00000000000000000000"},
      {"x86_64-linux-gnu",
       "long double x = 1.5L;",
       TARGET_FLOAT_X87_EXTENDED,
       "3fffc000000000000000"},
  };
  for (size_t i = 0; i < sizeof(kRows) / sizeof(kRows[0]); ++i) {
    ParserFixture f;
    ParserFixture_init(&f, kRows[i].target, kRows[i].literal);
    ParserFixture_parse(&f);
    TreeDump d;
    TreeDump_init(&d, &f.sema);
    StringBuffer out, expected;
    StringBuffer_init(&out);
    StringBuffer_init(&expected);
    TreeDump_print(&d, &out);
    const char *bits = ConstFloat_canFold(kRows[i].format) ? kRows[i].bits : "unknown";
    StringBuffer_sprintf(&expected, "\tbits=%s\n", bits);
    if (!strstr(out.data, expected.data))
      printf("  %s\n%s", kRows[i].literal, out.data);
    TEST_ASSERT(strstr(out.data, expected.data), "the encoding");
    StringBuffer_done(&expected);
    StringBuffer_done(&out);
    TreeDump_done(&d);
    ParserFixture_done(&f);
  }
  TEST_PASS();
}

/// The levels of the deep body of testDeep().
#define DEEP 200000u

/// Write a body of DEEP levels made by hand: a loop in a loop, then a compound literal in a list in
/// a compound literal, then parentheses. The parser stops far before such a depth.
///
/// \param context The fixture, `f` parsed.
/// \return NULL.
static void *writeDeep(void *context) {
  ParserFixture *f = context;
  static const SMRange kNowhere = {NULL, NULL};
  QualType type = TypeTable_builtin(&f->types, TY_INT);
  BumpAlloc a;
  BumpAlloc_init(&a, 65536, 1048576, 1024);
  Expr *e = Expr_create(&a, EXPR_INT_LITERAL, type, kNowhere, NULL);
  e->u.intLiteral.value = (Int128){7, 0};
  for (unsigned i = 0; i < DEEP / 4; ++i) {
    Expr *paren = Expr_create(&a, EXPR_PAREN, type, kNowhere, NULL);
    paren->u.paren.sub = e;
    e = paren;
  }
  for (unsigned i = 0; i < DEEP / 4; ++i) {
    Init *leaf = Init_create(&a, INIT_EXPR, type, kNowhere);
    leaf->u.expr = e;
    Init *list = Init_create(&a, INIT_LIST, type, kNowhere);
    Init_setSlot(list, &a, 0, leaf);
    e = Expr_create(&a, EXPR_COMPOUND_LITERAL, type, kNowhere, NULL);
    e->u.compound.init = list;
  }
  Stmt *s = Stmt_create(&a, STMT_EXPR, kNowhere);
  s->u.expr.expr = e;
  for (unsigned i = 0; i < DEEP / 4; ++i) {
    Stmt *block = Stmt_create(&a, STMT_COMPOUND, kNowhere);
    block->u.compound.items = BumpAlloc_alloc(&a, sizeof(Stmt *));
    block->u.compound.items[0] = s;
    block->u.compound.count = 1;
    s = block;
  }
  Decl *fn = ParserFixture_lookup(f, "f");
  TreeDump d;
  TreeDump_init(&d, &f->sema);
  fn->u.function.body = s;
  TreeDump_addBody(&d, fn);
  fn->u.function.body = NULL;
  StringBuffer out;
  StringBuffer_init(&out);
  TreeDump_print(&d, &out);
  static const char kEnd[] =
      "\n200001\tIntegerLiteral\ttype=int\tcategory=prvalue\tvalue=7\n"
      "end\tfunctions=1\tdeclarations=1\tnodes=200002\n";
  size_t length = sizeof(kEnd) - 1;
  TEST_ASSERT(out.length > length, "a text");
  if (strcmp(out.data + out.length - length, kEnd) != 0)
    printf("  the end is: %s", out.data + out.length - length);
  TEST_ASSERT(strcmp(out.data + out.length - length, kEnd) == 0, "the deepest line, then the end");
  StringBuffer_done(&out);
  TreeDump_done(&d);
  BumpAlloc_done(&a);
  return NULL;
}

/// A deep body on a stack of 256 KB: a level takes none of it, and no more time than another.
static void testDeep(void) {
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", "void f(void) {}");
  ParserFixture_parse(&f);
  pthread_attr_t attr;
  pthread_t thread;
  TEST_ASSERT(!pthread_attr_init(&attr), "the attributes of a thread");
  TEST_ASSERT(!pthread_attr_setstacksize(&attr, 256 * 1024), "a small stack");
  TEST_ASSERT(!pthread_create(&thread, &attr, writeDeep, &f), "a thread");
  TEST_ASSERT(!pthread_join(thread, NULL), "its end");
  pthread_attr_destroy(&attr);
  ParserFixture_done(&f);
  TEST_PASS();
}

/// A list with many holes and a long run of one node, and a long block: linear time.
static void testWide(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "int a[] = {");
  for (unsigned i = 0; i < 60000; ++i)
    StringBuffer_append(&src, "1,");
  StringBuffer_append(&src, "[80000] = 2, [80001 ... 80060] = 3, [200000] = 4 };\nvoid f(void) {");
  for (unsigned i = 0; i < 60000; ++i)
    StringBuffer_append(&src, ";");
  StringBuffer_append(&src, "}");
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  TreeDump d;
  TreeDump_init(&d, &f.sema);
  Parser_setBodyObserver(&f.parser, TreeDump_addBody, &d);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  StringBuffer out;
  StringBuffer_init(&out);
  TreeDump_print(&d, &out);
  static const char *const kLines[] = {
      "\n2\tImplicitValueInitExpr\ttype=int\tcategory=prvalue\tfirst=60000\tlast=79999\n",
      "\n2\tIntegerLiteral\ttype=int\tcategory=prvalue\tvalue=3\tfirst=80001\tlast=80060\n",
      "\n2\tImplicitValueInitExpr\ttype=int\tcategory=prvalue\tfirst=80061\tlast=199999\n",
      // The variable and its list, 60000 ones, two holes and three more; the function, its block
      // and what is in it.
      "\nend\tfunctions=1\tdeclarations=2\tnodes=120009\n",
  };
  for (size_t i = 0; i < sizeof(kLines) / sizeof(kLines[0]); ++i)
    TEST_ASSERT(strstr(out.data, kLines[i]), kLines[i]);
  StringBuffer_done(&out);
  TreeDump_done(&d);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
  TEST_PASS();
}

int test_tree_dump_main(void) {
  testDesugared();
  testOrder();
  testFile();
  testListForm();
  testErrors();
  testBits();
  testDeep();
  testWide();
  return 0;
}
