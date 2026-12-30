/// \file test_type_noreturn.c
/// Unit tests for the attribute `noreturn` as a part of function types: a type with it and one
/// without it are two types, compatible with each other; which of the two a composite type is; the
/// type an attribute behind a typedef name makes; and the spellings.

#include "Decl.h"
#include "Target.h"
#include "Type.h"
#include "TypeInternal.h"

#include "test_common.h"

#include <string.h>

/// The types the tests are about, over one table.
typedef struct NoReturnFixture {
  /// Holds the strings and the types.
  BumpAlloc alloc;
  /// The names of typedefs.
  StringTable strings;
  /// The table under test.
  TypeTable tt;
  /// `int`, `void (int)` and `void (int) __attribute__((noreturn))`.
  QualType intT, plain, never;
} NoReturnFixture;

/// \param f The fixture to initialize.
/// \param targetName The name of the target.
/// \param degenerate Whether every structure hashes to one key.
static void NoReturnFixture_init(NoReturnFixture *f, const char *targetName, bool degenerate) {
  BumpAlloc_init(&f->alloc, 4096, 65536, 1024);
  StringTable_init(&f->strings, &f->alloc);
  const Target *target = Target_find(StringRef_fromCString(targetName));
  TypeTable_init(&f->tt, target, &f->alloc, &f->strings);
  if (degenerate)
    TypeTable_setDegenerateHash(&f->tt);
  f->intT = TypeTable_builtin(&f->tt, TY_INT);
  f->plain =
      TypeTable_function(&f->tt, TypeTable_builtin(&f->tt, TY_VOID), &f->intT, 1, false, true);
  f->never = TypeTable_withNoReturn(&f->tt, f->plain, true);
}

/// \param f The fixture.
static void NoReturnFixture_done(NoReturnFixture *f) {
  TypeTable_done(&f->tt);
  StringTable_done(&f->strings);
  BumpAlloc_done(&f->alloc);
}

/// \param f The fixture.
/// \param name A name.
/// \param type A type.
/// \param align The alignment an attribute gives it, or 0.
/// \return the typedef name of the type.
static QualType typedefOf(NoReturnFixture *f, const char *name, QualType type, unsigned align) {
  const UniqString *id = StringTable_getString(&f->strings, StringRef_fromCString(name));
  return TypeTable_typedef(&f->tt, id, type, align);
}

/// \param f The fixture.
/// \param param The type of the one parameter.
/// \return the function type `void (param)`.
static QualType taking(NoReturnFixture *f, QualType param) {
  return TypeTable_function(&f->tt, TypeTable_builtin(&f->tt, TY_VOID), &param, 1, false, true);
}

/// Check the spelling of a type.
///
/// \param t The type.
/// \param expected What QualType_print() is to write.
static void expectPrint(QualType t, const char *expected) {
  StringBuffer sb;
  StringBuffer_init(&sb);
  QualType_print(t, &sb);
  if (strcmp(sb.data, expected) != 0)
    printf("  printed '%s', expected '%s'\n", sb.data, expected);
  TEST_ASSERT(strcmp(sb.data, expected) == 0, "the spelling");
  StringBuffer_done(&sb);
}

/// \param decl Not used.
/// \return true: every tag can be named.
static bool everyTagNamed(const Decl *decl) {
  (void)decl;
  return true;
}

/// Check whether QualType_printTypeName() finds that a type can be written in C.
///
/// \param t The type.
/// \param expected Whether it is to.
static void expectIsC(QualType t, bool expected) {
  StringBuffer sb;
  StringBuffer_init(&sb);
  bool isC = QualType_printTypeName(t, everyTagNamed, &sb);
  if (isC != expected)
    printf("  '%s'\n", sb.data);
  TEST_ASSERT(isC == expected, "whether a type name is C");
  StringBuffer_done(&sb);
}

/// The types: each once, the attribute told by the canonical type of a function alone.
static void testIdentity(void) {
  for (int degenerate = 0; degenerate < 2; ++degenerate) {
    NoReturnFixture f;
    NoReturnFixture_init(&f, "x86_64-linux-gnu", degenerate);
    TypeTable *tt = &f.tt;
    QualType plain = taking(&f, TypeTable_builtin(tt, TY_LONG));
    QualType never = TypeTable_withNoReturn(tt, plain, true);
    TEST_ASSERT(never.type != plain.type, "another type");
    TEST_ASSERT(!QualType_isSame(never, plain), "not the same type");
    TEST_ASSERT(
        QualType_equals(TypeTable_withNoReturn(tt, plain, true), never), "with it, one type");
    TEST_ASSERT(QualType_equals(TypeTable_withNoReturn(tt, never, true), never), "it has it");
    TEST_ASSERT(QualType_equals(TypeTable_withNoReturn(tt, plain, false), plain), "it has none");
    TEST_ASSERT(QualType_equals(TypeTable_withNoReturn(tt, never, false), plain), "taken away");
    TEST_ASSERT(Type_isNoReturn(never.type) && !Type_isNoReturn(plain.type), "which has it");
    TEST_ASSERT(!Type_isNoReturn(f.intT.type), "no function type");
    TEST_ASSERT(!Type_isNoReturn(TypeTable_pointer(tt, never).type), "a pointer to one");
    // What it is made of stays: the parameters, `...`, the prototype.
    TEST_ASSERT(
        FunctionType_isPrototyped(never) && FunctionType_paramCount(never) == 1 &&
            QualType_equals(FunctionType_param(never, 0), FunctionType_param(plain, 0)),
        "the parameters");
    QualType variadic = TypeTable_function(tt, f.intT, &f.intT, 1, true, true);
    variadic = TypeTable_withNoReturn(tt, variadic, true);
    TEST_ASSERT(FunctionType_isVariadic(variadic), "the `...`");
    QualType bare = TypeTable_function(tt, f.intT, NULL, 0, false, false);
    bare = TypeTable_withNoReturn(tt, bare, true);
    TEST_ASSERT(!FunctionType_isPrototyped(bare) && Type_isNoReturn(bare.type), "no prototype");

    // Typedef names: one that has it is kept, else what it stands for gets it.
    QualType namedNever = typedefOf(&f, "Never", never, 0);
    QualType namedPlain = typedefOf(&f, "Plain", plain, 0);
    TEST_ASSERT(Type_isNoReturn(namedNever.type), "through a typedef name");
    TEST_ASSERT(QualType_equals(TypeTable_withNoReturn(tt, namedNever, true), namedNever), "kept");
    TEST_ASSERT(QualType_equals(TypeTable_withNoReturn(tt, namedPlain, true), never), "looked in");
    // The canonical type of a type of typedef names has it too.
    QualType sugared = TypeTable_withNoReturn(tt, taking(&f, namedPlain), true);
    TEST_ASSERT(Type_isNoReturn(QualType_canonical(sugared).type), "the canonical type has it");
    TEST_ASSERT(
        QualType_isSame(sugared, TypeTable_withNoReturn(tt, taking(&f, plain), true)), "the same");
    NoReturnFixture_done(&f);
  }
}

/// With and without it are compatible, at every depth; the composite type has it if either has.
static void testComposite(void) {
  NoReturnFixture f;
  NoReturnFixture_init(&f, "x86_64-linux-gnu", false);
  TypeTable *tt = &f.tt;
  QualType pPlain = TypeTable_pointer(tt, f.plain), pNever = TypeTable_pointer(tt, f.never);
  TEST_ASSERT(QualType_compatible(f.plain, f.never), "functions");
  TEST_ASSERT(QualType_compatible(pNever, pPlain), "pointers");
  TEST_ASSERT(QualType_compatible(taking(&f, pNever), taking(&f, pPlain)), "parameters");

  TEST_ASSERT(QualType_equals(TypeTable_composite(tt, f.plain, f.never), f.never), "the second");
  TEST_ASSERT(QualType_equals(TypeTable_composite(tt, f.never, f.plain), f.never), "the first");
  TEST_ASSERT(QualType_equals(TypeTable_composite(tt, pNever, pPlain), pNever), "of pointers");
  TEST_ASSERT(
      QualType_equals(
          TypeTable_composite(tt, taking(&f, pNever), taking(&f, pPlain)), taking(&f, pNever)),
      "in a parameter");
  // Neither of the two is the composite type.
  QualType bare = TypeTable_function(tt, TypeTable_builtin(tt, TY_VOID), NULL, 0, false, false);
  QualType bareNever = TypeTable_withNoReturn(tt, bare, true);
  TEST_ASSERT(QualType_equals(TypeTable_composite(tt, bareNever, f.plain), f.never), "a prototype");

  // Of the operands of `?:` both must have it, but not in what the types are made of.
  TEST_ASSERT(
      QualType_equals(TypeTable_conditionalComposite(tt, f.plain, f.never), f.plain), "the first");
  TEST_ASSERT(
      QualType_equals(TypeTable_conditionalComposite(tt, f.never, f.plain), f.plain), "the second");
  TEST_ASSERT(
      QualType_equals(TypeTable_conditionalComposite(tt, f.never, f.never), f.never), "both");
  TEST_ASSERT(
      QualType_equals(TypeTable_conditionalComposite(tt, bareNever, f.plain), f.plain), "made of");
  TEST_ASSERT(
      QualType_equals(TypeTable_conditionalComposite(tt, pPlain, pNever), pNever), "pointers");
  TEST_ASSERT(
      QualType_equals(
          TypeTable_conditionalComposite(tt, taking(&f, pNever), taking(&f, pPlain)),
          taking(&f, pNever)),
      "a parameter");

  // The common type of two spellings of one type keeps it.
  QualType nameA = typedefOf(&f, "A", f.intT, 0), nameB = typedefOf(&f, "B", f.intT, 0);
  QualType a = TypeTable_withNoReturn(tt, taking(&f, TypeTable_pointer(tt, nameA)), true);
  QualType b = TypeTable_withNoReturn(tt, taking(&f, TypeTable_pointer(tt, nameB)), true);
  expectPrint(TypeTable_commonType(tt, a, b), "void (int *) __attribute__((noreturn))");
  NoReturnFixture_done(&f);
}

/// The attribute for the function type under pointers and arrays, each kept with its qualifiers.
static void testUnder(void) {
  NoReturnFixture f;
  NoReturnFixture_init(&f, "x86_64-linux-gnu", false);
  TypeTable *tt = &f.tt;
  QualType pPlain = TypeTable_pointer(tt, f.plain), pNever = TypeTable_pointer(tt, f.never);
  TEST_ASSERT(
      QualType_equals(TypeTable_withNoReturnUnder(tt, f.plain, true), f.never), "a function");
  TEST_ASSERT(QualType_equals(TypeTable_withNoReturnUnder(tt, pPlain, true), pNever), "a pointer");
  TEST_ASSERT(QualType_equals(TypeTable_withNoReturnUnder(tt, pNever, true), pNever), "it has it");
  TEST_ASSERT(
      QualType_equals(TypeTable_withNoReturnUnder(tt, f.intT, true), f.intT), "no function");
  TEST_ASSERT(QualType_hasFunctionUnder(pPlain) && !QualType_hasFunctionUnder(f.intT), "whether");
  QualType block = TypeTable_blockPointer(tt, f.plain);
  TEST_ASSERT(
      QualType_equals(
          TypeTable_withNoReturnUnder(tt, block, true), TypeTable_blockPointer(tt, f.never)),
      "a block pointer");
  QualType constPointer = typedefOf(&f, "ConstPointer", QualType_withQuals(pPlain, QUAL_CONST), 0);
  QualType volatileOne = QualType_withQuals(constPointer, QUAL_VOLATILE);
  TEST_ASSERT(
      QualType_equals(
          TypeTable_withNoReturnUnder(tt, volatileOne, true),
          QualType_withQuals(pNever, QUAL_CONST | QUAL_VOLATILE)),
      "the qualifiers in a typedef name and beside it");
  QualType array = TypeTable_array(tt, constPointer, ARRAY_BOUND_CONSTANT, 3, NULL);
  expectPrint(
      TypeTable_withNoReturnUnder(
          tt, TypeTable_pointer(tt, typedefOf(&f, "Array", array, 0)), true),
      "void (*const (*)[3])(int) __attribute__((noreturn))");
  // What an error left of the type is known of the new one.
  QualType marked = TypeTable_withError(tt, f.plain, TYPE_ERROR_WRITTEN);
  TEST_ASSERT(
      QualType_error(TypeTable_withNoReturn(tt, marked, true)) == TYPE_ERROR_WRITTEN,
      "the error in a function type");
  marked = TypeTable_withError(tt, pPlain, TYPE_ERROR_WRITTEN);
  TEST_ASSERT(
      QualType_error(TypeTable_withNoReturnUnder(tt, marked, true)) == TYPE_ERROR_WRITTEN,
      "the error in a pointer");

  // No result under a function: the attribute is for the first one.
  QualType returning = TypeTable_function(tt, pPlain, &f.intT, 1, false, true);
  expectPrint(
      TypeTable_withNoReturnUnder(tt, TypeTable_pointer(tt, returning), true),
      "void (*(*)(int) __attribute__((noreturn)))(int)");
  NoReturnFixture_done(&f);
}

/// The alignments that typedefs give the types above the function type: where layout follows Clang
/// all are lost; where it follows GCC, that of a pointer to a function that is all of the type of a
/// declaration, and no other.
static void testAlignments(void) {
  static const struct {
    const char *target;
    bool isGcc;
  } kTargets[] = {
      {"x86_64-linux-gnu", true},
      {"aarch64-linux-gnu", true},
      {"arm64-apple-macos", false},
      {"x86_64-apple-macos", false},
  };
  for (size_t i = 0; i < sizeof(kTargets) / sizeof(kTargets[0]); ++i) {
    NoReturnFixture f;
    NoReturnFixture_init(&f, kTargets[i].target, false);
    TypeTable *tt = &f.tt;
    bool isGcc = kTargets[i].isGcc;
    QualType pNever = TypeTable_pointer(tt, f.never);
    QualType aligned = typedefOf(&f, "Aligned", TypeTable_pointer(tt, f.plain), 32);
    TEST_ASSERT(QualType_alignedAttr(aligned) == 32, "the typedef name");
    TEST_ASSERT(
        QualType_equals(TypeTable_withNoReturnUnder(tt, aligned, true), pNever),
        "of a declaration");
    QualType t = TypeTable_withNoReturnUnder(tt, aligned, false);
    TEST_ASSERT(QualType_isSame(t, pNever), "the type");
    TEST_ASSERT(QualType_alignedAttr(t) == (isGcc ? 32 : 0), "within a declarator, a type name");
    TEST_ASSERT(
        QualType_equals(
            TypeTable_withNoReturnUnder(tt, typedefOf(&f, "Again", aligned, 0), true), pNever),
        "a typedef of a typedef");

    QualType never = typedefOf(&f, "AlignedNever", pNever, 32);
    TEST_ASSERT(
        QualType_equals(TypeTable_withNoReturnUnder(tt, never, true), isGcc ? pNever : never),
        "it has it");
    TEST_ASSERT(
        QualType_equals(TypeTable_withNoReturnUnder(tt, never, false), never),
        "it has it, within a declarator, a type name");
    QualType named = typedefOf(&f, "Never", pNever, 0);
    TEST_ASSERT(
        QualType_equals(TypeTable_withNoReturnUnder(tt, named, true), named),
        "it has it, and no alignment: the typedef name stays");

    // On a layer that is not the outermost, and above more than one.
    t = TypeTable_withNoReturnUnder(tt, TypeTable_pointer(tt, aligned), true);
    TEST_ASSERT(QualType_isSame(t, TypeTable_pointer(tt, pNever)), "a pointer to it");
    TEST_ASSERT(QualType_alignedAttr(PointerType_pointee(t)) == (isGcc ? 32 : 0), "under it");
    t = typedefOf(&f, "AlignedPointer", TypeTable_pointer(tt, aligned), 64);
    t = TypeTable_withNoReturnUnder(tt, t, true);
    TEST_ASSERT(QualType_alignedAttr(t) == (isGcc ? 64 : 0), "that of a pointer to a pointer");
    QualType low = typedefOf(&f, "Low", TypeTable_pointer(tt, f.plain), 1);
    QualType array = TypeTable_array(tt, low, ARRAY_BOUND_CONSTANT, 2, NULL);
    t = TypeTable_withNoReturnUnder(tt, array, true);
    TEST_ASSERT(QualType_alignOf(t) == (isGcc ? 1 : 8), "that of an element");
    NoReturnFixture_done(&f);
  }
}

/// Clang's spellings, and which types are no type name in C.
static void testPrint(void) {
  NoReturnFixture f;
  NoReturnFixture_init(&f, "x86_64-linux-gnu", false);
  TypeTable *tt = &f.tt;
  QualType pNever = TypeTable_pointer(tt, f.never);
  expectPrint(f.never, "void (int) __attribute__((noreturn))");
  expectPrint(pNever, "void (*)(int) __attribute__((noreturn))");
  expectPrint(taking(&f, pNever), "void (void (*)(int) __attribute__((noreturn)))");
  QualType bare = TypeTable_function(tt, f.intT, NULL, 0, false, false);
  expectPrint(TypeTable_withNoReturn(tt, bare, true), "int () __attribute__((noreturn))");
  QualType returning = TypeTable_function(tt, pNever, &f.intT, 1, false, true);
  expectPrint(returning, "void (*(int))(int) __attribute__((noreturn))");
  QualType named = typedefOf(&f, "Never", pNever, 0);
  expectPrint(named, "Never");

  expectIsC(f.plain, true);
  expectIsC(f.never, false);
  expectIsC(pNever, false);
  expectIsC(taking(&f, pNever), false);
  expectIsC(returning, false);
  expectIsC(named, true);
  expectIsC(taking(&f, named), true);
  NoReturnFixture_done(&f);
}

int test_type_noreturn_main(void) {
  testIdentity();
  testComposite();
  testUnder();
  testAlignments();
  testPrint();
  return 0;
}
