/// \file test_const_address.c
/// Unit tests for the address constants of the constant evaluator (ConstAddress.h and its
/// operations in ConstValue.h), on x86_64-linux-gnu: the offsets and paths of members (through
/// anonymous members), of elements of arrays of records, of a bit-field, an array of unknown
/// bound; pointer arithmetic in and out of the bounds of arrays and of non-array objects, and on
/// null pointers; differences of pointers; comparisons, decided or not, with the operands their
/// problems print; the texts of addresses as Clang's notes print them; truth values; which
/// addresses an address constant may have; and the compound-literal base kind, its identity per
/// object and its storage duration. The expected offsets, notes and texts are Clang 18's
/// (`__builtin_offsetof` and the notes of failed `enum` values on the same declarations).

#include "ConstValue.h"
#include "Expr.h"
#include "ParserFixture.h"
#include "test_common.h"

#include <string.h>

/// The declarations the rows use.
static const char *const kSource =
    "struct In { char c; int x; };\n"
    "struct S { char a; struct { short p; int q; }; struct In in; int arr[3];\n"
    "  struct In ins[4]; int bf : 3; int fam[]; } s;\n"
    "int g, h, arr10[10]; extern int ea[]; __attribute__((weak)) int w; struct E {} e[2];\n"
    "_Thread_local int tg; void fn(void);\n";

/// Start a fixture over kSource.
///
/// \param f The fixture to initialize; the caller frees it.
static void start(ParserFixture *f) {
  ParserFixture_init(f, "x86_64-linux-gnu", kSource);
  ParserFixture_parse(f);
  ParserFixture_expectDiags(f, "");
}

/// \param f The fixture.
/// \param name A declaration of kSource.
/// \return the address of the object or function, with an empty path.
static ConstAddress addressOf(ParserFixture *f, const char *name) {
  Decl *d = ParserFixture_lookup(f, name);
  TEST_ASSERT(d, "the declaration exists");
  ConstAddress a;
  ConstAddress_initDecl(&a, d, d->type);
  return a;
}

/// Check the text of \p a as a pointer to its subobject's type.
///
/// \param f The fixture.
/// \param a The address.
/// \param pointee The type pointed to.
/// \param expected The expected text.
static void
expectText(ParserFixture *f, const ConstAddress *a, QualType pointee, const char *expected) {
  StringBuffer sb;
  StringBuffer_init(&sb);
  ConstAddress_format(&f->types, a, TypeTable_pointer(&f->types, pointee), &sb);
  bool same = strcmp(sb.data, expected) == 0;
  if (!same)
    printf("  text '%s', expected '%s'\n", sb.data, expected);
  TEST_ASSERT(same, "the text is Clang's");
  StringBuffer_done(&sb);
}

/// \param f The fixture.
/// \param name An object of kSource.
/// \return its type.
static QualType typeOf(ParserFixture *f, const char *name) {
  Decl *d = ParserFixture_lookup(f, name);
  TEST_ASSERT(d, "the declaration exists");
  return d->type;
}

/// The members of a structure through an anonymous member, and the elements of an array of
/// records, add their offsets and their entries, and so does a bit-field, for a read of it; the
/// decay of a flexible array member is not supported.
static void testMembers(void) {
  ParserFixture f;
  start(&f);
  BumpAlloc *alloc = f.sema.alloc;
  QualType sType = typeOf(&f, "s");
  ConstDetail d;

  ConstAddress a = addressOf(&f, "s");
  TEST_ASSERT(ConstAddress_member(alloc, &a, sType, 1, &d) == CONST_PROBLEM_NONE, "s.<anon>");
  QualType anon = RecordType_member(sType, 1)->type;
  TEST_ASSERT(ConstAddress_member(alloc, &a, anon, 1, &d) == CONST_PROBLEM_NONE, "s.q");
  TEST_ASSERT(a.offset == 8 && a.path && a.path->length == 2, "s.q at 8, two entries");
  expectText(&f, &a, ConstAddress_subobjectType(&a), "&s.struct S::(anonymous at test.c:2:20).q");

  a = addressOf(&f, "s");
  ConstAddress_member(alloc, &a, sType, 4, &d);
  TEST_ASSERT(a.offset == 32, "s.ins at 32");
  QualType insType = RecordType_member(sType, 4)->type;
  TEST_ASSERT(ConstAddress_decay(alloc, &a, insType, &d) == CONST_PROBLEM_NONE, "s.ins decays");
  QualType in = ArrayType_element(insType);
  TEST_ASSERT(
      ConstAddress_adjust(alloc, &a, Int128_fromU64(2), QualType_sizeOf(in), &d) ==
          CONST_PROBLEM_NONE,
      "s.ins + 2");
  ConstAddress_member(alloc, &a, in, 1, &d);
  TEST_ASSERT(a.offset == 52 && !a.invalid, "s.ins[2].x at 52");
  expectText(&f, &a, ConstAddress_subobjectType(&a), "&s.ins[2].x");

  a = addressOf(&f, "s");
  ConstAddress_member(alloc, &a, sType, 5, &d);
  TEST_ASSERT(d.hasValue && a.offset == 64 && !a.invalid, "a bit-field at the byte it starts in");

  a = addressOf(&f, "s");
  ConstAddress_member(alloc, &a, sType, 6, &d);
  TEST_ASSERT(a.offset == 68, "s.fam at 68");
  TEST_ASSERT(
      ConstAddress_decay(alloc, &a, RecordType_member(sType, 6)->type, &d) ==
          CONST_PROBLEM_UNSIZED_ARRAY_DECAY,
      "s.fam decays without a bound");
  TEST_ASSERT(a.invalid, "its path is unknown");

  // For Clang `int[2][n]` is an array of variable length itself.
  TypeTable *tt = f.sema.types;
  QualType row = TypeTable_array(tt, TypeTable_builtin(tt, TY_INT), ARRAY_BOUND_VARIABLE, 0, NULL);
  a = addressOf(&f, "s");
  TEST_ASSERT(
      ConstAddress_decay(alloc, &a, TypeTable_array(tt, row, ARRAY_BOUND_CONSTANT, 2, NULL), &d) ==
          CONST_PROBLEM_NONE,
      "it decays");
  TEST_ASSERT(a.firstEntryIsUnsizedArray, "without its bound");
  ParserFixture_done(&f);
}

/// \param f The fixture.
/// \param name An array of kSource.
/// \return the address of its first element.
static ConstAddress decayed(ParserFixture *f, const char *name) {
  ConstAddress a = addressOf(f, name);
  ConstDetail d;
  ConstAddress_decay(f->sema.alloc, &a, a.baseType, &d);
  return a;
}

/// Pointer arithmetic: one past the end of an array or a non-array object is allowed, further is
/// Clang's problem with the element; an array of unknown bound is not checked; a null pointer
/// cannot move.
static void testArithmetic(void) {
  ParserFixture f;
  start(&f);
  BumpAlloc *alloc = f.sema.alloc;
  ConstDetail d;
  char buf[INT128_DECIMAL_SIZE];

  ConstAddress a = decayed(&f, "arr10");
  TEST_ASSERT(
      ConstAddress_adjust(alloc, &a, Int128_fromU64(10), 4, &d) == CONST_PROBLEM_NONE,
      "arr10 + 10");
  TEST_ASSERT(ConstAddress_isOnePastTheEnd(&a) && a.offset == 40, "one past the end");
  expectText(&f, &a, ConstAddress_subobjectType(&a), "&arr10[10]");
  a = decayed(&f, "arr10");
  TEST_ASSERT(
      ConstAddress_adjust(alloc, &a, Int128_fromU64(11), 4, &d) == CONST_PROBLEM_ARRAY_INDEX,
      "arr10 + 11");
  Int128_toDecimal(d.operand, d.operandSigned, buf);
  TEST_ASSERT(!strcmp(buf, "11") && d.arraySize == 10 && !d.nonArray, "element 11 of 10");
  TEST_ASSERT(a.invalid && a.offset == 44, "the offset kept, the path unknown");
  a = decayed(&f, "arr10");
  ConstAddress_adjust(alloc, &a, Int128_fromS64(-1), 4, &d);
  Int128_toDecimal(d.operand, d.operandSigned, buf);
  TEST_ASSERT(d.problem == CONST_PROBLEM_ARRAY_INDEX && !strcmp(buf, "-1"), "element -1");

  a = addressOf(&f, "g");
  ConstAddress_adjust(alloc, &a, Int128_fromU64(1), 4, &d);
  TEST_ASSERT(d.problem == CONST_PROBLEM_NONE && a.onePastTheEnd, "&g + 1");
  expectText(&f, &a, a.baseType, "&g + 1");
  ConstAddress_adjust(alloc, &a, Int128_fromU64(1), 4, &d);
  TEST_ASSERT(d.problem == CONST_PROBLEM_ARRAY_INDEX && d.nonArray, "&g + 2");
  StringBuffer note;
  StringBuffer_init(&note);
  ConstProblem_formatNote(d.problem, &d, &note);
  TEST_ASSERT(
      !strcmp(note.data, "cannot refer to element 2 of non-array object in a constant expression"),
      "Clang's note");
  StringBuffer_done(&note);

  a = decayed(&f, "ea");
  TEST_ASSERT(a.firstEntryIsUnsizedArray, "ea has no bound");
  TEST_ASSERT(
      ConstAddress_adjust(alloc, &a, Int128_fromU64(5), 4, &d) == CONST_PROBLEM_UNSIZED_ARRAY_INDEX,
      "ea + 5");
  TEST_ASSERT(!a.invalid && a.path->index == 5, "its path kept");
  expectText(&f, &a, ConstAddress_subobjectType(&a), "&ea[5]");

  QualType sType = typeOf(&f, "s");
  ConstAddress_initNull(&a, sType);
  ConstAddress_member(alloc, &a, sType, 0, &d);
  TEST_ASSERT(d.problem == CONST_PROBLEM_NULL_SUBOBJECT && a.invalid, "((S *)0)->a");
  StringBuffer_init(&note);
  ConstProblem_formatNote(d.problem, &d, &note);
  TEST_ASSERT(!strcmp(note.data, "cannot access field of null pointer"), "Clang's note");
  StringBuffer_done(&note);
  ConstAddress_initNull(&a, sType);
  ConstAddress_member(alloc, &a, sType, 2, &d);
  TEST_ASSERT(d.problem == CONST_PROBLEM_NONE && !a.isNull && a.offset == 12, "((S *)0)->in");
  ConstAddress_initNull(&a, TypeTable_builtin(&f.types, TY_INT));
  ConstAddress_adjust(alloc, &a, Int128_fromU64(1), 4, &d);
  TEST_ASSERT(d.problem == CONST_PROBLEM_NULL_SUBOBJECT && a.offset == 4, "(int *)0 + 1");
  ParserFixture_done(&f);
}

/// The difference of two pointers into one object: elements of the same array, or not (Clang's
/// problem, with the value), and elements of size zero (no value).
static void testDifference(void) {
  ParserFixture f;
  start(&f);
  BumpAlloc *alloc = f.sema.alloc;
  ConstDetail d;
  QualType ptrdiff = TypeTable_builtin(&f.types, TY_LONG);
  QualType intType = TypeTable_builtin(&f.types, TY_INT);
  ConstValue out;

  ConstAddress a = decayed(&f, "arr10"), b = decayed(&f, "arr10");
  ConstAddress_adjust(alloc, &a, Int128_fromU64(7), 4, &d);
  ConstAddress_adjust(alloc, &b, Int128_fromU64(2), 4, &d);
  ConstProblem p = ConstAddress_difference(&f.types, &a, &b, intType, 4, ptrdiff, &out, &d);
  TEST_ASSERT(
      p == CONST_PROBLEM_NONE && Int128_scmp(ConstValue_int(&out), Int128_fromU64(5)) == 0,
      "&arr10[7] - &arr10[2] is 5");
  p = ConstAddress_difference(&f.types, &b, &a, intType, 4, ptrdiff, &out, &d);
  TEST_ASSERT(Int128_scmp(ConstValue_int(&out), Int128_fromS64(-5)) == 0, "-5");

  QualType sType = typeOf(&f, "s");
  a = addressOf(&f, "s");
  b = addressOf(&f, "s");
  ConstAddress_member(alloc, &a, sType, 3, &d);
  ConstAddress_decay(alloc, &a, RecordType_member(sType, 3)->type, &d);
  ConstAddress_adjust(alloc, &a, Int128_fromU64(2), 4, &d);
  ConstAddress_member(alloc, &b, sType, 1, &d);
  ConstAddress_member(alloc, &b, RecordType_member(sType, 1)->type, 1, &d);
  p = ConstAddress_difference(&f.types, &a, &b, intType, 4, ptrdiff, &out, &d);
  TEST_ASSERT(p == CONST_PROBLEM_NOT_SAME_ARRAY && d.hasValue, "&s.arr[2] - &s.q");
  TEST_ASSERT(Int128_scmp(ConstValue_int(&out), Int128_fromU64(5)) == 0, "(28 - 8) / 4");

  a = decayed(&f, "e");
  b = decayed(&f, "e");
  QualType eType = ArrayType_element(a.baseType);
  p = ConstAddress_difference(&f.types, &a, &b, eType, 0, ptrdiff, &out, &d);
  TEST_ASSERT(p == CONST_PROBLEM_SUBTRACT_ZERO_SIZE && !d.hasValue, "elements of size zero");
  StringBuffer note;
  StringBuffer_init(&note);
  ConstProblem_formatNote(p, &d, &note);
  TEST_ASSERT(
      !strcmp(note.data, "subtraction of pointers to type 'struct E' of zero size"),
      "Clang's note");
  StringBuffer_done(&note);
  ParserFixture_done(&f);
}

/// Compare \p a and \p b with \p op as pointers to `int`.
///
/// \param f The fixture.
/// \param op The comparison.
/// \param a The left operand.
/// \param b The right operand.
/// \param note Receives the text of the problem, if any (initialized).
/// \param out Receives the result.
/// \return the problem.
static ConstProblem compare(
    ParserFixture *f,
    ConstOp op,
    const ConstAddress *a,
    const ConstAddress *b,
    StringBuffer *note,
    ConstValue *out) {
  QualType ip = TypeTable_pointer(&f->types, TypeTable_builtin(&f->types, TY_INT));
  ConstValue va, vb;
  ConstValue_initAddress(&va, ip, a);
  ConstValue_initAddress(&vb, ip, b);
  ConstDetail d;
  ConstProblem p =
      ConstAddress_compare(&f->types, op, &va, &vb, TypeTable_builtin(&f->types, TY_INT), out, &d);
  StringBuffer_clear(note);
  if (p != CONST_PROBLEM_NONE)
    ConstProblem_formatNote(p, &d, note);
  else if (!d.hasValue)
    StringBuffer_append(note, "<failure>");
  return p;
}

/// Comparisons: within one object by the offsets; of different objects an equality is false
/// but where Clang cannot decide it, and an ordering is not a constant, with Clang's notes and
/// the operands they print.
static void testCompare(void) {
  ParserFixture f;
  start(&f);
  StringBuffer note;
  StringBuffer_init(&note);
  ConstValue out;
  ConstAddress g = addressOf(&f, "g"), h = addressOf(&f, "h"), w = addressOf(&f, "w");

  TEST_ASSERT(
      compare(&f, CONST_OP_EQ, &g, &h, &note, &out) == CONST_PROBLEM_NONE &&
          Int128_isZero(ConstValue_int(&out)),
      "&g == &h is 0");
  TEST_ASSERT(
      compare(&f, CONST_OP_NE, &g, &h, &note, &out) == CONST_PROBLEM_NONE &&
          !Int128_isZero(ConstValue_int(&out)),
      "&g != &h is 1");
  TEST_ASSERT(
      compare(&f, CONST_OP_LT, &g, &h, &note, &out) == CONST_PROBLEM_COMPARE_UNSPECIFIED,
      "&g < &h");
  TEST_ASSERT(
      !strcmp(note.data, "comparison between '&g' and '&h' has unspecified value"), "its note");

  ConstAddress n4, zero;
  ConstAddress_initInteger(&n4, 4);
  ConstAddress_initNull(&zero, TypeTable_builtin(&f.types, TY_INT));
  TEST_ASSERT(
      compare(&f, CONST_OP_EQ, &g, &n4, &note, &out) == CONST_PROBLEM_COMPARE_NUMERIC,
      "&g == (int *)4");
  TEST_ASSERT(
      !strcmp(
          note.data,
          "comparison of numeric address '(int *)4' with pointer '&g' can "
          "only be performed at runtime"),
      "its note, the numeric address first");
  TEST_ASSERT(
      compare(&f, CONST_OP_EQ, &g, &zero, &note, &out) == CONST_PROBLEM_NONE &&
          Int128_isZero(ConstValue_int(&out)),
      "&g == 0 is 0");
  TEST_ASSERT(
      compare(&f, CONST_OP_GT, &g, &zero, &note, &out) == CONST_PROBLEM_COMPARE_UNSPECIFIED &&
          !strcmp(note.data, "comparison between '&g' and '0' has unspecified value"),
      "&g > 0");
  ConstAddress n8;
  ConstAddress_initInteger(&n8, 8);
  TEST_ASSERT(
      compare(&f, CONST_OP_LT, &n4, &n8, &note, &out) == CONST_PROBLEM_NONE &&
          !Int128_isZero(ConstValue_int(&out)),
      "(int *)4 < (int *)8 is 1");

  TEST_ASSERT(
      compare(&f, CONST_OP_EQ, &w, &g, &note, &out) == CONST_PROBLEM_COMPARE_WEAK &&
          !strcmp(
              note.data,
              "comparison against address of weak declaration '&w' can "
              "only be performed at runtime"),
      "&w == &g");
  TEST_ASSERT(
      compare(&f, CONST_OP_EQ, &g, &w, &note, &out) == CONST_PROBLEM_COMPARE_WEAK &&
          strstr(note.data, "'&w'"),
      "&g == &w names w");

  ConstAddress end = decayed(&f, "arr10");
  ConstDetail d;
  ConstAddress_adjust(f.sema.alloc, &end, Int128_fromU64(10), 4, &d);
  TEST_ASSERT(
      compare(&f, CONST_OP_EQ, &end, &h, &note, &out) == CONST_PROBLEM_COMPARE_PAST_END &&
          !strcmp(
              note.data,
              "comparison against pointer '&arr10[10]' that points past the "
              "end of a complete object has unspecified value"),
      "&arr10[10] == &h");
  TEST_ASSERT(
      compare(&f, CONST_OP_EQ, &h, &end, &note, &out) == CONST_PROBLEM_COMPARE_PAST_END &&
          strstr(note.data, "'&arr10[10]'"),
      "&h == &arr10[10] names the end");

  ConstAddress first = decayed(&f, "arr10"), third = decayed(&f, "arr10");
  ConstAddress_adjust(f.sema.alloc, &third, Int128_fromU64(2), 4, &d);
  TEST_ASSERT(
      compare(&f, CONST_OP_LT, &first, &third, &note, &out) == CONST_PROBLEM_NONE &&
          !Int128_isZero(ConstValue_int(&out)),
      "&arr10[0] < &arr10[2] is 1");
  ConstAddress beyond = decayed(&f, "arr10");
  ConstAddress_adjust(f.sema.alloc, &beyond, Int128_fromU64(20), 4, &d);
  TEST_ASSERT(
      compare(&f, CONST_OP_LT, &first, &beyond, &note, &out) == CONST_PROBLEM_NONE &&
          !strcmp(note.data, "<failure>"),
      "an ordering past the end of the object fails without a note");
  StringBuffer_done(&note);
  ParserFixture_done(&f);
}

/// The texts of addresses without a known path, as Clang's notes print them.
static void testFormat(void) {
  ParserFixture f;
  start(&f);
  QualType intType = TypeTable_builtin(&f.types, TY_INT);
  QualType charType = TypeTable_builtin(&f.types, TY_CHAR);
  ConstAddress a;
  ConstAddress_initInteger(&a, 4);
  expectText(&f, &a, intType, "(int *)4");
  ConstAddress_initNull(&a, intType);
  expectText(&f, &a, intType, "0");
  a = addressOf(&f, "g");
  ConstAddress_invalidate(&a);
  a.offset = 3;
  expectText(&f, &a, intType, "(char*)&g + 3");
  expectText(&f, &a, charType, "&g + 3");
  a.offset = 8;
  expectText(&f, &a, intType, "&g + 2");
  a.offset = 0;
  expectText(&f, &a, intType, "&g");
  ParserFixture_done(&f);
}

/// Truth values, and the addresses an address constant may have.
static void testTruthAndGlobal(void) {
  ParserFixture f;
  start(&f);
  bool truth = true;
  ConstAddress a;
  ConstAddress_initNull(&a, TypeTable_builtin(&f.types, TY_INT));
  TEST_ASSERT(ConstAddress_isTrue(&a, &truth) && !truth, "a null pointer is false");
  ConstAddress_initInteger(&a, 4);
  TEST_ASSERT(ConstAddress_isTrue(&a, &truth) && truth, "(int *)4 is true");
  a = addressOf(&f, "g");
  TEST_ASSERT(ConstAddress_isTrue(&a, &truth) && truth, "&g is true");
  a = addressOf(&f, "w");
  TEST_ASSERT(!ConstAddress_isTrue(&a, &truth), "&w may be null");
  TEST_ASSERT(Decl_isWeak(a.base.decl), "w is weak");

  a = addressOf(&f, "g");
  TEST_ASSERT(ConstAddress_isGlobal(&a), "&g is an address constant");
  a = addressOf(&f, "fn");
  TEST_ASSERT(ConstAddress_isGlobal(&a), "&fn is one");
  a = addressOf(&f, "tg");
  TEST_ASSERT(!ConstAddress_isGlobal(&a), "&tg, thread-local, is not");
  ConstAddress_initInteger(&a, 4096);
  TEST_ASSERT(ConstAddress_isGlobal(&a), "(int *)4096 is one");
  ParserFixture_done(&f);
}

/// The compound-literal base kind: each object is its own base, whatever its value; one with
/// static storage duration may be an address constant, an automatic one may not; it is a
/// literal for comparisons; its array decays like a declared one.
static void testCompoundLiteral(void) {
  ParserFixture f;
  start(&f);
  QualType intType = TypeTable_builtin(&f.types, TY_INT);
  QualType arrayType = TypeTable_array(&f.types, intType, ARRAY_BOUND_CONSTANT, 2, NULL);
  SMRange none = {NULL, NULL};
  Expr *e1 = Expr_create(f.sema.alloc, EXPR_INT_LITERAL, arrayType, none, NULL);
  Expr *e2 = Expr_create(f.sema.alloc, EXPR_INT_LITERAL, arrayType, none, NULL);
  Decl *owner = ParserFixture_lookup(&f, "g");
  ConstCompoundLiteral fileScope = {e1, arrayType, true, owner, NULL, NULL};
  ConstCompoundLiteral automatic = {e2, arrayType, false, NULL, NULL, NULL};

  ConstAddress a1, a1again, a2;
  ConstAddress_initCompoundLiteral(&a1, &fileScope);
  ConstAddress_initCompoundLiteral(&a1again, &fileScope);
  ConstAddress_initCompoundLiteral(&a2, &automatic);
  TEST_ASSERT(
      a1.baseKind == CONST_BASE_COMPOUND_LITERAL && a1.base.literal->owner == owner,
      "the base and its owner");
  TEST_ASSERT(ConstAddress_sameBase(&a1, &a1again), "one object per occurrence");
  TEST_ASSERT(!ConstAddress_sameBase(&a1, &a2), "two occurrences, two objects");
  TEST_ASSERT(ConstAddress_isGlobal(&a1), "static storage: an address constant");
  TEST_ASSERT(!ConstAddress_isGlobal(&a2), "automatic storage: not one");

  ConstDetail d;
  TEST_ASSERT(
      ConstAddress_decay(f.sema.alloc, &a1, arrayType, &d) == CONST_PROBLEM_NONE &&
          a1.mostDerivedArraySize == 2,
      "its array decays");
  ConstAddress_adjust(f.sema.alloc, &a1, Int128_fromU64(3), 4, &d);
  TEST_ASSERT(d.problem == CONST_PROBLEM_ARRAY_INDEX && d.arraySize == 2, "its bounds checked");

  StringBuffer note;
  StringBuffer_init(&note);
  ConstValue out;
  ConstAddress g = addressOf(&f, "g");
  ConstAddress_initCompoundLiteral(&a1, &fileScope);
  TEST_ASSERT(
      compare(&f, CONST_OP_EQ, &a1, &g, &note, &out) == CONST_PROBLEM_COMPARE_LITERALS &&
          !strcmp(note.data, "comparison of addresses of literals has unspecified value"),
      "compared with another object");
  TEST_ASSERT(
      compare(&f, CONST_OP_EQ, &a1, &a1again, &note, &out) == CONST_PROBLEM_NONE &&
          !Int128_isZero(ConstValue_int(&out)),
      "compared with itself");
  StringBuffer_done(&note);
  ParserFixture_done(&f);
}

/// A read of an object that is not of a constant type is known not to be a constant without
/// evaluating it again, nor what holds it: the shifts of a chain each fold their left operand
/// for Clang's warning, and cost a number of evaluated nodes linear in the length of the chain.
/// The address of the object, which is a constant, does not make the chain one either when it is
/// converted to an integer of another width.
static void testEvaluationCost(void) {
  static const char *const sources[] = {
      "int g; int x = sizeof(g",
      "const volatile int g = 1; int x = sizeof(g",
      "int g; int x = sizeof((int)(long)&g",
  };
  // Nodes evaluated per shift at most: the read of `g` is known at once never to be a constant,
  // the narrowing of an address once its first fold failed.
  static const unsigned perShift[] = {3, 3, 5};
  for (size_t k = 0; k < sizeof(sources) / sizeof(sources[0]); ++k) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_append(&src, sources[k]);
    for (unsigned i = 0; i < 2000; ++i)
      StringBuffer_append(&src, " << 1");
    StringBuffer_append(&src, ");\n");
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
    StringBuffer_done(&src);
    ParserFixture_parse(&f);
    if (k != 2)
      ParserFixture_expectDiags(&f, "");
    printf("  %s << 1 x 2000: %zu nodes evaluated\n", sources[k], f.sema.evaluatedNodes);
    TEST_ASSERT(f.sema.evaluatedNodes < perShift[k] * 2000, "linear in the length of the chain");
    ParserFixture_done(&f);
  }
}

/// A step through the elements of an array writes the last entry of the path in the caller's
/// entry, leaving the shared one as it was, with the bounds checked as pointer arithmetic does.
static void testStep(void) {
  ParserFixture f;
  start(&f);
  BumpAlloc *alloc = f.sema.alloc;
  ConstDetail d;
  ConstAddress a = decayed(&f, "arr10");
  ConstAddress_adjust(alloc, &a, Int128_fromU64(2), 4, &d);
  const ConstPathEntry *shared = a.path;
  ConstPathEntry scratch;
  TEST_ASSERT(
      ConstAddress_step(&a, Int128_fromU64(3), 4, &scratch, &d) == CONST_PROBLEM_NONE,
      "arr10 + 2 + 3");
  TEST_ASSERT(a.path == &scratch && scratch.index == 5 && a.offset == 20, "written in place");
  TEST_ASSERT(scratch.parent == shared->parent && scratch.length == shared->length, "same depth");
  TEST_ASSERT(shared->index == 2, "the shared entry unchanged");
  TEST_ASSERT(
      ConstAddress_step(&a, Int128_fromU64(5), 4, &scratch, &d) == CONST_PROBLEM_NONE &&
          a.path == &scratch && ConstAddress_isOnePastTheEnd(&a),
      "on to one past the end, in place again");
  TEST_ASSERT(
      ConstAddress_step(&a, Int128_fromU64(1), 4, &scratch, &d) == CONST_PROBLEM_ARRAY_INDEX &&
          a.invalid,
      "past the end");
  ParserFixture_done(&f);
}

/// The folds of the string comparisons skip the stretches of characters that hold one value in
/// both strings: their steps are bounded by the initializers, not by the bounds of the arrays.
static void testCompareCost(void) {
  static const char *const src =
      "#define N (1L << 20)\n"
      "static const char z1[N] = {1}, z2[N] = \"\\1\";\n"
      "static const char ra[N] = {[0 ... N / 2] = 'a', [N / 2 + 1 ... N - 2] = 'a'};\n"
      "static const char rb[N] = {[0 ... N / 3] = 'a', [N / 3 + 1 ... N - 3] = 'a'};\n"
      "_Static_assert(__builtin_memcmp(z1, z2, N) == 0, \"\");\n"
      "_Static_assert(__builtin_strcmp(ra, rb) == 1, \"\");\n"
      "_Static_assert(__builtin_strncmp(ra, rb, N - 2) == 0, \"\");\n";
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  printf("  string comparisons over 2^20 characters: %zu steps\n", f.sema.compareSteps);
  TEST_ASSERT(f.sema.compareSteps < 30, "a step per stretch");
  ParserFixture_done(&f);
}

int test_const_address_main(void) {
  testMembers();
  testArithmetic();
  testDifference();
  testCompare();
  testFormat();
  testTruthAndGlobal();
  testCompoundLiteral();
  testEvaluationCost();
  testStep();
  testCompareCost();
  TEST_PASS();
  return 0;
}
