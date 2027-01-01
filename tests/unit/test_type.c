/// \file test_type.c
/// Unit tests for the type table: unique types, qualifiers, typedefs and aligned types, arrays
/// of each bound, function types, incomplete records and enumerations, the scalar sizes and
/// alignments and __builtin_va_list of the four targets, printing, and the accessors.

#include "Type.h"

#include "TypeInternal.h"
#include "test_common.h"

#include <string.h>

/// The four targets, in the order of the per-target columns below.
static const char *const kTargetNames[4] = {
    "x86_64-linux-gnu",
    "aarch64-linux-gnu",
    "arm64-apple-macos",
    "x86_64-apple-macos",
};

/// A type table over one target, with a string table for the names the tests give.
typedef struct TypeFixture {
  /// Holds the strings and the types.
  BumpAlloc alloc;
  /// The names of typedefs and tags.
  StringTable strings;
  /// The table under test.
  TypeTable tt;
} TypeFixture;

/// Start a fixture on the target named \p targetName.
///
/// \param f The fixture to initialize.
/// \param targetName The name of a known target.
static void TypeFixture_init(TypeFixture *f, const char *targetName) {
  const Target *target = Target_find(StringRef_fromCString(targetName));
  TEST_ASSERT(target, "the target is known");
  BumpAlloc_init(&f->alloc, 4096, 65536, 1024);
  StringTable_init(&f->strings, &f->alloc);
  TypeTable_init(&f->tt, target, &f->alloc, &f->strings);
}

/// Free a fixture.
///
/// \param f The fixture.
static void TypeFixture_done(TypeFixture *f) {
  TypeTable_done(&f->tt);
  StringTable_done(&f->strings);
  BumpAlloc_done(&f->alloc);
}

/// \param f The fixture.
/// \param text A NUL-terminated name.
/// \return \p text interned in the fixture's string table.
static const UniqString *name(TypeFixture *f, const char *text) {
  return StringTable_getString(&f->strings, StringRef_fromCString(text));
}

/// \param f The fixture.
/// \param kind A built-in kind.
/// \return the built-in type of that kind.
static QualType builtin(TypeFixture *f, TypeKind kind) {
  return TypeTable_builtin(&f->tt, kind);
}

/// A TypeSizeExprPrinter for tests: `expr`, the int the size expression points to, and the
/// context, a string.
///
/// \param sizeExpr Points to an int.
/// \param ctx A string.
/// \param out Receives the text.
static void printFakeSizeExpr(const void *sizeExpr, void *ctx, StringBuffer *out) {
  StringBuffer_appendSprintf(out, "expr %d %s", *(const int *)sizeExpr, (const char *)ctx);
}

/// Check that QualType_print() spells \p t as \p expected.
///
/// \param t The type.
/// \param expected The spelling.
static void expectPrint(QualType t, const char *expected) {
  StringBuffer sb;
  StringBuffer_init(&sb);
  QualType_print(t, &sb);
  if (strcmp(sb.data, expected) != 0) {
    printf("  printed '%s', expected '%s'\n", sb.data, expected);
    TEST_FAIL("QualType_print spells the type as Clang does");
  }
  StringBuffer_done(&sb);
}

/// Check that QualType_printQuoted() spells \p t as \p expected.
///
/// \param t The type.
/// \param expected The spelling, with the quotes.
static void expectQuoted(QualType t, const char *expected) {
  StringBuffer sb;
  StringBuffer_init(&sb);
  QualType_printQuoted(t, &sb);
  if (strcmp(sb.data, expected) != 0) {
    printf("  printed %s, expected %s\n", sb.data, expected);
    TEST_FAIL("QualType_printQuoted spells the type as Clang does");
  }
  StringBuffer_done(&sb);
}

/// \param t A type.
/// \param size The expected size.
/// \param align The expected alignment.
/// \return whether \p t has that size and alignment.
static bool hasLayout(QualType t, uint64_t size, unsigned align) {
  return QualType_sizeOf(t) == size && QualType_alignOf(t) == align;
}

/// The size and alignment of a type on each of the four targets.
typedef struct ScalarRow {
  /// The kind of the type, or of the element of a complex type.
  TypeKind kind;
  /// Whether the type is the complex type of \c kind.
  bool isComplex;
  /// The size on each target.
  unsigned size[4];
  /// The alignment on each target.
  unsigned align[4];
} ScalarRow;

/// The sizes and alignments measured with GCC 13 and Clang 18.
static const ScalarRow kScalarRows[] = {
    {TY_BOOL, false, {1, 1, 1, 1}, {1, 1, 1, 1}},
    {TY_CHAR, false, {1, 1, 1, 1}, {1, 1, 1, 1}},
    {TY_SCHAR, false, {1, 1, 1, 1}, {1, 1, 1, 1}},
    {TY_UCHAR, false, {1, 1, 1, 1}, {1, 1, 1, 1}},
    {TY_SHORT, false, {2, 2, 2, 2}, {2, 2, 2, 2}},
    {TY_USHORT, false, {2, 2, 2, 2}, {2, 2, 2, 2}},
    {TY_INT, false, {4, 4, 4, 4}, {4, 4, 4, 4}},
    {TY_UINT, false, {4, 4, 4, 4}, {4, 4, 4, 4}},
    {TY_LONG, false, {8, 8, 8, 8}, {8, 8, 8, 8}},
    {TY_ULONG, false, {8, 8, 8, 8}, {8, 8, 8, 8}},
    {TY_LLONG, false, {8, 8, 8, 8}, {8, 8, 8, 8}},
    {TY_ULLONG, false, {8, 8, 8, 8}, {8, 8, 8, 8}},
    {TY_INT128, false, {16, 16, 16, 16}, {16, 16, 16, 16}},
    {TY_UINT128, false, {16, 16, 16, 16}, {16, 16, 16, 16}},
    {TY_FLOAT16, false, {2, 2, 2, 2}, {2, 2, 2, 2}},
    {TY_FLOAT, false, {4, 4, 4, 4}, {4, 4, 4, 4}},
    {TY_DOUBLE, false, {8, 8, 8, 8}, {8, 8, 8, 8}},
    {TY_LDOUBLE, false, {16, 16, 8, 16}, {16, 16, 8, 16}},
    {TY_FLOAT16, true, {4, 4, 4, 4}, {2, 2, 2, 2}},
    {TY_FLOAT, true, {8, 8, 8, 8}, {4, 4, 4, 4}},
    {TY_DOUBLE, true, {16, 16, 16, 16}, {8, 8, 8, 8}},
    {TY_LDOUBLE, true, {32, 32, 16, 32}, {16, 16, 8, 16}},
    {TY_CHAR, true, {2, 2, 2, 2}, {1, 1, 1, 1}},
    {TY_SHORT, true, {4, 4, 4, 4}, {2, 2, 2, 2}},
    {TY_INT, true, {8, 8, 8, 8}, {4, 4, 4, 4}},
    {TY_LLONG, true, {16, 16, 16, 16}, {8, 8, 8, 8}},
};

/// The size and alignment of every scalar kind, of the complex types and of pointers and block
/// pointers.
static void testScalars(void) {
  for (unsigned ti = 0; ti < 4; ++ti) {
    TypeFixture f;
    TypeFixture_init(&f, kTargetNames[ti]);
    for (size_t i = 0; i < sizeof(kScalarRows) / sizeof(kScalarRows[0]); ++i) {
      const ScalarRow *row = &kScalarRows[i];
      QualType t = row->isComplex ? TypeTable_complex(&f.tt, row->kind) : builtin(&f, row->kind);
      if (QualType_sizeOf(t) != row->size[ti] || QualType_alignOf(t) != row->align[ti]) {
        printf(
            "  %s, row %zu: %u/%u\n",
            kTargetNames[ti],
            i,
            (unsigned)QualType_sizeOf(t),
            QualType_alignOf(t));
        TEST_FAIL("the scalar has the measured size and alignment");
      }
      TEST_ASSERT(QualType_isComplete(t), "a scalar is complete");
      TEST_ASSERT(QualType_kind(t) == (row->isComplex ? TY_COMPLEX : row->kind), "the kind");
    }
    QualType voidT = builtin(&f, TY_VOID);
    TEST_ASSERT(!QualType_isComplete(voidT), "void is incomplete");
    TEST_ASSERT(!QualType_hasConstantSize(voidT), "void has no size");
    QualType voidPtr = TypeTable_pointer(&f.tt, voidT);
    TEST_ASSERT(hasLayout(voidPtr, 8, 8), "void * is 8/8");
    QualType fn = TypeTable_function(&f.tt, builtin(&f, TY_INT), NULL, 0, false, true);
    TEST_ASSERT(hasLayout(TypeTable_pointer(&f.tt, fn), 8, 8), "a function pointer is 8/8");
    QualType block = TypeTable_blockPointer(&f.tt, fn);
    TEST_ASSERT(hasLayout(block, 8, 8), "a block pointer is 8/8");
    TEST_ASSERT(QualType_isComplete(block), "a block pointer is complete");
    TEST_ASSERT(
        QualType_equals(TypeTable_complex(&f.tt, TY_FLOAT), TypeTable_complex(&f.tt, TY_FLOAT)),
        "a complex type is unique");
    TEST_ASSERT(
        QualType_equals(builtin(&f, TY_INT), builtin(&f, TY_INT)), "a built-in type is unique");
    TypeFixture_done(&f);
  }
}

/// Pointer types are unique per pointee, qualifiers included.
static void testPointerUnique(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  QualType constInt = QualType_withQuals(builtin(&f, TY_INT), QUAL_CONST);
  QualType p1 = TypeTable_pointer(&f.tt, constInt);
  QualType p2 = TypeTable_pointer(&f.tt, constInt);
  TEST_ASSERT(p1.type == p2.type, "pointer(const int) twice is the same Type *");
  TEST_ASSERT(QualType_equals(p1, p2), "pointer(const int) twice is the same QualType");
  QualType p3 = TypeTable_pointer(&f.tt, builtin(&f, TY_INT));
  TEST_ASSERT(p1.type != p3.type, "pointer(int) and pointer(const int) differ");
  TEST_ASSERT(!QualType_isSame(p1, p3), "pointer(int) and pointer(const int) are not the same");
  QualType cp = QualType_withQuals(p3, QUAL_CONST);
  TEST_ASSERT(
      cp.type == p3.type && QualType_quals(cp) == QUAL_CONST,
      "a qualifier on a pointer stays beside the pointer type");
  TypeFixture_done(&f);
}

/// Block pointer types are unique per function type, apart from the pointer types to it, and
/// keep the sugar of their pointee; their canonical type is to the canonical function type.
static void testBlockPointers(void) {
  TypeFixture f;
  TypeFixture_init(&f, "arm64-apple-macos");
  QualType intT = builtin(&f, TY_INT);
  QualType fn = TypeTable_function(&f.tt, builtin(&f, TY_VOID), &intT, 1, false, true);
  QualType b1 = TypeTable_blockPointer(&f.tt, fn);
  TEST_ASSERT(QualType_equals(b1, TypeTable_blockPointer(&f.tt, fn)), "unique per function type");
  TEST_ASSERT(QualType_kind(b1) == TY_BLOCK_POINTER, "a block pointer");
  QualType p = TypeTable_pointer(&f.tt, fn);
  TEST_ASSERT(!QualType_isSame(b1, p), "not the pointer to the same function type");
  TEST_ASSERT(QualType_equals(BlockPointerType_pointee(b1), fn), "its pointee");
  QualType fnT = TypeTable_typedef(&f.tt, name(&f, "F"), fn, 0);
  QualType b2 = TypeTable_blockPointer(&f.tt, fnT);
  TEST_ASSERT(!QualType_equals(b1, b2), "the pointee's sugar is kept");
  TEST_ASSERT(QualType_isSame(b1, b2), "the same type");
  TEST_ASSERT(QualType_equals(QualType_canonical(b2), b1), "canonical through the pointee");
  TEST_ASSERT(QualType_equals(BlockPointerType_pointee(b2), fn), "the canonical pointee");
  QualType cb = QualType_withQuals(b1, QUAL_CONST);
  TEST_ASSERT(QualType_quals(cb) == QUAL_CONST, "qualified at the top");
  TypeFixture_done(&f);
}

/// A qualifier on an array type belongs to its element type; QualType_hasElementQual() finds it.
static void testArrayQualifiers(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  QualType constInt = QualType_withQuals(intT, QUAL_CONST);
  QualType a1 = TypeTable_array(&f.tt, constInt, ARRAY_BOUND_CONSTANT, 3, NULL);
  QualType a2 =
      QualType_withQuals(TypeTable_array(&f.tt, intT, ARRAY_BOUND_CONSTANT, 3, NULL), QUAL_CONST);
  TEST_ASSERT(QualType_equals(a1, a2), "withQuals on an array qualifies the element");
  TEST_ASSERT(QualType_quals(a2) == 0, "the array type itself is unqualified");
  TEST_ASSERT(QualType_equals(ArrayType_element(a2), constInt), "the element is const int");
  expectPrint(a2, "const int[3]");

  // Through a typedef the sugar stays, and the canonical form moves the qualifier.
  QualType arrA = TypeTable_typedef(
      &f.tt, name(&f, "A"), TypeTable_array(&f.tt, intT, ARRAY_BOUND_CONSTANT, 3, NULL), 0);
  QualType constA = QualType_withQuals(arrA, QUAL_CONST);
  TEST_ASSERT(QualType_typeKind(constA) == TY_TYPEDEF, "const A keeps the typedef");
  TEST_ASSERT(QualType_equals(QualType_canonical(constA), a1), "const A is const int[3]");
  TEST_ASSERT(QualType_isSame(constA, a1), "const A and an array of const int are the same");
  TEST_ASSERT(QualType_quals(constA) == 0, "the canonical array is unqualified");
  expectPrint(constA, "const A");
  expectQuoted(constA, "'const A' (aka 'const int[3]')");
  expectQuoted(TypeTable_pointer(&f.tt, constA), "'const A *' (aka 'const int (*)[3]')");

  // Two dimensions: the qualifier reaches the innermost element.
  QualType a23 = TypeTable_array(
      &f.tt,
      TypeTable_array(&f.tt, intT, ARRAY_BOUND_CONSTANT, 3, NULL),
      ARRAY_BOUND_CONSTANT,
      2,
      NULL);
  QualType ca23 = QualType_withQuals(a23, QUAL_CONST);
  TEST_ASSERT(
      QualType_equals(ArrayType_element(ArrayType_element(ca23)), constInt),
      "const reaches the innermost element");
  expectPrint(TypeTable_pointer(&f.tt, ca23), "const int (*)[2][3]");

  // The qualifiers of the innermost element, through the arrays and the typedef.
  TEST_ASSERT(QualType_hasElementQual(ca23, QUAL_CONST), "an array of arrays of const int");
  TEST_ASSERT(QualType_hasElementQual(constA, QUAL_CONST), "const A");
  TEST_ASSERT(QualType_hasElementQual(constInt, QUAL_CONST), "const int");
  TEST_ASSERT(!QualType_hasElementQual(a23, QUAL_CONST), "an array of int");
  TEST_ASSERT(!QualType_hasElementQual(ca23, QUAL_VOLATILE), "not volatile");
  QualType va = QualType_withQuals(a23, QUAL_VOLATILE);
  TEST_ASSERT(
      QualType_hasElementQual(va, QUAL_VOLATILE) && !QualType_hasElementQual(va, QUAL_CONST),
      "an array of arrays of volatile int");
  TEST_ASSERT(
      QualType_elementQuals(QualType_withQuals(ca23, QUAL_VOLATILE)) ==
          (QUAL_CONST | QUAL_VOLATILE),
      "both");
  TEST_ASSERT(QualType_elementQuals(constA) == QUAL_CONST, "through the typedef");
  TEST_ASSERT(QualType_elementQuals(a23) == 0, "none");

  // The same type without the qualifiers of the innermost element.
  TEST_ASSERT(QualType_isSameUnqualified(ca23, va), "arrays of arrays of const and volatile int");
  TEST_ASSERT(QualType_isSameUnqualified(constA, arrA), "const A and A");
  TEST_ASSERT(QualType_isSameUnqualified(constInt, intT), "const int and int");
  TEST_ASSERT(!QualType_isSameUnqualified(constA, ca23), "arrays of other dimensions");
  TEST_ASSERT(!QualType_isSameUnqualified(constA, constInt), "an array and its element");
  TEST_ASSERT(
      !QualType_isSameUnqualified(
          constA, TypeTable_array(&f.tt, intT, ARRAY_BOUND_CONSTANT, 4, NULL)),
      "another bound");
  QualType unknown = TypeTable_array(&f.tt, intT, ARRAY_BOUND_UNKNOWN, 0, NULL);
  TEST_ASSERT(!QualType_isSameUnqualified(constA, unknown), "an unknown bound and a constant one");
  TEST_ASSERT(
      QualType_isSameUnqualified(QualType_withQuals(unknown, QUAL_CONST), unknown),
      "two unknown bounds");
  TEST_ASSERT(
      !QualType_isSameUnqualified(
          TypeTable_pointer(&f.tt, constInt), TypeTable_pointer(&f.tt, intT)),
      "the qualifiers of what a pointer points to stay");
  int size1 = 0, size2 = 0;
  QualType vla = TypeTable_array(&f.tt, intT, ARRAY_BOUND_VARIABLE, 0, &size1);
  TEST_ASSERT(QualType_isSameUnqualified(vla, vla), "one variable length array");
  TEST_ASSERT(
      !QualType_isSameUnqualified(
          vla, TypeTable_array(&f.tt, constInt, ARRAY_BOUND_VARIABLE, 0, &size2)),
      "two variable length arrays");
  TypeFixture_done(&f);
}

/// Parameters are adjusted; their top-level qualifiers are kept as sugar and are not part of the
/// canonical type.
static void testFunctionParams(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  QualType charT = builtin(&f, TY_CHAR);
  QualType intVoid = TypeTable_function(&f.tt, intT, NULL, 0, false, true);
  QualType params[3] = {
      TypeTable_array(&f.tt, intT, ARRAY_BOUND_CONSTANT, 3, NULL),
      QualType_withQuals(charT, QUAL_CONST),
      intVoid,
  };
  QualType fn = TypeTable_function(&f.tt, intT, params, 3, true, true);
  TEST_ASSERT(FunctionType_paramCount(fn) == 3, "three parameters");
  TEST_ASSERT(
      QualType_equals(FunctionType_param(fn, 0), TypeTable_pointer(&f.tt, intT)),
      "int[3] is stored as int *");
  TEST_ASSERT(QualType_equals(FunctionType_param(fn, 1), charT), "const char is stored as char");
  TEST_ASSERT(
      QualType_equals(FunctionType_param(fn, 2), TypeTable_pointer(&f.tt, intVoid)),
      "int (void) is stored as int (*)(void)");
  // Clang spells the qualifier the parameter was written with.
  expectPrint(fn, "int (int *, const char, int (*)(void), ...)");
  QualType plainParams[3] = {TypeTable_pointer(&f.tt, intT), charT, intVoid};
  QualType plain = TypeTable_function(&f.tt, intT, plainParams, 3, true, true);
  expectPrint(plain, "int (int *, char, int (*)(void), ...)");
  TEST_ASSERT(!QualType_equals(fn, plain), "the sugar differs");
  TEST_ASSERT(QualType_isSame(fn, plain), "but the two are the same type");
  TEST_ASSERT(QualType_compatible(fn, plain), "and compatible");
  TEST_ASSERT(
      QualType_equals(QualType_canonical(fn), plain), "the canonical type drops the qualifier");
  // A parameter's own type, adjusted with the qualifiers of its brackets, is kept as it is.
  QualType constPtr = QualType_withQuals(TypeTable_pointer(&f.tt, intT), QUAL_CONST);
  QualType bracket = TypeTable_function(&f.tt, intT, &constPtr, 1, false, true);
  expectPrint(bracket, "int (int *const)");
  TEST_ASSERT(
      QualType_equals(FunctionType_param(bracket, 0), TypeTable_pointer(&f.tt, intT)),
      "int *const is stored as int *");

  // The same parameters as adjusted give the same type.
  QualType adjusted[3] = {
      TypeTable_pointer(&f.tt, intT),
      QualType_withQuals(charT, QUAL_CONST),
      TypeTable_pointer(&f.tt, intVoid),
  };
  TEST_ASSERT(
      QualType_equals(fn, TypeTable_function(&f.tt, intT, adjusted, 3, true, true)),
      "a function type is unique");
  TEST_ASSERT(
      !QualType_equals(fn, TypeTable_function(&f.tt, intT, adjusted, 3, false, true)),
      "variadic and not variadic differ");

  // An array parameter's qualifiers go to the pointed-to element; a typedef carrying a
  // qualifier is kept; a function typedef is kept under the pointer.
  QualType constA = QualType_withQuals(
      TypeTable_typedef(
          &f.tt, name(&f, "A"), TypeTable_array(&f.tt, intT, ARRAY_BOUND_CONSTANT, 3, NULL), 0),
      QUAL_CONST);
  QualType ci = TypeTable_typedef(&f.tt, name(&f, "CI"), QualType_withQuals(intT, QUAL_CONST), 0);
  QualType fnT = TypeTable_typedef(&f.tt, name(&f, "Fn"), intVoid, 0);
  QualType sugared[3] = {constA, ci, fnT};
  QualType fn2 = TypeTable_function(&f.tt, builtin(&f, TY_VOID), sugared, 3, false, true);
  expectPrint(fn2, "void (const int *, CI, Fn *)");
  expectQuoted(
      fn2, "'void (const int *, CI, Fn *)' (aka 'void (const int *, const int, int (*)(void))')");
  TEST_ASSERT(QualType_equals(FunctionType_param(fn2, 1), intT), "CI is stored as int");

  // Unprototyped and prototyped without parameters.
  QualType noProto = TypeTable_function(&f.tt, intT, NULL, 0, false, false);
  TEST_ASSERT(!QualType_equals(noProto, intVoid), "int () and int (void) differ");
  TEST_ASSERT(!FunctionType_isPrototyped(noProto), "int () has no prototype");
  expectPrint(noProto, "int ()");
  expectPrint(intVoid, "int (void)");
  TEST_ASSERT(!QualType_isComplete(intVoid), "a function type is not a complete object type");
  TypeFixture_done(&f);
}

/// A parameter whose `aligned` typedef has a qualified underlying type keeps the alignment when
/// its qualifiers are dropped (GCC and Clang: `typedef const int CI8 __attribute__((aligned(8)))`
/// gives the parameter of `int (CI8)` alignment 8).
static void testAlignedQualifiedParam(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  QualType ci8 = TypeTable_typedef(&f.tt, name(&f, "CI8"), QualType_withQuals(intT, QUAL_CONST), 8);
  QualType i8 = TypeTable_typedef(&f.tt, name(&f, "I8"), intT, 8);
  QualType fnCI8 = TypeTable_function(&f.tt, intT, &ci8, 1, false, true);
  QualType fnI8 = TypeTable_function(&f.tt, intT, &i8, 1, false, true);
  QualType param = FunctionType_param(fnCI8, 0);
  TEST_ASSERT(QualType_alignOf(param) == 8, "the parameter of int (CI8) is aligned to 8");
  TEST_ASSERT(QualType_quals(param) == 0, "without its qualifier");
  TEST_ASSERT(QualType_isSame(fnCI8, fnI8), "int (CI8) is int (I8)");
  TypeFixture_done(&f);
}

/// Map a TargetIntType to the kind of the built-in type.
///
/// \param t The type.
/// \return its kind.
static TypeKind kindOfTargetInt(TargetIntType t) {
  switch (t) {
  case TARGET_INT_SCHAR:
    return TY_SCHAR;
  case TARGET_INT_UCHAR:
    return TY_UCHAR;
  case TARGET_INT_SHORT:
    return TY_SHORT;
  case TARGET_INT_USHORT:
    return TY_USHORT;
  case TARGET_INT_INT:
    return TY_INT;
  case TARGET_INT_UINT:
    return TY_UINT;
  case TARGET_INT_LONG:
    return TY_LONG;
  case TARGET_INT_ULONG:
    return TY_ULONG;
  case TARGET_INT_LLONG:
    return TY_LLONG;
  case TARGET_INT_ULLONG:
    return TY_ULLONG;
  }
  TEST_FAIL("unknown TargetIntType");
}

/// A typedef is sugar: its canonical type is the underlying one, and it prints by name.
static void testTypedefSizeT(void) {
  for (unsigned ti = 0; ti < 4; ++ti) {
    TypeFixture f;
    TypeFixture_init(&f, kTargetNames[ti]);
    QualType ulong = builtin(&f, kindOfTargetInt(TypeTable_target(&f.tt)->sizeType));
    QualType sizeT = TypeTable_typedef(&f.tt, name(&f, "size_t"), ulong, 0);
    TEST_ASSERT(QualType_typeKind(sizeT) == TY_TYPEDEF, "size_t is a typedef");
    TEST_ASSERT(QualType_equals(QualType_canonical(sizeT), ulong), "canonical: unsigned long");
    TEST_ASSERT(QualType_isSame(sizeT, ulong), "size_t and unsigned long are the same type");
    TEST_ASSERT(QualType_kind(sizeT) == TY_ULONG, "the kind of size_t is that of unsigned long");
    TEST_ASSERT(hasLayout(sizeT, 8, 8), "size_t is 8/8");
    TEST_ASSERT(
        QualType_equals(sizeT, TypeTable_typedef(&f.tt, name(&f, "size_t"), ulong, 0)),
        "the same typedef twice is the same type");
    expectPrint(sizeT, "size_t");
    expectQuoted(sizeT, "'size_t' (aka 'unsigned long')");
    expectQuoted(
        QualType_withQuals(sizeT, QUAL_CONST), "'const size_t' (aka 'const unsigned long')");
    expectQuoted(TypeTable_pointer(&f.tt, sizeT), "'size_t *' (aka 'unsigned long *')");
    expectQuoted(
        TypeTable_array(&f.tt, sizeT, ARRAY_BOUND_CONSTANT, 3, NULL),
        "'size_t[3]' (aka 'unsigned long[3]')");
    QualType sz = TypeTable_typedef(&f.tt, name(&f, "SZ"), sizeT, 0);
    expectQuoted(sz, "'SZ' (aka 'unsigned long')");
    QualType sizeFn = TypeTable_function(&f.tt, sizeT, &sizeT, 1, false, true);
    expectQuoted(
        TypeTable_pointer(&f.tt, sizeFn),
        "'size_t (*)(size_t)' (aka 'unsigned long (*)(unsigned long)')");
    expectQuoted(ulong, "'unsigned long'");
    // A parameter of a qualified typedef keeps it, as Clang spells it: `typedef size_t *const
    // SP;` gives `int (SP)`, `'int (SP)' (aka 'int (unsigned long *const)')`.
    QualType sp = TypeTable_typedef(
        &f.tt, name(&f, "SP"), QualType_withQuals(TypeTable_pointer(&f.tt, sizeT), QUAL_CONST), 0);
    QualType intT = builtin(&f, TY_INT);
    QualType spFn = TypeTable_function(&f.tt, intT, &sp, 1, false, true);
    expectPrint(spFn, "int (SP)");
    expectQuoted(spFn, "'int (SP)' (aka 'int (unsigned long *const)')");
    TEST_ASSERT(
        QualType_equals(FunctionType_param(spFn, 0), TypeTable_pointer(&f.tt, ulong)),
        "the canonical parameter is unsigned long *");

    // A typedef of a tag gets an aka; the one that names an anonymous record does not.
    QualType s = TypeTable_newRecord(&f.tt, false, name(&f, "S"));
    expectQuoted(TypeTable_typedef(&f.tt, name(&f, "S"), s, 0), "'S' (aka 'struct S')");
    QualType anon = TypeTable_newRecord(&f.tt, false, NULL);
    QualType t = TypeTable_typedef(&f.tt, name(&f, "T"), anon, 0);
    expectQuoted(TypeTable_pointer(&f.tt, t), "'T *' (aka 'struct (unnamed struct) *')");
    TagType_setTypedefName(anon, name(&f, "T"));
    expectQuoted(TypeTable_pointer(&f.tt, t), "'T *'");
    expectQuoted(TypeTable_typedef(&f.tt, name(&f, "T2"), anon, 0), "'T2' (aka 'T')");
    TypeFixture_done(&f);
  }
}

/// A typedef with the attribute `warn_unused_result` is another one than that of the same name
/// without it; what is declared with either stands for the same type.
static void testWarnedTypedef(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  QualType plain = TypeTable_typedef(&f.tt, name(&f, "T"), intT, 0);
  QualType warned = TypeTable_warnedTypedef(&f.tt, name(&f, "T"), intT, 0);
  TEST_ASSERT(!QualType_equals(plain, warned), "two typedefs");
  TEST_ASSERT(QualType_isSame(plain, warned), "of the same type");
  TEST_ASSERT(
      QualType_equals(warned, TypeTable_warnedTypedef(&f.tt, name(&f, "T"), intT, 0)),
      "one per name and type");
  TEST_ASSERT(!QualType_warnsIfUnused(intT) && !QualType_warnsIfUnused(plain), "without it");
  TEST_ASSERT(QualType_warnsIfUnused(warned), "with it");
  TEST_ASSERT(QualType_warnsIfUnused(QualType_withQuals(warned, QUAL_CONST)), "qualified");
  expectQuoted(warned, "'T' (aka 'int')");

  // What stands for it has it too, but not what is made of it.
  TEST_ASSERT(
      QualType_warnsIfUnused(TypeTable_typedef(&f.tt, name(&f, "U"), warned, 0)),
      "a typedef of the typedef");
  TEST_ASSERT(
      QualType_warnsIfUnused(TypeTable_typeof(&f.tt, TypeTable_typeof(&f.tt, warned))),
      "`__typeof__(__typeof__(T))`");
  TEST_ASSERT(!QualType_warnsIfUnused(TypeTable_typeof(&f.tt, plain)), "`__typeof__` without it");
  TEST_ASSERT(!QualType_warnsIfUnused(TypeTable_pointer(&f.tt, warned)), "a pointer to it");
  TEST_ASSERT(!QualType_warnsIfUnused(QualType_canonical(warned)), "the canonical type");

  // It stays where the alignment of the typedef does not.
  QualType volatileInt = QualType_withQuals(intT, QUAL_VOLATILE);
  QualType array = TypeTable_warnedTypedef(
      &f.tt, name(&f, "A"), TypeTable_array(&f.tt, volatileInt, ARRAY_BOUND_CONSTANT, 3, NULL), 16);
  QualType constArray = TypeTable_declaredQualified(&f.tt, array, QUAL_CONST);
  TEST_ASSERT(QualType_alignedAttr(array) == 16 && !QualType_alignedAttr(constArray), "`const A`");
  TEST_ASSERT(QualType_warnsIfUnused(constArray), "`const A` has the attribute");
  TypeFixture_done(&f);
}

/// A typedef with an `aligned` attribute: its own alignment, the underlying size, a canonical
/// TY_ALIGNED type.
static void testAlignedTypedef(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  QualType i1 = TypeTable_typedef(&f.tt, name(&f, "I1"), intT, 1);
  QualType i16 = TypeTable_typedef(&f.tt, name(&f, "I16"), intT, 16);
  TEST_ASSERT(hasLayout(i1, 4, 1), "aligned(1): 4/1");
  TEST_ASSERT(hasLayout(i16, 4, 16), "aligned(16): 4/16");
  QualType c1 = QualType_canonical(i1);
  TEST_ASSERT(QualType_typeKind(c1) == TY_ALIGNED, "the canonical type is TY_ALIGNED");
  TEST_ASSERT(QualType_kind(c1) == TY_INT, "over int");
  TEST_ASSERT(!QualType_equals(c1, intT), "which is not int");
  TEST_ASSERT(!QualType_equals(c1, QualType_canonical(i16)), "one per alignment");
  TEST_ASSERT(QualType_isSame(i1, intT), "but the same type");
  TEST_ASSERT(QualType_isSame(i1, i16), "two alignments of one type");
  TEST_ASSERT(
      QualType_alignedAttr(i1) == 1 && QualType_alignedAttr(i16) == 16,
      "the attribute's alignment");
  TEST_ASSERT(QualType_alignedAttr(intT) == 0, "int has no attribute");
  TEST_ASSERT(hasLayout(c1, 4, 1), "the canonical type keeps the layout");
  expectQuoted(i16, "'I16' (aka 'int')");
  expectPrint(c1, "int");

  // Unique per underlying type and alignment.
  QualType j16 = TypeTable_typedef(&f.tt, name(&f, "J16"), intT, 16);
  TEST_ASSERT(
      QualType_equals(QualType_canonical(j16), QualType_canonical(i16)),
      "one TY_ALIGNED type per type and alignment");
  // A typedef of the aligned typedef keeps it; a new attribute replaces it.
  QualType k = TypeTable_typedef(&f.tt, name(&f, "K"), i16, 0);
  TEST_ASSERT(hasLayout(k, 4, 16), "a typedef of I16 keeps 16");
  QualType k8 = TypeTable_typedef(&f.tt, name(&f, "K8"), i16, 8);
  TEST_ASSERT(hasLayout(k8, 4, 8), "aligned(8) on a typedef of I16 gives 8");
  TEST_ASSERT(QualType_kind(QualType_canonical(k8)) == TY_INT, "over int, not over I16");

  // A qualified underlying type: the qualifier is beside the TY_ALIGNED type.
  QualType ci = TypeTable_typedef(&f.tt, name(&f, "CI"), QualType_withQuals(intT, QUAL_CONST), 2);
  TEST_ASSERT(QualType_quals(ci) == QUAL_CONST, "const int aligned(2) is const");
  TEST_ASSERT(
      QualType_isSame(
          ci, QualType_withQuals(TypeTable_typedef(&f.tt, name(&f, "I2"), intT, 2), QUAL_CONST)),
      "const outside or inside the aligned typedef is the same type");
  TypeFixture_done(&f);
}

/// The alignment of an aligned typedef is kept through qualifiers, arrays and pointees.
static void testAlignedKept(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  QualType i1 = TypeTable_typedef(&f.tt, name(&f, "I"), intT, 1);
  QualType ci1 = QualType_withQuals(i1, QUAL_CONST);
  TEST_ASSERT(hasLayout(ci1, 4, 1), "const I is 4/1");
  TEST_ASSERT(QualType_quals(ci1) == QUAL_CONST, "const I is const");
  QualType arr = TypeTable_array(&f.tt, i1, ARRAY_BOUND_CONSTANT, 2, NULL);
  TEST_ASSERT(hasLayout(arr, 8, 1), "I[2] is 8/1");
  TEST_ASSERT(QualType_alignedAttr(ArrayType_element(arr)) == 1, "the element keeps aligned(1)");
  QualType carr = QualType_canonical(arr);
  TEST_ASSERT(hasLayout(carr, 8, 1), "the canonical I[2] is 8/1");
  TEST_ASSERT(
      QualType_isSame(arr, TypeTable_array(&f.tt, intT, ARRAY_BOUND_CONSTANT, 2, NULL)),
      "I[2] is int[2], alignment aside");
  QualType p = TypeTable_pointer(&f.tt, i1);
  TEST_ASSERT(QualType_isSame(p, TypeTable_pointer(&f.tt, intT)), "I * is int *");
  TEST_ASSERT(QualType_alignOf(PointerType_pointee(p)) == 1, "the pointee keeps aligned(1)");
  expectQuoted(p, "'I *' (aka 'int *')");

  // An aligned array typedef: a qualifier goes to the element, the alignment stays.
  QualType a4 = TypeTable_typedef(
      &f.tt, name(&f, "A4"), TypeTable_array(&f.tt, intT, ARRAY_BOUND_CONSTANT, 4, NULL), 32);
  QualType ca4 = QualType_canonical(QualType_withQuals(a4, QUAL_CONST));
  TEST_ASSERT(
      QualType_typeKind(ca4) == TY_ALIGNED && QualType_kind(ca4) == TY_ARRAY,
      "const A4 is an aligned array");
  TEST_ASSERT(hasLayout(ca4, 16, 32), "const A4 is 16/32");
  TEST_ASSERT(QualType_quals(ArrayType_element(ca4)) == QUAL_CONST, "of const int");
  TEST_ASSERT(
      QualType_equals(ca4, QualType_canonical(QualType_withQuals(a4, QUAL_CONST))),
      "the canonical form is unique");
  TypeFixture_done(&f);
}

/// Each variable length array is a type of its own.
static void testVla(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  int e1 = 0, e2 = 0;
  QualType v1 = TypeTable_array(&f.tt, intT, ARRAY_BOUND_VARIABLE, 0, &e1);
  QualType v2 = TypeTable_array(&f.tt, intT, ARRAY_BOUND_VARIABLE, 0, &e2);
  QualType v1again = TypeTable_array(&f.tt, intT, ARRAY_BOUND_VARIABLE, 0, &e1);
  TEST_ASSERT(!QualType_equals(v1, v2) && !QualType_isSame(v1, v2), "two VLAs differ");
  TEST_ASSERT(!QualType_isSame(v1, v1again), "each call makes a new VLA");
  TEST_ASSERT(
      !QualType_hasConstantSize(v1) && !QualType_hasConstantSize(v2), "a VLA has no constant size");
  TEST_ASSERT(QualType_isComplete(v1), "a VLA is complete");
  TEST_ASSERT(
      ArrayType_sizeExpr(v1) == &e1 && ArrayType_sizeExpr(v2) == &e2, "each holds its expression");
  TEST_ASSERT(QualType_alignOf(v1) == 4, "a VLA has its element's alignment");

  // Qualified and canonical forms of one VLA are stable.
  QualType cv1 = QualType_withQuals(v1, QUAL_CONST);
  TEST_ASSERT(
      QualType_equals(cv1, QualType_withQuals(v1, QUAL_CONST)),
      "the const form of a VLA is unique");
  TEST_ASSERT(ArrayType_sizeExpr(cv1) == &e1, "the const form keeps the expression");
  TEST_ASSERT(
      !QualType_isSame(cv1, QualType_withQuals(v2, QUAL_CONST)),
      "the const forms of two VLAs differ");
  QualType vt = TypeTable_typedef(&f.tt, name(&f, "V"), v1, 0);
  QualType cvt = QualType_withQuals(vt, QUAL_CONST);
  TEST_ASSERT(QualType_isSame(cvt, cv1), "const V is the const form of the VLA");
  QualType sv = TypeTable_array(
      &f.tt, TypeTable_typedef(&f.tt, name(&f, "J"), intT, 0), ARRAY_BOUND_VARIABLE, 0, &e1);
  TEST_ASSERT(
      QualType_equals(QualType_canonical(sv), QualType_canonical(sv)),
      "the canonical form of a VLA of sugar is unique");
  TEST_ASSERT(ArrayType_sizeExpr(QualType_canonical(sv)) == &e1, "and keeps the expression");
  TypeFixture_done(&f);
}

/// Types made of variable length arrays.
static void testVlaNested(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  int e = 0;
  QualType vla = TypeTable_array(&f.tt, intT, ARRAY_BOUND_VARIABLE, 0, &e);
  QualType p = TypeTable_pointer(&f.tt, vla);
  TEST_ASSERT(QualType_hasConstantSize(p) && hasLayout(p, 8, 8), "a pointer to a VLA is 8/8");
  TEST_ASSERT(!QualType_hasConstantSize(PointerType_pointee(p)), "its pointee is a VLA");
  QualType star = TypeTable_array(&f.tt, intT, ARRAY_BOUND_STAR, 0, NULL);
  QualType outer = TypeTable_array(&f.tt, star, ARRAY_BOUND_CONSTANT, 3, NULL);
  TEST_ASSERT(!QualType_hasConstantSize(star), "int[*] has no constant size");
  TEST_ASSERT(!QualType_hasConstantSize(outer), "an array of int[*] has no constant size");
  TEST_ASSERT(QualType_isComplete(star), "int[*] is complete");
  TEST_ASSERT(
      QualType_equals(star, TypeTable_array(&f.tt, intT, ARRAY_BOUND_STAR, 0, NULL)),
      "int[*] is unique");
  expectPrint(outer, "int[3][*]");
  QualType unknown = TypeTable_array(&f.tt, intT, ARRAY_BOUND_UNKNOWN, 0, NULL);
  TEST_ASSERT(!QualType_isComplete(unknown), "int[] is incomplete");
  TEST_ASSERT(QualType_alignOf(unknown) == 4, "int[] has int's alignment");
  TEST_ASSERT(!QualType_hasConstantSize(unknown), "int[] has no size");
  TEST_ASSERT(
      hasLayout(TypeTable_array(&f.tt, intT, ARRAY_BOUND_CONSTANT, 5, NULL), 20, 4),
      "int[5] is 20/4");
  TypeFixture_done(&f);
}

/// Records and enumerations are unique by identity, and made incomplete.
static void testRecords(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  QualType s1 = TypeTable_newRecord(&f.tt, false, name(&f, "S"));
  QualType s2 = TypeTable_newRecord(&f.tt, false, name(&f, "S"));
  QualType e = TypeTable_newEnum(&f.tt, name(&f, "E"));
  QualType u = TypeTable_newRecord(&f.tt, true, name(&f, "U"));
  TEST_ASSERT(!QualType_isSame(s1, s2), "two records with one tag are two types");
  TEST_ASSERT(!QualType_isSame(s1, e), "a record and an enumeration differ");
  TEST_ASSERT(
      !QualType_isComplete(s1) && !QualType_isComplete(e) && !QualType_isComplete(u),
      "made incomplete");
  TEST_ASSERT(!QualType_hasConstantSize(s1), "an incomplete record has no size");
  TEST_ASSERT(
      QualType_kind(s1) == TY_STRUCT && QualType_kind(u) == TY_UNION && QualType_kind(e) == TY_ENUM,
      "the kinds");
  expectPrint(s1, "struct S");
  expectPrint(e, "enum E");
  expectPrint(u, "union U");
  expectQuoted(s1, "'struct S'");
  expectPrint(
      QualType_withQuals(
          TypeTable_pointer(&f.tt, QualType_withQuals(s1, QUAL_CONST)), QUAL_CONST | QUAL_VOLATILE),
      "const struct S *const volatile");
  expectPrint(TypeTable_newRecord(&f.tt, false, NULL), "struct (unnamed struct)");
  expectPrint(TypeTable_newRecord(&f.tt, true, NULL), "union (unnamed union)");
  expectPrint(TypeTable_newEnum(&f.tt, NULL), "enum (unnamed enum)");
  TypeFixture_done(&f);
}

/// The expected shape of __builtin_va_list on one target.
typedef struct VaListRow {
  /// The target.
  const char *target;
  /// The size and alignment of __builtin_va_list.
  unsigned size, align;
  /// How Clang spells its canonical type.
  const char *canonical;
  /// The tag of the record, or NULL for none.
  const char *tag;
  /// The number of members of the record.
  size_t memberCount;
  /// The members' names.
  const char *names[5];
  /// The members' types.
  const char *types[5];
  /// The members' byte offsets.
  unsigned offsets[5];
} VaListRow;

/// __builtin_va_list on each target.
static const VaListRow kVaListRows[] = {
    {"x86_64-linux-gnu",
     24,
     8,
     "struct __va_list_tag[1]",
     "__va_list_tag",
     4,
     {"gp_offset", "fp_offset", "overflow_arg_area", "reg_save_area"},
     {"unsigned int", "unsigned int", "void *", "void *"},
     {0, 4, 8, 16}},
    {"aarch64-linux-gnu",
     32,
     8,
     "struct __va_list",
     "__va_list",
     5,
     {"__stack", "__gr_top", "__vr_top", "__gr_offs", "__vr_offs"},
     {"void *", "void *", "void *", "int", "int"},
     {0, 8, 16, 24, 28}},
    {"arm64-apple-macos", 8, 8, "char *", NULL, 0, {NULL}, {NULL}, {0}},
    {"x86_64-apple-macos",
     24,
     8,
     "struct __va_list_tag[1]",
     "__va_list_tag",
     4,
     {"gp_offset", "fp_offset", "overflow_arg_area", "reg_save_area"},
     {"unsigned int", "unsigned int", "void *", "void *"},
     {0, 4, 8, 16}},
};

/// __builtin_va_list: its size, alignment, shape and members, and the typedefs of __int128.
static void testVaList(void) {
  for (size_t ri = 0; ri < sizeof(kVaListRows) / sizeof(kVaListRows[0]); ++ri) {
    const VaListRow *row = &kVaListRows[ri];
    TypeFixture f;
    TypeFixture_init(&f, row->target);
    QualType va = TypeTable_vaList(&f.tt);
    TEST_ASSERT(QualType_equals(va, TypeTable_vaList(&f.tt)), "made once");
    TEST_ASSERT(QualType_typeKind(va) == TY_TYPEDEF, "a typedef");
    TEST_ASSERT(hasLayout(va, row->size, row->align), "the measured size and alignment");
    expectPrint(va, "__builtin_va_list");
    expectQuoted(va, "'__builtin_va_list'");
    expectQuoted(TypeTable_pointer(&f.tt, va), "'__builtin_va_list *'");
    expectPrint(QualType_canonical(va), row->canonical);
    if (row->tag) {
      QualType rec = va;
      if (QualType_kind(va) == TY_ARRAY) {
        TEST_ASSERT(
            ArrayType_bound(va) == ARRAY_BOUND_CONSTANT && ArrayType_size(va) == 1,
            "an array of one");
        rec = ArrayType_element(va);
      }
      TEST_ASSERT(QualType_kind(rec) == TY_STRUCT, "a structure");
      TEST_ASSERT(QualType_isComplete(rec), "complete");
      const UniqString *tag = TagType_tag(rec);
      TEST_ASSERT(tag && strcmp(tag->data, row->tag) == 0, "the tag");
      TEST_ASSERT(tag != name(&f, row->tag), "the tag is not a program's identifier");
      TEST_ASSERT(RecordType_memberCount(rec) == row->memberCount, "the number of members");
      for (size_t i = 0; i < row->memberCount; ++i) {
        const RecordMember *m = RecordType_member(rec, i);
        TEST_ASSERT(
            m->name == name(&f, row->names[i]), "the member's name is a program's identifier");
        TEST_ASSERT(
            RecordType_memberBitOffset(rec, i) == 8u * row->offsets[i], "the member's offset");
        expectPrint(m->type, row->types[i]);
      }
    } else {
      TEST_ASSERT(QualType_kind(va) == TY_POINTER, "a pointer");
    }

    QualType i128 = TypeTable_int128Typedef(&f.tt, false);
    QualType u128 = TypeTable_int128Typedef(&f.tt, true);
    TEST_ASSERT(hasLayout(i128, 16, 16) && hasLayout(u128, 16, 16), "16/16");
    TEST_ASSERT(
        QualType_kind(i128) == TY_INT128 && QualType_kind(u128) == TY_UINT128,
        "over __int128 and unsigned __int128");
    expectQuoted(i128, "'__int128_t' (aka '__int128')");
    expectQuoted(u128, "'__uint128_t' (aka 'unsigned __int128')");
    TEST_ASSERT(QualType_equals(i128, TypeTable_int128Typedef(&f.tt, false)), "made once");
    TypeFixture_done(&f);
  }
}

/// Spellings of declarators, as Clang gives them.
static void testPrint(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  QualType charT = builtin(&f, TY_CHAR);
  QualType intOfChar = TypeTable_function(&f.tt, intT, &charT, 1, false, true);
  expectPrint(TypeTable_pointer(&f.tt, intOfChar), "int (*)(char)");
  QualType charPtrConst = QualType_withQuals(TypeTable_pointer(&f.tt, charT), QUAL_CONST);
  expectPrint(TypeTable_pointer(&f.tt, charPtrConst), "char *const *");
  QualType int3 = TypeTable_array(&f.tt, intT, ARRAY_BOUND_CONSTANT, 3, NULL);
  expectPrint(int3, "int[3]");
  expectPrint(TypeTable_pointer(&f.tt, int3), "int (*)[3]");
  expectPrint(
      TypeTable_pointer(&f.tt, TypeTable_newRecord(&f.tt, false, name(&f, "S"))), "struct S *");
  expectPrint(TypeTable_array(&f.tt, intT, ARRAY_BOUND_STAR, 0, NULL), "int[*]");
  expectPrint(TypeTable_array(&f.tt, intT, ARRAY_BOUND_UNKNOWN, 0, NULL), "int[]");

  // More declarators, each checked against Clang 18.
  QualType intVoid = TypeTable_function(&f.tt, intT, NULL, 0, false, true);
  QualType pf = TypeTable_pointer(&f.tt, intVoid);
  expectPrint(TypeTable_pointer(&f.tt, pf), "int (**)(void)");
  expectPrint(TypeTable_pointer(&f.tt, QualType_withQuals(pf, QUAL_CONST)), "int (*const *)(void)");
  QualType ppfConst = QualType_withQuals(TypeTable_pointer(&f.tt, pf), QUAL_CONST);
  QualType arr2 = TypeTable_array(&f.tt, ppfConst, ARRAY_BOUND_CONSTANT, 2, NULL);
  expectPrint(TypeTable_pointer(&f.tt, arr2), "int (**const (*)[2])(void)");
  QualType longT = builtin(&f, TY_LONG);
  QualType voidOfLong = TypeTable_function(&f.tt, builtin(&f, TY_VOID), &longT, 1, false, true);
  QualType retFp =
      TypeTable_function(&f.tt, TypeTable_pointer(&f.tt, voidOfLong), &intT, 1, false, true);
  expectPrint(TypeTable_pointer(&f.tt, TypeTable_pointer(&f.tt, retFp)), "void (*(**)(int))(long)");
  QualType cvInt = QualType_withQuals(intT, QUAL_CONST | QUAL_VOLATILE);
  QualType restrictPtr = QualType_withQuals(TypeTable_pointer(&f.tt, cvInt), QUAL_RESTRICT);
  expectPrint(TypeTable_pointer(&f.tt, restrictPtr), "const volatile int *restrict *");
  QualType ptrArr =
      TypeTable_array(&f.tt, TypeTable_pointer(&f.tt, intT), ARRAY_BOUND_CONSTANT, 3, NULL);
  expectPrint(TypeTable_pointer(&f.tt, TypeTable_pointer(&f.tt, ptrArr)), "int *(**)[3]");
  QualType variadic = TypeTable_function(&f.tt, intT, &intT, 1, true, true);
  expectPrint(TypeTable_pointer(&f.tt, variadic), "int (*)(int, ...)");
  expectPrint(TypeTable_complex(&f.tt, TY_FLOAT), "_Complex float");
  expectPrint(TypeTable_complex(&f.tt, TY_UCHAR), "_Complex unsigned char");
  expectPrint(TypeTable_complex(&f.tt, TY_LDOUBLE), "_Complex long double");
  expectPrint(builtin(&f, TY_UINT128), "unsigned __int128");
  expectPrint(builtin(&f, TY_BOOL), "_Bool");
  expectPrint(builtin(&f, TY_SCHAR), "signed char");
  expectPrint(builtin(&f, TY_ULLONG), "unsigned long long");
  QualType fnT = TypeTable_typedef(&f.tt, name(&f, "F"), intOfChar, 0);
  QualType ppF = TypeTable_pointer(&f.tt, TypeTable_pointer(&f.tt, fnT));
  expectQuoted(ppF, "'F **' (aka 'int (**)(char)')");
  int e = 0;
  QualType vla = TypeTable_array(&f.tt, intT, ARRAY_BOUND_VARIABLE, 0, &e);
  expectPrint(TypeTable_pointer(&f.tt, vla), "int (*)[*]");
  // With a printer of size expressions, the bound of a variable length array is its expression
  // (`[*]` stays `[*]`), in the canonical spelling too.
  char ctx[] = "ctx";
  TypeTable_setSizeExprPrinter(&f.tt, printFakeSizeExpr, ctx);
  QualType vla2 = TypeTable_array(&f.tt, intT, ARRAY_BOUND_VARIABLE, 0, &e);
  QualType star2 = TypeTable_array(&f.tt, vla2, ARRAY_BOUND_STAR, 0, NULL);
  expectPrint(TypeTable_pointer(&f.tt, star2), "int (*)[*][expr 0 ctx]");
  expectPrint(TypeTable_pointer(&f.tt, vla), "int (*)[expr 0 ctx]");
  QualType iT = TypeTable_typedef(&f.tt, name(&f, "I"), intT, 0);
  QualType vlaOfI = TypeTable_array(&f.tt, iT, ARRAY_BOUND_VARIABLE, 0, &e);
  expectQuoted(TypeTable_pointer(&f.tt, vlaOfI), "'I (*)[expr 0 ctx]' (aka 'int (*)[expr 0 ctx]')");
  TypeTable_setSizeExprPrinter(&f.tt, NULL, NULL);
  expectPrint(TypeTable_pointer(&f.tt, vla), "int (*)[*]");

  // `_Float16` and block pointers, as Clang 18 spells them.
  QualType half = builtin(&f, TY_FLOAT16);
  expectPrint(half, "_Float16");
  expectPrint(TypeTable_complex(&f.tt, TY_FLOAT16), "_Complex _Float16");
  expectPrint(TypeTable_pointer(&f.tt, half), "_Float16 *");
  QualType voidOfInt = TypeTable_function(&f.tt, builtin(&f, TY_VOID), &intT, 1, false, true);
  QualType blk = TypeTable_blockPointer(&f.tt, voidOfInt);
  expectPrint(blk, "void (^)(int)");
  expectPrint(TypeTable_blockPointer(&f.tt, variadic), "int (^)(int, ...)");
  QualType doubleT = builtin(&f, TY_DOUBLE);
  QualType voidOfDouble = TypeTable_function(&f.tt, builtin(&f, TY_VOID), &doubleT, 1, false, true);
  QualType retBlk =
      TypeTable_function(&f.tt, TypeTable_blockPointer(&f.tt, voidOfDouble), &intT, 1, false, true);
  expectPrint(TypeTable_blockPointer(&f.tt, retBlk), "void (^(^)(int))(double)");
  QualType retFp2 =
      TypeTable_function(&f.tt, TypeTable_pointer(&f.tt, intOfChar), NULL, 0, false, true);
  expectPrint(TypeTable_blockPointer(&f.tt, retFp2), "int (*(^)(void))(char)");
  QualType blkVoid = TypeTable_blockPointer(&f.tt, intVoid);
  expectPrint(TypeTable_pointer(&f.tt, blkVoid), "int (^*)(void)");
  QualType constBlk = QualType_withQuals(TypeTable_blockPointer(&f.tt, intOfChar), QUAL_CONST);
  expectPrint(constBlk, "int (^const)(char)");
  expectPrint(TypeTable_pointer(&f.tt, constBlk), "int (^const *)(char)");
  expectPrint(TypeTable_array(&f.tt, blkVoid, ARRAY_BOUND_CONSTANT, 4, NULL), "int (^[4])(void)");
  QualType bT = TypeTable_typedef(&f.tt, name(&f, "B"), blk, 0);
  expectQuoted(bT, "'B' (aka 'void (^)(int)')");
  expectPrint(TypeTable_blockPointer(&f.tt, fnT), "F ^");
  TypeFixture_done(&f);
}

/// The accessors give the components a type was made of, canonical.
static void testAccessors(void) {
  TypeFixture f;
  TypeFixture_init(&f, "aarch64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  QualType sizeT = TypeTable_typedef(&f.tt, name(&f, "size_t"), builtin(&f, TY_ULONG), 0);
  QualType constSizeT = QualType_withQuals(sizeT, QUAL_CONST);

  QualType p = TypeTable_pointer(&f.tt, constSizeT);
  TEST_ASSERT(QualType_kind(p) == TY_POINTER, "a pointer");
  TEST_ASSERT(
      QualType_equals(
          PointerType_pointee(p), QualType_withQuals(builtin(&f, TY_ULONG), QUAL_CONST)),
      "the pointee, canonical");
  QualType pt = TypeTable_typedef(&f.tt, name(&f, "P"), p, 0);
  TEST_ASSERT(
      QualType_equals(PointerType_pointee(pt), PointerType_pointee(p)), "through a typedef");

  QualType sizes = TypeTable_array(&f.tt, sizeT, ARRAY_BOUND_UNKNOWN, 0, NULL);
  QualType named = TypeTable_typedef(&f.tt, name(&f, "Sizes"), sizes, 0);
  QualType constNamed = {named.type, QUAL_CONST};
  TEST_ASSERT(
      QualType_equals(ArrayType_element(sizes), builtin(&f, TY_ULONG)), "the element, canonical");
  TEST_ASSERT(QualType_equals(ArrayType_elementAsWritten(sizes), sizeT), "the element as written");
  TEST_ASSERT(
      QualType_equals(ArrayType_elementAsWritten(constNamed), constSizeT),
      "the element as written, through a qualified typedef");
  TEST_ASSERT(
      QualType_equals(
          ArrayType_elementAsWritten(TypeTable_typedef(&f.tt, name(&f, "Al"), constNamed, 64)),
          constSizeT),
      "the element as written, through an aligned typedef");

  QualType fn = TypeTable_function(&f.tt, sizeT, &constSizeT, 1, true, true);
  TEST_ASSERT(QualType_kind(fn) == TY_FUNCTION, "a function");
  TEST_ASSERT(QualType_equals(FunctionType_return(fn), builtin(&f, TY_ULONG)), "the return type");
  TEST_ASSERT(FunctionType_paramCount(fn) == 1, "one parameter");
  TEST_ASSERT(
      QualType_equals(FunctionType_param(fn, 0), builtin(&f, TY_ULONG)),
      "the parameter, canonical and unqualified");
  TEST_ASSERT(FunctionType_isVariadic(fn) && FunctionType_isPrototyped(fn), "variadic, prototyped");

  int e = 0;
  QualType c = TypeTable_array(&f.tt, sizeT, ARRAY_BOUND_CONSTANT, 7, NULL);
  QualType u = TypeTable_array(&f.tt, sizeT, ARRAY_BOUND_UNKNOWN, 0, NULL);
  QualType s = TypeTable_array(&f.tt, sizeT, ARRAY_BOUND_STAR, 0, NULL);
  QualType v = TypeTable_array(&f.tt, sizeT, ARRAY_BOUND_VARIABLE, 0, &e);
  const QualType arrays[4] = {c, u, s, v};
  const ArrayBound bounds[4] = {
      ARRAY_BOUND_CONSTANT, ARRAY_BOUND_UNKNOWN, ARRAY_BOUND_STAR, ARRAY_BOUND_VARIABLE};
  for (unsigned i = 0; i < 4; ++i) {
    TEST_ASSERT(QualType_kind(arrays[i]) == TY_ARRAY, "an array");
    TEST_ASSERT(ArrayType_bound(arrays[i]) == bounds[i], "the bound");
    TEST_ASSERT(
        QualType_equals(ArrayType_element(arrays[i]), builtin(&f, TY_ULONG)),
        "the element, canonical");
    TEST_ASSERT(ArrayType_size(arrays[i]) == (i == 0 ? 7u : 0u), "the size");
    TEST_ASSERT(ArrayType_sizeExpr(arrays[i]) == (i == 3 ? &e : NULL), "the expression");
  }
  TEST_ASSERT(hasLayout(c, 56, 8), "size_t[7] is 56/8");
  // The qualifiers on a typedef of an array go to the element.
  QualType a3 = TypeTable_typedef(&f.tt, name(&f, "A3"), c, 0);
  TEST_ASSERT(
      QualType_equals(
          ArrayType_element(QualType_withQuals(a3, QUAL_CONST)),
          QualType_withQuals(builtin(&f, TY_ULONG), QUAL_CONST)),
      "the element of const A3, const");

  QualType rec = TypeTable_newRecord(&f.tt, true, name(&f, "U"));
  TEST_ASSERT(TagType_tag(rec) == name(&f, "U"), "the tag");
  TEST_ASSERT(
      TagType_tag(TypeTable_typedef(&f.tt, name(&f, "UT"), rec, 0)) == name(&f, "U"),
      "the tag through a typedef");
  TEST_ASSERT(TagType_tag(TypeTable_newEnum(&f.tt, NULL)) == NULL, "no tag");
  TEST_ASSERT(
      QualType_quals(QualType_withQuals(intT, QUAL_VOLATILE)) == QUAL_VOLATILE, "the qualifiers");
  TypeFixture_done(&f);
}

/// The types made so far by testDegenerateHash(), each a distinct type.
typedef struct DistinctTypes {
  /// The types.
  QualType types[64];
  /// Their number.
  unsigned count;
} DistinctTypes;

/// Make sure that \p t is the same object as \p again and differs from every type seen so far,
/// then add it to them.
///
/// \param d The types seen so far.
/// \param t A type.
/// \param again The same type, asked for again.
/// \param what What the type is.
static void expectDistinct(DistinctTypes *d, QualType t, QualType again, const char *what) {
  if (!QualType_equals(t, again)) {
    printf("  %s\n", what);
    TEST_FAIL("asking twice gives the same type");
  }
  for (unsigned i = 0; i < d->count; ++i) {
    if (QualType_equals(d->types[i], t)) {
      printf("  %s\n", what);
      TEST_FAIL("a type of another structure is another type");
    }
  }
  TEST_ASSERT(d->count < sizeof(d->types) / sizeof(d->types[0]), "room for the type");
  d->types[d->count++] = t;
}

/// With every structure hash on one key, the table still tells the structures apart: each part
/// of each kind's structure makes another type.
static void testDegenerateHash(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  TypeTable_setDegenerateHash(&f.tt);
  TypeTable *tt = &f.tt;
  DistinctTypes d;
  d.count = 0;
  QualType intT = builtin(&f, TY_INT);
  QualType longT = builtin(&f, TY_LONG);
  QualType constInt = QualType_withQuals(intT, QUAL_CONST);

  // Pointers: the pointee and its qualifiers.
  QualType pInt = TypeTable_pointer(tt, intT);
  expectDistinct(&d, pInt, TypeTable_pointer(tt, intT), "int *");
  expectDistinct(&d, TypeTable_pointer(tt, constInt), TypeTable_pointer(tt, constInt), "const *");
  expectDistinct(&d, TypeTable_pointer(tt, longT), TypeTable_pointer(tt, longT), "long *");

  // Arrays: the element, the bound, the size, the variable length array they are a form of.
  static const struct {
    ArrayBound bound;
    uint64_t size;
  } kArrays[4] = {
      {ARRAY_BOUND_CONSTANT, 3},
      {ARRAY_BOUND_CONSTANT, 4},
      {ARRAY_BOUND_UNKNOWN, 0},
      {ARRAY_BOUND_STAR, 0},
  };
  for (unsigned i = 0; i < 4; ++i) {
    QualType a = TypeTable_array(tt, intT, kArrays[i].bound, kArrays[i].size, NULL);
    QualType again = TypeTable_array(tt, intT, kArrays[i].bound, kArrays[i].size, NULL);
    expectDistinct(&d, a, again, "an array of int");
  }
  QualType a3l = TypeTable_array(tt, longT, ARRAY_BOUND_CONSTANT, 3, NULL);
  expectDistinct(&d, a3l, TypeTable_array(tt, longT, ARRAY_BOUND_CONSTANT, 3, NULL), "long[3]");
  int e1 = 0, e2 = 0;
  QualType v1 = TypeTable_array(tt, intT, ARRAY_BOUND_VARIABLE, 0, &e1);
  QualType v2 = TypeTable_array(tt, intT, ARRAY_BOUND_VARIABLE, 0, &e2);
  expectDistinct(&d, v1, v1, "int[e1]");
  expectDistinct(&d, v2, v2, "int[e2]");
  QualType cv1 = QualType_withQuals(v1, QUAL_CONST);
  expectDistinct(&d, cv1, QualType_withQuals(v1, QUAL_CONST), "const int[e1]");
  expectDistinct(&d, QualType_withQuals(v2, QUAL_CONST), QualType_withQuals(v2, QUAL_CONST), "e2");

  // The marks of an error: the type and the error.
  for (TypeError error = TYPE_ERROR_CONTAINED; error <= TYPE_ERROR_LASTING; ++error) {
    expectDistinct(
        &d, TypeTable_withError(tt, intT, error), TypeTable_withError(tt, intT, error), "int");
    expectDistinct(
        &d, TypeTable_withError(tt, longT, error), TypeTable_withError(tt, longT, error), "long");
  }

  // Functions: the return type, the parameters, `...`, the prototype.
  const QualType two[2] = {intT, intT}, intLong[2] = {intT, longT};
  QualType fn[7], again[7];
  for (unsigned i = 0; i < 2; ++i) {
    QualType *out = i ? again : fn;
    out[0] = TypeTable_function(tt, intT, two, 1, false, true);
    out[1] = TypeTable_function(tt, longT, two, 1, false, true);
    out[2] = TypeTable_function(tt, intT, &longT, 1, false, true);
    out[3] = TypeTable_function(tt, intT, two, 1, true, true);
    out[4] = TypeTable_function(tt, intT, NULL, 0, false, true);
    out[5] = TypeTable_function(tt, intT, NULL, 0, false, false);
    out[6] = TypeTable_function(tt, intT, intLong, 2, false, true);
  }
  for (unsigned i = 0; i < 7; ++i)
    expectDistinct(&d, fn[i], again[i], "a function type");
  expectDistinct(
      &d,
      TypeTable_function(tt, intT, two, 2, false, true),
      TypeTable_function(tt, intT, two, 2, false, true),
      "int (int, int)");

  // Typedefs: the name, the underlying type, the alignment; aligned types: the underlying type
  // and the alignment.
  QualType tInt = TypeTable_typedef(tt, name(&f, "T"), intT, 0);
  expectDistinct(&d, tInt, TypeTable_typedef(tt, name(&f, "T"), intT, 0), "T");
  QualType uInt = TypeTable_typedef(tt, name(&f, "U"), intT, 0);
  expectDistinct(&d, uInt, TypeTable_typedef(tt, name(&f, "U"), intT, 0), "U");
  QualType tLong = TypeTable_typedef(tt, name(&f, "T"), longT, 0);
  expectDistinct(&d, tLong, TypeTable_typedef(tt, name(&f, "T"), longT, 0), "T of long");
  QualType t8 = TypeTable_typedef(tt, name(&f, "T"), intT, 8);
  expectDistinct(&d, t8, TypeTable_typedef(tt, name(&f, "T"), intT, 8), "T aligned(8)");
  QualType u8 = TypeTable_typedef(tt, name(&f, "U"), intT, 8);
  expectDistinct(&d, QualType_canonical(t8), QualType_canonical(u8), "int aligned(8)");
  QualType t16 = TypeTable_typedef(tt, name(&f, "T"), intT, 16);
  expectDistinct(&d, QualType_canonical(t16), QualType_canonical(t16), "int aligned(16)");
  QualType l8 = TypeTable_typedef(tt, name(&f, "T"), longT, 8);
  expectDistinct(&d, QualType_canonical(l8), QualType_canonical(l8), "long aligned(8)");
  TypeFixture_done(&f);
}

/// Two tables over one target are independent.
static void testTwoTables(void) {
  TypeFixture a, b;
  TypeFixture_init(&a, "x86_64-linux-gnu");
  TypeFixture_init(&b, "x86_64-linux-gnu");
  QualType pa = TypeTable_pointer(&a.tt, builtin(&a, TY_INT));
  QualType pb = TypeTable_pointer(&b.tt, builtin(&b, TY_INT));
  TEST_ASSERT(pa.type != pb.type, "each table makes its own types");
  TEST_ASSERT(builtin(&a, TY_INT).type != builtin(&b, TY_INT).type, "and its own built-in types");
  TEST_ASSERT(
      TypeTable_vaList(&a.tt).type != TypeTable_vaList(&b.tt).type,
      "and its own __builtin_va_list");
  TypeFixture_done(&a);
  QualType pb2 = TypeTable_pointer(&b.tt, builtin(&b, TY_INT));
  TEST_ASSERT(QualType_equals(pb, pb2), "one table still works after the other is gone");
  expectQuoted(TypeTable_pointer(&b.tt, TypeTable_vaList(&b.tt)), "'__builtin_va_list *'");
  TypeFixture_done(&b);
}

/// Which types are variably modified, and which are arrays of variable length, through sugar,
/// qualifiers and alignments; and chains of pointers and of arrays so long that a walk of one for
/// each of its types does not end.
static void testVariablyModified(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  int e = 0;
  QualType vla = TypeTable_array(&f.tt, intT, ARRAY_BOUND_VARIABLE, 0, &e);
  QualType sugar = TypeTable_typedef(&f.tt, name(&f, "V"), vla, 0);
  QualType aligned = TypeTable_typedef(&f.tt, name(&f, "A"), vla, 16);
  const QualType leaves[] = {vla, sugar, aligned, QualType_withQuals(vla, QUAL_CONST)};
  for (size_t i = 0; i < sizeof(leaves) / sizeof(leaves[0]); ++i) {
    TEST_ASSERT(QualType_isVariablyModified(leaves[i]), "a VLA is variably modified");
    TEST_ASSERT(QualType_isVariableArray(leaves[i]), "and an array of variable length");
    QualType outer = TypeTable_array(&f.tt, leaves[i], ARRAY_BOUND_CONSTANT, 3, NULL);
    TEST_ASSERT(QualType_isVariableArray(outer), "an array of them is one too");
    TEST_ASSERT(QualType_isVariableArray(QualType_canonical(outer)), "its canonical form");
    QualType p = TypeTable_pointer(&f.tt, leaves[i]);
    TEST_ASSERT(QualType_isVariablyModified(p), "a pointer to a VLA");
    TEST_ASSERT(!QualType_isVariableArray(p), "which is no array of variable length");
    TEST_ASSERT(QualType_isVariablyModified(QualType_canonical(p)), "its canonical form");
    TEST_ASSERT(
        QualType_isVariablyModified(QualType_withQuals(p, QUAL_CONST)), "its qualified form");
    QualType a = TypeTable_array(&f.tt, p, ARRAY_BOUND_CONSTANT, 3, NULL);
    TEST_ASSERT(QualType_isVariablyModified(a), "an array of pointers to a VLA");
    TEST_ASSERT(!QualType_isVariableArray(a), "which is not of variable length");
    TEST_ASSERT(
        QualType_isVariablyModified(QualType_withQuals(a, QUAL_CONST)), "its qualified form");
    TEST_ASSERT(
        QualType_isVariablyModified(TypeTable_function(&f.tt, p, NULL, 0, false, false)),
        "a function that returns one");
    QualType open = TypeTable_array(&f.tt, leaves[i], ARRAY_BOUND_UNKNOWN, 0, NULL);
    TEST_ASSERT(QualType_isVariablyModified(open), "an array of unknown length of VLAs");
    TEST_ASSERT(!QualType_isVariableArray(open), "which has no variable length itself");
  }
  QualType param = TypeTable_pointer(&f.tt, vla);
  TEST_ASSERT(
      !QualType_isVariablyModified(TypeTable_function(&f.tt, intT, &param, 1, false, true)),
      "not a function with a parameter of such a type");
  TEST_ASSERT(!QualType_isVariablyModified(intT), "not int");
  // One of constant length of such arrays with its size expression is a type of its own, as in
  // Clang; its qualified form is not another one.
  int two = 0;
  QualType own = TypeTable_array(&f.tt, vla, ARRAY_BOUND_CONSTANT, 2, &two);
  QualType shared = TypeTable_array(&f.tt, vla, ARRAY_BOUND_CONSTANT, 2, NULL);
  TEST_ASSERT(ArrayType_sizeExpr(own) == &two && ArrayType_size(own) == 2, "both are there");
  TEST_ASSERT(!ArrayType_sizeExpr(shared), "none was given");
  TEST_ASSERT(!QualType_isSame(own, shared) && QualType_compatible(own, shared), "compatible");
  TEST_ASSERT(
      !QualType_isSame(own, TypeTable_array(&f.tt, vla, ARRAY_BOUND_CONSTANT, 2, &two)),
      "another one");
  QualType constOwn = QualType_withQuals(own, QUAL_CONST);
  TEST_ASSERT(ArrayType_sizeExpr(constOwn) == &two, "its qualified form has the expression");
  TEST_ASSERT(QualType_isSame(constOwn, QualType_withQuals(own, QUAL_CONST)), "and is one type");
  TEST_ASSERT(
      !ArrayType_sizeExpr(TypeTable_array(&f.tt, intT, ARRAY_BOUND_CONSTANT, 2, &two)),
      "an array of constant size has no use for it");
  QualType star = TypeTable_array(&f.tt, intT, ARRAY_BOUND_STAR, 0, NULL);
  TEST_ASSERT(QualType_isVariablyModified(star), "an array of unspecified size is one too");
  TEST_ASSERT(QualType_isVariableArray(star), "and of variable length");
  static const ArrayBound others[] = {ARRAY_BOUND_CONSTANT, ARRAY_BOUND_UNKNOWN};
  for (size_t i = 0; i < sizeof(others) / sizeof(others[0]); ++i) {
    QualType a = TypeTable_array(&f.tt, intT, others[i], i == 0 ? 3 : 0, NULL);
    TEST_ASSERT(!QualType_isVariablyModified(a), "not an array of another bound");
    TEST_ASSERT(!QualType_isVariableArray(a), "nor of variable length");
    TEST_ASSERT(!QualType_isVariablyModified(TypeTable_pointer(&f.tt, a)), "nor a pointer to it");
  }

  QualType plain = intT, modified = vla, fixed = intT, variable = vla;
  bool ok = true;
  for (unsigned i = 0; i < 200000; ++i) {
    plain = TypeTable_pointer(&f.tt, plain);
    modified = TypeTable_pointer(&f.tt, modified);
    ok = ok && !QualType_isVariablyModified(plain) && QualType_isVariablyModified(modified);
    fixed = TypeTable_array(&f.tt, fixed, ARRAY_BOUND_CONSTANT, 1, NULL);
    variable = TypeTable_array(&f.tt, variable, ARRAY_BOUND_CONSTANT, 1, NULL);
    ok = ok && !QualType_isVariableArray(fixed) && QualType_isVariableArray(variable);
  }
  TEST_ASSERT(ok, "each type of the long chains");
  TypeFixture_done(&f);
}

/// Arrays whose bound is not computed: of variable length everywhere, and the types made of them
/// say whether a bound that surely is no constant is in them too.
static void testBoundNotComputed(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  TypeTable *tt = &f.tt;
  QualType intT = builtin(&f, TY_INT);
  int e = 0, e2 = 0;
  QualType open = TypeTable_array(tt, intT, ARRAY_BOUND_NOT_COMPUTED, 0, &e);
  TEST_ASSERT(ArrayType_bound(open) == ARRAY_BOUND_NOT_COMPUTED, "the bound");
  TEST_ASSERT(ArrayType_sizeExpr(open) == &e, "its expression");
  TEST_ASSERT(!QualType_hasConstantSize(open) && QualType_isComplete(open), "no constant size");
  TEST_ASSERT(
      !QualType_isSame(open, TypeTable_array(tt, intT, ARRAY_BOUND_NOT_COMPUTED, 0, &e)),
      "a type of its own");
  QualType vla = TypeTable_array(tt, intT, ARRAY_BOUND_VARIABLE, 0, &e);
  QualType star = TypeTable_array(tt, intT, ARRAY_BOUND_STAR, 0, NULL);
  QualType fixed = TypeTable_array(tt, intT, ARRAY_BOUND_CONSTANT, 3, NULL);
  const struct {
    QualType leaf;
    /// Whether nothing but bounds that are not computed makes it one of variable length.
    bool notComputed;
  } leaves[] = {
      {open, true},
      {TypeTable_typedef(tt, name(&f, "V"), open, 0), true},
      {TypeTable_typedef(tt, name(&f, "A"), open, 16), true},
      {QualType_withQuals(open, QUAL_CONST), true},
      {TypeTable_array(tt, open, ARRAY_BOUND_NOT_COMPUTED, 0, &e2), true},
      {TypeTable_array(tt, fixed, ARRAY_BOUND_NOT_COMPUTED, 0, &e2), true},
      {vla, false},
      {star, false},
      {TypeTable_array(tt, open, ARRAY_BOUND_VARIABLE, 0, &e2), false},
      {TypeTable_array(tt, vla, ARRAY_BOUND_NOT_COMPUTED, 0, &e2), false},
      {TypeTable_array(tt, star, ARRAY_BOUND_NOT_COMPUTED, 0, &e2), false},
  };
  for (size_t i = 0; i < sizeof(leaves) / sizeof(leaves[0]); ++i) {
    QualType leaf = leaves[i].leaf;
    bool notComputed = leaves[i].notComputed;
    QualType outer = TypeTable_array(tt, leaf, ARRAY_BOUND_CONSTANT, 3, NULL);
    const QualType arrays[] = {leaf, outer, QualType_canonical(outer)};
    for (size_t k = 0; k < 3; ++k) {
      TEST_ASSERT(QualType_isVariableArray(arrays[k]), "of variable length");
      TEST_ASSERT(QualType_isVariablyModified(arrays[k]), "and variably modified");
      TEST_ASSERT(QualType_isSizeNotComputed(arrays[k]) == notComputed, "its size");
      TEST_ASSERT(QualType_areBoundsNotComputed(arrays[k]) == notComputed, "its bounds");
    }
    QualType p = TypeTable_pointer(tt, leaf);
    const QualType others[] = {
        p,
        QualType_withQuals(p, QUAL_CONST),
        TypeTable_array(tt, p, ARRAY_BOUND_CONSTANT, 3, NULL),
        TypeTable_array(tt, leaf, ARRAY_BOUND_UNKNOWN, 0, NULL),
        TypeTable_function(tt, p, NULL, 0, false, false),
        TypeTable_atomic(tt, p)};
    for (size_t k = 0; k < sizeof(others) / sizeof(others[0]); ++k) {
      TEST_ASSERT(QualType_isVariablyModified(others[k]), "variably modified");
      TEST_ASSERT(!QualType_isSizeNotComputed(others[k]), "its size is that of no such array");
      TEST_ASSERT(QualType_areBoundsNotComputed(others[k]) == notComputed, "the bounds in it");
    }
  }
  const QualType plain[] = {intT, fixed, TypeTable_pointer(tt, fixed)};
  for (size_t i = 0; i < sizeof(plain) / sizeof(plain[0]); ++i) {
    TEST_ASSERT(!QualType_isSizeNotComputed(plain[i]), "a constant size");
    TEST_ASSERT(!QualType_areBoundsNotComputed(plain[i]), "no such bound");
  }
  TypeFixture_done(&f);
}

/// Arrays whose bound has an error: each a type of its own, with its expression; and the types
/// made of them, which all say so.
static void testBoundError(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  QualType intT = builtin(&f, TY_INT);
  int e1 = 1, e2 = 2;
  char ctx[] = "ctx";
  TypeTable_setSizeExprPrinter(&f.tt, printFakeSizeExpr, ctx);
  QualType b1 = TypeTable_array(&f.tt, intT, ARRAY_BOUND_ERROR, 0, &e1);
  QualType b2 = TypeTable_array(&f.tt, intT, ARRAY_BOUND_ERROR, 0, &e2);
  TEST_ASSERT(!QualType_isSame(b1, b2), "two of them differ");
  TEST_ASSERT(!QualType_isSameUnqualified(b1, b2), "without their qualifiers too");
  TEST_ASSERT(
      !QualType_isSame(b1, TypeTable_array(&f.tt, intT, ARRAY_BOUND_ERROR, 0, &e1)),
      "each call makes a new one");
  TEST_ASSERT(QualType_isComplete(b1) && !QualType_hasConstantSize(b1), "complete, of no size");
  TEST_ASSERT(QualType_alignOf(b1) == 4, "its element's alignment");
  TEST_ASSERT(!QualType_isVariablyModified(b1), "no variable length array");
  TEST_ASSERT(ArrayType_sizeExpr(b1) == &e1 && ArrayType_sizeExpr(b2) == &e2, "its expression");
  TEST_ASSERT(ArrayType_bound(b1) == ARRAY_BOUND_ERROR && ArrayType_size(b1) == 0, "its bound");
  expectPrint(b1, "int[expr 1 ctx]");
  expectPrint(TypeTable_pointer(&f.tt, b2), "int (*)[expr 2 ctx]");

  // Its qualified and canonical forms are forms of the same array.
  QualType cb1 = QualType_withQuals(b1, QUAL_CONST);
  TEST_ASSERT(QualType_equals(cb1, QualType_withQuals(b1, QUAL_CONST)), "one const form");
  TEST_ASSERT(!QualType_isSame(cb1, QualType_withQuals(b2, QUAL_CONST)), "of its own array");
  expectPrint(cb1, "const int[expr 1 ctx]");
  QualType iT = TypeTable_typedef(&f.tt, name(&f, "I"), intT, 0);
  QualType sugar = TypeTable_array(&f.tt, iT, ARRAY_BOUND_ERROR, 0, &e2);
  expectQuoted(sugar, "'I[expr 2 ctx]' (aka 'int[expr 2 ctx]')");
  TEST_ASSERT(ArrayType_sizeExpr(QualType_canonical(sugar)) == &e2, "the canonical form keeps it");

  QualType leaves[] = {
      b1,
      cb1,
      sugar,
      TypeTable_typedef(&f.tt, name(&f, "B"), b1, 0),
      TypeTable_typedef(&f.tt, name(&f, "A"), b1, 16),
      TypeTable_array(&f.tt, b1, ARRAY_BOUND_CONSTANT, 2, NULL),
      TypeTable_array(&f.tt, b1, ARRAY_BOUND_UNKNOWN, 0, NULL),
      TypeTable_array(&f.tt, b1, ARRAY_BOUND_VARIABLE, 0, &e2)};
  for (size_t i = 0; i < sizeof(leaves) / sizeof(leaves[0]); ++i) {
    QualType p = TypeTable_pointer(&f.tt, leaves[i]);
    QualType fromP = TypeTable_function(&f.tt, intT, (QualType[]){intT, p}, 2, false, true);
    const QualType made[] = {
        leaves[i],
        p,
        QualType_canonical(p),
        QualType_withQuals(p, QUAL_CONST),
        TypeTable_array(&f.tt, p, ARRAY_BOUND_CONSTANT, 3, NULL),
        TypeTable_atomic(&f.tt, p),
        TypeTable_function(&f.tt, p, NULL, 0, false, true),
        fromP,
        TypeTable_pointer(&f.tt, fromP),
        TypeTable_blockPointer(&f.tt, fromP),
        TypeTable_function(&f.tt, intT, &fromP, 1, false, true)};
    for (size_t j = 0; j < sizeof(made) / sizeof(made[0]); ++j)
      TEST_ASSERT(QualType_hasError(made[j]), "a type made of an array with an error");
    // A function without a prototype is known, whatever it returns.
    QualType old = TypeTable_function(&f.tt, p, NULL, 0, false, false);
    TEST_ASSERT(QualType_error(old) == TYPE_ERROR_CONTAINED, "a function without a prototype");
    TEST_ASSERT(QualType_error(QualType_canonical(old)) == TYPE_ERROR_CONTAINED, "canonical");
  }
  static const ArrayBound others[] = {
      ARRAY_BOUND_CONSTANT, ARRAY_BOUND_UNKNOWN, ARRAY_BOUND_STAR, ARRAY_BOUND_VARIABLE};
  for (size_t i = 0; i < sizeof(others) / sizeof(others[0]); ++i) {
    QualType a = TypeTable_array(&f.tt, intT, others[i], 0, &e1);
    TEST_ASSERT(!QualType_hasError(a), "not an array of another bound");
    TEST_ASSERT(!QualType_hasError(TypeTable_pointer(&f.tt, a)), "nor a pointer to it");
  }
  // One without an expression, of an initializer that does not give the bound.
  QualType none = TypeTable_array(&f.tt, intT, ARRAY_BOUND_ERROR, 0, NULL);
  TEST_ASSERT(QualType_hasError(none) && !ArrayType_sizeExpr(none), "no expression");
  TEST_ASSERT(QualType_isComplete(none), "complete all the same");
  expectPrint(none, "int[]");

  // The type of a parameter is a pointer, which does not show the error.
  QualType plain = TypeTable_function(&f.tt, intT, &b1, 1, false, true);
  TEST_ASSERT(!QualType_hasError(plain), "a parameter of such an array type is a pointer");
  TypeFixture_done(&f);
}

/// The mark of an error on a type that does not show it: sugar that nothing prints, on what is
/// made of the type too; a typedef drops it unless it lasts, its canonical type always does.
static void testWithError(void) {
  TypeFixture f;
  TypeFixture_init(&f, "x86_64-linux-gnu");
  QualType intT = TypeTable_builtin(&f.tt, TY_INT);
  QualType ptr = TypeTable_pointer(&f.tt, TypeTable_typedef(&f.tt, name(&f, "T"), intT, 0));
  TEST_ASSERT(QualType_error(ptr) == TYPE_ERROR_NONE && !QualType_hasError(ptr), "no mark");
  for (TypeError error = TYPE_ERROR_CONTAINED; error <= TYPE_ERROR_LASTING; ++error) {
    TypeError kept = error == TYPE_ERROR_LASTING ? error : TYPE_ERROR_NONE;
    QualType p = TypeTable_withError(&f.tt, ptr, error);
    TEST_ASSERT(QualType_error(p) == error, "the mark");
    TEST_ASSERT(QualType_hasError(p) == (error != TYPE_ERROR_CONTAINED), "what it says");
    TEST_ASSERT(QualType_equals(p, TypeTable_withError(&f.tt, ptr, error)), "one such type");
    for (TypeError other = TYPE_ERROR_CONTAINED; other < error; ++other) {
      TEST_ASSERT(!QualType_equals(p, TypeTable_withError(&f.tt, ptr, other)), "another mark");
      TEST_ASSERT(
          QualType_error(TypeTable_withError(&f.tt, p, other)) == error, "a weaker one on it");
    }
    TEST_ASSERT(QualType_isSame(p, ptr), "the same type as without it");
    TEST_ASSERT(QualType_error(QualType_canonical(p)) == TYPE_ERROR_NONE, "its canonical type");
    expectPrint(p, "T *");
    expectQuoted(p, "'T *' (aka 'int *')");
    expectQuoted(TypeTable_withError(&f.tt, intT, error), "'int'");
    expectQuoted(QualType_withQuals(p, QUAL_CONST), "'T *const' (aka 'int *const')");
    QualType fn = TypeTable_function(&f.tt, intT, &p, 1, false, true);
    expectQuoted(fn, "'int (T *)' (aka 'int (int *)')");
    TEST_ASSERT(QualType_error(FunctionType_paramAsWritten(fn, 0)) == error, "the parameter of it");
    QualType made[] = {
        fn,
        TypeTable_pointer(&f.tt, fn),
        TypeTable_function(&f.tt, p, NULL, 0, false, true),
        TypeTable_atomic(&f.tt, p),
        TypeTable_typeof(&f.tt, p),
        TypeTable_typeofExpr(&f.tt, p, "(p)", NULL),
        TypeTable_array(&f.tt, p, ARRAY_BOUND_CONSTANT, 2, NULL)};
    for (size_t i = 0; i < sizeof(made) / sizeof(made[0]); ++i) {
      TEST_ASSERT(QualType_error(made[i]) == error, "a type made of it");
      TEST_ASSERT(
          QualType_error(QualType_canonical(made[i])) == TYPE_ERROR_NONE,
          "the canonical type of that");
      QualType td = TypeTable_typedef(&f.tt, name(&f, "F"), made[i], 0);
      TEST_ASSERT(QualType_error(td) == kept, "a typedef of that");
      QualType again = TypeTable_typedef(&f.tt, name(&f, "G"), TypeTable_pointer(&f.tt, td), 0);
      TEST_ASSERT(QualType_error(again) == kept, "a typedef of a type made of it");
    }
    expectPrint(made[1], "int (*)(T *)");
    TEST_ASSERT(
        QualType_error(PointerType_pointeeAsWritten(made[1])) == error, "what a pointer points to");
    TEST_ASSERT(
        QualType_error(ArrayType_elementAsWritten(made[6])) == error, "the element of an array");
    // An alignment dropped from under it, for a qualifier GCC does not combine with it.
    QualType elem = QualType_withQuals(intT, QUAL_CONST);
    QualType array = TypeTable_array(&f.tt, elem, ARRAY_BOUND_CONSTANT, 2, NULL);
    QualType aligned = TypeTable_typedef(&f.tt, name(&f, "A"), array, 16);
    QualType marked = TypeTable_withError(&f.tt, aligned, error);
    TEST_ASSERT(QualType_alignedAttr(marked) == 16, "the alignment under the mark");
    QualType q = TypeTable_declaredQualified(&f.tt, marked, QUAL_VOLATILE);
    TEST_ASSERT(QualType_alignedAttr(q) == 0, "dropped");
    TEST_ASSERT(QualType_error(q) == error, "the mark is not");
  }
  TypeFixture_done(&f);
}

int test_type_main(void) {
  testScalars();
  testPointerUnique();
  testBlockPointers();
  testArrayQualifiers();
  testFunctionParams();
  testAlignedQualifiedParam();
  testTypedefSizeT();
  testWarnedTypedef();
  testAlignedTypedef();
  testAlignedKept();
  testVla();
  testVlaNested();
  testVariablyModified();
  testBoundNotComputed();
  testBoundError();
  testWithError();
  testRecords();
  testVaList();
  testPrint();
  testAccessors();
  testDegenerateHash();
  testTwoTables();
  return 0;
}
