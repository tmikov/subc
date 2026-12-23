/// \file test_layout_assert.c
/// Unit tests for the layout assertions and the bit-field objects (LayoutAssert.h): the exact text
/// for records, typedefs, enumeration types and constants, the declared types, nothing after an
/// error, and each type asserted once.

#include "LayoutAssert.h"
#include "ParserFixture.h"
#include "test_common.h"

#include <string.h>
#include <time.h>

/// The first line of every output.
#define MARKER "# 1 \"subc-assertions\"\n"

/// Parse \p src on \p target and write its assertions.
///
/// \param target The name of the target.
/// \param src The translation unit.
/// \param diags The expected diagnostics, as ParserFixture_expectDiags() takes them; NULL to
///   leave them unchecked.
/// \param out Receives the assertions (initialized).
static void
assertSource(const char *target, const char *src, const char *diags, StringBuffer *out) {
  ParserFixture f;
  ParserFixture_init(&f, target, src);
  ParserFixture_parse(&f);
  LayoutAssert_print(&f.sema, out);
  if (diags)
    ParserFixture_expectDiags(&f, diags);
  ParserFixture_done(&f);
}

/// \param line A line of the assertions.
/// \param length Its length.
/// \return whether it is about a declared type or the signedness of an enumeration.
static bool isTypeLine(const char *line, size_t length) {
  static const char *const kStarts[] = {
      "extern ", "_Static_assert(__builtin_types_compatible_p(", "_Static_assert(((enum "};
  for (size_t i = 0; i < sizeof(kStarts) / sizeof(kStarts[0]); ++i) {
    size_t n = strlen(kStarts[i]);
    if (length > n && memcmp(line, kStarts[i], n) == 0)
      return true;
  }
  return false;
}

/// Remove the lines of one of the two kinds from the assertions.
///
/// \param out The assertions; changed.
/// \param types Whether to keep the lines of isTypeLine(), or else the others.
static void keepLines(StringBuffer *out, bool types) {
  size_t at = 0;
  while (at < out->length) {
    size_t length = (size_t)(strchr(out->data + at, '\n') - (out->data + at)) + 1;
    if (isTypeLine(out->data + at, length) == types)
      at += length;
    else
      StringBuffer_remove(out, at, length);
  }
}

/// Check the assertions of \p src on \p target of one of the two kinds: the declared types and
/// the signedness, or all the others.
///
/// \param types Which (see keepLines()).
/// \param target The name of the target.
/// \param src The translation unit.
/// \param diags The expected diagnostics.
/// \param expected The expected text.
static void checkLines(
    bool types,
    const char *target,
    const char *src,
    const char *diags,
    const char *expected) {
  StringBuffer out;
  StringBuffer_init(&out);
  printf("  row: %s\n", src);
  assertSource(target, src, diags, &out);
  keepLines(&out, types);
  bool same = strcmp(out.data, expected) == 0;
  if (!same)
    printf("--- assertions:\n%s--- expected:\n%s---\n", out.data, expected);
  TEST_ASSERT(same, "the assertions");
  StringBuffer_done(&out);
}

/// Check the assertions of \p src on \p target but those of the declared types.
///
/// \param target The name of the target.
/// \param src The translation unit.
/// \param diags The expected diagnostics.
/// \param expected The expected text.
static void
checkAsserts(const char *target, const char *src, const char *diags, const char *expected) {
  checkLines(false, target, src, diags, expected);
}

/// The type assertion of a type name.
#define TYPE_NAME(name, type) \
  "_Static_assert(__builtin_types_compatible_p(" name ", " type "), \"type " name "\");\n"

/// The type assertion of the member \p path of the type \p in, called \p name in the message.
#define TYPE_IN(in, path, type, name)                                                      \
  "_Static_assert(__builtin_types_compatible_p(__typeof__(((" in " *)0)->" path "), " type \
  "), "                                                                                    \
  "\"type " name "\");\n"

/// The type assertion of the member \p path of a type with a name.
#define TYPE_MEMBER(name, path, type) TYPE_IN(name, path, type, name " " path)

/// The declaration of an object or a function once more.
#define AGAIN(name, type) "extern __typeof__(" type ") " name "; /* type " name " */\n"

/// The assertion of a typedef name whose type \p type cannot be written.
#define PRESENT_NAME(name, type)                                                                  \
  "_Static_assert(__builtin_types_compatible_p(" name ", " name "), \"name " name "\"); /* " type \
  " */\n"

/// The declaration once more of an object or a function whose type \p type cannot be written.
#define PRESENT(name, type) "extern __typeof__(" name ") " name "; /* name " name ": " type " */\n"

/// The declared types of typedef names and members: as declared, by the typedef names; with an
/// unnamed structure, union or enumeration in it, directly or behind a pointer or a function,
/// only that the typedef name is there, and nothing for a member; one with a typedef name of it
/// like any other; a bit-field none; each typedef name once.
static void testMemberTypes(void) {
  checkLines(
      true,
      "x86_64-linux-gnu",
      "typedef unsigned long size_t;\n"
      "typedef struct { size_t a; } T;\n"
      "typedef T *PT, T2;\n"
      "typedef T T2;\n"
      "typedef struct { int b; } *PU;\n"
      "typedef enum { E0 } FE(void);\n"
      "struct S { const T *t[2]; int b : 2; enum { K } k; union { PU u; }; struct { void *w; } v; "
      "};\n",
      "",
      TYPE_NAME("size_t", "unsigned long") PRESENT_NAME("T", "struct (unnamed)")
          TYPE_MEMBER("T", "a", "size_t") TYPE_NAME("PT", "T *") TYPE_NAME("T2", "T")
              PRESENT_NAME("PU", "struct (unnamed) *") PRESENT_NAME("FE", "enum (unnamed) (void)")
                  TYPE_MEMBER("struct S", "t", "const T *[2]") TYPE_MEMBER("struct S", "u", "PU")
                      TYPE_MEMBER("struct S", "v.w", "void *")
                          TYPE_IN("__typeof__(*(PU)0)", "b", "int", "PU *.b"));
}

/// The objects and the functions: once, with the type of the last declaration; not an
/// `overloadable` function; by its own type if that has a tag of the prototype, even if a tag of
/// the same name is declared later, or an unnamed structure; the array of `va_list` by its element.
static void testObjectTypes(void) {
  checkLines(
      true,
      "x86_64-linux-gnu",
      "int a[];\nint f();\nint f(int, const int *);\nextern int a[3];\n"
      "void o(int) __attribute__((overloadable));\n"
      "void o(char) __attribute__((overloadable));\n"
      "void p(struct Q *);\nstruct Q { int q; };\nvoid p2(struct Q *);\n"
      "struct { int u; } var;\n"
      "int print(const char *, __builtin_va_list);\n"
      "extern _Thread_local int t;\n"
      "static _Thread_local struct { int l; } *local[2];\n"
      "enum E { E0 = -1 } e;\n",
      NULL,
      AGAIN("f", "int (int, const int *)") AGAIN("a", "int[3]")
          PRESENT("p", "void (struct Q *)") TYPE_MEMBER("struct Q", "q", "int")
          AGAIN("p2", "void (struct Q *)") PRESENT("var", "struct (unnamed)") AGAIN(
              "print", "int (const char *, __typeof__((*(__builtin_va_list *)0)[0]) *)")
              "extern _Thread_local __typeof__(int) t; /* type t */\n"
              "extern _Thread_local __typeof__(local) local; /* name local: struct (unnamed) *[2] "
              "*/\n"
              "_Static_assert(((enum E)-1 < 0) == 1, \"signedness enum E\");\n" AGAIN("e", "enum E")
                  TYPE_IN("__typeof__(var)", "u", "int", "var u")
                  TYPE_IN("__typeof__(*local[0])", "l", "int", "local [0]*.l"));
  checkLines(
      true,
      "aarch64-linux-gnu",
      "int print(const char *, __builtin_va_list);\n__typeof__(*(__builtin_va_list *)0) ap;\n",
      "",
      AGAIN("print", "int (const char *, __builtin_va_list)") AGAIN("ap", "__builtin_va_list"));
  checkLines(
      true,
      "arm64-apple-macos",
      "typedef void (^Block)(int);\nvoid run(Block, int (^)(void));\n",
      "",
      TYPE_NAME("Block", "void (^)(int)") AGAIN("run", "void (Block, int (^)(void))"));
}

/// The records that only a typedef name of an array or a pointer, or an object, reaches: after
/// everything else, each once, by the first of them; not where a typedef name or a member that
/// comes later reaches it.
static void testThroughDecls(void) {
#define OFFSET(in, path, at, name) \
  "_Static_assert(__builtin_offsetof(" in ", " path ") == " at ", \"offsetof " name "\");\n"
  checkAsserts(
      "x86_64-linux-gnu",
      "typedef struct { int a; } A[2][3];\n"
      "typedef struct { int p; } *const *P;\n"
      "typedef struct { int late; } Array[2], Named;\n"
      "struct { char x; struct { int y; } in[2]; } var, *pvar;\n",
      "",
      MARKER
      "_Static_assert(sizeof(A) == 24, \"sizeof A\");\n"
      "_Static_assert(_Alignof(A) == 4, \"_Alignof A\");\n"
      "_Static_assert(sizeof(P) == 8, \"sizeof P\");\n"
      "_Static_assert(_Alignof(P) == 8, \"_Alignof P\");\n"
      "_Static_assert(sizeof(Array) == 8, \"sizeof Array\");\n"
      "_Static_assert(_Alignof(Array) == 4, \"_Alignof Array\");\n"
      "_Static_assert(sizeof(Named) == 4, \"sizeof Named\");\n"
      "_Static_assert(_Alignof(Named) == 4, \"_Alignof Named\");\n" OFFSET(
          "Named", "late", "0", "Named late")
          OFFSET("__typeof__((*(A *)0)[0][0])", "a", "0", "A [0][0].a") OFFSET(
              "__typeof__(**(P)0)", "p", "0", "P **.p") OFFSET("__typeof__(var)", "x", "0", "var x")
              OFFSET("__typeof__(var)", "in", "4", "var in")
                  OFFSET("__typeof__(var)", "in[0].y", "4", "var in[0].y"));
#undef OFFSET
}

/// A record: an anonymous union crossed by its members' names, a bit-field without an offset,
/// named members of unnamed record types by their paths (an array at element 0), a flexible
/// array member's offset; a redeclaration after the definition and an incomplete tag add
/// nothing.
static void testRecords(void) {
  checkAsserts(
      "x86_64-linux-gnu",
      "struct S {\n"
      "  char c;\n"
      "  union { int i; float f; };\n"
      "  int b : 3;\n"
      "  struct { int a; } m;\n"
      "  struct { int a; } n[3];\n"
      "  int fam[];\n"
      "};\n"
      "struct S;\n"
      "struct X;\n",
      "",
      MARKER
      "_Static_assert(sizeof(struct S) == 28, \"sizeof struct S\");\n"
      "_Static_assert(_Alignof(struct S) == 4, \"_Alignof struct S\");\n"
      "_Static_assert(__builtin_offsetof(struct S, c) == 0, \"offsetof struct S c\");\n"
      "_Static_assert(__builtin_offsetof(struct S, i) == 4, \"offsetof struct S i\");\n"
      "_Static_assert(__builtin_offsetof(struct S, f) == 4, \"offsetof struct S f\");\n"
      "_Static_assert(__builtin_offsetof(struct S, m) == 12, \"offsetof struct S m\");\n"
      "_Static_assert(__builtin_offsetof(struct S, m.a) == 12, \"offsetof struct S m.a\");\n"
      "_Static_assert(__builtin_offsetof(struct S, n) == 16, \"offsetof struct S n\");\n"
      "_Static_assert(__builtin_offsetof(struct S, n[0].a) == 16, \"offsetof struct S n[0].a\");\n"
      "_Static_assert(__builtin_offsetof(struct S, fam) == 28, \"offsetof struct S fam\");\n");
  // Nested unnamed records, arrays of arrays, and a union.
  checkAsserts(
      "x86_64-linux-gnu",
      "union U { struct { char x; struct { short y; } q[2][2]; } p; long l; };",
      "",
      MARKER
      "_Static_assert(sizeof(union U) == 16, \"sizeof union U\");\n"
      "_Static_assert(_Alignof(union U) == 8, \"_Alignof union U\");\n"
      "_Static_assert(__builtin_offsetof(union U, p) == 0, \"offsetof union U p\");\n"
      "_Static_assert(__builtin_offsetof(union U, p.x) == 0, \"offsetof union U p.x\");\n"
      "_Static_assert(__builtin_offsetof(union U, p.q) == 2, \"offsetof union U p.q\");\n"
      "_Static_assert(__builtin_offsetof(union U, p.q[0][0].y) == 2, "
      "\"offsetof union U p.q[0][0].y\");\n"
      "_Static_assert(__builtin_offsetof(union U, l) == 0, \"offsetof union U l\");\n");
}

/// Typedefs: an unnamed record through its typedef name, once; an over-aligned typedef; a
/// typedef of a named record, its members asserted through the tag only; no built-in typedef.
static void testTypedefs(void) {
  checkAsserts(
      "x86_64-linux-gnu",
      "typedef struct { int a; } T;\n"
      "typedef T T2;\n"
      "typedef int A16 __attribute__((aligned(16)));\n"
      "struct R { char r; };\n"
      "typedef struct R RT;\n"
      "typedef const struct { short s; } CV;\n"
      "typedef void V;\n"
      "typedef int F(void);\n"
      "typedef int IA[];\n"
      "typedef struct { T t; } W;\n",
      "",
      MARKER
      "_Static_assert(sizeof(T) == 4, \"sizeof T\");\n"
      "_Static_assert(_Alignof(T) == 4, \"_Alignof T\");\n"
      "_Static_assert(__builtin_offsetof(T, a) == 0, \"offsetof T a\");\n"
      "_Static_assert(sizeof(T2) == 4, \"sizeof T2\");\n"
      "_Static_assert(_Alignof(T2) == 4, \"_Alignof T2\");\n"
      "_Static_assert(sizeof(A16) == 4, \"sizeof A16\");\n"
      "_Static_assert(_Alignof(A16) == 16, \"_Alignof A16\");\n"
      "_Static_assert(sizeof(struct R) == 1, \"sizeof struct R\");\n"
      "_Static_assert(_Alignof(struct R) == 1, \"_Alignof struct R\");\n"
      "_Static_assert(__builtin_offsetof(struct R, r) == 0, \"offsetof struct R r\");\n"
      "_Static_assert(sizeof(RT) == 1, \"sizeof RT\");\n"
      "_Static_assert(_Alignof(RT) == 1, \"_Alignof RT\");\n"
      "_Static_assert(sizeof(CV) == 2, \"sizeof CV\");\n"
      "_Static_assert(_Alignof(CV) == 2, \"_Alignof CV\");\n"
      "_Static_assert(__builtin_offsetof(CV, s) == 0, \"offsetof CV s\");\n"
      "_Static_assert(sizeof(W) == 4, \"sizeof W\");\n"
      "_Static_assert(_Alignof(W) == 4, \"_Alignof W\");\n"
      "_Static_assert(__builtin_offsetof(W, t) == 0, \"offsetof W t\");\n");
}

/// Enumeration types and constants: the value as its low 64 bits and its sign, the type for
/// Clang only, once for each typing rule where they differ; the constants of an unnamed
/// enumeration too.
static void testEnums(void) {
  checkAsserts(
      "x86_64-linux-gnu",
      "enum F { B = -1, C = 0xffffffff };\n"
      "enum M { M0 = -0x7fffffffffffffffL - 1, M1 = 0xffffffffffffffffUL };\n"
      "enum { A = 1 };\n",
      "warning 2:6 enumeration values exceed range of largest integer",
      MARKER
      "_Static_assert(sizeof(enum F) == 8, \"sizeof enum F\");\n"
      "_Static_assert(_Alignof(enum F) == 8, \"_Alignof enum F\");\n"
      "_Static_assert((unsigned long long)(B) == 0xffffffffffffffffULL && ((B) <= 0) == 1, "
      "\"value B\");\n"
      "_Static_assert(_Generic(B, int: 1, default: 0), \"clang18: type B\");\n"
      "_Static_assert(_Generic(B, long: 1, default: 0), \"clang23: type B\");\n"
      "_Static_assert((unsigned long long)(C) == 0xffffffffULL && ((C) <= 0) == 0, "
      "\"value C\");\n"
      "_Static_assert(_Generic(C, long: 1, default: 0), \"clang: type C\");\n"
      "_Static_assert(sizeof(enum M) == 16, \"sizeof enum M\");\n"
      "_Static_assert(_Alignof(enum M) == 16, \"_Alignof enum M\");\n"
      "_Static_assert((unsigned long long)(M0) == 0x8000000000000000ULL && ((M0) <= 0) == 1, "
      "\"clang: value M0\");\n"
      "_Static_assert(_Generic(M0, long long: 1, default: 0), \"clang: type M0\");\n"
      "_Static_assert((unsigned long long)(M1) == 0xffffffffffffffffULL && ((M1) <= 0) == 1, "
      "\"clang: value M1\");\n"
      "_Static_assert(_Generic(M1, long long: 1, default: 0), \"clang: type M1\");\n"
      "_Static_assert((unsigned long long)(A) == 0x1ULL && ((A) <= 0) == 0, \"value A\");\n"
      "_Static_assert(_Generic(A, int: 1, default: 0), \"clang: type A\");\n");
  checkAsserts(
      "x86_64-linux-gnu",
      "enum L { L0 = -0x7fffffffffffffffL - 1 };\n"
      "enum U { U0 = 0xffffffffffffffffUL };\n"
      "enum P { P0 = (__int128)1 << 100 };\n",
      "",
      MARKER
      "_Static_assert(sizeof(enum L) == 8, \"sizeof enum L\");\n"
      "_Static_assert(_Alignof(enum L) == 8, \"_Alignof enum L\");\n"
      "_Static_assert((unsigned long long)(L0) == 0x8000000000000000ULL && ((L0) <= 0) == 1, "
      "\"value L0\");\n"
      "_Static_assert(_Generic(L0, long: 1, default: 0), \"clang: type L0\");\n"
      "_Static_assert(sizeof(enum U) == 8, \"sizeof enum U\");\n"
      "_Static_assert(_Alignof(enum U) == 8, \"_Alignof enum U\");\n"
      "_Static_assert((unsigned long long)(U0) == 0xffffffffffffffffULL && ((U0) <= 0) == 0, "
      "\"value U0\");\n"
      "_Static_assert(_Generic(U0, unsigned long: 1, default: 0), \"clang: type U0\");\n"
      "_Static_assert(sizeof(enum P) == 16, \"sizeof enum P\");\n"
      "_Static_assert(_Alignof(enum P) == 16, \"_Alignof enum P\");\n"
      "_Static_assert((unsigned long long)(P0) == 0x0ULL && ((P0) <= 0) == 1, "
      "\"clang: value P0\");\n"
      "_Static_assert(_Generic(P0, unsigned long long: 1, default: 0), \"clang: type P0\");\n");
  // On macOS the same enumeration is 64 bits wide: its values are asserted for both.
  checkAsserts(
      "arm64-apple-macos",
      "enum M { M0 = -1, M1 = 0xffffffffffffffffUL };\n",
      "warning 1:6 enumeration values exceed range of largest integer",
      MARKER
      "_Static_assert(sizeof(enum M) == 8, \"sizeof enum M\");\n"
      "_Static_assert(_Alignof(enum M) == 8, \"_Alignof enum M\");\n"
      "_Static_assert((unsigned long long)(M0) == 0xffffffffffffffffULL && ((M0) <= 0) == 1, "
      "\"value M0\");\n"
      "_Static_assert(_Generic(M0, int: 1, default: 0), \"clang18: type M0\");\n"
      "_Static_assert(_Generic(M0, long long: 1, default: 0), \"clang23: type M0\");\n"
      "_Static_assert((unsigned long long)(M1) == 0xffffffffffffffffULL && ((M1) <= 0) == 1, "
      "\"value M1\");\n"
      "_Static_assert(_Generic(M1, long long: 1, default: 0), \"clang: type M1\");\n");
}

/// A constant of an enumeration with a fixed underlying type has that type, which may be one no
/// enumeration takes otherwise (`short`, `_Bool`): its name is spelled as the type prints, a
/// typedef looked through.
static void testEnumsFixed(void) {
  checkAsserts(
      "x86_64-linux-gnu",
      "enum E : short { E0 = 1 };\n"
      "typedef unsigned char UC;\n"
      "enum G : UC { G0 };\n"
      "enum H : _Bool { H0 };\n",
      "",
      MARKER
      "_Static_assert(sizeof(enum E) == 2, \"sizeof enum E\");\n"
      "_Static_assert(_Alignof(enum E) == 2, \"_Alignof enum E\");\n"
      "_Static_assert((unsigned long long)(E0) == 0x1ULL && ((E0) <= 0) == 0, \"value E0\");\n"
      "_Static_assert(_Generic(E0, short: 1, default: 0), \"clang: type E0\");\n"
      "_Static_assert(sizeof(UC) == 1, \"sizeof UC\");\n"
      "_Static_assert(_Alignof(UC) == 1, \"_Alignof UC\");\n"
      "_Static_assert(sizeof(enum G) == 1, \"sizeof enum G\");\n"
      "_Static_assert(_Alignof(enum G) == 1, \"_Alignof enum G\");\n"
      "_Static_assert((unsigned long long)(G0) == 0x0ULL && ((G0) <= 0) == 1, \"value G0\");\n"
      "_Static_assert(_Generic(G0, unsigned char: 1, default: 0), \"clang: type G0\");\n"
      "_Static_assert(sizeof(enum H) == 1, \"sizeof enum H\");\n"
      "_Static_assert(_Alignof(enum H) == 1, \"_Alignof enum H\");\n"
      "_Static_assert((unsigned long long)(H0) == 0x0ULL && ((H0) <= 0) == 1, \"value H0\");\n"
      "_Static_assert(_Generic(H0, _Bool: 1, default: 0), \"clang: type H0\");\n");
}

/// The two typing rules of Clang on enumerations nested in each other, whose constants are
/// declared in turns, and on one with a `mode`: each constant that fits `int` gets the pair of
/// assertions only if a constant of its own enumeration does not fit, before or after it.
static void testEnumTypingRules(void) {
  static const char kSrc[] =
      "enum { A0 = sizeof(enum { B0 }), A1 = 0x80000000, A2 = sizeof(enum { C0 = 1L << 40, C1 "
      "= 2 }) };\n"
      "enum { D0, D1 = 1L << 40 } __attribute__((mode(DI)));\n";
  static const char *const kLines[] = {
      "_Generic(B0, int: 1, default: 0), \"clang: type B0\"",
      "_Generic(A0, int: 1, default: 0), \"clang18: type A0\"",
      "_Generic(A0, unsigned int: 1, default: 0), \"clang23: type A0\"",
      "_Generic(A1, unsigned int: 1, default: 0), \"clang: type A1\"",
      "_Generic(C0, unsigned long: 1, default: 0), \"clang: type C0\"",
      "_Generic(C1, int: 1, default: 0), \"clang18: type C1\"",
      "_Generic(C1, unsigned long: 1, default: 0), \"clang23: type C1\"",
      "_Generic(A2, int: 1, default: 0), \"clang18: type A2\"",
      "_Generic(A2, unsigned int: 1, default: 0), \"clang23: type A2\"",
      "_Generic(D0, int: 1, default: 0), \"clang18: type D0\"",
      "_Generic(D0, long: 1, default: 0), \"clang23: type D0\"",
      "_Generic(D1, long: 1, default: 0), \"clang: type D1\"",
  };
  StringBuffer out;
  StringBuffer_init(&out);
  assertSource("x86_64-linux-gnu", kSrc, "", &out);
  printf("%s", out.data);
  // Every type assertion, in order, and no other.
  const char *at = out.data;
  for (size_t i = 0; i < sizeof(kLines) / sizeof(kLines[0]); ++i) {
    at = strstr(at, "_Generic(");
    TEST_ASSERT(at && strncmp(at, kLines[i], strlen(kLines[i])) == 0, kLines[i]);
    ++at;
  }
  TEST_ASSERT(!strstr(at, "_Generic("), "no other type assertion");
  StringBuffer_done(&out);
}

/// An enumeration constant whose implicit value wraps past the largest type (Clang's warning
/// `incremented enumerator value ... is not representable`): its value and the ones after it are
/// Clang's, GCC's being 2^64 more, so their value lines are for Clang alone; on the Linux
/// targets the enumeration takes GCC's layout, of the 128-bit type when GCC's values need 65
/// bits.
static void testEnumsIncremented(void) {
  static const char kSrc[] =
      "enum I { I0 = 0xffffffffffffffffUL, I1, I2 };\n"
      "enum J { J0 = 0x7fffffffffffffffL, J1, J2 = 1 };\n";
  static const char kWarnings[] =
      "warning 1:37 incremented enumerator value 18446744073709551616 is not representable in "
      "the largest integer type / "
      "warning 2:36 incremented enumerator value 9223372036854775808 is not representable in "
      "the largest integer type";
  static const char kConstants[] =
      "_Static_assert((unsigned long long)(I0) == 0xffffffffffffffffULL && ((I0) <= 0) == 0, "
      "\"%svalue I0\");\n"
      "_Static_assert(_Generic(I0, unsigned long: 1, default: 0), \"clang: type I0\");\n"
      "_Static_assert((unsigned long long)(I1) == 0x0ULL && ((I1) <= 0) == 1, "
      "\"clang: value I1\");\n"
      "_Static_assert(_Generic(I1, int: 1, default: 0), \"clang18: type I1\");\n"
      "_Static_assert(_Generic(I1, unsigned long: 1, default: 0), \"clang23: type I1\");\n"
      "_Static_assert((unsigned long long)(I2) == 0x1ULL && ((I2) <= 0) == 0, "
      "\"clang: value I2\");\n"
      "_Static_assert(_Generic(I2, int: 1, default: 0), \"clang18: type I2\");\n"
      "_Static_assert(_Generic(I2, unsigned long: 1, default: 0), \"clang23: type I2\");\n"
      "_Static_assert(sizeof(enum J) == 8, \"sizeof enum J\");\n"
      "_Static_assert(_Alignof(enum J) == 8, \"_Alignof enum J\");\n"
      "_Static_assert((unsigned long long)(J0) == 0x7fffffffffffffffULL && ((J0) <= 0) == 0, "
      "\"value J0\");\n"
      "_Static_assert(_Generic(J0, long: 1, default: 0), \"clang: type J0\");\n"
      "_Static_assert((unsigned long long)(J1) == 0x8000000000000000ULL && ((J1) <= 0) == 1, "
      "\"clang: value J1\");\n"
      "_Static_assert(_Generic(J1, long: 1, default: 0), \"clang: type J1\");\n"
      "_Static_assert((unsigned long long)(J2) == 0x1ULL && ((J2) <= 0) == 0, "
      "\"value J2\");\n"
      "_Static_assert(_Generic(J2, int: 1, default: 0), \"clang18: type J2\");\n"
      "_Static_assert(_Generic(J2, long: 1, default: 0), \"clang23: type J2\");\n";
  char expected[4096];
  snprintf(
      expected,
      sizeof(expected),
      "%s"
      "_Static_assert(sizeof(enum I) == 16, \"sizeof enum I\");\n"
      "_Static_assert(_Alignof(enum I) == 16, \"_Alignof enum I\");\n",
      MARKER);
  size_t used = strlen(expected);
  snprintf(expected + used, sizeof(expected) - used, kConstants, "clang: ");
  checkAsserts("x86_64-linux-gnu", kSrc, kWarnings, expected);
  checkAsserts("aarch64-linux-gnu", kSrc, kWarnings, expected);
  // On macOS the enumeration is Clang's, of 64 bits.
  snprintf(
      expected,
      sizeof(expected),
      "%s"
      "_Static_assert(sizeof(enum I) == 8, \"sizeof enum I\");\n"
      "_Static_assert(_Alignof(enum I) == 8, \"_Alignof enum I\");\n",
      MARKER);
  used = strlen(expected);
  snprintf(expected + used, sizeof(expected) - used, kConstants, "");
  checkAsserts("arm64-apple-macos", kSrc, kWarnings, expected);
}

/// The signedness of an enumeration: of its compatible type or its fixed underlying type; none
/// with a constant that wrapped, nor without a tag.
static void testEnumsSignedness(void) {
  checkLines(
      true,
      "x86_64-linux-gnu",
      "enum U { U0 };\nenum S { S0 = -1 };\nenum W { W0 = 0x7fffffffffffffffL, W1 };\n"
      "enum F : signed char { F0 };\nenum B : _Bool { B0 };\nenum { N0 = -1 };\n"
      "enum __attribute__((packed)) P { P0 = -1 };\n",
      NULL,
      "_Static_assert(((enum U)-1 < 0) == 0, \"signedness enum U\");\n"
      "_Static_assert(((enum S)-1 < 0) == 1, \"signedness enum S\");\n"
      "_Static_assert(((enum F)-1 < 0) == 1, \"signedness enum F\");\n"
      "_Static_assert(((enum B)-1 < 0) == 0, \"signedness enum B\");\n"
      "_Static_assert(((enum P)-1 < 0) == 1, \"signedness enum P\");\n");
}

/// An enumerator with a value written after a wrapped constant may be computed from it (`K2 =
/// K1`), with Clang's value where GCC's differs: the enumeration's layout is then counted with
/// Clang's values, which give the size of both compilers here (8: GCC's values are 2^63, Clang's
/// -2^63). The wrapped constant's value is still for Clang alone; `value K2`, whose GCC value
/// is 2^63 too, is not marked (GCC's value is not carried through expressions).
static void testEnumsIncrementedThenWritten(void) {
  static const char kSrc[] =
      "enum K { K0 = 0x7fffffffffffffffL, K1, K2 = K1 };\n"
      "enum Q { Q0 = 0x7fffffffffffffffL, Q1, Q2 = Q1 + 1 };\n";
  static const char kWarnings[] =
      "warning 1:36 incremented enumerator value 9223372036854775808 is not representable in "
      "the largest integer type / "
      "warning 2:36 incremented enumerator value 9223372036854775808 is not representable in "
      "the largest integer type";
  static const char kExpected[] = MARKER
      "_Static_assert(sizeof(enum K) == 8, \"sizeof enum K\");\n"
      "_Static_assert(_Alignof(enum K) == 8, \"_Alignof enum K\");\n"
      "_Static_assert((unsigned long long)(K0) == 0x7fffffffffffffffULL && ((K0) <= 0) == 0, "
      "\"value K0\");\n"
      "_Static_assert(_Generic(K0, long: 1, default: 0), \"clang: type K0\");\n"
      "_Static_assert((unsigned long long)(K1) == 0x8000000000000000ULL && ((K1) <= 0) == 1, "
      "\"clang: value K1\");\n"
      "_Static_assert(_Generic(K1, long: 1, default: 0), \"clang: type K1\");\n"
      "_Static_assert((unsigned long long)(K2) == 0x8000000000000000ULL && ((K2) <= 0) == 1, "
      "\"value K2\");\n"
      "_Static_assert(_Generic(K2, long: 1, default: 0), \"clang: type K2\");\n"
      "_Static_assert(sizeof(enum Q) == 8, \"sizeof enum Q\");\n"
      "_Static_assert(_Alignof(enum Q) == 8, \"_Alignof enum Q\");\n"
      "_Static_assert((unsigned long long)(Q0) == 0x7fffffffffffffffULL && ((Q0) <= 0) == 0, "
      "\"value Q0\");\n"
      "_Static_assert(_Generic(Q0, long: 1, default: 0), \"clang: type Q0\");\n"
      "_Static_assert((unsigned long long)(Q1) == 0x8000000000000000ULL && ((Q1) <= 0) == 1, "
      "\"clang: value Q1\");\n"
      "_Static_assert(_Generic(Q1, long: 1, default: 0), \"clang: type Q1\");\n"
      "_Static_assert((unsigned long long)(Q2) == 0x8000000000000001ULL && ((Q2) <= 0) == 1, "
      "\"value Q2\");\n"
      "_Static_assert(_Generic(Q2, long: 1, default: 0), \"clang: type Q2\");\n";
  checkAsserts("x86_64-linux-gnu", kSrc, kWarnings, kExpected);
  checkAsserts("aarch64-linux-gnu", kSrc, kWarnings, kExpected);
}

/// Nothing after an error; warnings do not stop the assertions.
static void testErrors(void) {
  checkAsserts(
      "x86_64-linux-gnu",
      "struct S { int a; };\nint y = undeclared;\n",
      "error 2:9 use of undeclared identifier 'undeclared'",
      "");
  checkAsserts(
      "x86_64-linux-gnu",
      "struct S { int a; };\nint a[];\n",
      "warning 2:5 tentative array definition assumed to have one element",
      MARKER
      "_Static_assert(sizeof(struct S) == 4, \"sizeof struct S\");\n"
      "_Static_assert(_Alignof(struct S) == 4, \"_Alignof struct S\");\n"
      "_Static_assert(__builtin_offsetof(struct S, a) == 0, \"offsetof struct S a\");\n");
}

/// Check the bit-field objects of \p src on x86-64 Linux.
///
/// \param src The translation unit.
/// \param diags The expected diagnostics.
/// \param expected The expected text.
static void checkBitFields(const char *src, const char *diags, const char *expected) {
  StringBuffer out;
  StringBuffer_init(&out);
  printf("  row: %s\n", src);
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src);
  ParserFixture_parse(&f);
  LayoutAssert_printBitFields(&f.sema, &out);
  ParserFixture_expectDiags(&f, diags);
  ParserFixture_done(&f);
  bool same = strcmp(out.data, expected) == 0;
  if (!same)
    printf("--- objects:\n%s--- expected:\n%s---\n", out.data, expected);
  TEST_ASSERT(same, "the bit-field objects");
  StringBuffer_done(&out);
}

/// The bit-field objects: a record through its tag and not again through its typedefs; an unnamed
/// record through its first typedef name only; an element of an array and the field after it, whose
/// object is of the outer type again; a record that only a typedef name of arrays leads to, a
/// bit-field of an enumeration type without a tag, which has no name; enumeration constants and
/// records without bit-fields give nothing; the marker line alone without a bit-field; nothing
/// after an error, but after a warning all of it.
static void testBitFields(void) {
  checkBitFields(
      "struct S { int k; struct { char c; int a : 1; } m[2]; int : 3; int b : 2; };\n"
      "typedef struct S ST;\n"
      "typedef struct { _Bool t : 1; } T;\n"
      "typedef T T2;\n"
      "struct U { T t; int n; };\n"
      "enum E { E0 };\n"
      "int w[];\n"
      "typedef struct { enum { Z } z : 1; struct { int : 7; unsigned n : 1; } in[2]; } A[2];\n",
      "warning 7:5 tentative array definition assumed to have one element",
      "# 1 \"subc-bit-fields\"\n"
      "const __typeof__(((struct S *)0)->m[0]) subc_ones_0 = {.a = -1}; "
      "/* 8 1 struct S m[0].a: int */\n"
      "const __typeof__(((struct S *)0)->m[0]) subc_bit_0_0 = {.a = (unsigned __int128)1 << 0};\n"
      "const struct S subc_ones_1 = {.b = -1}; /* 99 2 struct S b: int */\n"
      "const struct S subc_bit_1_0 = {.b = (unsigned __int128)1 << 0};\n"
      "const struct S subc_bit_1_1 = {.b = (unsigned __int128)1 << 1};\n"
      "const T subc_ones_2 = {.t = -1}; /* 0 1 T t: _Bool */\n"
      "const T subc_bit_2_0 = {.t = (unsigned __int128)1 << 0};\n"
      "const __typeof__((*(A *)0)[0]) subc_ones_3 = {.z = -1}; /* 0 1 A [0].z: enum (unnamed) */\n"
      "const __typeof__((*(A *)0)[0]) subc_bit_3_0 = {.z = (unsigned __int128)1 << 0};\n"
      "const __typeof__(((__typeof__((*(A *)0)[0]) *)0)->in[0]) subc_ones_4 = {.n = -1}; "
      "/* 7 1 A [0].in[0].n: unsigned int */\n"
      "const __typeof__(((__typeof__((*(A *)0)[0]) *)0)->in[0]) subc_bit_4_0 = "
      "{.n = (unsigned __int128)1 << 0};\n");
  checkBitFields("struct S { int a; int : 3; };\n", "", "# 1 \"subc-bit-fields\"\n");
  checkBitFields(
      "struct S { int a : 3; };\nint y = undeclared;\n",
      "error 2:9 use of undeclared identifier 'undeclared'",
      "");
}

/// \param text A text.
/// \return its number of lines.
static size_t lineCount(const char *text) {
  size_t n = 0;
  for (; *text; ++text)
    n += *text == '\n';
  return n;
}

/// A record type is asserted once, however many typedefs and members use it: the text is
/// linear in the source.
static void testLinear(void) {
  StringBuffer src, out;
  StringBuffer_init(&src);
  StringBuffer_init(&out);
  StringBuffer_append(&src, "typedef struct {");
  for (int i = 0; i < 100; ++i)
    StringBuffer_appendSprintf(&src, " int a%d;", i);
  StringBuffer_append(&src, " } T;\nstruct S {");
  for (int i = 0; i < 100; ++i)
    StringBuffer_appendSprintf(&src, " T m%d;", i);
  StringBuffer_append(&src, " };\n");
  for (int i = 0; i < 100; ++i)
    StringBuffer_appendSprintf(&src, "typedef T T%d;\n", i);
  assertSource("x86_64-linux-gnu", src.data, "", &out);
  // T: 3 + 200; struct S: 2 + 200; each typedef: 3.
  printf("  %zu lines\n", lineCount(out.data));
  TEST_ASSERT(lineCount(out.data) == 1 + 203 + 202 + 300, "each record asserted once");
  StringBuffer_done(&out);
  StringBuffer_done(&src);
}

/// A chain of typedef names, each of a pointer to the one before: the walk looks at each once, not
/// at all those before it, whether a structure without a tag is at its end or not.
static void testLinearChain(void) {
  static const char *const kEnds[] = {"int", "struct { int m, b : 2; }"};
  for (size_t i = 0; i < sizeof(kEnds) / sizeof(kEnds[0]); ++i) {
    StringBuffer src, out;
    StringBuffer_init(&src);
    StringBuffer_init(&out);
    StringBuffer_appendSprintf(&src, "typedef %s *T0;\n", kEnds[i]);
    for (int n = 1; n < 8000; ++n)
      StringBuffer_appendSprintf(&src, "typedef T%d *T%d;\n", n - 1, n);
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", src.data);
    ParserFixture_parse(&f);
    clock_t start = clock();
    LayoutAssert_print(&f.sema, &out);
    LayoutAssert_printBitFields(&f.sema, &out);
    double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
    printf("  a chain to %s: %.3f s\n", kEnds[i], seconds);
    // The members, once: an offset and a type, a bit-field of three objects.
    TEST_ASSERT(lineCount(out.data) == 1 + 3 * 8000 + 1 + i * 5, "the lines of the chain");
    TEST_ASSERT(seconds < 0.5, "the time is linear in the length of the chain");
    ParserFixture_done(&f);
    StringBuffer_done(&out);
    StringBuffer_done(&src);
  }
}

int test_layout_assert_main(void) {
  printf("=== LayoutAssert Unit Tests ===\n\n");
  testRecords();
  testTypedefs();
  testMemberTypes();
  testObjectTypes();
  testThroughDecls();
  testEnums();
  testEnumsFixed();
  testEnumTypingRules();
  testEnumsIncremented();
  testEnumsSignedness();
  testEnumsIncrementedThenWritten();
  testErrors();
  testBitFields();
  testLinear();
  testLinearChain();
  printf("\nAll LayoutAssert tests passed!\n");
  return 0;
}
