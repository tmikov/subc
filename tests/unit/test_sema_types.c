/// \file test_sema_types.c
/// Unit tests for the types of declarations: the built-in typedefs on each target and their
/// redeclarations, the declared types of parameters against the function type's parameter
/// types, what `_Atomic` may be applied to, and a tag's type and a member leading back to their
/// declarations.

#include "RecordLayout.h"
#include "Sema.h"
#include "SemaQual.h"

#include "SemaFixture.h"
#include "test_common.h"

#include <string.h>

/// The four targets.
static const char *const kTargetNames[4] = {
    "x86_64-linux-gnu",
    "aarch64-linux-gnu",
    "arm64-apple-macos",
    "x86_64-apple-macos",
};

/// \param f The fixture.
/// \param kind A built-in kind.
/// \return the built-in type of that kind.
static QualType builtin(SemaFixture *f, TypeKind kind) {
  return TypeTable_builtin(&f->tt, kind);
}

/// \param f The fixture.
/// \param elem The element type.
/// \param size The number of elements.
/// \return the array type `elem[size]`.
static QualType arrayOf(SemaFixture *f, QualType elem, uint64_t size) {
  return TypeTable_array(&f->tt, elem, ARRAY_BOUND_CONSTANT, size, NULL);
}

/// \param f The fixture.
/// \param pointee The pointee.
/// \return the pointer type `pointee *`.
static QualType ptr(SemaFixture *f, QualType pointee) {
  return TypeTable_pointer(&f->tt, pointee);
}

/// \param f The fixture.
/// \param ret The return type.
/// \param params The parameter types; may be NULL if \p count is 0.
/// \param count The number of parameters.
/// \return the prototyped function type, not variadic.
static QualType proto(SemaFixture *f, QualType ret, const QualType *params, size_t count) {
  return TypeTable_function(&f->tt, ret, params, count, false, true);
}

/// The built-in typedefs are found by lookup on each target, with the target's va_list.
static void testBuiltinTypedefs(void) {
  static const char *const vaListShapes[4] = {
      "struct __va_list_tag[1]",
      "struct __va_list",
      "char *",
      "struct __va_list_tag[1]",
  };
  for (unsigned i = 0; i < 4; ++i) {
    SemaFixture f;
    SemaFixture_init(&f, kTargetNames[i], "");
    Decl *va = SemaFixture_lookup(&f, "__builtin_va_list");
    Decl *i128 = SemaFixture_lookup(&f, "__int128_t");
    Decl *u128 = SemaFixture_lookup(&f, "__uint128_t");
    ROW_ASSERT(kTargetNames[i], va && i128 && u128, "the three are declared");
    ROW_ASSERT(
        kTargetNames[i],
        va->kind == DECL_TYPEDEF && va->implicit && !va->invalid,
        "an implicit typedef");
    ROW_ASSERT(
        kTargetNames[i], i128->kind == DECL_TYPEDEF && i128->implicit, "an implicit typedef");
    ROW_ASSERT(
        kTargetNames[i], u128->kind == DECL_TYPEDEF && u128->implicit, "an implicit typedef");
    ROW_ASSERT(kTargetNames[i], va->nameRange.start == NULL, "no location");
    ROW_ASSERT(
        kTargetNames[i],
        QualType_equals(va->type, TypeTable_vaList(&f.tt)),
        "the target's va_list");
    ROW_ASSERT(
        kTargetNames[i],
        SemaFixture_spelled(QualType_canonical(va->type), vaListShapes[i]),
        "its shape");
    ROW_ASSERT(kTargetNames[i], SemaFixture_spelled(va->type, "__builtin_va_list"), "named");
    ROW_ASSERT(
        kTargetNames[i],
        QualType_equals(i128->type, TypeTable_int128Typedef(&f.tt, false)),
        "__int128_t");
    ROW_ASSERT(
        kTargetNames[i],
        SemaFixture_spelled(QualType_canonical(i128->type), "__int128"),
        "of __int128");
    ROW_ASSERT(
        kTargetNames[i],
        QualType_equals(u128->type, TypeTable_int128Typedef(&f.tt, true)),
        "__uint128_t");
    ROW_ASSERT(
        kTargetNames[i],
        SemaFixture_spelled(QualType_canonical(u128->type), "unsigned __int128"),
        "unsigned");
    ROW_ASSERT(
        kTargetNames[i], Scope_fileDeclCount(&f.sema.scopes) == 3, "three file declarations");
    ROW_ASSERT(
        kTargetNames[i],
        Scope_lookup(SemaFixture_ident(&f, "__builtin_va_list"), NS_TAG) == NULL,
        "not tags");
    SemaFixture_done(&f);
  }
}

/// Redeclarations of the built-in typedefs, as Clang reports them: no note at an implicit
/// declaration.
static void testBuiltinRedeclaration(void) {
  SemaFixture f;
  SemaFixture_init(
      &f,
      "x86_64-linux-gnu",
      "typedef int __int128_t;\n"
      "typedef __int128 __int128_t;\n"
      "typedef unsigned __int128 __uint128_t;\n"
      "typedef long __uint128_t;\n"
      "int __builtin_va_list;\n"
      "typedef __builtin_va_list __builtin_va_list;\n");
  Decl *builtinI128 = SemaFixture_lookup(&f, "__int128_t");
  Decl *builtinVa = SemaFixture_lookup(&f, "__builtin_va_list");
  Decl *a = SemaFixture_declareTypedef(&f, "__int128_t", 1, 13, builtin(&f, TY_INT), 0);
  Decl *b = SemaFixture_declareTypedef(&f, "__int128_t", 2, 18, builtin(&f, TY_INT128), 0);
  Decl *c = SemaFixture_declareTypedef(&f, "__uint128_t", 3, 27, builtin(&f, TY_UINT128), 0);
  SemaFixture_declareTypedef(&f, "__uint128_t", 4, 14, builtin(&f, TY_LONG), 0);
  Decl *e = SemaFixture_declare(
      &f, DECL_VAR, "__builtin_va_list", 5, 5, builtin(&f, TY_INT), SC_NONE, DEF_NONE);
  Decl *g = SemaFixture_declareTypedef(&f, "__builtin_va_list", 6, 27, builtinVa->type, 0);
  ExpectedDiag diags[4] = {
      {DIAG_KIND_ERROR, 1, 13, "typedef redefinition with different types ('int' vs '__int128')"},
      {DIAG_KIND_ERROR,
       4,
       14,
       "typedef redefinition with different types ('long' vs 'unsigned __int128')"},
      {DIAG_KIND_NOTE, 3, 27, "previous definition is here"},
      {DIAG_KIND_ERROR, 5, 5, "redefinition of '__builtin_va_list' as different kind of symbol"},
  };
  SemaFixture_expectDiags(&f, diags, 4);
  TEST_ASSERT(a->invalid && !a->prev, "a different __int128_t is invalid");
  TEST_ASSERT(b->prev == builtinI128 && b->first == builtinI128, "the same one is linked");
  TEST_ASSERT(c->prev && c->prev->implicit, "__uint128_t linked to the built-in");
  TEST_ASSERT(e->invalid, "a variable named __builtin_va_list is invalid");
  TEST_ASSERT(g->prev == builtinVa, "__builtin_va_list redeclared as itself");
  SemaFixture_done(&f);

  // The underlying type of __builtin_va_list is spelled per target.
  static const char *const messages[4] = {
      "typedef redefinition with different types ('int' vs 'struct __va_list_tag[1]')",
      "typedef redefinition with different types ('int' vs 'struct __va_list')",
      "typedef redefinition with different types ('int' vs 'char *')",
      "typedef redefinition with different types ('int' vs 'struct __va_list_tag[1]')",
  };
  for (unsigned i = 0; i < 4; ++i) {
    SemaFixture_init(&f, kTargetNames[i], "typedef int __builtin_va_list;\n");
    SemaFixture_declareTypedef(&f, "__builtin_va_list", 1, 13, builtin(&f, TY_INT), 0);
    ExpectedDiag vaDiag = {DIAG_KIND_ERROR, 1, 13, messages[i]};
    SemaFixture_expectDiags(&f, &vaDiag, 1);
    SemaFixture_done(&f);
  }
}

// ---------------------------------------------------------------------------------------------
// Parameters

/// A parameter's declared type keeps the qualifiers written in the brackets of an array, which
/// the function type's parameter types drop.
static void testParamTypes(void) {
  SemaFixture f;
  SemaFixture_init(
      &f,
      "x86_64-linux-gnu",
      "void f(int a[const static 4], const int b[restrict 5]);\n"
      "typedef long L;\n"
      "void g(L c[2], int d(void), const int e);\n");
  QualType intT = builtin(&f, TY_INT);
  QualType constInt = QualType_withQuals(intT, QUAL_CONST);
  SMRange none = {NULL, NULL};
  Decl *a = Decl_create(&f.alloc, DECL_PARAM, SemaFixture_ident(&f, "a"), none, none, intT);
  Decl *b = Decl_create(&f.alloc, DECL_PARAM, SemaFixture_ident(&f, "b"), none, none, intT);
  QualType aWritten = arrayOf(&f, intT, 4);
  Decl_setParamType(a, &f.tt, aWritten, QUAL_CONST, false, true, NULL);
  Decl_setParamType(b, &f.tt, arrayOf(&f, constInt, 5), QUAL_RESTRICT, false, false, NULL);
  TEST_ASSERT(SemaFixture_spelled(a->type, "int *const"), "a is 'int *const'");
  TEST_ASSERT(SemaFixture_spelled(b->type, "const int *restrict"), "b is 'const int *restrict'");
  TEST_ASSERT(QualType_equals(a->u.param.writtenType, aWritten), "a's written type is kept");
  TEST_ASSERT(
      SemaFixture_spelled(b->u.param.writtenType, "const int[5]"), "b's written type is kept");
  TEST_ASSERT(a->u.param.bracketStatic && !b->u.param.bracketStatic, "static is kept");
  QualType params[2] = {a->type, b->type};
  QualType fType = proto(&f, builtin(&f, TY_VOID), params, 2);
  TEST_ASSERT(
      SemaFixture_spelled(fType, "void (int *const, const int *restrict)"),
      "the function type spells them");
  TEST_ASSERT(QualType_isSame(FunctionType_param(fType, 0), ptr(&f, intT)), "int *");
  TEST_ASSERT(QualType_isSame(FunctionType_param(fType, 1), ptr(&f, constInt)), "const int *");

  QualType longL = SemaFixture_typedef(&f, "L", builtin(&f, TY_LONG), 0);
  Decl *c = Decl_create(&f.alloc, DECL_PARAM, SemaFixture_ident(&f, "c"), none, none, intT);
  Decl *d = Decl_create(&f.alloc, DECL_PARAM, SemaFixture_ident(&f, "d"), none, none, intT);
  Decl *e = Decl_create(&f.alloc, DECL_PARAM, SemaFixture_ident(&f, "e"), none, none, intT);
  Decl_setParamType(c, &f.tt, arrayOf(&f, longL, 2), 0, false, false, NULL);
  Decl_setParamType(d, &f.tt, proto(&f, intT, NULL, 0), 0, false, false, NULL);
  Decl_setParamType(e, &f.tt, constInt, 0, false, false, NULL);
  TEST_ASSERT(SemaFixture_spelled(c->type, "L *"), "an array of L becomes 'L *'");
  TEST_ASSERT(SemaFixture_spelled(d->type, "int (*)(void)"), "a function becomes a pointer to it");
  TEST_ASSERT(
      SemaFixture_spelled(e->type, "const int"), "a qualified parameter keeps its qualifier");
  QualType gParams[3] = {c->type, d->type, e->type};
  QualType gType = proto(&f, builtin(&f, TY_VOID), gParams, 3);
  TEST_ASSERT(SemaFixture_spelled(gType, "void (L *, int (*)(void), const int)"), "g's type");
  TEST_ASSERT(
      QualType_isSame(FunctionType_param(gType, 2), intT), "whose last parameter is an int");

  // A function declaration keeps its parameters.
  Decl *fn = SemaFixture_make(&f, DECL_FUNCTION, "f", 1, 6, fType, SC_NONE);
  Decl *const ab[2] = {a, b};
  Decl_setParams(fn, &f.alloc, ab, 2, true);
  TEST_ASSERT(fn->u.function.paramCount == 2, "two parameters");
  TEST_ASSERT(fn->u.function.params[0] == a && fn->u.function.params[1] == b, "a and b");
  TEST_ASSERT(fn->u.function.hasPrototype, "with a prototype");
  TEST_ASSERT(Sema_declare(&f.sema, fn) && SemaFixture_lookup(&f, "f") == fn, "declared");
  SemaFixture_expectNoDiags(&f);
  SemaFixture_done(&f);
}

/// `_Atomic` in the brackets of an array parameter makes the pointer atomic, also in the function
/// type; the type of the element and the one written are not touched.
static void testAtomicParams(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "void f(int a[const _Atomic 4], const _Atomic int b);");
  QualType intT = builtin(&f, TY_INT);
  SMRange none = {NULL, NULL};
  Decl *a = Decl_create(&f.alloc, DECL_PARAM, SemaFixture_ident(&f, "a"), none, none, intT);
  Decl *b = Decl_create(&f.alloc, DECL_PARAM, SemaFixture_ident(&f, "b"), none, none, intT);
  QualType written = arrayOf(&f, intT, 4);
  QualType atomicInt = TypeTable_atomic(&f.tt, intT);
  QualType atomicPtr = TypeTable_atomic(&f.tt, ptr(&f, intT));
  Decl_setParamType(a, &f.tt, written, QUAL_CONST, true, false, NULL);
  Decl_setParamType(b, &f.tt, QualType_withQuals(atomicInt, QUAL_CONST), 0, false, false, NULL);
  TEST_ASSERT(SemaFixture_spelled(a->type, "const _Atomic(int *)"), "a is an atomic pointer");
  TEST_ASSERT(QualType_equals(a->u.param.writtenType, written), "a's written type is kept");
  TEST_ASSERT(SemaFixture_spelled(b->type, "const _Atomic(int)"), "b is as written");
  QualType params[2] = {a->type, b->type};
  QualType fType = proto(&f, builtin(&f, TY_VOID), params, 2);
  TEST_ASSERT(QualType_isSame(FunctionType_param(fType, 0), atomicPtr), "_Atomic(int *)");
  TEST_ASSERT(QualType_isSame(FunctionType_param(fType, 1), atomicInt), "_Atomic(int)");
  SemaFixture_expectNoDiags(&f);
  SemaFixture_done(&f);
}

/// The type of one use of `_Atomic` and its diagnostic, on lines of their own.
typedef struct AtomicRow {
  /// What the row is.
  const char *name;
  /// The type `_Atomic` is applied to.
  QualType type;
  /// The resulting type, as the qualifier; as the specifier.
  const char *qualified, *specified;
  /// The kind of type that the qualifier, the specifier is an error on; NULL for none.
  const char *qualifierError, *specifierError;
} AtomicRow;

/// Sema_qualifiedType() and Sema_atomicType(): what each may be applied to.
static void testAtomicTypes(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "_Atomic\n_Atomic\n");
  QualType intT = builtin(&f, TY_INT);
  QualType fn = proto(&f, intT, NULL, 0);
  QualType unknown = TypeTable_array(&f.tt, intT, ARRAY_BOUND_UNKNOWN, 0, NULL);
  QualType s = TypeTable_newRecord(
      &f.tt, false, StringTable_getString(&f.strings, StringRef_fromCString("S")));
  const AtomicRow rows[] = {
      {"int", intT, "const _Atomic(int)", "_Atomic(int)", NULL, NULL},
      {"an incomplete structure", s, "const _Atomic(struct S)", "_Atomic(struct S)", NULL, NULL},
      {"void", builtin(&f, TY_VOID), "const _Atomic(void)", "_Atomic(void)", NULL, NULL},
      {"a qualified type",
       QualType_withQuals(intT, QUAL_VOLATILE),
       "const volatile _Atomic(int)",
       "int",
       NULL,
       "qualified type 'volatile int'"},
      {"an atomic type",
       TypeTable_atomic(&f.tt, intT),
       "const _Atomic(int)",
       "int",
       NULL,
       "atomic type '_Atomic(int)'"},
      {"an array",
       arrayOf(&f, intT, 3),
       "int[3]",
       "int",
       "array type 'int[3]'",
       "array type 'int[3]'"},
      {"an array of unknown bound",
       unknown,
       "int[]",
       "int",
       "incomplete type 'int[]'",
       "incomplete type 'int[]'"},
      {"a function",
       fn,
       "int (void)",
       "int",
       "function type 'int (void)'",
       "function type 'int (void)'"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    const AtomicRow *row = &rows[i];
    SMLoc at = SemaFixture_at(&f, 1, 1);
    WrittenQuals w = {QUAL_CONST, true, at, at, at};
    bool invalid[2] = {false, false};
    QualType q = Sema_qualifiedType(&f.sema, row->type, &w, NULL, &invalid[0]);
    QualType a = Sema_atomicType(&f.sema, row->type, SemaFixture_at(&f, 2, 1), &invalid[1]);
    ROW_ASSERT(row->name, SemaFixture_spelled(q, row->qualified), "the qualified type");
    ROW_ASSERT(row->name, SemaFixture_spelled(a, row->specified), "the atomic type");
    ExpectedDiag diags[2];
    char messages[2][100];
    unsigned count = 0;
    const char *const errors[2] = {row->qualifierError, row->specifierError};
    for (unsigned form = 0; form < 2; ++form) {
      ROW_ASSERT(row->name, invalid[form] == (errors[form] != NULL), "invalid after an error");
      if (!errors[form])
        continue;
      snprintf(
          messages[count],
          sizeof(messages[count]),
          "_Atomic cannot be applied to %s ",
          errors[form]);
      diags[count] = (ExpectedDiag){DIAG_KIND_ERROR, form + 1, 1, messages[count]};
      ++count;
    }
    SemaFixture_expectDiags(&f, diags, count);
  }
  SemaFixture_done(&f);
}

/// A tag's type and a member lead back to their declarations.
static void testTypeLeadsToDecl(void) {
  SemaFixture f;
  SemaFixture_init(&f, "x86_64-linux-gnu", "struct S { int m; };\n");
  const UniqString *s = StringTable_getString(&f.strings, StringRef_fromCString("S"));
  QualType rec = TypeTable_newRecord(&f.tt, false, s);
  SMRange none = {NULL, NULL};
  Decl *tag = Decl_create(&f.alloc, DECL_TAG, SemaFixture_ident(&f, "S"), none, none, rec);
  Decl *field = Decl_create(
      &f.alloc, DECL_FIELD, SemaFixture_ident(&f, "m"), none, none, builtin(&f, TY_INT));
  TEST_ASSERT(TagType_decl(rec) == NULL, "no declaration yet");
  TagType_setDecl(rec, tag);
  TEST_ASSERT(TagType_decl(rec) == tag, "the record leads to its tag");
  RecordMember m;
  memset(&m, 0, sizeof(m));
  m.name = field->ident->name;
  m.type = field->type;
  m.bitWidth = -1;
  m.decl = field;
  RecordAttrs attrs;
  memset(&attrs, 0, sizeof(attrs));
  TypeTable_completeRecord(&f.tt, rec, &m, 1, &attrs);
  TEST_ASSERT(RecordType_member(rec, 0)->decl == field, "the member leads to its declaration");
  TEST_ASSERT(TagType_decl(QualType_withQuals(rec, QUAL_CONST)) == tag, "through qualifiers");
  SemaFixture_done(&f);
}

int test_sema_types_main(void) {
  testBuiltinTypedefs();
  testBuiltinRedeclaration();
  testParamTypes();
  testAtomicParams();
  testAtomicTypes();
  testTypeLeadsToDecl();
  return 0;
}
