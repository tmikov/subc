/// \file test_sema_init.c
/// Unit tests for the typed initializer tree (Init.h) that sema makes of the initializers of
/// declarations and compound literals, on x86_64-linux-gnu: the subobjects in layout order with
/// the elided braces made explicit, designators that move the walk back and override, GNU ranges
/// whose elements share one node, string literals with the characters they copy, updates of a
/// subobject initialized by an expression of its whole type, unions, flexible array members,
/// anonymous members, braced scalars, compound literals, atomic objects; a large initializer and a
/// long chain of designators; and the stack each level of the check's recursion uses in an
/// optimized build. The diagnostics and the types the declarations get are Clang 18's.

#include "ConstAddress.h"
#include "Expr.h"
#include "Init.h"
#include "ParserFixture.h"
#include "SemaExpr.h"
#include "test_common.h"

#include <stdint.h>
#include <string.h>

/// A declaration with an initializer and what sema makes of it.
typedef struct TreeRow {
  /// The source, which declares the object `x` last.
  const char *src;
  /// The tree of the initializer of `x`, as ParserFixture_describeInit() describes it.
  const char *tree;
  /// The type of `x`.
  const char *type;
  /// The diagnostics, as ParserFixture_expectDiags() takes them.
  const char *diags;
} TreeRow;

/// Check that the nodes under \p init have the kinds and types they may have: lists, updates and
/// strings are of no atomic type, a list or an update that initializes an atomic object is under
/// an INIT_ATOMIC of the object's type, and each node is held by a place at least.
///
/// \param init A node, or NULL.
/// \param isRoot Whether it is that of a whole object, which no place of the tree holds.
static void checkNodes(const Init *init, bool isRoot) {
  if (!init)
    return;
  TEST_ASSERT(isRoot || init->refs, "a node in the tree is held");
  bool isAtomic = QualType_kind(init->type) == TY_ATOMIC;
  switch (init->kind) {
  case INIT_EXPR:
    return;
  case INIT_STRING:
    TEST_ASSERT(!isAtomic, "a string literal initializes an array");
    return;
  case INIT_UPDATE: {
    const Init *base = init->u.update.base;
    TEST_ASSERT(!isAtomic, "an update is of the type an atomic type holds");
    TEST_ASSERT(
        base->kind == INIT_EXPR || base->kind == INIT_STRING ||
            (init->u.update.elided &&
             (base->kind == INIT_UPDATE
                  ? !base->u.update.elided
                  : base->kind == INIT_LIST && !base->keepHoles && !base->u.list.overridden)),
        "the base of an update is a leaf, or what designators made of one");
    TEST_ASSERT(
        init->u.update.updater->kind == INIT_LIST && init->u.update.updater->keepHoles &&
            QualType_isSame(init->u.update.updater->type, init->type),
        "the changes of an update are a list of its type");
    checkNodes(base, false);
    checkNodes(init->u.update.updater, false);
    return;
  }
  case INIT_ATOMIC: {
    const Init *value = init->u.atomic.value;
    TEST_ASSERT(isAtomic, "of an atomic type");
    TEST_ASSERT(value->kind == INIT_LIST || value->kind == INIT_UPDATE, "a list or an update");
    TEST_ASSERT(
        QualType_isSame(value->type, QualType_valueType(init->type)), "of the type it holds");
    TEST_ASSERT(
        init->range.start == value->range.start && init->range.end == value->range.end,
        "written where it is");
    checkNodes(value, false);
    return;
  }
  case INIT_LIST:
    TEST_ASSERT(!isAtomic, "a list is of the type an atomic type holds");
    for (uint64_t i = 0; i < Init_entryCount(init); ++i)
      checkNodes(Init_entry(init, i, NULL, NULL), false);
    return;
  }
}

/// Check \p row.
///
/// \param row The row.
static void checkTree(const TreeRow *row) {
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", row->src);
  ParserFixture_parse(&f);
  printf("  row: %s\n", row->src);
  ParserFixture_expectDiags(&f, row->diags);
  Decl *x = ParserFixture_lookup(&f, "x");
  TEST_ASSERT(x && x->u.var.init, "x is initialized");
  checkNodes(x->u.var.init, true);
  StringBuffer sb;
  StringBuffer_init(&sb);
  ParserFixture_describeInit(x->u.var.init, &sb);
  bool same = strcmp(sb.data, row->tree) == 0;
  if (!same)
    printf("  tree '%s', expected '%s'\n", sb.data, row->tree);
  TEST_ASSERT(same, "the tree");
  StringBuffer_done(&sb);
  ParserFixture_expectType(&f, "x", row->type);
  ParserFixture_done(&f);
}

/// The types of the rows of a range followed by designators.
#define PS "struct S { int a, b; }; struct P { struct S s; int y; int arr[2]; }; "

/// The diagnostics of an override at \p at of what is at \p old, both line and column.
#define OVERRIDES(at, old)                                                                  \
  "warning " at " initializer overrides prior initialization of this subobject / note " old \
  " previous initialization is here"

/// As OVERRIDES(), of a part of it.
#define UPDATES(at, old)                                                       \
  "warning " at                                                                \
  " initializer partially overrides prior initialization of this subobject / " \
  "note " old " previous initialization is here"

/// The type of the rows of unions.
#define UN "union U { struct { int a, b; } s; int i; }; union U "

/// The types of the rows of elided braces over an initializer of the whole.
#define EL                                   \
  "typedef struct { int a, b; } S; typedef " \
  "struct { S s; char t[4]; } R; typedef union { S s; int i; } U;\n"

/// The trees: elided braces, designators, overrides, ranges, strings, updates, unions,
/// flexible array members, anonymous members, braced scalars, compound literals.
static void testTrees(void) {
  static const TreeRow rows[] = {
      // Brace elision across nested aggregates.
      {"struct P { int x, y; }; struct Q { struct P p; int a[2]; } x = {1, 2, 3, 4};",
       "{{1, 2}, {3, 4}}",
       "struct Q",
       ""},
      {"int x[][2] = {1, 2, 3};", "{{1, 2}, {3}}", "int[2][2]", ""},
      {"struct P { int x, y; }; struct P x[] = {1, 2, 3};", "{{1, 2}, {3, _}}", "struct P[2]", ""},
      // Designators that move the walk back; the later initializer wins.
      {"int x[5] = {[3] = 1, 2, [1] = 3, 4};", "{_, 3, 4, 1, 2}", "int[5]", ""},
      {"int x[3] = {1, [0] = 2};",
       "{2}",
       "int[3]",
       "warning 1:22 initializer overrides prior initialization of this subobject / note 1:13 "
       "previous initialization is here"},
      {"struct P { int x, y; }; struct Q { struct P p; int a[2]; } x = {.p.y = 1, .a[1] = 2, "
       ".p.x = 3};",
       "{{3, 1}, {_, 2}}",
       "struct Q",
       ""},
      // A compound literal in a designator's index, whose designators the parse keeps apart.
      {"struct S { int a; }; int x[4][4] = {[1][(struct S){.a = 2}.a] = 5, [(struct S){3}.a] = "
       "{1}};",
       "{_, {_, _, 5}, _, {1}}",
       "int[4][4]",
       ""},
      // A GNU range: one node for its elements; an element overridden alone.
      {"int x[4] = {[0 ... 2] = 7, [1] = 8};",
       "{*7, 8, *7}",
       "int[4]",
       "warning 1:34 initializer overrides prior initialization of this subobject / note 1:25 "
       "previous initialization is here"},
      {"int x[] = {[1 ... 3] = 1 + 2};", "{_, *(+ 1 2), *(+ 1 2), *(+ 1 2)}", "int[4]", ""},
      // A list a range shares, copied for the element a designator changes.
      {"struct P { int x, y; }; struct P x[3] = {[0 ... 2] = {1, 2}, [1].y = 5};",
       "{*{*1, 2}, {*1, 5}, *{*1, 2}}",
       "struct P[3]",
       "warning 1:70 initializer overrides prior initialization of this subobject / note 1:58 "
       "previous initialization is here"},
      // The value of a range lands deeper in each element: one node all the same.
      {"struct P { int x, y; }; struct P x[3] = {[0 ... 2] = 1 + 2};",
       "{{*(+ 1 2), _}, *{*(+ 1 2), _}, *{*(+ 1 2), _}}",
       "struct P[3]",
       ""},
      {"struct P { int x, y; }; struct P x[3] = {[0 ... 2].y = 1 + 2};",
       "{{_, *(+ 1 2)}, *{_, *(+ 1 2)}, *{_, *(+ 1 2)}}",
       "struct P[3]",
       ""},
      {"char x[2][3] = {[0 ... 1] = \"abcd\"};",
       "{*\"abcd\"#3, *\"abcd\"#3}",
       "char[2][3]",
       "warning 1:29 initializer-string for char array is too long"},
      // A braced list after designators that follow a range: one node, whatever the chain.
      {PS "struct P x[3] = {[0 ... 2].s = {1 + 2, 2}};",
       "{{*{(+ 1 2), 2}, _, _}, *{*{(+ 1 2), 2}, _, _}, *{*{(+ 1 2), 2}, _, _}}",
       "struct P[3]",
       ""},
      {PS "struct P x[3] = {[0 ... 2].s = {1 + 2, 2}, [1].s.b = 5};",
       "{{*{*(+ 1 2), 2}, _, _}, {{*(+ 1 2), 5}, _, _}, {*{*(+ 1 2), 2}, _, _}}",
       "struct P[3]",
       "warning 1:123 initializer overrides prior initialization of this subobject / note 1:109 "
       "previous initialization is here"},
      {PS "struct P x[3] = {[0 ... 2].s.a = 1 + 2};",
       "{{{*(+ 1 2), _}, _, _}, *{{*(+ 1 2), _}, _, _}, *{{*(+ 1 2), _}, _, _}}",
       "struct P[3]",
       ""},
      {PS "struct P x[3] = {[0 ... 2].s.a = 1 + 2, [2].s.b = 5};",
       "{{{*(+ 1 2), _}, _, _}, {{*(+ 1 2), _}, _, _}, {{*(+ 1 2), 5}, _, _}}",
       "struct P[3]",
       ""},
      {PS "struct P x[3] = {[0 ... 2].arr[1] = {1 + 2}};",
       "{{_, _, {_, *{(+ 1 2)}}}, *{_, _, {_, *{(+ 1 2)}}}, *{_, _, {_, *{(+ 1 2)}}}}",
       "struct P[3]",
       "warning 1:106 braces around scalar initializer / warning 1:106 braces around scalar "
       "initializer / warning 1:106 braces around scalar initializer"},
      {PS "struct P x[3] = {[0 ... 2].arr[1] = {1 + 2}, [0].arr[1] = 4};",
       "{{_, _, {_, 4}}, *{_, _, {_, {(+ 1 2)}}}, *{_, _, {_, {(+ 1 2)}}}}",
       "struct P[3]",
       "warning 1:106 braces around scalar initializer / warning 1:106 braces around scalar "
       "initializer / warning 1:106 braces around scalar initializer / warning 1:128 initializer "
       "overrides prior initialization of this subobject / note 1:106 previous initialization is "
       "here"},
      {PS "struct P x[3] = {[0 ... 2].s = 1 + 2};",
       "{{{*(+ 1 2), _}, _, _}, *{{*(+ 1 2), _}, _, _}, *{{*(+ 1 2), _}, _, _}}",
       "struct P[3]",
       ""},
      {PS "struct P x[3] = {[0 ... 2].s = 1 + 2, [1].s = {7}};",
       "{{{*(+ 1 2), _}, _, _}, {{7, _}, _, _}, {{*(+ 1 2), _}, _, _}}",
       "struct P[3]",
       "warning 1:116 initializer overrides prior initialization of this subobject / note 1:101 "
       "previous initialization is here"},
      // A designator far past the elements: the list is sparse.
      {"int x[] = {1, [0x1000000000000000] = 2, [5] = 3, [0x1000000000000000] = 4, "
       "[0x100 ... 0x101] = 5};",
       "{[0]=1, [5]=3, [256]=*5, [257]=*5, [1152921504606846976]=4}",
       "int[1152921504606846977]",
       "warning 1:73 initializer overrides prior initialization of this subobject / note 1:38 "
       "previous initialization is here"},
      // An element set before a range: checked (its override warned of), not run over.
      {"int x[6] = {[3] = 9, [0 ... 5] = 1};",
       "{*1, *1, *1, *1, *1, *1}",
       "int[6]",
       "warning 1:34 initializer overrides prior initialization of this subobject / note 1:19 "
       "previous initialization is here"},
      // A range as runs of a sparse list, however many elements it has; overrides split them.
      {"char x[] = {[0x7fffffffffffffff ... 0xfffffffffffffffe] = 2};",
       "{[9223372036854775807]=*2, [9223372036854775808]=*2, "
       "[9223372036854775809 ... 18446744073709551614]=*2}",
       "char[18446744073709551615]",
       ""},
      {"int x[] = {[0 ... 0xffffffffff] = 1, [5] = 2};",
       "{[0]=*1, [1]=*1, [2 ... 4]=*1, [5]=2, [6 ... 1099511627775]=*1}",
       "int[1099511627776]",
       "warning 1:44 initializer overrides prior initialization of this subobject / note 1:35 "
       "previous initialization is here"},
      // Split twice; each element of the run a range overrides warned of, as in Clang.
      {"int x[] = {[0 ... 0xffffffffff] = 1, [5] = 2, [0x1000 ... 0x1003] = 3};",
       "{[0]=*1, [1]=*1, [2 ... 4]=*1, [5]=2, [6 ... 4095]=*1, [4096]=*3, [4097]=*3, "
       "[4098 ... 4099]=*3, [4100 ... 1099511627775]=*1}",
       "int[1099511627776]",
       "warning 1:44 initializer overrides prior initialization of this subobject / note 1:35 "
       "previous initialization is here / "
       "warning 1:69 initializer overrides prior initialization of this subobject / note 1:35 "
       "previous initialization is here / "
       "warning 1:69 initializer overrides prior initialization of this subobject / note 1:35 "
       "previous initialization is here / "
       "warning 1:69 initializer overrides prior initialization of this subobject / note 1:35 "
       "previous initialization is here / "
       "warning 1:69 initializer overrides prior initialization of this subobject / note 1:35 "
       "previous initialization is here"},
      // A conversion checked once for a range: its leaf held by every element, its diagnostics
      // once (Clang replaces the expression with its conversion at the first element); a string
      // literal too long warned of once, braced or not; the rest for each element.
      {"int *x[3] = {[0 ... 2] = 1};",
       "{*1, *1, *1}",
       "int *[3]",
       "error 1:26 incompatible integer to pointer conversion initializing 'int *' with an "
       "expression of type 'int'"},
      {"char x[100][3] = {[0 ... 99] = {\"abcd\"}};",
       "{[0]=*\"abcd\"#3, [1]=*\"abcd\"#3, [2 ... 99]=*\"abcd\"#3}",
       "char[100][3]",
       "warning 1:33 initializer-string for char array is too long"},
      {"char x[3][3] = {[0 ... 2] = {\"abcd\", 1}};",
       "{*\"abcd\"#3, *\"abcd\"#3, *\"abcd\"#3}",
       "char[3][3]",
       "warning 1:30 initializer-string for char array is too long / warning 1:38 excess elements "
       "in char array initializer / warning 1:38 excess elements in char array initializer / "
       "warning 1:38 excess elements in char array initializer"},
      {"struct S { int a; } s; struct S x[3] = {[0 ... 2] = s};",
       "{*s, *s, *s}",
       "struct S[3]",
       "error 1:53 initializer element is not a compile-time constant"},
      {"struct B { int b : 2; } x[3] = {[0 ... 2].b = 5};",
       "{{*5}, *{*5}, *{*5}}",
       "struct B[3]",
       "warning 1:47 implicit truncation from 'int' to bit-field changes value from 5 to 1 / "
       "warning 1:47 implicit truncation from 'int' to bit-field changes value from 5 to 1 / "
       "warning 1:47 implicit truncation from 'int' to bit-field changes value from 5 to 1"},
      {"int *x[2][3] = {[0 ... 1] = {[0 ... 2] = 1}};",
       "{*{*1, *1, *1}, *{*1, *1, *1}}",
       "int *[2][3]",
       "error 1:42 incompatible integer to pointer conversion initializing 'int *' with an "
       "expression of type 'int'"},
      {"int *x[] = {[0 ... 0xffffffffff] = 1};",
       "{[0]=*1, [1]=*1, [2 ... 1099511627775]=*1}",
       "int *[1099511627776]",
       "error 1:36 incompatible integer to pointer conversion initializing 'int *' with an "
       "expression of type 'int'"},
      // The braced list of a range checked for more elements than two (the elements held
      // different nodes before): the diagnostics of its structure reported again for each.
      {"int x[4] = {[1] = 1, [3] = 3, [0 ... 3] = {2}};",
       "{*{2}, *{2}, *{2}, *{2}}",
       "int[4]",
       "warning 1:43 braces around scalar initializer / warning 1:43 braces around scalar "
       "initializer / warning 1:43 initializer overrides prior initialization of this subobject "
       "/ note 1:19 previous initialization is here / warning 1:43 braces around scalar "
       "initializer / warning 1:43 braces around scalar initializer / warning 1:43 initializer "
       "overrides prior initialization of this subobject / note 1:28 previous initialization is "
       "here"},
      // The items after a range's value that its elided braces take: in its last element only,
      // where GCC puts them (Clang puts them in each element), their diagnostics there once
      // (Clang's three in the last two rows, and its warnings that 2 overrides 7 and 8).
      {"struct S { int a, b; } x[3] = {[0 ... 2] = 1, 2};",
       "{{*1, _}, {*1, _}, {*1, 2}}",
       "struct S[3]",
       ""},
      {"int x[4][2] = {[1 ... 2] = 5, 6, 7};", "{_, {*5}, {*5, 6}, {7}}", "int[4][2]", ""},
      {"struct S { int a, b; } x[3] = {[0].b = 7, [1].b = 8, [0 ... 2] = 1, 2};",
       "{{*1, 7}, {*1, 8}, {*1, 2}}",
       "struct S[3]",
       ""},
      {"int f(void), g(void); struct S { int a, b; } x[100] = {[0 ... 99] = f(), g()};",
       "{[0]={*(call f), _}, [1]=*{*(call f), _}, [2 ... 98]=*{*(call f), _}, "
       "[99]={*(call f), (call g)}}",
       "struct S[100]",
       "error 1:69 initializer element is not a compile-time constant"},
      {"int x[2][3][2] = {[0 ... 1][0 ... 2] = 1, 2};",
       "{{{*1}, *{*1}, *{*1}}, {*{*1}, *{*1}, {*1, 2}}}",
       "int[2][3][2]",
       ""},
      // Designators after the range: the last element goes on after the subobject they reach.
      {"struct S { int a, b; } x[4] = {[0 ... 1].a = 1, 2, 3};",
       "{{*1, _}, {*1, 2}, {3, _}}",
       "struct S[4]",
       ""},
      {"int x[3][3] = {[0 ... 1][0 ... 1] = 1, 2, 3};",
       "{{*1, *1}, {*1, *1, 2}, {3}}",
       "int[3][3]",
       ""},
      {"struct S { int a, b; } x[3] = {[0 ... 2] = 1, {2}};",
       "{{*1, _}, {*1, _}, {*1, {2}}}",
       "struct S[3]",
       "warning 1:47 braces around scalar initializer"},
      {"char x[3][2] = {[0 ... 2] = 1, 1000};",
       "{{*1}, {*1}, {*1, 1000}}",
       "char[3][2]",
       "warning 1:32 implicit conversion from 'int' to 'char' changes value from 1000 to -24"},
      // String literals: the characters copied, the NUL when there is room.
      {"char x[2][4] = {\"ab\", [1] = \"cdef\"};", "{\"ab\"#3, \"cdef\"#4}", "char[2][4]", ""},
      {"char x[] = \"abc\";", "\"abc\"#4", "char[4]", ""},
      {"char x[3] = {\"abc\"};", "\"abc\"#3", "char[3]", ""},
      // An expression of the whole subobject, then a change to a part of it.
      {"struct P { int x, y; }; const struct P t = {1, 2}; struct R { struct P s; } x = {.s = t, "
       ".s.y = 3};",
       "{update(t, {~_, 3})}",
       "struct R",
       "warning 1:92 initializer partially overrides prior initialization of this subobject / "
       "note 1:87 previous initialization is here"},
      {"struct N { char n[4]; int k; } x = {\"abc\", 1, .n[1] = 'z'};",
       "{update(\"abc\"#4, {~_, 'z'}), 1}",
       "struct N",
       "warning 1:49 initializer partially overrides prior initialization of this subobject / "
       "note 1:37 previous initialization is here"},
      // A union: one member; another one designated overrides it.
      {"union U { int i; float f; } x = {.i = 1, .f = 2};",
       "{.1=2}",
       "union U",
       "warning 1:42 initializer overrides prior initialization of this subobject / note 1:39 "
       "previous initialization is here"},
      {"union U { int i; float f; } x = {};", "{.0=_}", "union U", ""},
      // Once an update initializes another member of a union than its base has, it is no update.
      {UN "x[1] = {[0] = (union U){{1, 2}}, [0].s.b = 3};",
       "{update((compound union U {.0={1, 2}}), {~.0={~_, 3}})}",
       "union U[1]",
       UPDATES("1:89", "1:67")},
      {UN "x[1] = {[0] = (union U){.i = 1}, [0].s.b = 3};",
       "{{.0={_, 3}}}",
       "union U[1]",
       UPDATES("1:89", "1:67")},
      {UN "x[1] = {[0] = (union U){{1, 2}}, [0].i = 3, [0].s.b = 4};",
       "{{.0={_, 4}}}",
       "union U[1]",
       UPDATES("1:89", "1:67") " / " UPDATES("1:100", "1:67") " / " OVERRIDES("1:100", "1:94")},
      // Elided braces over an expression or a string literal update it; Clang has a new list, which
      // what follows goes into.
      {EL "R x = {.s = (S){1, 2}, .s = 3, .s.b = 4, .s = 5};",
       "{elided((compound S {1, 2}), {~5, 4}), _}",
       "R",
       OVERRIDES("2:29", "2:13") " / " OVERRIDES("2:47", "2:29")},
      {EL "R x = {.t = \"abc\", .t = 'x'};",
       "{_, elided(\"abc\"#4, {~'x'})}",
       "R",
       OVERRIDES("2:25", "2:13")},
      // Over an update: it stays under the new list. Nothing of the first expression comes back
      // when another one was updated.
      {EL "R x = {.s = (S){1, 2}, .s.b = 3, .s = 4};",
       "{elided(update((compound S {1, 2}), {~_, 3}), {~4, _}), _}",
       "R",
       UPDATES("2:26", "2:13") " / " OVERRIDES("2:39", "2:13")},
      {EL "R x[1] = {[0] = (R){{1, 2}}, [0].s = (S){3, 4}, [0].s = 5};",
       "{update((compound R {{1, 2}, _}), {~elided((compound S {3, 4}), {~5, _}), _})}",
       "R[1]",
       UPDATES("2:33", "2:17") " / " UPDATES("2:52", "2:17") " / " OVERRIDES("2:57", "2:38")},
      // Over the list a union was left with after its update; and a union that changes its member,
      // which is no update any more, nor one in Clang.
      {EL "U x[1] = {[0] = (U){{1, 2}}, [0].i = 3, [0].s.b = 4, [0] = 5};",
       "{elided({.0={_, 4}}, {~.0={~5, _}})}",
       "U[1]",
       UPDATES("2:33", "2:17") " / " UPDATES("2:44", "2:17") " / " OVERRIDES(
           "2:44", "2:38") " / " OVERRIDES("2:60", "2:17")},
      {EL "U x[1] = {[0] = (U){.i = 1}, [0] = 5, [0].s.b = 6};",
       "{{.0={5, 6}}}",
       "U[1]",
       OVERRIDES("2:36", "2:17")},
      // The elements of a range apart once one of them changes.
      {EL "S x[3] = {[0 ... 2] = (S){1, 2}, [0 ... 1] = 3, [1].b = 4};",
       "{elided(*(compound S {1, 2}), {~*3, _}), elided(*(compound S {1, 2}), {~*3, 4}), "
       "*(compound S {1, 2})}",
       "S[3]",
       OVERRIDES("2:46", "2:23") " / " OVERRIDES("2:46", "2:23")},
      // A member that an item with elided braces initialized, overridden by another member's: in
      // Clang its list goes on as that of the first member.
      {EL "union { S s; S t; } x = {.t = (S){1, 2}, .t = 3, .s = 4};",
       "{.0={4, _}}",
       "union (unnamed union at test.c:2:1)",
       OVERRIDES("2:47", "2:31") " / " OVERRIDES("2:50", "2:47")},
      // A flexible array member, its list of the type it completes.
      {"struct F { int n; int d[]; } x = {1, {2, 3}};", "{1, {2, 3}}", "struct F", ""},
      // Items without braces after it: the elements they do not initialize stay, the length too.
      {"struct F { int n; char d[]; } x = {.d = \"abc\", .n = 1, 'x'};",
       "{1, elided(\"abc\"#4, {~'x'})}",
       "struct F",
       OVERRIDES("1:56", "1:41")},
      {"struct F { int n; char d[]; } x = {.d = \"abc\", .n = 1, \"xy\"};",
       "{1, \"xy\"#3}",
       "struct F",
       OVERRIDES("1:56", "1:41")},
      // Members of anonymous members, reached through them.
      {"struct A { int a; struct { int b; int c; }; } x = {.c = 2, 1};",
       "{_, {_, 2}}",
       "struct A",
       "warning 1:60 excess elements in struct initializer"},
      // A scalar in braces, and empty braces: the value zero.
      {"int x = {1};", "{1}", "int", ""},
      {"int x = {};", "{}", "int", ""},
      // A bit-field and the unnamed one skipped.
      {"struct B { int a : 3; int : 4; int c; } x = {1, 2};", "{1, _, 2}", "struct B", ""},
      // A compound literal: its own tree, its type completed.
      {"int *x = (int[]){1, [3] = 2};", "(compound int[4] {1, _, _, 2})", "int *", ""},
      // GNU: an array from a compound literal of its type.
      {"int x[] = (int[]){1, 2};", "(compound int[2] {1, 2})", "int[2]", ""},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i)
    checkTree(&rows[i]);
}

/// The types of the rows of atomic structures.
#define AS "struct S { int x, y; }; struct R { int n; _Atomic(struct S) m; }; "

/// The trees of atomic objects: an expression is a leaf, a list or an update of the type held is
/// under a node of the atomic type, changed in place or copied with it where a range shares it.
static void testAtomicTrees(void) {
  static const TreeRow rows[] = {
      {"_Atomic(int) x = 1;", "1", "_Atomic(int)", ""},
      {"_Atomic(int) x = {1};", "atomic({1})", "_Atomic(int)", ""},
      {"_Atomic(int) x = {};", "atomic({})", "_Atomic(int)", ""},
      {"_Atomic(_Complex double) x[2] = {{1.0}, 2.0};",
       "{atomic({1.0}), 2.0}",
       "_Atomic(_Complex double)[2]",
       "warning 1:34 braces around scalar initializer"},
      {"_Atomic(int) x[2] = {1, 2};", "{1, 2}", "_Atomic(int)[2]", ""},
      {AS "_Atomic(struct S) x = (struct S){1, 2};",
       "(compound struct S {1, 2})",
       "_Atomic(struct S)",
       ""},
      // A list, its braces written or elided.
      {AS "_Atomic(struct S) x = {.y = 1};", "atomic({_, 1})", "_Atomic(struct S)", ""},
      {AS "_Atomic(struct S) x[] = {1, 2, {3}, 4};",
       "{atomic({1, 2}), atomic({3, _}), atomic({4, _})}",
       "_Atomic(struct S)[3]",
       ""},
      {AS "_Atomic(union { int a; float f; }) x = {.f = 1.5f};",
       "atomic({.1=1.5f})",
       "_Atomic(union (unnamed union at test.c:1:75))",
       ""},
      // A list changed in place.
      {AS "_Atomic(struct S) x[2] = {[0] = {1, 2}, [0].y = 3};",
       "{atomic({1, 3})}",
       "_Atomic(struct S)[2]",
       OVERRIDES("1:115", "1:103")},
      {AS "_Atomic(struct S) x[2] = {[0].y = 1, [0].x = 2, 3};",
       "{atomic({2, 3})}",
       "_Atomic(struct S)[2]",
       OVERRIDES("1:115", "1:101")},
      // An update: the node of the expression is its base; further changes are made to it.
      {AS "_Atomic(struct S) x[2] = {[0] = (struct S){1, 2}, [0].y = 3};",
       "{atomic(update((compound struct S {1, 2}), {~_, 3}))}",
       "_Atomic(struct S)[2]",
       UPDATES("1:120", "1:99")},
      {AS "struct R x = {.m = (struct S){1, 2}, .m.y = 3, .m.x = 4};",
       "{_, atomic(update((compound struct S {1, 2}), {~4, 3}))}",
       "struct R",
       UPDATES("1:106", "1:86") " / " UPDATES("1:116", "1:86")},
      // An atomic member of what an update changes: its list keeps the rest of the member.
      {AS "struct { struct R r; } x = {.r = (struct R){1}, .r.m.y = 3};",
       "{update((compound struct R {1, _}), {~_, atomic({~_, 3})})}",
       "struct (unnamed struct at test.c:1:67)",
       UPDATES("1:117", "1:100")},
      // The elements of a range share the node; one changed after it has a copy, whose children
      // are those of the original.
      {AS "_Atomic(struct S) x[3] = {[0 ... 2] = {1, 2}};",
       "{*atomic({1, 2}), *atomic({1, 2}), *atomic({1, 2})}",
       "_Atomic(struct S)[3]",
       ""},
      {AS "_Atomic(struct S) x[3] = {[0 ... 2] = {1, 2}, [1].y = 3};",
       "{*atomic({*1, 2}), atomic({*1, 3}), *atomic({*1, 2})}",
       "_Atomic(struct S)[3]",
       OVERRIDES("1:121", "1:109")},
      {AS "_Atomic(struct S) x[2] = {[0 ... 1].y = 3};",
       "{atomic({_, *3}), atomic({_, *3})}",
       "_Atomic(struct S)[2]",
       ""},
      // The base of an update is still the node the others hold, evaluated once for all.
      {AS "_Atomic(struct S) x[3] = {[0 ... 2] = (struct S){1, 2}, [1].y = 3, [1].x = 4};",
       "{*(compound struct S {1, 2}), atomic(update(*(compound struct S {1, 2}), {~4, 3})), "
       "*(compound struct S {1, 2})}",
       "_Atomic(struct S)[3]",
       UPDATES("1:126", "1:105") " / " UPDATES("1:137", "1:105")},
      // Replaced whole.
      {AS "_Atomic(struct S) x[1] = {[0].y = 1, [0] = (struct S){1, 2}, [0] = {3}};",
       "{atomic({3, _})}",
       "_Atomic(struct S)[1]",
       OVERRIDES("1:110", "1:96") " / " OVERRIDES("1:134", "1:110")},
      // An atomic structure in another.
      {AS "_Atomic(struct R) x = {1, 2, 3};",
       "atomic({1, atomic({2, 3})})",
       "_Atomic(struct R)",
       ""},
      {AS "_Atomic(struct R) x[1] = {[0].m = {1, 2}, [0].m.y = 3};",
       "{atomic({_, atomic({1, 3})})}",
       "_Atomic(struct R)[1]",
       OVERRIDES("1:119", "1:105")},
      // A compound literal.
      {"int x = (_Atomic(int)){1};", "(compound _Atomic(int) atomic({1}))", "int", ""},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i)
    checkTree(&rows[i]);
}

/// \param e An expression.
/// \return the compound literal under its parentheses, implicit conversions, `&` and `sizeof`;
///   NULL if there is none.
static const Expr *findCompoundLiteral(const Expr *e) {
  for (;;) {
    e = Expr_ignoreParenImpCasts(e);
    if (e->kind == EXPR_UNARY)
      e = e->u.unary.operand;
    else if (e->kind == EXPR_SIZEOF && !e->u.trait.isType)
      e = e->u.trait.argExpr;
    else
      return e->kind == EXPR_COMPOUND_LITERAL ? e : NULL;
  }
}

/// \param f The fixture.
/// \param name An object initialized by an expression with a compound literal in it.
/// \return the object of the compound literal.
static const ConstCompoundLiteral *literalOf(ParserFixture *f, const char *name) {
  const Init *init = ParserFixture_lookup(f, name)->u.var.init;
  TEST_ASSERT(init && init->kind == INIT_EXPR, "initialized by an expression");
  const Expr *e = findCompoundLiteral(init->u.expr);
  TEST_ASSERT(e && e->u.compound.object->expr == e, "a compound literal, its object's identity");
  return e->u.compound.object;
}

/// Each compound literal is an object of its own, of static storage duration at file scope, which
/// belongs to the object whose initializer it is in (none in an unevaluated operand); its type
/// completed by its initializer.
static void testCompoundLiteralObjects(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "int *p = (int[]){1, 2}; int *q = &(int){2}, *r = &(int){2};\n"
      "unsigned long n = sizeof((int){1});");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  const ConstCompoundLiteral *p = literalOf(&f, "p"), *q = literalOf(&f, "q"),
                             *r = literalOf(&f, "r"), *n = literalOf(&f, "n");
  TEST_ASSERT(p->isStatic && q->isStatic && n->isStatic, "static storage duration");
  TEST_ASSERT(p->owner == ParserFixture_lookup(&f, "p"), "p's literal is p's");
  TEST_ASSERT(q->owner == ParserFixture_lookup(&f, "q"), "q's literal is q's");
  TEST_ASSERT(r->owner == ParserFixture_lookup(&f, "r"), "r's literal is r's");
  TEST_ASSERT(q != r && q->expr != r->expr, "an object per occurrence");
  TEST_ASSERT(!n->owner, "none in sizeof");
  ParserFixture_expectTypeSpelled(p->type, "int[2]");
  ParserFixture_done(&f);
}

/// A leaf of a whole aggregate that reads an object keeps where that object is (Init::source), for
/// the reads of its subobjects; one that reads none does not; a compound literal knows its first
/// update.
static void testSourceObjects(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "struct S { int a, b; }; struct R { struct S s; int c; };\n"
      "const struct S cs = {1, 2};\n"
      "const struct R r1 = {cs, 3}, r2 = {(struct S){4, 5}, 6}, r3 = {{7, 8}, 9};\n"
      "struct R *p = &(struct R){.s = cs, .s.b = 7}, *q = &(struct R){cs};");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f,
      "warning 4:38 initializer partially overrides prior initialization of this subobject / "
      "note 4:32 previous initialization is here");
  const Init *s1 = Init_slot(ParserFixture_lookup(&f, "r1")->u.var.init, 0);
  TEST_ASSERT(
      s1->kind == INIT_EXPR && s1->source && s1->source->baseKind == CONST_BASE_DECL &&
          s1->source->base.decl == ParserFixture_lookup(&f, "cs") && !s1->source->path,
      "r1.s copies cs");
  const Init *s2 = Init_slot(ParserFixture_lookup(&f, "r2")->u.var.init, 0);
  TEST_ASSERT(
      s2->kind == INIT_EXPR && s2->source && s2->source->baseKind == CONST_BASE_COMPOUND_LITERAL,
      "r2.s copies its compound literal");
  const Init *c1 = Init_slot(ParserFixture_lookup(&f, "r1")->u.var.init, 1);
  TEST_ASSERT(c1->kind == INIT_EXPR && !c1->source, "r1.c copies nothing");
  TEST_ASSERT(
      ParserFixture_lookup(&f, "r1")->u.var.constStatus == VAR_CONST_VALUE &&
          ParserFixture_lookup(&f, "r3")->u.var.constStatus == VAR_CONST_VALUE,
      "r1 and r3 are constants");
  const ConstCompoundLiteral *p = literalOf(&f, "p"), *q = literalOf(&f, "q");
  TEST_ASSERT(p->updateLoc && p->updateLoc[0] == 'c' && p->updateLoc[1] == 's', "p's update at cs");
  TEST_ASSERT(!q->updateLoc, "q has no update");
  ParserFixture_done(&f);

  // An update by elided braces is none in Clang: the object is a constant, the leaves of the base
  // evaluated too.
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "struct S { int a, b; }; struct R { struct S s; int c; };\n"
      "const struct S cs = {1, 2};\n"
      "const struct R r = {.s = cs, .s.b = 7, .s = 8};\n"
      "struct R *p = &(struct R){.s = cs, .s = 7};\n"
      "_Static_assert(r.s.a == 8 && r.s.b == 7, \"\");");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f, UPDATES("3:32", "3:26") " / " OVERRIDES("3:45", "3:26") " / " OVERRIDES("4:41", "4:32"));
  TEST_ASSERT(
      ParserFixture_lookup(&f, "r")->u.var.constStatus == VAR_CONST_VALUE, "r is a constant");
  const Init *update = Init_slot(ParserFixture_lookup(&f, "r")->u.var.init, 0);
  TEST_ASSERT(
      update->kind == INIT_UPDATE && update->u.update.elided &&
          update->u.update.base->kind == INIT_UPDATE &&
          update->u.update.base->u.update.base->source,
      "cs is what r.s starts from");
  TEST_ASSERT(!literalOf(&f, "p")->updateLoc, "p's literal has no update");
  ParserFixture_done(&f);

  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "struct S { int a, b; }; struct R { struct S s; int c; };\n"
      "const struct S cs = {1, 2};\n"
      "const struct R r = {.s = cs, .s.b = 7};");
  ParserFixture_parse(&f);
  TEST_ASSERT(
      ParserFixture_lookup(&f, "r")->u.var.constStatus == VAR_CONST_NOT_CONSTANT,
      "an update makes r's initializer not a constant");
  ParserFixture_done(&f);
}

/// A large initializer: 10000 elements, then 10000 designators in the reverse order; and a
/// chain of 199 designators into nested structures, 50 times, each overriding the last; and many
/// items that update one array or structure.
static void testLarge(void) {
  enum { N = 10000 };
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "int x[] = {");
  for (int i = 0; i < N; ++i)
    StringBuffer_appendSprintf(&src, "%s[%d] = %d", i ? ", " : "", N - 1 - i, i);
  StringBuffer_append(&src, "};");
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  ParserFixture_expectType(&f, "x", "int[10000]");
  const Init *init = ParserFixture_lookup(&f, "x")->u.var.init;
  TEST_ASSERT(
      init->kind == INIT_LIST && !init->sparse && Init_entryCount(init) == N, "a slot per element");
  bool inOrder = true;
  for (uint64_t i = 0; i < N; ++i) {
    const Init *slot = Init_slot(init, i);
    inOrder = inOrder && slot && slot->kind == INIT_EXPR &&
        Int128_ucmp(Expr_intValue(slot->u.expr), Int128_fromU64(N - 1 - i)) == 0;
  }
  TEST_ASSERT(inOrder, "the elements in layout order");
  ParserFixture_done(&f);

  enum { DEPTH = 200, CHAINS = 50 };
  StringBuffer_clear(&src);
  StringBuffer_append(&src, "struct S0 { int a; };\n");
  for (int i = 1; i < DEPTH; ++i)
    StringBuffer_appendSprintf(&src, "struct S%d { struct S%d a; int b; };\n", i, i - 1);
  StringBuffer_appendSprintf(&src, "struct S%d x = {", DEPTH - 1);
  for (int k = 0; k < CHAINS; ++k) {
    StringBuffer_append(&src, k ? ",\n" : "");
    for (int i = 0; i < DEPTH - 1; ++i)
      StringBuffer_append(&src, ".a");
    StringBuffer_appendSprintf(&src, " = %d", k);
  }
  StringBuffer_append(&src, "};");
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  ParserFixture_parse(&f);
  init = ParserFixture_lookup(&f, "x")->u.var.init;
  for (int i = 0; i < DEPTH && init; ++i)
    init = init->kind == INIT_LIST ? Init_slot(init, 0) : NULL;
  TEST_ASSERT(
      init && init->kind == INIT_EXPR &&
          Int128_ucmp(Expr_intValue(init->u.expr), Int128_fromU64(CHAINS - 1)) == 0,
      "the last chain wins");
  ParserFixture_done(&f);

  // Elided braces over an expression: 10000 items over one array, and 1000 updates of one
  // structure, by designators and by elided braces in turn. The updates do not pile up.
  StringBuffer_clear(&src);
  StringBuffer_append(
      &src, "struct A { int m[10000]; } a; int x = sizeof((struct { struct A s; })");
  StringBuffer_append(&src, "{.s = a, .s = 0");
  for (int i = 1; i < N; ++i)
    StringBuffer_appendSprintf(&src, ", %d", i);
  StringBuffer_append(&src, "});\nstruct S { int a, b; }; struct { struct S s; } y = {.s = {}");
  StringBuffer_append(&src, ", .s = (struct S){1, 2}");
  enum { UPDATES_OF_ONE = 1000 };
  for (int i = 0; i < UPDATES_OF_ONE; ++i)
    StringBuffer_appendSprintf(&src, i % 2 ? ", .s = %d" : ", .s.b = %d", i);
  StringBuffer_append(&src, "};");
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  uint64_t before = f.sema.initItemsChecked;
  ParserFixture_parse(&f);
  uint64_t checked = f.sema.initItemsChecked - before;
  printf("  %llu items checked\n", (unsigned long long)checked);
  TEST_ASSERT(checked <= 2 * (N + UPDATES_OF_ONE) + 10, "each item is checked once a level");
  init = Init_slot(ParserFixture_lookup(&f, "y")->u.var.init, 0);
  TEST_ASSERT(
      init->kind == INIT_UPDATE && init->u.update.elided &&
          init->u.update.base->kind == INIT_UPDATE &&
          init->u.update.base->u.update.base->kind == INIT_EXPR,
      "two updates over the expression");
  StringBuffer text;
  StringBuffer_init(&text);
  ParserFixture_describeInit(init, &text);
  TEST_ASSERT(
      strcmp(text.data, "elided(update((compound struct S {1, 2}), {~_, 0}), {~999, 998})") == 0,
      "the last values");
  StringBuffer_done(&text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// Designators far apart: a sparse list, its entries written out of order found through its hash
/// table, then sorted for the walks; and the indexes an array of 2^64 elements would need.
static void testSparse(void) {
  enum { N = 100000 };
  StringBuffer src;
  StringBuffer_init(&src);
  // Out of order: the even indexes up from the bottom between the odd ones down from the top,
  // each set twice (the second time with its final value).
  StringBuffer_append(&src, "long long x[] = {");
  for (int pass = 0; pass < 2; ++pass) {
    for (int i = 0; i < N; ++i) {
      int k = i % 2 ? N - i : i;
      StringBuffer_appendSprintf(
          &src, "%s[%dLL << 32] = %d", pass || i ? ", " : "", k, pass ? k : -1);
    }
  }
  StringBuffer_append(&src, "};");
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  ParserFixture_parse(&f);
  ParserFixture_expectType(&f, "x", "long long[429492434632705]");
  const Init *init = ParserFixture_lookup(&f, "x")->u.var.init;
  TEST_ASSERT(init && init->kind == INIT_LIST && init->sparse, "a sparse list");
  TEST_ASSERT(Init_entryCount(init) == N, "an entry per element");
  bool inOrder = true;
  for (uint64_t k = 0; k < N; ++k) {
    uint64_t index, last;
    const Init *slot = Init_entry(init, k, &index, &last);
    inOrder = inOrder && index == k << 32 && last == index && slot && slot->kind == INIT_EXPR &&
        Int128_ucmp(Expr_intValue(Expr_ignoreParenImpCasts(slot->u.expr)), Int128_fromU64(k)) == 0;
  }
  TEST_ASSERT(inOrder, "the entries in order, the last values kept");
  TEST_ASSERT(!Init_slot(init, 1) && Init_slot(init, (uint64_t)(N - 1) << 32), "slots looked up");
  ParserFixture_done(&f);
  StringBuffer_done(&src);

  // The last index an index can designate makes 2^64 elements: subc's error (Clang 18 does not
  // end).
  static const struct {
    const char *src, *diags;
  } rows[] = {
      {"char x[] = {[0xffffffffffffffff] = 1};",
       "error 1:12 array is too large (18446744073709551616 elements)"},
      {"char x[] = {[0xfffffffffffffffe] = 1, 2};",
       "error 1:12 array is too large (18446744073709551616 elements)"},
      {"char x[] = {[0xfffffffffffffffe ... 0xffffffffffffffff] = 1};",
       "error 1:12 array is too large (18446744073709551616 elements)"},
      {"char x[] = {[0xfffffffffffffffe] = 1};", ""},
      {"char x[0x1000000000000000] = {[0x0fffffffffffffff] = 1, 2};",
       "warning 1:57 excess elements in array initializer"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    printf("  row: %s\n", rows[i].src);
    ParserFixture_init(&f, "x86_64-linux-gnu", rows[i].src);
    ParserFixture_parse(&f);
    ParserFixture_expectDiags(&f, rows[i].diags);
    ParserFixture_done(&f);
  }
}

/// Counts the diagnostics delivered, notes included.
static void countDiagnostic(const DiagnosticInfo *info, void *context) {
  (void)info;
  ++*(uint64_t *)context;
}

/// \param src A translation unit.
/// \return the number of diagnostics its parse delivers, notes included.
static uint64_t countDiagnostics(const char *src) {
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src);
  uint64_t count = 0;
  SourceMgr_setDiagnosticHandler(&f.pp.tsm.sm, countDiagnostic, &count);
  ParserFixture_parse(&f);
  ParserFixture_done(&f);
  return count;
}

/// The diagnostics Clang repeats for each element of a range, or of a run in the walks: one
/// element's reported again for the others of its stretch or run, SEMA_REPEAT_MAX times at most
/// (Clang does not end); for a range of 2^20 elements, as many as Clang's (measured).
static void testRangeRepeats(void) {
  static const struct {
    const char *src;
    uint64_t count;
  } rows[] = {
      // The first element, the second, then the rest of the stretch.
      {"int x[] = {[0 ... 0xffffffffff] = {1}};", SEMA_REPEAT_MAX + 2},
      {"int x[] = {[0 ... 0xfffff] = {1}};", 1u << 20},
      // A warning and its note for each element.
      {"int x[] = {[0 ... 0xffffffffff] = 1, [0 ... 0xffffffffff] = 2};",
       2 * (SEMA_REPEAT_MAX + 2)},
      {"int x[] = {[0 ... 0xfffff] = 1, [0 ... 0xfffff] = 2};", 2u << 20},
      // The walks: the runs [0], [1] and [2 ... N] of the tree, the node of the last walked
      // once and its diagnostics repeated.
      {"char x[] = {[0 ... 0xffffffffff] = 1000};", SEMA_REPEAT_MAX + 3},
      {"char x[] = {[0 ... 0xfffff] = 1000};", 1u << 20},
      {"int x[] = {[0 ... 0xffffffffff] = 0x7fffffff + 1};", SEMA_REPEAT_MAX + 3},
      {"int x[] = {[0 ... 0xfffff] = 0x7fffffff + 1};", 1u << 20},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    printf("  row: %s\n", rows[i].src);
    uint64_t count = countDiagnostics(rows[i].src);
    if (count != rows[i].count)
      printf(
          "  %llu diagnostics, expected %llu\n",
          (unsigned long long)count,
          (unsigned long long)rows[i].count);
    TEST_ASSERT(count == rows[i].count, "the diagnostics of each element");
  }
}

/// The elements of a range that held one node before it come out as one node, whichever stretch
/// they are in: the elements 1 to 4 and 6 to 999, which held the list of the first range, hold
/// one node after the second; 0, checked alone, and 5, which held another, their own. Each
/// element's warning that `.y = 3` overrides, as in Clang.
static void testRangeMemo(void) {
  static const char src[] =
      "struct P { int x, y; } x[1000] = {[0 ... 999] = {1, 2}, [5].y = 7, [0 ... 999].y = 3};";
  TEST_ASSERT(countDiagnostics(src) == 2002, "a warning and a note for each override");
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src);
  SourceMgr_setIgnoreAllWarnings(&f.pp.tsm.sm, true);
  ParserFixture_parse(&f);
  const Init *init = ParserFixture_lookup(&f, "x")->u.var.init;
  const Init *e1 = Init_slot(init, 1);
  TEST_ASSERT(
      e1 && Init_slot(init, 4) == e1 && Init_slot(init, 6) == e1 && Init_slot(init, 999) == e1,
      "one node for the elements that held the same one");
  TEST_ASSERT(
      Init_slot(init, 0) != e1 && Init_slot(init, 5) != e1 &&
          Init_slot(init, 0) != Init_slot(init, 5),
      "their own for the others");
  ParserFixture_done(&f);

  // The braced list of a range over 100 elements that held 100 different nodes: checked twice,
  // its diagnostics reported again for the others, not checked for each.
  enum { N = 100 };
  StringBuffer list;
  StringBuffer_init(&list);
  StringBuffer_appendSprintf(&list, "int x[%d][%d] = {", 2 * N, N);
  for (int i = 0; i < N; ++i)
    StringBuffer_appendSprintf(&list, "[%d][0] = 1, ", 2 * i);
  StringBuffer_appendSprintf(&list, "[0 ... %d] = {", 2 * N - 1);
  for (int i = 0; i < N; ++i)
    StringBuffer_appendSprintf(&list, "%s%d", i ? ", " : "", i);
  StringBuffer_append(&list, "}};");
  ParserFixture_init(&f, "x86_64-linux-gnu", list.data);
  ParserFixture_parse(&f);
  printf(
      "  %zu items checked for a list of %d over %d elements\n", f.sema.initItemsChecked, N, 2 * N);
  TEST_ASSERT(f.sema.initItemsChecked < 6 * N, "the list checked twice");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.pp.tsm) == 2 * N, "each override and its note");
  ParserFixture_done(&f);
  StringBuffer_done(&list);
}

/// Ranges in ranges, 60 deep (2^60 elements): their elements cost each range a few checks, not
/// twice those of the range inside it, and the walks of the tree each node once, not each place
/// that holds it: ranges as designators of one item, as items of nested lists, then overridden
/// (the side effects of what is overridden looked for), and in a compound literal (its updates
/// looked for); the conversion of the value once.
static void testNestedRanges(void) {
  enum { DEPTH = 60 };
  StringBuffer src, type;
  StringBuffer_init(&src);
  StringBuffer_init(&type);
  StringBuffer_append(&type, "const char");
  StringBuffer_append(&type, "[2]");
  for (int i = 1; i < DEPTH; ++i)
    StringBuffer_append(&type, "[2]");
  for (int form = 0; form < 4; ++form) {
    StringBuffer_clear(&src);
    if (form == 3)
      StringBuffer_appendSprintf(&src, "const char *x = (const char *)(%s){", type.data);
    else
      StringBuffer_appendSprintf(&src, "const char x%s = {", type.data + strlen("const char"));
    for (int i = 0; i < DEPTH; ++i)
      StringBuffer_append(&src, form == 1 && i ? " = {[0 ... 1]" : "[0 ... 1]");
    StringBuffer_append(&src, " = (void *)0");
    for (int i = 1; i < DEPTH; ++i)
      StringBuffer_append(&src, form == 1 ? "}" : "");
    StringBuffer_append(&src, form == 2 ? ", [0] = {}};" : "};");
    printf("  form %d\n", form);
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
    ParserFixture_parse(&f);
    TestSourceMgr *tsm = &f.pp.tsm;
    TEST_ASSERT(
        TestSourceMgr_hasErrorContaining(tsm, "incompatible pointer to integer conversion"),
        "the conversion");
    TEST_ASSERT(
        TestSourceMgr_getDiagnosticCount(tsm) == (form == 2 ? 3u : 1u),
        "once, and the override of x[0]");
    if (form != 3) {
      const Init *init = ParserFixture_lookup(&f, "x")->u.var.init;
      for (int i = 0; i < DEPTH && init; ++i)
        init = init->kind == INIT_LIST ? Init_slot(init, 1) : NULL;
      TEST_ASSERT(init && init->kind == INIT_EXPR, "the last element set");
    }
    ParserFixture_done(&f);
  }
  StringBuffer_done(&type);
  StringBuffer_done(&src);
}

/// Types nested deeper than the check of an initializer goes: its own error, once.
static void testDepthLimit(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "typedef int T0[1];\n");
  for (int i = 1; i < 300; ++i)
    StringBuffer_appendSprintf(&src, "typedef T%d T%d[1];\n", i - 1, i);
  StringBuffer_append(&src, "T299 x = {1}; T200 y = {1};");
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "error 301:11 initializer is nested too deeply");
  const Init *x = ParserFixture_lookup(&f, "x")->u.var.init;
  TEST_ASSERT(x && x->kind == INIT_EXPR && x->u.expr->kind == EXPR_RECOVERY, "x has the error");
  const Init *y = ParserFixture_lookup(&f, "y")->u.var.init;
  TEST_ASSERT(y && y->kind == INIT_LIST, "y is initialized");
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

// ---------------------------------------------------------------------------------------------
// The stack per level

/// Store the address of a local variable of this function, as a number: where the stack is.
///
/// \param position Receives the address.
static COMPILER_NEVER_INLINE void stackPosition(uintptr_t *position) {
  volatile char here = 0;
  *position = (uintptr_t)&here;
}

/// What deepestHandler() records.
typedef struct DeepProbe {
  /// Whether the first error was reported.
  bool reported;
  /// The stack position of the handler when it was.
  uintptr_t position;
} DeepProbe;

/// A diagnostic handler that records where the stack is at the first error: at the deepest level
/// of the check's recursion, for the sources below.
///
/// \param info The diagnostic.
/// \param context The DeepProbe.
static void deepestHandler(const DiagnosticInfo *info, void *context) {
  DeepProbe *probe = context;
  if (!probe->reported && (info->kind == DIAG_KIND_ERROR || info->kind == DIAG_KIND_FATAL)) {
    probe->reported = true;
    stackPosition(&probe->position);
  }
}

/// The most stack, in bytes, that one subobject of the check's recursion may use in an
/// optimized build, as one level of the parser's (see ParserFixture_checkStackPerLevel()):
/// SEMA_INIT_MAX_DEPTH levels must fit a small thread stack.
#define MAX_INIT_STACK_PER_LEVEL 1400u

/// Measure the stack per level of an initializer whose first error is at its deepest level.
///
/// \param what What is measured.
/// \param decls The declarations before it.
/// \param init The declaration with the initializer.
/// \param levels The number of levels.
static void checkStack(const char *what, const char *decls, const char *init, unsigned levels) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_appendSprintf(&src, "%s\n%s", decls, init);
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  // Parse the declarations, then measure the initializer alone.
  DeepProbe probe = {false, 0};
  SourceMgr_setDiagnosticHandler(&f.pp.tsm.sm, deepestHandler, &probe);
  uintptr_t top;
  stackPosition(&top);
  ParserFixture_parse(&f);
  TEST_ASSERT(probe.reported, "the error was reported");
  size_t used = (size_t)(top > probe.position ? top - probe.position : probe.position - top);
  printf(
      "  %s: %zu bytes per level (%zu bytes for %u levels)\n", what, used / levels, used, levels);
#if defined(__OPTIMIZE__) && !defined(__SANITIZE_ADDRESS__)
  TEST_ASSERT(used / levels <= MAX_INIT_STACK_PER_LEVEL, "a level fits its budget");
#endif
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// The stack of each kind of level: nested braces (parsed, then checked), elided braces,
/// designators, each over 250 levels of array types, ranges over 60; the error at the innermost
/// element.
static void testStackPerLevel(void) {
  enum { LEVELS = 250 };
  StringBuffer decls, init;
  StringBuffer_init(&decls);
  StringBuffer_init(&init);
  StringBuffer_append(&decls, "typedef int *T0[1];\n");
  for (int i = 1; i < LEVELS; ++i)
    StringBuffer_appendSprintf(&decls, "typedef T%d T%d[1];\n", i - 1, i);
  StringBuffer_appendSprintf(&init, "T%d x = ", LEVELS - 1);
  for (int i = 0; i < LEVELS; ++i)
    StringBuffer_append(&init, "{");
  StringBuffer_append(&init, "1.5");
  for (int i = 0; i < LEVELS; ++i)
    StringBuffer_append(&init, "}");
  StringBuffer_append(&init, ";");
  checkStack("nested braces", decls.data, init.data, LEVELS);
  StringBuffer_clear(&init);
  StringBuffer_appendSprintf(&init, "T%d x = {1.5};", LEVELS - 1);
  checkStack("elided braces", decls.data, init.data, LEVELS);
  StringBuffer_clear(&init);
  StringBuffer_appendSprintf(&init, "T%d x = {", LEVELS - 1);
  for (int i = 0; i < LEVELS; ++i)
    StringBuffer_append(&init, "[0]");
  StringBuffer_append(&init, " = 1.5};");
  checkStack("designators", decls.data, init.data, LEVELS);
  // The same through structures.
  StringBuffer_clear(&decls);
  StringBuffer_append(&decls, "struct S0 { int *a; };\n");
  for (int i = 1; i < LEVELS; ++i)
    StringBuffer_appendSprintf(&decls, "struct S%d { int b; struct S%d a; };\n", i, i - 1);
  StringBuffer_clear(&init);
  StringBuffer_appendSprintf(&init, "struct S%d x = ", LEVELS - 1);
  for (int i = 0; i < LEVELS - 1; ++i)
    StringBuffer_append(&init, "{0, ");
  StringBuffer_append(&init, "{1.5}");
  for (int i = 0; i < LEVELS - 1; ++i)
    StringBuffer_append(&init, "}");
  StringBuffer_append(&init, ";");
  checkStack("nested braces through structures", decls.data, init.data, LEVELS);
  StringBuffer_clear(&init);
  StringBuffer_appendSprintf(&init, "struct S%d x = {", LEVELS - 1);
  for (int i = 0; i < LEVELS - 1; ++i)
    StringBuffer_append(&init, "0, ");
  StringBuffer_append(&init, "1.5};");
  checkStack("elided braces through structures", decls.data, init.data, LEVELS);
  StringBuffer_clear(&init);
  StringBuffer_appendSprintf(&init, "struct S%d x = {", LEVELS - 1);
  for (int i = 0; i < LEVELS; ++i)
    StringBuffer_append(&init, ".a");
  StringBuffer_append(&init, " = 1.5};");
  checkStack("designators through structures", decls.data, init.data, LEVELS);
  // Ranges in ranges, as deep as an array of 2^60 characters goes: designators of one item, and
  // items of nested lists.
  enum { RANGES = 60 };
  StringBuffer_clear(&decls);
  StringBuffer_append(&decls, "typedef char R0[2];\n");
  for (int i = 1; i < RANGES; ++i)
    StringBuffer_appendSprintf(&decls, "typedef R%d R%d[2];\n", i - 1, i);
  StringBuffer_clear(&init);
  StringBuffer_appendSprintf(&init, "R%d x = {", RANGES - 1);
  for (int i = 0; i < RANGES; ++i)
    StringBuffer_append(&init, "[0 ... 1]");
  StringBuffer_append(&init, " = (void *)0};");
  checkStack("ranges", decls.data, init.data, RANGES);
  StringBuffer_clear(&init);
  StringBuffer_appendSprintf(&init, "R%d x = ", RANGES - 1);
  for (int i = 0; i < RANGES; ++i)
    StringBuffer_append(&init, "{[0 ... 1] = ");
  StringBuffer_append(&init, "(void *)0");
  for (int i = 0; i < RANGES; ++i)
    StringBuffer_append(&init, "}");
  StringBuffer_append(&init, ";");
  // Two levels of SEMA_INIT_MAX_DEPTH each: the braces and the designator.
  checkStack("ranges in nested braces", decls.data, init.data, 2 * RANGES);
  // The parse of nested braces, to the bracket limit.
  StringBuffer_clear(&init);
  StringBuffer_append(&init, "int x = ");
  for (int i = 0; i < 300; ++i)
    StringBuffer_append(&init, "{");
  ParserFixture_checkStackPerLevel("braces of an initializer", init.data, true, 256);
  // Compound literals in compound literals, to the bracket limit.
  StringBuffer_clear(&init);
  StringBuffer_append(&init, "int x = ");
  for (int i = 0; i < 300; ++i)
    StringBuffer_append(&init, "(int){");
  ParserFixture_checkStackPerLevel("compound literals", init.data, true, 256);
  StringBuffer_done(&decls);
  StringBuffer_done(&init);
}

int test_sema_init_main(void) {
  testTrees();
  testAtomicTrees();
  testCompoundLiteralObjects();
  testSourceObjects();
  testLarge();
  testSparse();
  testRangeRepeats();
  testRangeMemo();
  testNestedRanges();
  testDepthLimit();
  testStackPerLevel();
  return 0;
}
