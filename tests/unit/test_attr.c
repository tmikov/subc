/// \file test_attr.c
/// Unit tests for GNU attributes: the table of the names Clang 18 knows, the parse of attribute
/// lists, what the attributes give declarations (asm labels, `aligned`, `noreturn`,
/// `deprecated`, `gnu_inline`, `overloadable`), an overload set of an enumeration and its
/// compatible type, and the attributes of a structure, union or enumeration.
///
/// The expected values are Clang 18's (`clang -std=c11 -fsyntax-only`), GCC 13's for the
/// alignment of a record on the Linux targets.

#include "ParserFixture.h"
#include "ParserInternal.h"
#include "SemaAttr.h"
#include "SemaFixture.h"
#include "test_common.h"

#include <string.h>

// ---------------------------------------------------------------------------------------------
// The table

/// \param target The name of a target.
/// \return the target.
static const Target *targetNamed(const char *target) {
  const Target *t = Target_find(StringRef_fromCString(target));
  TEST_ASSERT(t != NULL, "a known target");
  return t;
}

/// The table is sorted, which its binary search needs, and names are normalized as Clang
/// normalizes them; an attribute of one architecture is unknown on the other.
static void testTable(void) {
  for (size_t i = 1; i < Attr_tableSize(); ++i) {
    TEST_ASSERT(
        strcmp(Attr_tableEntry(i - 1)->name, Attr_tableEntry(i)->name) < 0,
        "the table is sorted by name");
  }
  const Target *x86 = targetNamed("x86_64-linux-gnu");
  const Target *a64 = targetNamed("aarch64-linux-gnu");
  const AttrInfo *packed = Attr_lookup(StringRef_fromCString("__packed__"), x86);
  TEST_ASSERT(packed && packed->kind == ATTR_PACKED, "__packed__ is packed");
  TEST_ASSERT(packed->action == ATTR_ACT && (packed->flags & ATTR_FLAG_GCC), "GCC knows packed");
  const AttrInfo *ovl = Attr_lookup(StringRef_fromCString("overloadable"), x86);
  TEST_ASSERT(ovl && !(ovl->flags & ATTR_FLAG_GCC), "GCC does not know overloadable");
  TEST_ASSERT(
      Attr_lookup(StringRef_fromCString("__const__"), x86) ==
          Attr_lookup(StringRef_fromCString("const"), x86),
      "__const__ is const");
  const AttrInfo *gnuConst = Attr_lookup(StringRef_fromCString("__const"), x86);
  TEST_ASSERT(gnuConst && strcmp(gnuConst->name, "__const") == 0, "__const is a name of its own");
  TEST_ASSERT(!Attr_lookup(StringRef_fromCString("____"), x86), "____ is the empty name");
  TEST_ASSERT(!Attr_lookup(StringRef_fromCString("foo"), x86), "foo is unknown");
  TEST_ASSERT(!Attr_lookup(StringRef_fromCString("gcc_struct"), x86), "Clang does not know it");
  TEST_ASSERT(Attr_lookup(StringRef_fromCString("interrupt"), x86), "interrupt on x86-64");
  TEST_ASSERT(!Attr_lookup(StringRef_fromCString("interrupt"), a64), "not on AArch64");
  TEST_ASSERT(
      Attr_lookup(StringRef_fromCString("__clang_arm_builtin_alias"), a64) &&
          !Attr_lookup(StringRef_fromCString("__clang_arm_builtin_alias"), x86),
      "an AArch64 attribute");
  TEST_ASSERT(!Attr_lookup(StringRef_fromCString("mips16"), x86), "no MIPS attribute");
  TEST_ASSERT(
      Attr_lookup(StringRef_fromCString("vector_size"), x86)->action == ATTR_REJECT,
      "vector_size changes the type");
  TEST_ASSERT(
      Attr_lookup(StringRef_fromCString("device"), x86)->action == ATTR_IGNORE, "device is CUDA's");
  const AttrInfo *format = Attr_lookup(StringRef_fromCString("__format__"), x86);
  TEST_ASSERT(format && format->action == ATTR_DROP && format->kind == ATTR_OTHER, "format");
  TEST_ASSERT(
      format->minArgs == 3 && format->maxArgs == 3 && (format->flags & ATTR_FLAG_IDENT) &&
          Attr_subjects(format)->on == ATTR_ON_PROTOTYPED && !Attr_subjects(format)->isError,
      "what format takes and is on");
  const AttrInfo *cold = Attr_lookup(StringRef_fromCString("cold"), x86);
  TEST_ASSERT(strcmp(Attr_subjects(cold)->text, "functions") == 0, "cold is for functions");
  TEST_ASSERT(!Attr_subjects(packed)->text && !Attr_isStatementOnly(packed), "packed is not");
  TEST_ASSERT(
      Attr_isStatementOnly(Attr_lookup(StringRef_fromCString("fallthrough"), x86)) &&
          !Attr_isStatementOnly(Attr_lookup(StringRef_fromCString("noinline"), x86)),
      "fallthrough is for statements, noinline for functions too");
  const AttrInfo *deprecated = Attr_lookup(StringRef_fromCString("deprecated"), x86);
  TEST_ASSERT(deprecated->stringArgs == 3 && deprecated->maxArgs == 2, "two string literals");
  TEST_ASSERT(
      (Attr_lookup(StringRef_fromCString("may_alias"), x86)->flags & ATTR_FLAG_TYPE) &&
          !(packed->flags & ATTR_FLAG_TYPE),
      "Clang takes may_alias as a type attribute, not packed");
}

// ---------------------------------------------------------------------------------------------
// Parsing

/// The attribute lists of one parse: their kinds, their arguments, and the token after them.
static void testParse(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "__attribute__((packed, , aligned(8))) __attribute((__mode__(QI), foo(a, 2), "
      "deprecated(\"m\" \"n\", \"r\"), format(printf, 1, 2), aligned)) int\n");
  AttrList list;
  AttrList_init(&list);
  Parser_parseAttributes(&f.parser, &list, 3);
  ParserFixture_expectDiags(&f, "");
  const AttrKind kinds[] = {
      ATTR_PACKED,
      ATTR_ALIGNED,
      ATTR_MODE,
      ATTR_UNKNOWN,
      ATTR_DEPRECATED,
      ATTR_OTHER,
      ATTR_ALIGNED};
  const unsigned args[] = {0, 1, 1, 2, 2, 3, 0};
  size_t n = 0;
  for (const Attr *a = list.first; a; a = a->next, ++n) {
    TEST_ASSERT(n < 7 && a->kind == kinds[n] && a->argCount == args[n], "kind and arguments");
    TEST_ASSERT(a->batch == 3, "the number of the list");
  }
  TEST_ASSERT(n == 7, "seven attributes");
  const Attr *mode = list.first->next->next;
  TEST_ASSERT(strcmp(Attr_firstArg(mode)->ident->name->str.data, "QI") == 0, "the mode");
  const Attr *dep = mode->next->next;
  TEST_ASSERT(StringRef_equals(dep->args[0].string, StringRef_fromCString("mn")), "joined message");
  TEST_ASSERT(Attr_firstArg(list.first->next)->expr != NULL, "the operand of aligned");
  const AttrArg *none = Attr_firstArg(list.last);
  TEST_ASSERT(
      !none->ident && !none->string.data && !none->expr && !none->range.start,
      "an empty one for the first argument of `aligned` alone");
  TEST_ASSERT(Parser_keyword(&f.parser) == KW_int, "the attributes end before int");
  ParserFixture_done(&f);

  // An error in the arguments drops the attribute; the list goes on.
  ParserFixture_init(
      &f, "x86_64-linux-gnu", "__attribute__((unused, aligned(1 +), deprecated(1), cold)) ;\n");
  AttrList_init(&list);
  Parser_parseAttributes(&f.parser, &list, 0);
  ParserFixture_expectDiags(
      &f,
      "error 1:35 expected expression / "
      "error 1:49 expected string literal as argument of 'deprecated' attribute");
  TEST_ASSERT(
      list.first && list.first->kind == ATTR_UNUSED && list.first->next &&
          list.first->next->kind == ATTR_OTHER && !list.first->next->next,
      "unused and cold are kept");
  TEST_ASSERT(Parser_kind(&f.parser) == TOK_SEMI, "the list is consumed");
  ParserFixture_done(&f);
}

/// Append the arguments of an attribute, `ident:x`, `string:"x"`, or an expression as
/// ParserFixture_describeExpr() writes it, with the text of the source each is.
///
/// \param a The attribute.
/// \param out Receives the text.
static void describeArgs(const Attr *a, StringBuffer *out) {
  for (unsigned i = 0; i < a->argCount; ++i) {
    const AttrArg *arg = &a->args[i];
    StringBuffer_append(out, i ? ", " : "");
    TEST_ASSERT(
        (arg->ident != NULL) + (arg->string.data != NULL) + (arg->expr != NULL) == 1,
        "an argument is one thing");
    if (arg->ident)
      StringBuffer_appendSprintf(out, "ident:%s", arg->ident->name->str.data);
    else if (arg->string.data)
      StringBuffer_appendSprintf(out, "string:\"%s\"", arg->string.data);
    else
      ParserFixture_describeExpr(arg->expr, false, out);
    StringBuffer_append(out, " @");
    StringBuffer_appendSequence(out, arg->range.start, arg->range.end);
  }
}

/// Every argument of an attribute is kept, whatever it is, also around attributes in one of them,
/// and those of an attribute given up are not among those of the one around it.
static void testArguments(void) {
  static const struct {
    const char *src;
    const char *args;
    const char *diags;
  } kRows[] = {
      {"__attribute__((nonnull(1, 1 + 2)))", "1 @1, (+ 1 2) @1 + 2", ""},
      {"__attribute__((sentinel(0, 1)))", "0 @0, 1 @1", ""},
      {"__attribute__((format(printf, 2, 3)))", "ident:printf @printf, 2 @2, 3 @3", ""},
      {"__attribute__((deprecated(\"old\", (\"n\" \"ew\"))))",
       "string:\"old\" @\"old\", string:\"new\" @(\"n\" \"ew\")",
       ""},
      {"__attribute__((annotate(\"a\", 1, 2)))", "string:\"a\" @\"a\", 1 @1, 2 @2", ""},
      {"__attribute__((unavailable(\"\")))", "string:\"\" @\"\"", ""},
      {"__attribute__((unavailable()))", "", ""},
      {"__attribute__((nonnull(1, 2, 3, 4, 5, 6, 7, 8, 9, 10)))",
       "1 @1, 2 @2, 3 @3, 4 @4, 5 @5, 6 @6, 7 @7, 8 @8, 9 @9, 10 @10",
       ""},
      {"__attribute__((nonnull(1, sizeof(struct S { int m __attribute__((annotate(\"b\", 7, 8, 9, "
       "6))); }), 3)))",
       "1 @1, (sizeof struct S) @sizeof(struct S { int m __attribute__((annotate(\"b\", 7, 8, 9, "
       "6))); }), 3 @3",
       ""},
      {"__attribute__((nonnull(1, sizeof(struct S { int m "
       "__attribute__((annotate(\"b\", 7, 8 +))); }), 3)))",
       "1 @1, (sizeof struct S) @sizeof(struct S { int m "
       "__attribute__((annotate(\"b\", 7, 8 +))); }), 3 @3",
       "error 1:86 expected expression"},
  };
  for (size_t i = 0; i < sizeof(kRows) / sizeof(kRows[0]); ++i) {
    printf("  row: %s\n", kRows[i].src);
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", kRows[i].src);
    AttrList list;
    AttrList_init(&list);
    Parser_parseAttributes(&f.parser, &list, 0);
    ParserFixture_expectDiags(&f, kRows[i].diags);
    TEST_ASSERT(list.first && !list.first->next, "one attribute");
    StringBuffer text;
    StringBuffer_init(&text);
    describeArgs(list.first, &text);
    if (strcmp(text.data, kRows[i].args))
      printf("  found: %s\n", text.data);
    TEST_ASSERT(strcmp(text.data, kRows[i].args) == 0, "the arguments");
    StringBuffer_done(&text);
    ParserFixture_done(&f);
  }

  // Skipped ones are one that is nothing.
  ParserFixture f;
  ParserFixture_init(
      &f, "x86_64-linux-gnu", "__attribute__((availability(macos, introduced=10.4)))\n");
  AttrList list;
  AttrList_init(&list);
  Parser_parseAttributes(&f.parser, &list, 0);
  ParserFixture_expectDiags(&f, "");
  const Attr *a = list.first;
  TEST_ASSERT(a->argCount == 1 && a->args == Attr_firstArg(a), "one argument");
  TEST_ASSERT(!a->args->ident && !a->args->string.data && !a->args->expr, "an empty one");
  ParserFixture_done(&f);
}

// ---------------------------------------------------------------------------------------------
// Declarations

/// What attributes and asm labels give the declarations that have them.
static void testDeclarations(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "void f(void) __attribute__((unused)) __asm__(\"renamed\");\n"
      "int fstat(int, char *) __asm(\"_\" \"fstat\" \"$INODE64\");\n"
      "int g(void) __asm(\"gg\");\n"
      "int g(void) __attribute__((__noreturn__, deprecated(\"use h\")));\n"
      "int x __attribute__((aligned(4), aligned(16), aligned(8))), y __attribute__((aligned(1)));\n"
      "typedef int T __asm__(\"T\");\n"
      "extern inline __attribute__((gnu_inline)) int i(void) { return 0; }\n"
      "int j(int) __attribute__((overloadable));\n"
      "int j(int);\n"
      "void k(int p __attribute__((mode(QI), unused)));\n"
      "_Alignas(16) _Alignas(8) int z __attribute__((aligned(4)));\n");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f,
      "error 9:5 redeclaration of 'j' must have the 'overloadable' attribute / "
      "note 8:5 previous overload of function is here");
  Decl *fn = ParserFixture_lookup(&f, "f");
  TEST_ASSERT(
      StringRef_equals(Decl_extra(fn)->asmLabel, StringRef_fromCString("renamed")) &&
          fn->ownAsmLabel && fn->unused,
      "a label after the attributes");
  TEST_ASSERT(
      StringRef_equals(
          Decl_extra(ParserFixture_lookup(&f, "fstat"))->asmLabel,
          StringRef_fromCString("_fstat$INODE64")),
      "the pieces of the label joined");
  Decl *g = ParserFixture_lookup(&f, "g");
  TEST_ASSERT(
      g->prev && !g->ownAsmLabel &&
          StringRef_equals(Decl_extra(g)->asmLabel, StringRef_fromCString("gg")),
      "the label inherited");
  TEST_ASSERT(
      Type_isNoReturn(g->type.type) && !Type_isNoReturn(g->prev->type.type) && !g->noreturn,
      "noreturn in the type of the redeclaration, which has no `_Noreturn`");
  TEST_ASSERT(
      g->deprecated &&
          StringRef_equals(
              Attr_firstArg(Decl_extra(g)->deprecated)->string, StringRef_fromCString("use h")),
      "deprecated with its message");
  TEST_ASSERT(ParserFixture_lookup(&f, "x")->alignedAttr == 16, "an object takes the largest");
  TEST_ASSERT(ParserFixture_lookup(&f, "y")->alignedAttr == 1, "lowering");
  TEST_ASSERT(!Decl_extra(ParserFixture_lookup(&f, "T"))->asmLabel.data, "no label on a typedef");
  Decl *i = ParserFixture_lookup(&f, "i");
  TEST_ASSERT(i->gnuInline && i->isInline && (i->storage & SC_EXTERN), "a GNU89 inline body");
  Decl *j = ParserFixture_lookup(&f, "j");
  TEST_ASSERT(j->prev && j->overloadable && j->implicitOverloadable, "given overloadable");
  ParserFixture_expectType(&f, "k", "void (signed char)");
  Decl *z = ParserFixture_lookup(&f, "z");
  TEST_ASSERT(z->alignAs == 16 && z->hasAlignAs && z->alignedAttr == 4, "_Alignas and aligned");
  TEST_ASSERT(Decl_extra(z)->attrCount == 3, "three attributes kept on z");
  ParserFixture_done(&f);
}

/// Check an attribute that counts for the uses of a declaration.
///
/// \param src The source.
/// \param isThere Whether the declaration is said to have it.
/// \param a The attribute, or NULL.
/// \param name Its name.
/// \param message Its message as written, "" for none; NULL if the declaration must not have it.
static void expectAvailability(
    const char *src,
    bool isThere,
    const Attr *a,
    const char *name,
    const char *message) {
  TEST_ASSERT(isThere == (message != NULL) && isThere == (a != NULL), src);
  if (!a)
    return;
  TEST_ASSERT(StringRef_equals(Attr_firstArg(a)->string, StringRef_fromCString(message)), src);
  StringBuffer text;
  StringBuffer_init(&text);
  StringBuffer_append(&text, name);
  if (*message)
    StringBuffer_appendSprintf(&text, "(\"%s\"", message);
  TEST_ASSERT(strncmp(a->loc, text.data, text.length) == 0, "where it is written");
  StringBuffer_done(&text);
}

/// An attribute list with `unavailable`.
#define UNAVAILABLE(message) "__attribute__((unavailable(\"" message "\")))"

/// `deprecated` and `unavailable` with their messages and places, on each kind of declaration, of
/// several the first one that is taken; a later declaration has its own or that of an earlier one,
/// and one after a definition neither. Clang 18 has these messages where the last declaration of
/// `d` is used, and Clang 23 but where a comment says so.
static void testAvailability(void) {
  static const struct {
    const char *src;
    NameSpace ns;
    const char *deprecated;
    const char *unavailable;
  } kRows[] = {
      {"void d(void) __attribute__((unavailable));", NS_ORDINARY, NULL, ""},
      {"void d(void) __attribute__((unavailable(\"a\")));", NS_ORDINARY, NULL, "a"},
      {"int d __attribute__((unavailable(\"a\"), deprecated(\"b\", \"c\")));",
       NS_ORDINARY,
       "b",
       "a"},
      {"typedef int d __attribute__((unavailable(\"a\")));", NS_ORDINARY, NULL, "a"},
      {"enum E { c, d __attribute__((unavailable(\"a\"))) };", NS_ORDINARY, NULL, "a"},
      {"struct d { int m; } __attribute__((unavailable(\"a\")));", NS_TAG, NULL, "a"},
      {"enum __attribute__((unavailable(\"a\"))) d { c };", NS_TAG, NULL, "a"},
      {"enum d { c } __attribute__((deprecated(\"a\")));", NS_TAG, "a", NULL},
      // Several on one declaration.
      {"int d __attribute__((unavailable(\"a\"), unavailable(\"b\")));", NS_ORDINARY, NULL, "a"},
      {"int d __attribute__((deprecated(\"a\"), deprecated(\"b\")));", NS_ORDINARY, "a", NULL},
      {"struct __attribute__((unavailable(\"a\"))) d { int m; } "
       "__attribute__((unavailable(\"b\")));",
       NS_TAG,
       NULL,
       "a"},
      // Several lists on one declaration. After a comma Clang 18 takes those behind the declarator
      // before the ones in front of it; Clang 23 has "a" in each of these rows but that with `*`.
      {UNAVAILABLE("a") " int " UNAVAILABLE("b") " d " UNAVAILABLE("c") ";",
       NS_ORDINARY,
       NULL,
       "a"},
      {"int " UNAVAILABLE("a") " " UNAVAILABLE("b") " d;", NS_ORDINARY, NULL, "a"},
      {"int d " UNAVAILABLE("a") " " UNAVAILABLE("b") ";", NS_ORDINARY, NULL, "a"},
      {"int *" UNAVAILABLE("a") " d " UNAVAILABLE("b") ";", NS_ORDINARY, NULL, "a"},
      {"void (" UNAVAILABLE("a") " d)(void) " UNAVAILABLE("b") ";", NS_ORDINARY, NULL, "a"},
      {"int z, d " UNAVAILABLE("a") " " UNAVAILABLE("b") ";", NS_ORDINARY, NULL, "a"},
      {"int z, " UNAVAILABLE("a") " " UNAVAILABLE("b") " d;", NS_ORDINARY, NULL, "a"},
      {"int z, " UNAVAILABLE("a") " d " UNAVAILABLE("b") ";", NS_ORDINARY, NULL, "b"},
      {"int z, " UNAVAILABLE("a") " d " UNAVAILABLE("b") " " UNAVAILABLE("c") ";",
       NS_ORDINARY,
       NULL,
       "b"},
      {"int z, " UNAVAILABLE("a") " *" UNAVAILABLE("b") " d " UNAVAILABLE("c") ";",
       NS_ORDINARY,
       NULL,
       "b"},
      {"void z(void), " UNAVAILABLE("a") " d(void) " UNAVAILABLE("b") ";", NS_ORDINARY, NULL, "b"},
      {"typedef int z, " UNAVAILABLE("a") " d " UNAVAILABLE("b") ";", NS_ORDINARY, NULL, "b"},
      {UNAVAILABLE("a") " int z, " UNAVAILABLE("b") " d " UNAVAILABLE("c") ";",
       NS_ORDINARY,
       NULL,
       "a"},
      // Several declarations.
      {"void d(void) __attribute__((unavailable(\"a\"))); void d(void);", NS_ORDINARY, NULL, "a"},
      {"void d(void); void d(void) __attribute__((unavailable(\"a\"))); void d(void);",
       NS_ORDINARY,
       NULL,
       "a"},
      {"int d __attribute__((unavailable(\"a\"))); "
       "extern int d __attribute__((unavailable(\"b\")));",
       NS_ORDINARY,
       NULL,
       "b"},
      {"int d __attribute__((unavailable(\"a\"))); "
       "extern int d __attribute__((deprecated(\"b\")));",
       NS_ORDINARY,
       "b",
       "a"},
      {"typedef int d __attribute__((unavailable(\"a\"))); typedef int d;", NS_ORDINARY, NULL, "a"},
      {"struct __attribute__((unavailable(\"a\"))) d; struct d { int m; };", NS_TAG, NULL, "a"},
      {"struct __attribute__((unavailable(\"a\"))) d; "
       "struct __attribute__((unavailable(\"b\"))) d { int m; };",
       NS_TAG,
       NULL,
       "b"},
      {"struct __attribute__((unavailable(\"a\"))) d; "
       "struct d { int m; } __attribute__((unavailable(\"b\")));",
       NS_TAG,
       NULL,
       "a"},
      {"struct d { int m; } __attribute__((unavailable(\"a\"))); struct d;", NS_TAG, NULL, "a"},
      {"struct d { int m; } __attribute__((unavailable(\"a\"))); "
       "struct __attribute__((unavailable(\"b\"))) d;",
       NS_TAG,
       NULL,
       "b"},
      {"enum __attribute__((deprecated(\"a\"))) d : int; enum d : int { c };", NS_TAG, "a", NULL},
      {"enum __attribute__((deprecated(\"a\"))) d : int; "
       "enum d : int { c } __attribute__((unavailable));",
       NS_TAG,
       "a",
       ""},
      // After a definition.
      {"int d = 1; extern int d __attribute__((unavailable(\"a\"), deprecated)); extern int d;",
       NS_ORDINARY,
       NULL,
       NULL},
      {"struct d { int m; }; struct __attribute__((unavailable(\"a\"))) d; struct d;",
       NS_TAG,
       NULL,
       NULL},
      // With an error in it.
      {"int d __attribute__((unavailable(\"a\", \"b\")));", NS_ORDINARY, NULL, NULL},
      {"int d __attribute__((unavailable(1)));", NS_ORDINARY, NULL, NULL},
  };
  for (size_t i = 0; i < sizeof(kRows) / sizeof(kRows[0]); ++i) {
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", kRows[i].src);
    ParserFixture_parse(&f);
    const Ident *id = IdentTable_get(
        f.sema.idents, StringTable_getString(f.sema.strings, StringRef_fromCString("d")));
    const Decl *d = Scope_lookup(id, kRows[i].ns);
    TEST_ASSERT(d != NULL, kRows[i].src);
    const DeclExtra *extra = Decl_extra(d);
    expectAvailability(
        kRows[i].src, d->deprecated, extra->deprecated, "deprecated", kRows[i].deprecated);
    expectAvailability(
        kRows[i].src, d->unavailable, extra->unavailable, "unavailable", kRows[i].unavailable);
    ParserFixture_done(&f);
  }

  // A parameter and members, which no name leads to; one in the arguments of another attribute.
  static const char kParts[] =
      "void f(int p __attribute__((unavailable(\"a\"))));\n"
      "struct S { int m __attribute__((unavailable(\"b\"))); };\n"
      "int o __attribute__((annotate(\"o\", 1, sizeof(struct T {\n"
      "  int m __attribute__((unavailable(\"c\")));\n"
      "}))));\n";
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", kParts);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  const Decl *p = ParserFixture_lookup(&f, "f")->u.function.params[0];
  expectAvailability(kParts, p->unavailable, Decl_extra(p)->unavailable, "unavailable", "a");
  static const char *const kTags[][2] = {{"S", "b"}, {"T", "c"}};
  for (size_t i = 0; i < 2; ++i) {
    const Ident *id = IdentTable_get(
        f.sema.idents, StringTable_getString(f.sema.strings, StringRef_fromCString(kTags[i][0])));
    const Decl *m = Scope_lookup(id, NS_TAG)->u.tag.children[0];
    expectAvailability(
        kParts, m->unavailable, Decl_extra(m)->unavailable, "unavailable", kTags[i][1]);
  }
  ParserFixture_done(&f);
}

/// A redeclaration of an object keeps the larger of its own `aligned` and the one it inherits, as
/// Clang's mergeAlignedAttrs() does (GCC also keeps 16).
static void testInheritedAligned(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "extern int x __attribute__((aligned(16)));\n"
      "int x __attribute__((aligned(4)));\n"
      "extern int y __attribute__((aligned(4)));\n"
      "int y __attribute__((aligned(16)));\n"
      "extern int z __attribute__((aligned(8)));\n"
      "int z;\n");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  TEST_ASSERT(ParserFixture_lookup(&f, "x")->alignedAttr == 16, "the inherited one is larger");
  TEST_ASSERT(ParserFixture_lookup(&f, "y")->alignedAttr == 16, "its own is larger");
  TEST_ASSERT(ParserFixture_lookup(&f, "z")->alignedAttr == 8, "inherited");
  ParserFixture_done(&f);
}

/// An overload set may have a function of an enumeration parameter beside one of its compatible
/// type: Clang's overloads compare the types, not their compatibility. Without the attribute
/// the two are one function, compatible in C.
static void testOverloadEnum(void) {
  for (int overloaded = 0; overloaded < 2; ++overloaded) {
    SemaFixture f;
    SemaFixture_init(&f, "x86_64-linux-gnu", "int f(enum E);\nint f(unsigned);\n");
    QualType en = TypeTable_newEnum(&f.tt, NULL);
    EnumValue zero = {0, 0, false, false};
    QualType constType;
    EnumValue converted;
    StringBuffer warning;
    StringBuffer_init(&warning);
    TypeTable_completeEnum(&f.tt, en, &zero, 1, false, 0, &constType, &converted, &warning);
    StringBuffer_done(&warning);
    QualType intT = TypeTable_builtin(&f.tt, TY_INT);
    QualType uintT = TypeTable_builtin(&f.tt, TY_UINT);
    TEST_ASSERT(QualType_isSame(EnumType_compatibleType(en), uintT), "compatible with unsigned");
    QualType t1 = TypeTable_function(&f.tt, intT, &en, 1, false, true);
    QualType t2 = TypeTable_function(&f.tt, intT, &uintT, 1, false, true);
    Decl *d1 = SemaFixture_make(&f, DECL_FUNCTION, "f", 1, 5, t1, SC_NONE);
    Decl *d2 = SemaFixture_make(&f, DECL_FUNCTION, "f", 2, 5, t2, SC_NONE);
    d1->overloadable = d2->overloadable = overloaded;
    TEST_ASSERT(Sema_declare(&f.sema, d1) && Sema_declare(&f.sema, d2), "both kept");
    SemaFixture_expectNoDiags(&f);
    TEST_ASSERT(SemaFixture_lookup(&f, "f") == d2, "the second is visible");
    if (overloaded)
      TEST_ASSERT(!d2->prev && d2->shadowed == d1, "two functions, both visible");
    else
      TEST_ASSERT(d2->prev == d1, "one function");
    SemaFixture_done(&f);
  }
}

// ---------------------------------------------------------------------------------------------
// Records

/// The attributes of a structure, union or enumeration: `packed`, and `aligned` combined as the
/// target's reference compiler does (GCC's last on Linux, Clang's largest on macOS).
static void testTagAlignment(void) {
  static const struct {
    const char *target;
    unsigned aligned;
  } rows[] = {
      {"x86_64-linux-gnu", 4},
      {"aarch64-linux-gnu", 4},
      {"arm64-apple-macos", 8},
      {"x86_64-apple-macos", 8},
  };
  for (size_t r = 0; r < sizeof(rows) / sizeof(rows[0]); ++r) {
    ParserFixture f;
    ParserFixture_init(
        &f,
        rows[r].target,
        "__attribute__((aligned(8), packed(1), unused)) __attribute__((aligned(4), packed))\n");
    AttrList list;
    AttrList_init(&list);
    Parser_parseAttributes(&f.parser, &list, 0);
    DeclAttrs out;
    Sema_processTagAttrs(&f.sema, &list, TypeTable_newRecord(&f.types, false, NULL), &out);
    ParserFixture_expectDiags(&f, "error 1:28 'packed' attribute takes no arguments");
    TEST_ASSERT(out.packed && out.alignedAttr == rows[r].aligned, "the target's alignment");
    TEST_ASSERT(out.unused && !out.invalid, "unused");
    ParserFixture_done(&f);
  }
}

/// Parse \p src as attributes and take them for a tag of type \p tag made by \p make.
///
/// \param src The attribute lists.
/// \param kind TY_STRUCT, TY_UNION or TY_ENUM.
/// \param diags The expected diagnostics (Clang 18's, measured on `struct __attribute__((...)) T
///   { int a; };` and its union and enumeration forms).
/// \param message The message of `deprecated` they must give, checked while the arena that holds
///   it is alive; NULL for none.
/// \param out Receives what they give; its attributes, in the arena, must not be read.
static void
tagRow(const char *src, TypeKind kind, const char *diags, const char *message, DeclAttrs *out) {
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src);
  AttrList list;
  AttrList_init(&list);
  Parser_parseAttributes(&f.parser, &list, 0);
  QualType tag = kind == TY_ENUM ? TypeTable_newEnum(&f.types, NULL)
                                 : TypeTable_newRecord(&f.types, kind == TY_UNION, NULL);
  Sema_processTagAttrs(&f.sema, &list, tag, out);
  printf("  row: %s\n", src);
  ParserFixture_expectDiags(&f, diags);
  if (message) {
    TEST_ASSERT(
        StringRef_equals(Attr_firstArg(out->deprecated)->string, StringRef_fromCString(message)),
        "the message");
  }
  ParserFixture_done(&f);
}

/// The diagnostics of the attributes of a tag, which differ from a declaration's in places, and
/// what each gives.
static void testTagDiagnostics(void) {
  DeclAttrs out;
  tagRow(
      "__attribute__((foo, device, noreturn, mode(QI), gnu_inline, overloadable, "
      "transparent_union, ms_struct, deprecated(\"m\"), may_alias, unused))\n",
      TY_STRUCT,
      "warning 1:16 unknown attribute 'foo' ignored / "
      "warning 1:21 'device' attribute ignored / "
      "warning 1:29 'noreturn' attribute only applies to functions and methods / "
      "error 1:39 'mode' attribute only applies to variables, enums, typedefs, and non-static "
      "data members / "
      "warning 1:49 'gnu_inline' attribute only applies to functions / "
      "error 1:61 'overloadable' attribute only applies to functions / "
      "warning 1:75 'transparent_union' attribute only applies to unions / "
      "error 1:94 'ms_struct' attribute is not supported",
      "m",
      &out);
  TEST_ASSERT(
      out.invalid && out.deprecated && out.mayAlias && out.unused && !out.transparentUnion,
      "a struct: ms_struct rejected, deprecated, may_alias, unused");
  tagRow("__attribute__((transparent_union))\n", TY_UNION, "", NULL, &out);
  TEST_ASSERT(out.transparentUnion, "a transparent union");
  tagRow(
      "__attribute__((mode(QI), ms_struct, packed))\n",
      TY_ENUM,
      "warning 1:26 'ms_struct' attribute only applies to structs, unions, and classes",
      NULL,
      &out);
  TEST_ASSERT(
      out.mode && out.packed && !out.invalid, "an enumeration: its mode for its code, packed");
}

/// A member (DECL_FIELD): `packed` applies, `aligned` takes the largest, `mode` changes its type;
/// `noreturn` first, as in Clang (`struct S { int x __attribute__((...)); };`).
static void testFieldAttrs(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "__attribute__((packed, aligned(4), aligned(8), mode(QI), ms_struct, noreturn))\n");
  DeclSpec ds;
  DeclSpec_init(&ds, NULL);
  Declarator d;
  memset(&d, 0, sizeof(d));
  Parser_parseDeclaratorAttributes(&f.parser, &d, false);
  QualType type = TypeTable_builtin(&f.types, TY_INT);
  DeclAttrs out;
  Sema_processDeclAttrs(&f.sema, DECL_FIELD, &ds, &d, ATTR_ON_FIELD, &type, &out);
  ParserFixture_expectDiags(
      &f,
      "warning 1:69 'noreturn' only applies to function types; type here is 'int' / "
      "warning 1:58 'ms_struct' attribute only applies to structs, unions, and classes");
  TEST_ASSERT(out.packed && out.alignedAttr == 8, "packed, the largest alignment");
  ParserFixture_expectTypeSpelled(type, "signed char");
  ParserFixture_done(&f);
}

/// A declaration with more attributes than fit on the stack of their order: they are all taken.
static void testManyAttrs(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "int x");
  for (unsigned i = 0; i < 40; ++i)
    StringBuffer_appendSprintf(&src, " __attribute__((aligned(%u), unused))", 1u << (i % 6));
  StringBuffer_append(&src, ";\n");
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  Decl *x = ParserFixture_lookup(&f, "x");
  TEST_ASSERT(x->alignedAttr == 32 && Decl_extra(x)->attrCount == 80, "every attribute is taken");
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

int test_attr_main(void) {
  testTable();
  testParse();
  testArguments();
  testDeclarations();
  testAvailability();
  testInheritedAligned();
  testOverloadEnum();
  testManyAttrs();
  testTagAlignment();
  testTagDiagnostics();
  testFieldAttrs();
  return 0;
}
