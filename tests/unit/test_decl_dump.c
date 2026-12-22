/// \file test_decl_dump.c
/// Unit tests for the dump of the declarations (DeclDump.h), on x86_64-linux-gnu: the lines of
/// the declarations, the layouts under the definitions, and the initializers, whose shared nodes
/// are written once, so that the output is linear in the source.

#include "DeclDump.h"
#include "ParserFixture.h"
#include "test_common.h"

#include <string.h>

/// Parse \p src and dump its declarations.
///
/// \param src The translation unit.
/// \param diags The expected diagnostics, as ParserFixture_expectDiags() takes them; NULL to
///   leave them unchecked.
/// \param out Receives the dump (initialized).
static void dumpSource(const char *src, const char *diags, StringBuffer *out) {
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src);
  ParserFixture_parse(&f);
  if (diags)
    ParserFixture_expectDiags(&f, diags);
  DeclDump_print(&f.sema, out);
  ParserFixture_done(&f);
}

/// Check the dump of \p src.
///
/// \param src The translation unit.
/// \param diags The expected diagnostics.
/// \param expected The expected dump.
static void checkDump(const char *src, const char *diags, const char *expected) {
  StringBuffer out;
  StringBuffer_init(&out);
  printf("  row: %s\n", src);
  dumpSource(src, diags, &out);
  bool same = strcmp(out.data, expected) == 0;
  if (!same)
    printf("--- dump:\n%s--- expected:\n%s---\n", out.data, expected);
  TEST_ASSERT(same, "the dump");
  StringBuffer_done(&out);
}

/// Members with their offsets, anonymous members, bit-fields, and enumeration constants.
static void testTags(void) {
  checkDump(
      "struct S { char c; union { int i; float f; }; int b : 3; int : 2; int d : 4; };",
      "",
      "struct S 'struct S' none definition 1:8 size=12 align=4\n"
      "  member c 'char' offset=0\n"
      "  member (anonymous) 'union (unnamed union at test.c:1:20)' offset=4\n"
      "    member i 'int' offset=4\n"
      "    member f 'float' offset=4\n"
      "  member b 'int' bit-offset=64 width=3\n"
      "  member (unnamed bit-field) 'int' bit-offset=67 width=2\n"
      "  member d 'int' bit-offset=69 width=4\n"
      "union (unnamed) 'union (unnamed union at test.c:1:20)' none definition 1:20 size=4 "
      "align=4\n");
  checkDump(
      "enum E { A = -1, B = 0x100000000 };",
      "",
      "enum E 'enum E' none definition 1:6 size=8 align=8\n"
      "  enum-const A 'int' = -1\n"
      "  enum-const B 'long' = 4294967296\n");
  checkDump(
      "enum __attribute__((packed)) K { K0, K1 = 200 };",
      "",
      "enum K 'enum K' none definition packed 1:30 size=1 align=1\n"
      "  enum-const K0 'int' = 0\n"
      "  enum-const K1 'int' = 200\n");
  checkDump(
      "struct T; struct T *p; typedef struct { int x; } U;\n"
      "struct __attribute__((packed, aligned(8))) P { char a; int b; };",
      "",
      "struct T 'struct T' none 1:8 incomplete\n"
      "var p 'struct T *' external tentative 1:21 size=8 align=8\n"
      "struct (unnamed) 'struct U' none definition 1:32 size=4 align=4\n"
      "  member x 'int' offset=0\n"
      "typedef U 'struct U' none 1:50 size=4 align=4\n"
      "struct P 'struct P' none definition packed aligned=8 2:44 size=8 align=8\n"
      "  member a 'char' offset=0\n"
      "  member b 'int' offset=1\n");
}

/// Declarations: every one has its line, tentative definitions completed, attributes,
/// parameters; no implicit one is listed.
static void testDeclarations(void) {
  checkDump(
      "int a[]; int a[];",
      "warning 1:14 tentative array definition assumed to have one element",
      "var a 'int[]' external tentative 1:5\n"
      "var a 'int[1]' external tentative 1:14 size=4 align=4\n");
  checkDump(
      "extern int x; int x = 1;",
      "",
      "var x 'int' extern external 1:12 size=4 align=4\n"
      "var x 'int' external definition 1:19 size=4 align=4\n"
      "  init 1\n");
  checkDump(
      "static int f(int a, char *);\n"
      "typedef int T __attribute__((aligned(16)));\n"
      "_Alignas(8) char c __asm__(\"c\\\"s\");\n"
      "_Static_assert(1, \"\");",
      "",
      "function f 'int (int, char *)' static internal 1:12\n"
      "  param a 'int'\n"
      "  param (unnamed) 'char *'\n"
      "typedef T 'int' none aligned=16 2:13 size=4 align=16\n"
      "var c 'char' external tentative aligned=8 asm=\"c\\\"s\" 3:18 size=1 align=8\n"
      "static-assert (unnamed) 'void' none 4:1\n");
  // Implicit declarations and the built-in typedefs are not listed.
  checkDump(
      "int g(void) { return 0; }\nint y = sizeof(__builtin_strlen(\"a\"));",
      "",
      "function g 'int (void)' external definition 1:5\n"
      "var y 'int' external definition 2:5 size=4 align=4\n"
      "  init sizeof (__builtin_strlen(\"a\"))\n");
  checkDump(
      "int v; float v;",
      "error 1:14 redefinition of 'v' with a different type: 'float' vs 'int' / "
      "note 1:5 previous definition is here",
      "var v 'int' external tentative 1:5 size=4 align=4\n"
      "var v 'float' external tentative invalid 1:14 size=4 align=4\n");
}

/// Initializers: strings, holes, updates, braced scalars, unions.
static void testInitializers(void) {
  checkDump(
      "char s[4] = \"abc\"; int z = {5}; union U { int i; float f; } u = {.f = 1};",
      "",
      "var s 'char[4]' external definition 1:6 size=4 align=1\n"
      "  string \"abc\" length=4\n"
      "var z 'int' external definition 1:24 size=4 align=4\n"
      "  init-list 'int'\n"
      "    init 5\n"
      "union U 'union U' none definition 1:39 size=4 align=4\n"
      "  member i 'int' offset=0\n"
      "  member f 'float' offset=0\n"
      "var u 'union U' external definition 1:61 size=4 align=4\n"
      "  init-list 'union U'\n"
      "    .f init 1\n");
  checkDump(
      "int h[10] = {[1] = 1, [5] = 2}; struct R { int a, b, c, d; int : 3; int e; };\n"
      "struct R r = {.a = 1, .e = 2}, q = {.c = 3};",
      "",
      "var h 'int[10]' external definition 1:5 size=40 align=4\n"
      "  init-list 'int[10]'\n"
      "    [1] init 1\n"
      "    [2...4] zero\n"
      "    [5] init 2\n"
      "struct R 'struct R' none definition 1:40 size=24 align=4\n"
      "  member a 'int' offset=0\n"
      "  member b 'int' offset=4\n"
      "  member c 'int' offset=8\n"
      "  member d 'int' offset=12\n"
      "  member (unnamed bit-field) 'int' bit-offset=128 width=3\n"
      "  member e 'int' offset=20\n"
      "var r 'struct R' external definition 2:10 size=24 align=4\n"
      "  init-list 'struct R'\n"
      "    .a init 1\n"
      "    .b...d zero\n"
      "    .e init 2\n"
      "var q 'struct R' external definition 2:32 size=24 align=4\n"
      "  init-list 'struct R'\n"
      "    .c init 3\n");
  // A whole initializer, then part of it changed.
  checkDump(
      "struct A { int a, b; } t = {1, 2};\n"
      "struct B { struct A s; } x = {.s = (struct A){3}, .s.b = 4};",
      NULL,
      "struct A 'struct A' none definition 1:8 size=8 align=4\n"
      "  member a 'int' offset=0\n"
      "  member b 'int' offset=4\n"
      "var t 'struct A' external definition 1:24 size=8 align=4\n"
      "  init-list 'struct A'\n"
      "    .a init 1\n"
      "    .b init 2\n"
      "struct B 'struct B' none definition 2:8 size=8 align=4\n"
      "  member s 'struct A' offset=0\n"
      "var x 'struct B' external definition 2:26 size=8 align=4\n"
      "  init-list 'struct B'\n"
      "    .s update\n"
      "      init (struct A){3}\n"
      "      init-list 'struct A'\n"
      "        .b init 4\n");
}

/// The changes of an update keep what they do not set: no hole of theirs is zero.
static void testUpdateHoles(void) {
  checkDump(
      "struct A { int a, b, c; int v[3]; } t = {1};\n"
      "struct B { struct A s; } x = {.s = (struct A){0}, .s.a = 1, .s.c = 3, .s.v[0] = 4, "
      ".s.v[2] = 5};",
      NULL,
      "struct A 'struct A' none definition 1:8 size=24 align=4\n"
      "  member a 'int' offset=0\n"
      "  member b 'int' offset=4\n"
      "  member c 'int' offset=8\n"
      "  member v 'int[3]' offset=12\n"
      "var t 'struct A' external definition 1:37 size=24 align=4\n"
      "  init-list 'struct A'\n"
      "    .a init 1\n"
      "struct B 'struct B' none definition 2:8 size=24 align=4\n"
      "  member s 'struct A' offset=0\n"
      "var x 'struct B' external definition 2:26 size=24 align=4\n"
      "  init-list 'struct B'\n"
      "    .s update\n"
      "      init (struct A){0}\n"
      "      init-list 'struct A'\n"
      "        .a init 1\n"
      "        .c init 3\n"
      "        .v init-list 'int[3]'\n"
      "          [0] init 4\n"
      "          [2] init 5\n");
}

/// A function whose declaration writes no parameters has those of its type.
static void testParameters(void) {
  checkDump(
      "typedef int F(int, char *); F f; int g(long); int g();",
      NULL,
      "typedef F 'int (int, char *)' none 1:13\n"
      "function f 'F' (aka 'int (int, char *)') external 1:31\n"
      "  param (unnamed) 'int'\n"
      "  param (unnamed) 'char *'\n"
      "function g 'int (long)' external 1:38\n"
      "  param (unnamed) 'long'\n"
      "function g 'int (long)' external 1:51\n"
      "  param (unnamed) 'long'\n");
}

/// Subobjects that hold what those of a copied list, or of the list it was copied from, hold are
/// one line; every other one has its own.
static void testCopies(void) {
  checkDump(
      "struct T { int a, b, c, d; } t[3] = {[0 ... 2] = {1, 2, 3, 4}, [1].b = 5};",
      NULL,
      "struct T 'struct T' none definition 1:8 size=16 align=4\n"
      "  member a 'int' offset=0\n"
      "  member b 'int' offset=4\n"
      "  member c 'int' offset=8\n"
      "  member d 'int' offset=12\n"
      "var t 'struct T[3]' external definition 1:30 size=48 align=4\n"
      "  init-list 'struct T[3]'\n"
      "    [0] init-list 'struct T' #1\n"
      "      .a init 1 #2\n"
      "      .b init 2\n"
      "      .c init 3 #3\n"
      "      .d init 4 #4\n"
      "    [1] init-list 'struct T' #5\n"
      "      .a -> #2\n"
      "      .b init 5\n"
      "      .c...d as in #1\n"
      "    [2] -> #1\n");
  // Holes of both among them, and one that only one of the two has after them.
  checkDump(
      "struct T { int a, b, c, d, e; } t[3] = {[0 ... 2] = {.a = 1, .c = 3}, [1].e = 5};",
      NULL,
      "struct T 'struct T' none definition 1:8 size=20 align=4\n"
      "  member a 'int' offset=0\n"
      "  member b 'int' offset=4\n"
      "  member c 'int' offset=8\n"
      "  member d 'int' offset=12\n"
      "  member e 'int' offset=16\n"
      "var t 'struct T[3]' external definition 1:33 size=60 align=4\n"
      "  init-list 'struct T[3]'\n"
      "    [0] init-list 'struct T' #1\n"
      "      .a init 1 #2\n"
      "      .b zero\n"
      "      .c init 3 #3\n"
      "    [1] init-list 'struct T' #4\n"
      "      .a...c as in #1\n"
      "      .d zero\n"
      "      .e init 5\n"
      "    [2] -> #1\n");
  // A copy of a list of changes.
  checkDump(
      "struct A { int a, b, c, d; };\n"
      "struct B { struct A s; } x[3] = {[0 ... 2] = {.s = (struct A){0}, .s.a = 1, .s.c = 3}, "
      "[1].s.d = 4};",
      NULL,
      "struct A 'struct A' none definition 1:8 size=16 align=4\n"
      "  member a 'int' offset=0\n"
      "  member b 'int' offset=4\n"
      "  member c 'int' offset=8\n"
      "  member d 'int' offset=12\n"
      "struct B 'struct B' none definition 2:8 size=16 align=4\n"
      "  member s 'struct A' offset=0\n"
      "var x 'struct B[3]' external definition 2:26 size=48 align=4\n"
      "  init-list 'struct B[3]'\n"
      "    [0] init-list 'struct B' #1\n"
      "      .s update #2\n"
      "        init (struct A){0} #3\n"
      "        init-list 'struct A' #4\n"
      "          .a init 1 #5\n"
      "          .c init 3 #6\n"
      "    [1] init-list 'struct B' #7\n"
      "      .s update\n"
      "        -> #3\n"
      "        init-list 'struct A' #8\n"
      "          .a...c as in #4\n"
      "          .d init 4\n"
      "    [2] -> #1\n");
  // An element that differs among equal ones is not passed over.
  checkDump(
      "struct A { int v[4]; } t[2] = {[0 ... 1] = {{[0 ... 2] = 1, [1] = 5, [3] = 7}}, "
      "[1].v[3] = 9};",
      NULL,
      "struct A 'struct A' none definition 1:8 size=16 align=4\n"
      "  member v 'int[4]' offset=0\n"
      "var t 'struct A[2]' external definition 1:24 size=32 align=4\n"
      "  init-list 'struct A[2]'\n"
      "    [0] init-list 'struct A' #1\n"
      "      .v init-list 'int[4]' #2\n"
      "        [0] init 1 #3\n"
      "        [1] init 5 #4\n"
      "        [2] -> #3\n"
      "        [3] init 7\n"
      "    [1] init-list 'struct A' #5\n"
      "      .v init-list 'int[4]' #6\n"
      "        [0...2] as in #2\n"
      "        [3] init 9\n");
  // Nor a member, whichever of the lists holds what it does.
  checkDump(
      "struct T { int a, b, c, d, e; } u[10] = {[0 ... 9] = {1, 2, 3, 4, 5}, [2 ... 5].b = 9, "
      "[3].e = 7, [4].c = 8};",
      NULL,
      "struct T 'struct T' none definition 1:8 size=20 align=4\n"
      "  member a 'int' offset=0\n"
      "  member b 'int' offset=4\n"
      "  member c 'int' offset=8\n"
      "  member d 'int' offset=12\n"
      "  member e 'int' offset=16\n"
      "var u 'struct T[10]' external definition 1:33 size=200 align=4\n"
      "  init-list 'struct T[10]'\n"
      "    [0...1] init-list 'struct T' #1\n"
      "      .a init 1 #2\n"
      "      .b init 2\n"
      "      .c init 3 #3\n"
      "      .d init 4 #4\n"
      "      .e init 5 #5\n"
      "    [2] init-list 'struct T' #6\n"
      "      .a -> #2\n"
      "      .b init 9 #7\n"
      "      .c...e as in #1\n"
      "    [3] init-list 'struct T' #8\n"
      "      .a -> #2\n"
      "      .b...d as in #6\n"
      "      .e init 7\n"
      "    [4] init-list 'struct T' #9\n"
      "      .a -> #2\n"
      "      .b -> #7\n"
      "      .c init 8\n"
      "      .d...e as in #1\n"
      "    [5] init-list 'struct T' #10\n"
      "      .a -> #2\n"
      "      .b...e as in #6\n"
      "    [6...9] -> #1\n");
  // A copy written before the list it was copied from: that list is written under it.
  checkDump(
      "struct T { int a, b, c; } w[3] = {[0 ... 2] = {1, 2, 3}, [0].b = 9};",
      NULL,
      "struct T 'struct T' none definition 1:8 size=12 align=4\n"
      "  member a 'int' offset=0\n"
      "  member b 'int' offset=4\n"
      "  member c 'int' offset=8\n"
      "var w 'struct T[3]' external definition 1:27 size=36 align=4\n"
      "  init-list 'struct T[3]'\n"
      "    [0] init-list 'struct T' #1\n"
      "      original init-list 'struct T' #2\n"
      "        .a init 1 #3\n"
      "        .b init 2\n"
      "        .c init 3 #4\n"
      "      .a -> #3\n"
      "      .b init 9\n"
      "      .c -> #4\n"
      "    [1...2] -> #2\n");
}

/// \param text A text.
/// \return the number of lines in it.
static size_t lineCount(const char *text) {
  size_t n = 0;
  for (; *text; ++text) {
    if (*text == '\n')
      ++n;
  }
  return n;
}

/// GNU ranges and shared nodes: one line for a range, and a shared node written once however
/// many places hold it.
static void testSharedNodes(void) {
  checkDump(
      "int v[100000] = {[0 ... 99999] = 1};",
      "",
      "var v 'int[100000]' external definition 1:5 size=400000 align=4\n"
      "  init-list 'int[100000]'\n"
      "    [0...99999] init 1 #1\n");
  checkDump(
      "int w[4] = {[0 ... 2] = 7, [1] = 8};",
      NULL,
      "var w 'int[4]' external definition 1:5 size=16 align=4\n"
      "  init-list 'int[4]'\n"
      "    [0] init 7 #1\n"
      "    [1] init 8\n"
      "    [2] -> #1\n");
  checkDump(
      "struct T { int a, b; } t[3] = {[0 ... 2] = {1, 2}, [1].a = 3};",
      NULL,
      "struct T 'struct T' none definition 1:8 size=8 align=4\n"
      "  member a 'int' offset=0\n"
      "  member b 'int' offset=4\n"
      "var t 'struct T[3]' external definition 1:24 size=24 align=4\n"
      "  init-list 'struct T[3]'\n"
      "    [0] init-list 'struct T' #1\n"
      "      .a init 1\n"
      "      .b init 2 #2\n"
      "    [1] init-list 'struct T' #3\n"
      "      .a init 3\n"
      "      .b -> #2\n"
      "    [2] -> #1\n");

  // 500 overrides of an element each: a few lines each, not the whole array each time.
  StringBuffer src, out;
  StringBuffer_init(&src);
  StringBuffer_init(&out);
  StringBuffer_append(&src, "struct T { int a, b; } t[1000] = {[0 ... 999] = {1, 2}");
  for (int i = 0; i < 500; ++i)
    StringBuffer_appendSprintf(&src, ", [%d].a = 3", 2 * i + 1);
  StringBuffer_append(&src, "};");
  dumpSource(src.data, NULL, &out);
  printf("  500 overrides: %zu lines, %zu bytes\n", lineCount(out.data), out.length);
  TEST_ASSERT(strstr(out.data, "[0] init-list 'struct T' #1\n"), "the shared list once");
  TEST_ASSERT(strstr(out.data, "[998] -> #1\n"), "and then referred to");
  // Three lines of the struct, two of the object, five of the shared list's first place and of
  // the first override, then four per override.
  TEST_ASSERT(lineCount(out.data) < 500 * 4 + 20, "linear in the overrides");
  StringBuffer_done(&out);
  StringBuffer_done(&src);
}

/// Copies of a large shared list, each with one member changed, and deeply nested anonymous
/// members: lines in proportion to the source.
static void testLinear(void) {
  enum { MEMBERS = 100, OVERRIDES = 100, DEPTH = 50 };
  StringBuffer src, out;
  StringBuffer_init(&src);
  StringBuffer_init(&out);
  // Each copy changes a member of its own; half the members are holes.
  StringBuffer_append(&src, "struct T { int m0");
  for (int i = 1; i < MEMBERS; ++i)
    StringBuffer_appendSprintf(&src, ", m%d", i);
  StringBuffer_appendSprintf(&src, "; } t[%d] = {[0 ... %d] = {", 2 * OVERRIDES, 2 * OVERRIDES - 1);
  for (int i = 0; i < MEMBERS; i += 2)
    StringBuffer_appendSprintf(&src, ".m%d = 1, ", i);
  StringBuffer_append(&src, "}");
  for (int i = 0; i < OVERRIDES; ++i)
    StringBuffer_appendSprintf(&src, ", [%d].m%d = 2", 2 * i, i % MEMBERS);
  StringBuffer_append(&src, "};");
  dumpSource(src.data, NULL, &out);
  printf("  %d copies: %zu lines\n", (int)OVERRIDES, lineCount(out.data));
  TEST_ASSERT(lineCount(out.data) < 3 * MEMBERS + 8 * OVERRIDES, "linear in the overrides");

  // The first copy changes every other member, and each later one a member of its own: the
  // later ones are compared with the list they were copied from.
  StringBuffer_clear(&src);
  StringBuffer_clear(&out);
  StringBuffer_append(&src, "struct T { int m0");
  for (int i = 1; i < MEMBERS; ++i)
    StringBuffer_appendSprintf(&src, ", m%d", i);
  StringBuffer_appendSprintf(&src, "; } t[%d] = {[0 ... %d] = {", 2 * OVERRIDES, 2 * OVERRIDES - 1);
  for (int i = 0; i < MEMBERS; ++i)
    StringBuffer_append(&src, "1, ");
  StringBuffer_append(&src, "}");
  for (int i = 0; i < MEMBERS; i += 2)
    StringBuffer_appendSprintf(&src, ", [0].m%d = 2", i);
  for (int i = 1; i < OVERRIDES; ++i)
    StringBuffer_appendSprintf(&src, ", [%d].m%d = 3", 2 * i, i % MEMBERS);
  StringBuffer_append(&src, "};");
  dumpSource(src.data, NULL, &out);
  printf("  a changed first copy: %zu lines\n", lineCount(out.data));
  TEST_ASSERT(lineCount(out.data) < 5 * MEMBERS + 8 * OVERRIDES, "linear in the changes");

  StringBuffer_clear(&src);
  StringBuffer_clear(&out);
  for (int i = 0; i < DEPTH; ++i)
    StringBuffer_appendSprintf(&src, "struct { int x%d; ", i);
  for (int i = 0; i < DEPTH - 1; ++i)
    StringBuffer_append(&src, "}; ");
  StringBuffer_append(&src, "} v;");
  dumpSource(src.data, "", &out);
  printf("  %d levels: %zu lines\n", (int)DEPTH, lineCount(out.data));
  // A line per definition, and two per level under the outermost one.
  TEST_ASSERT(lineCount(out.data) < 3 * DEPTH + 4, "each member listed once");
  StringBuffer_done(&out);
  StringBuffer_done(&src);
}

int test_decl_dump_main(void) {
  printf("=== DeclDump Unit Tests ===\n\n");
  testTags();
  testDeclarations();
  testInitializers();
  testUpdateHoles();
  testSharedNodes();
  testParameters();
  testCopies();
  testLinear();
  printf("\nAll DeclDump tests passed!\n");
  return 0;
}
