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
  TEST_ASSERT(strcmp(mode->arg.ident->name->str.data, "QI") == 0, "the mode");
  const Attr *dep = mode->next->next;
  TEST_ASSERT(StringRef_equals(dep->arg.string, StringRef_fromCString("mn")), "joined message");
  TEST_ASSERT(list.first->next->arg.expr != NULL, "the operand of aligned");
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
          StringRef_equals(Decl_extra(g)->deprecatedMessage, StringRef_fromCString("use h")),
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
/// \param out Receives what they give; its message, which points into the arena, is cleared.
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
        StringRef_equals(out->deprecatedMessage, StringRef_fromCString(message)), "the message");
  }
  out->deprecatedMessage = StringRef_empty();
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
  testDeclarations();
  testInheritedAligned();
  testOverloadEnum();
  testManyAttrs();
  testTagAlignment();
  testTagDiagnostics();
  testFieldAttrs();
  return 0;
}
