/// \file test_parse_decl.c
/// Unit tests for the parser of declarations: the declaration specifiers and the types they
/// build, with Clang's diagnostics for the combinations it rejects; declarators of every shape;
/// abstract declarators; the decision between a typedef name and a declarator name; the
/// recovery at file scope; `__extension__`; what subc does not support; and `#pragma pack`
/// applied wherever the parser meets it.
///
/// The expected types and diagnostics are Clang 18's (`clang -std=c11 -fsyntax-only
/// --target=x86_64-linux-gnu`, the types from `-Xclang -ast-dump`), but where a row says
/// otherwise.

#include "ParserFixture.h"
#include "test_common.h"

#include <string.h>

/// A declaration and what it gives.
typedef struct DeclRow {
  /// The source.
  const char *src;
  /// A name it declares, or NULL if it declares none to check.
  const char *name;
  /// The type of \c name, as QualType_print() spells it.
  const char *type;
  /// Whether the declaration of \c name is invalid.
  bool invalid;
  /// The diagnostics, as ParserFixture_expectDiags() describes them.
  const char *diags;
} DeclRow;

/// Parse each row on \p target and check its diagnostics and the type of its name.
///
/// \param target The name of the target.
/// \param rows The rows.
/// \param count Their number.
/// \param flags PARSER_FIXTURE_* bits.
static void checkDeclRows(const char *target, const DeclRow *rows, size_t count, unsigned flags) {
  for (size_t i = 0; i < count; ++i) {
    const DeclRow *row = &rows[i];
    ParserFixture f;
    ParserFixture_initWith(&f, target, row->src, flags);
    ParserFixture_parse(&f);
    printf("  row: %s\n", row->src);
    ParserFixture_expectDiags(&f, row->diags);
    if (row->name) {
      ParserFixture_expectType(&f, row->name, row->type);
      TEST_ASSERT(
          ParserFixture_lookup(&f, row->name)->invalid == row->invalid,
          "the declaration is invalid as in Clang");
    } else {
      TEST_ASSERT(!ParserFixture_lookup(&f, "x"), "x is not declared");
    }
    ParserFixture_done(&f);
  }
}

// ---------------------------------------------------------------------------------------------
// Declaration specifiers

/// Each combination of specifiers that builds a type, the conflicts with the specifier Clang
/// drops, the storage classes and function specifiers.
static void testSpecifiers(void) {
  static const DeclRow rows[] = {
      {"unsigned x;", "x", "unsigned int", false, ""},
      {"signed x;", "x", "int", false, ""},
      {"short x;", "x", "short", false, ""},
      {"short int x;", "x", "short", false, ""},
      {"unsigned short int x;", "x", "unsigned short", false, ""},
      {"long x;", "x", "long", false, ""},
      {"long int x;", "x", "long", false, ""},
      {"unsigned long x;", "x", "unsigned long", false, ""},
      {"long long x;", "x", "long long", false, ""},
      {"long long int x;", "x", "long long", false, ""},
      {"unsigned long long x;", "x", "unsigned long long", false, ""},
      {"long unsigned long x;", "x", "unsigned long long", false, ""},
      {"int long long unsigned x;", "x", "unsigned long long", false, ""},
      {"char x;", "x", "char", false, ""},
      {"signed char x;", "x", "signed char", false, ""},
      {"char signed x;", "x", "signed char", false, ""},
      {"unsigned char x;", "x", "unsigned char", false, ""},
      {"_Bool x;", "x", "_Bool", false, ""},
      {"float x;", "x", "float", false, ""},
      {"double x;", "x", "double", false, ""},
      {"long double x;", "x", "long double", false, ""},
      {"double long x;", "x", "long double", false, ""},
      {"__int128 x;", "x", "__int128", false, ""},
      {"unsigned __int128 x;", "x", "unsigned __int128", false, ""},
      {"signed __int128 x;", "x", "__int128", false, ""},
      {"_Complex double x;", "x", "_Complex double", false, ""},
      {"double _Complex x;", "x", "_Complex double", false, ""},
      {"_Complex float x;", "x", "_Complex float", false, ""},
      {"_Complex long double x;", "x", "_Complex long double", false, ""},
      {"_Complex int x;", "x", "_Complex int", false, ""},
      {"_Complex unsigned char x;", "x", "_Complex unsigned char", false, ""},
      {"_Complex x;",
       "x",
       "_Complex double",
       false,
       "warning 1:1 plain '_Complex' requires a type specifier; assuming '_Complex double'"},
      {"_Complex unsigned x;", "x", "_Complex unsigned int", false, ""},
      {"const volatile int x;", "x", "const volatile int", false, ""},
      {"int const x;", "x", "const int", false, ""},
      {"__const int x;", "x", "const int", false, ""},
      {"__volatile__ int x;", "x", "volatile int", false, ""},
      {"__signed__ char x;", "x", "signed char", false, ""},
      {"__signed x;", "x", "int", false, ""},
      {"void *x;", "x", "void *", false, ""},
      {"__int128_t x;", "x", "__int128_t", false, ""},
      {"__uint128_t x;", "x", "__uint128_t", false, ""},
      {"__builtin_va_list x;", "x", "__builtin_va_list", false, ""},
      {"typedef int T; T x;", "x", "T", false, ""},
      {"typedef int T; const T x;", "x", "const T", false, ""},
      {"typedef const int CI; const CI x;", "x", "const CI", false, ""},
      {"int int x;",
       "x",
       "int",
       false,
       "error 1:5 cannot combine with previous 'int' declaration specifier"},
      {"long long long x;",
       "x",
       "long long",
       false,
       "error 1:11 cannot combine with previous 'long long' declaration specifier"},
      {"short long x;",
       "x",
       "short",
       false,
       "error 1:7 cannot combine with previous 'short' declaration specifier"},
      {"long short x;",
       "x",
       "long",
       false,
       "error 1:6 cannot combine with previous 'long' declaration specifier"},
      {"signed unsigned x;",
       "x",
       "int",
       false,
       "error 1:8 cannot combine with previous 'signed' declaration specifier"},
      {"unsigned signed x;",
       "x",
       "unsigned int",
       false,
       "error 1:10 cannot combine with previous 'unsigned' declaration specifier"},
      {"unsigned float x;", "x", "float", false, "error 1:1 'float' cannot be signed or unsigned"},
      {"signed double x;", "x", "double", false, "error 1:1 'double' cannot be signed or unsigned"},
      {"unsigned _Bool x;", "x", "_Bool", false, "error 1:1 '_Bool' cannot be signed or unsigned"},
      {"signed void *x;", "x", "void *", false, "error 1:1 'void' cannot be signed or unsigned"},
      {"char double x;",
       "x",
       "char",
       false,
       "error 1:6 cannot combine with previous 'char' declaration specifier"},
      {"float int x;",
       "x",
       "float",
       false,
       "error 1:7 cannot combine with previous 'float' declaration specifier"},
      {"long double long x;", "x", "long long", false, "error 1:1 'long long double' is invalid"},
      {"long float x;", "x", "long", false, "error 1:1 'long float' is invalid"},
      {"short double x;", "x", "short", false, "error 1:1 'short double' is invalid"},
      {"long _Bool x;", "x", "long", false, "error 1:1 'long _Bool' is invalid"},
      {"long __int128 x;", "x", "long", false, "error 1:1 'long __int128' is invalid"},
      {"__int128 long x;", "x", "long", false, "error 1:10 'long __int128' is invalid"},
      {"unsigned long float x;",
       "x",
       "long",
       false,
       "error 1:1 'float' cannot be signed or unsigned / error 1:10 'long float' is invalid"},
      {"long unsigned float x;",
       "x",
       "long",
       false,
       "error 1:6 'float' cannot be signed or unsigned / error 1:1 'long float' is invalid"},
      {"_Imaginary double x;", "x", "double", false, "error 1:1 imaginary types are not supported"},
      {"_Imaginary x;",
       "x",
       "double",
       false,
       "warning 1:1 plain '_Complex' requires a type specifier; assuming '_Complex double' / "
       "error 1:1 imaginary types are not supported"},
      {"_Complex __int128 x;", "x", "__int128", false, "error 1:1 '_Complex __int128' is invalid"},
      {"_Complex _Bool x;", "x", "_Bool", false, "error 1:1 '_Complex _Bool' is invalid"},
      {"_Complex _Complex double x;",
       "x",
       "_Complex double",
       false,
       "warning 1:10 duplicate 'complex' declaration specifier"},
      {"_Complex _Imaginary double x;",
       "x",
       "_Complex double",
       false,
       "error 1:10 cannot combine with previous 'complex' declaration specifier"},
      {"signed signed int x;",
       "x",
       "int",
       false,
       "warning 1:8 duplicate 'signed' declaration specifier"},
      {"unsigned unsigned x;",
       "x",
       "unsigned int",
       false,
       "warning 1:10 duplicate 'unsigned' declaration specifier"},
      {"short short x;",
       "x",
       "short",
       false,
       "warning 1:7 duplicate 'short' declaration specifier"},
      {"typedef int T; unsigned T x;",
       NULL,
       NULL,
       false,
       "error 1:25 redefinition of 'T' as different kind of symbol / note 1:13 previous "
       "definition is here / error 1:26 expected ';' after top level declarator"},
      {"typedef int T; T int x;",
       "x",
       "T",
       false,
       "error 1:18 cannot combine with previous 'type-name' declaration specifier"},
      {"typedef int T; int T x;",
       NULL,
       NULL,
       false,
       "error 1:20 redefinition of 'T' as different kind of symbol / note 1:13 previous "
       "definition is here / error 1:21 expected ';' after top level declarator"},
      {"typedef int T; T T x;",
       NULL,
       NULL,
       false,
       "error 1:18 redefinition of 'T' as different kind of symbol / note 1:13 previous "
       "definition is here / error 1:19 expected ';' after top level declarator"},
      {"_Bool int x;",
       "x",
       "_Bool",
       false,
       "error 1:7 cannot combine with previous '_Bool' declaration specifier"},
      {"const const int x;",
       "x",
       "const int",
       false,
       "warning 1:7 duplicate 'const' declaration specifier"},
      {"volatile volatile int x;",
       "x",
       "volatile int",
       false,
       "warning 1:10 duplicate 'volatile' declaration specifier"},
      {"const __const int x;",
       "x",
       "const int",
       false,
       "warning 1:7 duplicate 'const' declaration specifier"},
      {"int * restrict restrict x;",
       "x",
       "int *restrict",
       false,
       "warning 1:16 duplicate 'restrict' declaration specifier"},
      {"static extern int x;",
       "x",
       "int",
       false,
       "error 1:8 cannot combine with previous 'static' declaration specifier"},
      {"extern static int x;",
       "x",
       "int",
       false,
       "error 1:8 cannot combine with previous 'extern' declaration specifier"},
      {"static static int x;",
       "x",
       "int",
       false,
       "warning 1:8 duplicate 'static' declaration specifier"},
      {"typedef static int x;",
       "x",
       "int",
       false,
       "error 1:9 cannot combine with previous 'typedef' declaration specifier"},
      {"static typedef int x;",
       "x",
       "int",
       false,
       "error 1:8 cannot combine with previous 'static' declaration specifier"},
      {"_Thread_local _Thread_local int x;",
       "x",
       "int",
       false,
       "warning 1:15 duplicate '_Thread_local' declaration specifier"},
      {"typedef _Thread_local int x;",
       "x",
       "int",
       false,
       "error 1:9 cannot combine with previous 'typedef' declaration specifier"},
      {"_Thread_local typedef int x;",
       "x",
       "int",
       false,
       "error 1:15 cannot combine with previous '_Thread_local' declaration specifier"},
      {"static _Thread_local int x;", "x", "int", false, ""},
      {"extern _Thread_local int x;", "x", "int", false, ""},
      {"_Thread_local static int x;", "x", "int", false, ""},
      {"inline inline void x(void);",
       "x",
       "void (void)",
       false,
       "warning 1:8 duplicate 'inline' declaration specifier"},
      {"_Noreturn _Noreturn void x(void);",
       "x",
       "void (void)",
       false,
       "warning 1:11 duplicate '_Noreturn' declaration specifier"},
      {"__inline__ __inline void x(void);",
       "x",
       "void (void)",
       false,
       "warning 1:12 duplicate 'inline' declaration specifier"},
      {"static __inline__ int x(void);", "x", "int (void)", false, ""},
  };
  checkDeclRows("x86_64-linux-gnu", rows, sizeof(rows) / sizeof(rows[0]), 0);
}

/// The extensions among the specifiers under -pedantic.
static void testSpecifiersPedantic(void) {
  static const DeclRow rows[] = {
      {"_Complex int x;",
       "x",
       "_Complex int",
       false,
       "warning 1:10 complex integer types are a GNU extension"},
      {"_Complex unsigned char x;",
       "x",
       "_Complex unsigned char",
       false,
       "warning 1:19 complex integer types are a GNU extension"},
      {"int _Complex x;",
       "x",
       "_Complex int",
       false,
       "warning 1:1 complex integer types are a GNU extension"},
      // No type keyword is written: Clang's warning has no location.
      {"_Complex unsigned x;",
       "x",
       "_Complex unsigned int",
       false,
       "warning ? complex integer types are a GNU extension"},
      {"_Complex long x;",
       "x",
       "_Complex long",
       false,
       "warning ? complex integer types are a GNU extension"},
  };
  checkDeclRows("x86_64-linux-gnu", rows, sizeof(rows) / sizeof(rows[0]), PARSER_FIXTURE_PEDANTIC);
}

/// The storage class, `_Thread_local`, `inline` and `_Noreturn` are recorded on the declaration.
static void testStorageRecorded(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "static int a; extern int b; _Thread_local int c; static _Thread_local int d;\n"
      "typedef int T; static inline int f(void); _Noreturn void g(void); register int r;\n");
  ParserFixture_parse(&f);
  // `register` at file scope is Clang's error; the declaration keeps it, invalid.
  ParserFixture_expectDiags(&f, "error 2:80 illegal storage class on file-scoped variable");
  TEST_ASSERT(ParserFixture_lookup(&f, "a")->storage == SC_STATIC, "a is static");
  TEST_ASSERT(ParserFixture_lookup(&f, "b")->storage == SC_EXTERN, "b is extern");
  TEST_ASSERT(ParserFixture_lookup(&f, "c")->storage == SC_THREAD_LOCAL, "c is _Thread_local");
  TEST_ASSERT(
      ParserFixture_lookup(&f, "d")->storage == (SC_STATIC | SC_THREAD_LOCAL),
      "d is static _Thread_local");
  Decl *t = ParserFixture_lookup(&f, "T");
  TEST_ASSERT(t->kind == DECL_TYPEDEF && t->storage == SC_TYPEDEF, "T is a typedef name");
  Decl *fn = ParserFixture_lookup(&f, "f");
  TEST_ASSERT(fn->kind == DECL_FUNCTION && fn->isInline, "f is inline");
  TEST_ASSERT(fn->storage == SC_STATIC && fn->linkage == LINKAGE_INTERNAL, "f is static");
  TEST_ASSERT(ParserFixture_lookup(&f, "g")->noreturn, "g is _Noreturn");
  Decl *r = ParserFixture_lookup(&f, "r");
  TEST_ASSERT(r->storage == SC_REGISTER && r->invalid, "r is register, invalid");
  ParserFixture_done(&f);
}

/// `_Alignas` of a type and of an integer constant is recorded; a value that is not a power of 2
/// is Clang's error, and not recorded.
static void testAlignAs(void) {
  ParserFixture f;
  ParserFixture_init(
      &f,
      "x86_64-linux-gnu",
      "_Alignas(8) int a; _Alignas(double) char b; _Alignas(4) _Alignas(16) int c;\n"
      "_Alignas(long double) char d; _Alignas(3) int e;\n");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "error 2:31 requested alignment is not a power of 2");
  TEST_ASSERT(ParserFixture_lookup(&f, "a")->alignAs == 8, "a is aligned to 8");
  TEST_ASSERT(ParserFixture_lookup(&f, "b")->alignAs == 8, "b is aligned as double");
  TEST_ASSERT(ParserFixture_lookup(&f, "c")->alignAs == 16, "c has the largest");
  TEST_ASSERT(ParserFixture_lookup(&f, "d")->alignAs == 16, "d is aligned as long double");
  TEST_ASSERT(ParserFixture_lookup(&f, "e")->alignAs == 0, "3 is not an alignment");
  ParserFixture_done(&f);
}

// ---------------------------------------------------------------------------------------------
// Declarators

/// Each declarator shape of the corpus and of Clang's catalog, with the errors of the
/// derivations C forbids and Clang's recovery.
static void testDeclarators(void) {
  static const DeclRow rows[] = {
      {"int *x;", "x", "int *", false, ""},
      {"int **x;", "x", "int **", false, ""},
      {"int *const x;", "x", "int *const", false, ""},
      {"int *const *volatile x;", "x", "int *const *volatile", false, ""},
      {"const int *x;", "x", "const int *", false, ""},
      {"int x[3];", "x", "int[3]", false, ""},
      {"int x[3][4];", "x", "int[3][4]", false, ""},
      {"int (*x)[3];", "x", "int (*)[3]", false, ""},
      {"int *x[3];", "x", "int *[3]", false, ""},
      {"int (*x)(int);", "x", "int (*)(int)", false, ""},
      {"int (*x)(int, char *);", "x", "int (*)(int, char *)", false, ""},
      {"int (*(*x)(void))[3];", "x", "int (*(*)(void))[3]", false, ""},
      {"int (*(*(*(*x)[2])(int))[3])(void);", "x", "int (*(*(*(*)[2])(int))[3])(void)", false, ""},
      {"char *(*x[2])(void);", "x", "char *(*[2])(void)", false, ""},
      {"void x(int, ...);", "x", "void (int, ...)", false, ""},
      {"int x();", "x", "int ()", false, ""},
      {"int x(void);", "x", "int (void)", false, ""},
      // The function type spells the qualifiers of its parameters as Clang does (sugar, see
      // TypeTable_function()).
      {"void x(int a[restrict], int b[16]);", "x", "void (int *restrict, int *)", false, ""},
      {"void x(int a[const static 4], const int b[restrict 5]);",
       "x",
       "void (int *const, const int *restrict)",
       false,
       ""},
      {"void x(int (*)(int, int));", "x", "void (int (*)(int, int))", false, ""},
      {"typedef int (*x)(int __key, char *__arg);", "x", "int (*)(int, char *)", false, ""},
      {"typedef void (*x)();", "x", "void (*)()", false, ""},
      {"int (x);", "x", "int", false, ""},
      {"int ((x));", "x", "int", false, ""},
      {"int (*x(void))[3];", "x", "int (*(void))[3]", false, ""},
      {"int *(*x)(int (*)(char), long);", "x", "int *(*)(int (*)(char), long)", false, ""},
      {"void x(int (*p)[*]);", "x", "void (int (*)[*])", false, ""},
      {"typedef int T; void x(int (T));", "x", "void (int (*)(T))", false, ""},
      {"typedef int T; int x(T (y));", "x", "int (T)", false, ""},
      {"typedef int T; T (x);", "x", "T", false, ""},
      {"typedef int T; T (*x)(T);", "x", "T (*)(T)", false, ""},
      {"typedef void V; void x(V);", "x", "void (void)", false, ""},
      {"void x(void);", "x", "void (void)", false, ""},
      {"int x(int a, int b);", "x", "int (int, int)", false, ""},
      {"int x(a, b);",
       "x",
       "int ()",
       true,
       "error 1:7 a parameter list without types is only allowed in a function definition"},
      {"int x(void)(void);",
       "x",
       "int (void)",
       true,
       "error 1:6 function cannot return function type 'int (void)'"},
      {"int x(void)[3];",
       "x",
       "int (void)",
       true,
       "error 1:6 function cannot return array type 'int[3]'"},
      {"int x[3](void);",
       "x",
       "int",
       true,
       "error 1:6 'x' declared as array of functions of type 'int (void)'"},
      {"typedef int F(void); F x(void);",
       "x",
       "int (void)",
       true,
       "error 1:25 function cannot return function type 'F' (aka 'int (void)')"},
      {"typedef int A[3]; A x(void);",
       "x",
       "int (void)",
       true,
       "error 1:22 function cannot return array type 'A' (aka 'int[3]')"},
      {"typedef int F(void); F x[2];",
       "x",
       "int",
       true,
       "error 1:25 'x' declared as array of functions of type 'F' (aka 'int (void)')"},
      {"void x[3];", "x", "int", true, "error 1:7 array has incomplete element type 'void'"},
      {"int x[3][];", "x", "int", true, "error 1:6 array has incomplete element type 'int[]'"},
      {"int (*x)(void) { return 0; }",
       "x",
       "int (*)(void)",
       false,
       "error 1:15 expected ';' after top level declarator"},
      {"int x(void) { return 0; }", "x", "int (void)", false, ""},
      {"int (*x(void))[3] { return 0; }", "x", "int (*(void))[3]", false, ""},
      {"static int x(int a) { return a; }", "x", "int (int)", false, ""},
      {"typedef int F(void); F *x(void) { return 0; }", "x", "F *(void)", false, ""},
      {"typedef int x(void) { return 0; }",
       "x",
       "int (void)",
       false,
       "error 1:21 function definition declared 'typedef'"},
      {"int y; int x;", "x", "int", false, ""},
      {"int a, x, *c;", "x", "int", false, ""},
      {"int x, (*y)(void), z[2];", "x", "int", false, ""},
  };
  checkDeclRows("x86_64-linux-gnu", rows, sizeof(rows) / sizeof(rows[0]), 0);
}

/// A parameter keeps its own declared type, with the qualifiers of its brackets, and the
/// function type has the adjusted parameter types.
static void testParameters(void) {
  ParserFixture f;
  ParserFixture_init(
      &f, "x86_64-linux-gnu", "void f(int a[const static 4], const int b[restrict 5], int);\n");
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, "");
  Decl *fn = ParserFixture_lookup(&f, "f");
  TEST_ASSERT(fn->u.function.paramCount == 3, "three parameters");
  TEST_ASSERT(fn->u.function.hasPrototype, "a prototype");
  Decl *a = fn->u.function.params[0];
  Decl *b = fn->u.function.params[1];
  TEST_ASSERT(a->ident && strcmp(Decl_name(a), "a") == 0, "a is named");
  TEST_ASSERT(a->u.param.bracketStatic && a->u.param.bound, "a keeps static and its bound");
  StringBuffer sb;
  StringBuffer_init(&sb);
  QualType_print(a->type, &sb);
  StringBuffer_append(&sb, " / ");
  QualType_print(b->type, &sb);
  StringBuffer_append(&sb, " / ");
  QualType_print(a->u.param.writtenType, &sb);
  TEST_ASSERT(strcmp(sb.data, "int *const / const int *restrict / int[4]") == 0, sb.data);
  StringBuffer_done(&sb);
  TEST_ASSERT(!fn->u.function.params[2]->ident, "the third is unnamed");
  // The parameters left the prototype scope.
  TEST_ASSERT(!ParserFixture_lookup(&f, "a"), "a is not visible after the prototype");
  ParserFixture_done(&f);
}

/// A type name and its type.
typedef struct TypeNameRow {
  /// The type name.
  const char *src;
  /// Its type, as QualType_print() spells it.
  const char *type;
} TypeNameRow;

/// Abstract declarators in type names: the parenthesis that groups against the one that starts
/// the parameters of a function. Each is parsed alone with Parser_parseTypeName(), and in
/// `__typeof__` after `typedef int T;`.
static void testTypeNames(void) {
  static const TypeNameRow rows[] = {
      {"int", "int"},
      {"int *", "int *"},
      {"int *const", "int *const"},
      {"int [3]", "int[3]"},
      {"int (*)[3]", "int (*)[3]"},
      {"int *[3]", "int *[3]"},
      {"int (void)", "int (void)"},
      {"int ()", "int ()"},
      {"int (*)(void)", "int (*)(void)"},
      {"int (*[2])(int)", "int (*[2])(int)"},
      {"char *(*)(char *, ...)", "char *(*)(char *, ...)"},
      {"int (*(*)(void))[3]", "int (*(*)(void))[3]"},
      {"const char *", "const char *"},
      {"unsigned long", "unsigned long"},
      {"int ((*))", "int *"},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    ParserFixture f;
    ParserFixture_init(&f, "x86_64-linux-gnu", rows[i].src);
    QualType t;
    TEST_ASSERT(Parser_parseTypeName(&f.parser, &t), "the type name is valid");
    TEST_ASSERT(Parser_atEnd(&f.parser), "the type name is the whole source");
    ParserFixture_expectDiags(&f, "");
    StringBuffer sb;
    StringBuffer_init(&sb);
    QualType_print(t, &sb);
    if (strcmp(sb.data, rows[i].type) != 0)
      printf("  %s: '%s', expected '%s'\n", rows[i].src, sb.data, rows[i].type);
    TEST_ASSERT(strcmp(sb.data, rows[i].type) == 0, "the type is Clang's");
    StringBuffer_done(&sb);
    ParserFixture_done(&f);
  }
  static const DeclRow typeofRows[] = {
      {"typedef int T; __typeof__(T) x;", "x", "typeof(T)", false, ""},
      {"typedef int T; __typeof__(T (*)(T)) x;", "x", "typeof(T (*)(T))", false, ""},
      {"typedef int T; __typeof__(int (T)) x;", "x", "typeof(int (T))", false, ""},
      {"typedef int T; __typeof__(int (*)(T *)) x;", "x", "typeof(int (*)(T *))", false, ""},
      {"__typeof__(int static) x;",
       "x",
       "typeof(int)",
       false,
       "error 1:16 type name does not allow storage class to be specified"},
      {"__typeof__(int inline) x;",
       "x",
       "typeof(int)",
       false,
       "error 1:16 type name does not allow function specifier to be specified"},
  };
  checkDeclRows("x86_64-linux-gnu", typeofRows, sizeof(typeofRows) / sizeof(typeofRows[0]), 0);
}

// ---------------------------------------------------------------------------------------------
// Typedef names, recovery

/// An identifier is a type specifier only when no type specifier is written yet and a typedef
/// of that name is visible: shadowing in a prototype scope, `T;`, `typeof` and `asm`, which are
/// not keywords, and Clang's recovery at file scope. `__typeof__` gives the type it names with
/// Clang's `typeof(...)` sugar.
static void testTypedefNamesAndRecovery(void) {
  static const DeclRow rows[] = {
      // Skipping to a closer stops before a closer that belongs to an outer bracket.
      {"void f(int a[3 4); int x;",
       "x",
       "int",
       false,
       "error 1:16 expected ']' / note 1:13 to match this '['"},
      {"void f(int (a b), int c); int x;",
       "x",
       "int",
       false,
       "error 1:15 expected ')' / note 1:12 to match this '('"},
      {"typedef int T; void x(int T, T y);",
       "x",
       "void (int, int)",
       true,
       "error 1:30 unknown type name 'T'"},
      {"typedef int T; void x(T T);", "x", "void (T)", false, ""},
      {"typedef int T; void x(T);", "x", "void (T)", false, ""},
      {"typedef int T; T; int x;",
       "x",
       "int",
       false,
       "warning 1:16 declaration does not declare anything"},
      {"typedef int T; const T; int x;",
       "x",
       "int",
       false,
       "warning 1:16 declaration does not declare anything"},
      {"int typeof; int x;", "x", "int", false, ""},
      {"int asm; int x;", "x", "int", false, ""},
      {"_Float32 x;", "x", "int", true, "error 1:1 unknown type name '_Float32'"},
      {"typedef int U; void x(U, int U);", "x", "void (U, int)", false, ""},
      {"typedef int T; void f(int T); T x;", "x", "T", false, ""},
      {"__typeof__(int *) x;", "x", "typeof(int *)", false, ""},
      {"__typeof(const char) x;", "x", "typeof(const char)", false, ""},
      {"typedef long L; __typeof__(L) x;", "x", "typeof(L)", false, ""},
      {"foo x;", "x", "int", true, "error 1:1 unknown type name 'foo'"},
      {"foo *x;", "x", "int *", true, "error 1:1 unknown type name 'foo'"},
      {"static foo x;", "x", "int", true, "error 1:8 unknown type name 'foo'"},
      {"foo const x;", "x", "const int", true, "error 1:1 unknown type name 'foo'"},
      {"x;",
       "x",
       "int",
       false,
       "error 1:1 type specifier missing, defaults to 'int'; ISO C99 and later do not support "
       "implicit int"},
      {"const x;",
       "x",
       "const int",
       false,
       "error 1:7 type specifier missing, defaults to 'int'; ISO C99 and later do not support "
       "implicit int"},
      {"static x;",
       "x",
       "int",
       false,
       "error 1:8 type specifier missing, defaults to 'int'; ISO C99 and later do not support "
       "implicit int"},
      {"x();",
       "x",
       "int ()",
       false,
       "error 1:1 type specifier missing, defaults to 'int'; ISO C99 and later do not support "
       "implicit int"},
      {"int f(foo); int x;",
       "x",
       "int",
       false,
       "error 1:7 a parameter list without types is only allowed in a function definition"},
      {"int f(foo *); int x;", "x", "int", false, "error 1:7 unknown type name 'foo'"},
      {"void x(foo a, bar b);",
       "x",
       "void (int, int)",
       true,
       "error 1:8 unknown type name 'foo' / error 1:15 unknown type name 'bar'"},
      {"int x(int a, b);",
       "x",
       "int (int, int)",
       false,
       "error 1:14 type specifier missing, defaults to 'int'; ISO C99 and later do not support "
       "implicit int"},
      {"int;  int x;", "x", "int", false, "warning 1:1 declaration does not declare anything"},
      {"int *;  int x;", "x", "int", false, "error 1:6 expected identifier or '('"},
      {"int (void) { return 0; } int x;",
       "x",
       "int",
       false,
       "error 1:6 expected identifier or '(' / error 1:6 expected ')' / note 1:5 to match this "
       "'('"},
      {"int [3]; int x;", "x", "int", false, "error 1:5 expected identifier or '('"},
      {"; int x;", "x", "int", false, ""},
      {"} int x;", "x", "int", false, "error 1:1 extraneous closing brace ('}')"},
      {"+ 1 2 3; int x;",
       "x",
       "int",
       false,
       "error 1:1 expected external declaration / error 1:3 expected identifier or '('"},
      {"5; int x;", "x", "int", false, "error 1:1 expected identifier or '('"},
      {"int f(int)); int x;",
       "x",
       "int",
       false,
       "error 1:11 expected function body after function declarator"},
      {"int g(int y; int x;",
       "x",
       "int",
       false,
       "error 1:12 expected ')' / note 1:6 to match this '('"},
      {"int a b; int x;", "x", "int", false, "error 1:6 expected ';' after top level declarator"},
      {"int a int x;", "x", "int", false, "error 1:6 expected ';' after top level declarator"},
      {"int a, int x;",
       "x",
       "int",
       false,
       "error 1:8 expected identifier or '(' / error 1:7 expected ';' after top level declarator"},
      {"void f(1); int x;",
       "x",
       "int",
       false,
       "error 1:8 expected parameter declarator / error 1:8 expected ')' / note 1:7 to match "
       "this '('"},
      {"void f(int a, ); int x;", "x", "int", false, "error 1:15 expected parameter declarator"},
      {"void f(, int a); int x;", "x", "int", false, "error 1:8 expected parameter declarator"},
      {"void f(int a b); int x;",
       "x",
       "int",
       false,
       "error 1:14 expected ')' / note 1:7 to match this '('"},
      {"void f(int a,, int b); int x;",
       "x",
       "int",
       false,
       "error 1:14 expected parameter declarator"},
      {"void f(int, ...,); int x;",
       "x",
       "int",
       false,
       "error 1:16 expected ')' / note 1:7 to match this '('"},
      {"void f(int a\nint x;",
       NULL,
       NULL,
       false,
       "error 2:1 expected ')' / note 1:7 to match this '('"},
      {"int f(int a { return a; }\nint x;",
       NULL,
       NULL,
       false,
       "error 1:13 expected ')' / note 1:6 to match this '('"},
      {"void f(int (*p)(int);\nint x;",
       "x",
       "int",
       false,
       "error 1:21 expected ')' / note 1:7 to match this '('"},
      {"void f(int a[3);\nint x;",
       "x",
       "int",
       false,
       "error 1:15 expected ']' / note 1:13 to match this '['"},
      {"int x(void) {\n  if (1) {\n    return 0;\n}",
       "x",
       "int (void)",
       false,
       "error 4:2 expected '}' / note 1:13 to match this '{'"},
  };
  checkDeclRows("x86_64-linux-gnu", rows, sizeof(rows) / sizeof(rows[0]), 0);
}

/// `_Atomic` as a qualifier and as a type specifier; an error in the parentheses; a type that
/// cannot be atomic, after which the declaration is invalid; the end of the file inside.
static void testAtomic(void) {
  static const DeclRow rows[] = {
      {"_Atomic int y; int x;", "x", "int", false, ""},
      {"_Atomic int x;", "x", "_Atomic(int)", false, ""},
      {"_Atomic(long) x;", "x", "_Atomic(long)", false, ""},
      {"int *_Atomic x;", "x", "_Atomic(int *)", false, ""},
      {"int *_Atomic (x);", "x", "_Atomic(int *)", false, ""},
      {"_Atomic(int y) x;",
       "x",
       "_Atomic(int)",
       false,
       "error 1:13 expected ')' / note 1:8 to match this '('"},
      {"_Atomic(int[3]) x, y;",
       "x",
       "int",
       true,
       "error 1:1 _Atomic cannot be applied to array type 'int[3]' "},
      {"int x; _Atomic(int",
       "x",
       "int",
       false,
       "error 1:19 expected ')' / note 1:15 to match this '(' / "
       "error 1:19 expected identifier or '('"},
      {"int x; _Atomic", "x", "int", false, "error 1:15 expected identifier or '('"},
      {"int x; _Atomic(",
       "x",
       "int",
       false,
       "error 1:16 expected a type / error 1:16 expected identifier or '('"},
  };
  checkDeclRows("x86_64-linux-gnu", rows, sizeof(rows) / sizeof(rows[0]), 0);
}

/// Function definitions with an identifier list: the type of the declaration is the prototype made
/// of the promoted types, and the declarations after it are declared.
static void testIdentifierLists(void) {
  static const DeclRow rows[] = {
      {"int x(a, b) int a; int b; { return a + b; } int y;",
       "x",
       "int (int, int)",
       false,
       "warning 1:5 a function definition without a prototype is deprecated in all "
       "versions of C and is not supported in C23"},
      {"int x(a) { return a; } int y;",
       "x",
       "int (int)",
       false,
       "error 1:7 parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not "
       "support implicit int / "
       "warning 1:5 a function definition without a prototype is deprecated in all "
       "versions of C and is not supported in C23"},
      {"int x(a, b, c, d) char b; float c; short *d; long a; { } int y;",
       "x",
       "int (long, int, double, short *)",
       false,
       "warning 1:5 a function definition without a prototype is deprecated in all "
       "versions of C and is not supported in C23 / "
       "warning 1:56 non-void function does not return a value"},
      // The composite type with an earlier prototype has the parameters' own types.
      {"int x(char, ...); int x(a) char a; { }",
       "x",
       "int (char, ...)",
       false,
       "warning 1:23 a function definition without a prototype is deprecated in all "
       "versions of C and is not supported in C23 / "
       "warning 1:33 promoted type 'int' of K&R function parameter is not compatible with the "
       "parameter type 'char' declared in a previous prototype / "
       "note 1:11 previous declaration is here / "
       "warning 1:38 non-void function does not return a value"},
      // The names of the list are its own, and an error in it is not one of the function.
      {"int x(y) int z; { } int y;",
       "y",
       "int",
       false,
       "error 1:14 parameter named 'z' is missing / "
       "error 1:7 parameter 'y' was not declared, defaults to 'int'; ISO C99 and later do not "
       "support implicit int / "
       "warning 1:5 a function definition without a prototype is deprecated in all "
       "versions of C and is not supported in C23"},
  };
  checkDeclRows("x86_64-linux-gnu", rows, sizeof(rows) / sizeof(rows[0]), 0);
}

/// The diagnostic of a target without Blocks, at each `^`.
#define BLOCKS_OFF \
  "blocks support disabled - compile with -fblocks or pick a deployment target that supports them"

/// Block pointer declarators: accepted on the macOS targets, in every position, with the
/// qualifiers after the `^`, `restrict` rejected as Clang rejects it; a pointee that is not a
/// function type invalid; on Linux each `^` is Clang's error, the type made all the same.
static void testBlocks(void) {
  static const DeclRow darwinRows[] = {
      {"void (^x)(int);", "x", "void (^)(int)", false, ""},
      {"typedef void (^x)(int);", "x", "void (^)(int)", false, ""},
      {"int (^const x)(void);", "x", "int (^const)(void)", false, ""},
      {"int (^volatile x)(void);", "x", "int (^volatile)(void)", false, ""},
      {"void x(void (^)(int), int (^[3])(void));",
       "x",
       "void (void (^)(int), int (^*)(void))",
       false,
       ""},
      {"void (^(^x)(int))(double);", "x", "void (^(^)(int))(double)", false, ""},
      {"int (*(^x)(void))(int);", "x", "int (*(^)(void))(int)", false, ""},
      {"int (^*x)(void);", "x", "int (^*)(void)", false, ""},
      {"int (^x[4])(void);", "x", "int (^[4])(void)", false, ""},
      {"int (^ (x))(void);", "x", "int (^)(void)", false, ""},
      {"typedef int F(void); F ^x;", "x", "F ^", false, ""},
      {"struct S { int (^m)(int); char c; } x;", "x", "struct S", false, ""},
      {"int (^restrict x)(void);",
       "x",
       "int (^)(void)",
       false,
       "error 1:6 restrict requires a pointer or reference ('int (^)(void)' is invalid)"},
      {"int ^x;", "x", "int", true, "error 1:6 block pointer to non-function type is invalid"},
      {"int (^x)[3];", "x", "int", true, "error 1:7 block pointer to non-function type is invalid"},
      {"int (^x(void))[2];",
       "x",
       "int (void)",
       true,
       "error 1:7 block pointer to non-function type is invalid"},
      {"int (^x)(void)(int);",
       "x",
       "int (^)(void)",
       true,
       "error 1:9 function cannot return function type 'int (int)'"},
      // After the error the outer derivations apply to `int`.
      {"int (^*(^x)(void))[3];",
       "x",
       "int *(^)(void)",
       true,
       "error 1:10 block pointer to non-function type is invalid"},
      {"_Static_assert(sizeof(int (^)[3]), \"\"); int x;",
       "x",
       "int",
       false,
       "error 1:29 block pointer to non-function type is invalid"},
      {"void (^x)(int); void (^x)(const int);", "x", "void (^)(const int)", false, ""},
      {"void (^x)(); void (^x)(int);", "x", "void (^)(int)", false, ""},
      {"void (^x)(int); int (^x)(int);",
       "x",
       "void (^)(int)",
       false,
       "error 1:23 redefinition of 'x' with a different type: 'int (^)(int)' vs 'void (^)(int)' / "
       "note 1:8 previous definition is here"},
  };
  checkDeclRows("arm64-apple-macos", darwinRows, sizeof(darwinRows) / sizeof(darwinRows[0]), 0);
  checkDeclRows("x86_64-apple-macos", darwinRows, sizeof(darwinRows) / sizeof(darwinRows[0]), 0);

  static const DeclRow pedantic[] = {
      {"int (^x)();",
       "x",
       "int (^)()",
       false,
       "warning 1:9 a block declaration without a prototype is deprecated "},
      {"void (*(^x)())();",
       "x",
       "void (*(^)())()",
       false,
       "warning 1:12 a block declaration without a prototype is deprecated  / warning 1:15 a "
       "function declaration without a prototype is deprecated in all versions of C"},
      {"int (^*x)();",
       "x",
       "int (^*)()",
       false,
       "warning 1:10 a block declaration without a prototype is deprecated "},
  };
  checkDeclRows(
      "arm64-apple-macos",
      pedantic,
      sizeof(pedantic) / sizeof(pedantic[0]),
      PARSER_FIXTURE_PEDANTIC);

  static const DeclRow linuxRows[] = {
      {"void (^x)(int);", "x", "void (^)(int)", false, "error 1:7 " BLOCKS_OFF},
      {"void x(void (^)(int), int (^[3])(void));",
       "x",
       "void (void (^)(int), int (^*)(void))",
       false,
       "error 1:14 " BLOCKS_OFF " / error 1:28 " BLOCKS_OFF},
      {"void (^(^x)(int))(double);",
       "x",
       "void (^(^)(int))(double)",
       false,
       "error 1:7 " BLOCKS_OFF " / error 1:9 " BLOCKS_OFF},
      {"int (^restrict x)(void);",
       "x",
       "int (^)(void)",
       false,
       "error 1:6 " BLOCKS_OFF
       " / error 1:6 restrict requires a pointer or reference ('int (^)(void)' is invalid)"},
      {"int ^x;",
       "x",
       "int",
       true,
       "error 1:5 " BLOCKS_OFF " / error 1:6 block pointer to non-function type is invalid"},
  };
  checkDeclRows("x86_64-linux-gnu", linuxRows, sizeof(linuxRows) / sizeof(linuxRows[0]), 0);
  checkDeclRows("aarch64-linux-gnu", linuxRows, sizeof(linuxRows) / sizeof(linuxRows[0]), 0);
}

/// `_Float16`: a type specifier on every target, alone or with `_Complex`, any other
/// combination rejected as Clang rejects it (the type then Clang's); a keyword, not an
/// identifier.
static void testFloat16(void) {
  static const DeclRow rows[] = {
      {"_Float16 x;", "x", "_Float16", false, ""},
      {"_Complex _Float16 x;", "x", "_Complex _Float16", false, ""},
      {"_Float16 _Complex x;", "x", "_Complex _Float16", false, ""},
      {"const _Float16 *x;", "x", "const _Float16 *", false, ""},
      {"_Float16 x(_Float16, _Complex _Float16);",
       "x",
       "_Float16 (_Float16, _Complex _Float16)",
       false,
       ""},
      // Compatible: the default argument promotions leave `_Float16` alone.
      {"void x(); void x(_Float16);",
       "x",
       "void (_Float16)",
       false,
       "warning 1:6 a function declaration without a prototype is deprecated in all versions of C "
       "and is treated as a zero-parameter prototype in C23, conflicting with a subsequent "
       "declaration / note 1:16 conflicting prototype is here"},
      {"long _Float16 x;", "x", "long", false, "error 1:1 'long _Float16' is invalid"},
      {"short _Float16 x;", "x", "short", false, "error 1:1 'short _Float16' is invalid"},
      {"unsigned _Float16 x;",
       "x",
       "_Float16",
       false,
       "error 1:1 '_Float16' cannot be signed or unsigned"},
      {"_Float16 float x;",
       "x",
       "_Float16",
       false,
       "error 1:10 cannot combine with previous '_Float16' declaration specifier"},
      {"int _Float16 x;",
       "x",
       "int",
       false,
       "error 1:5 cannot combine with previous 'int' declaration specifier"},
      {"_Imaginary _Float16 x;",
       "x",
       "_Float16",
       false,
       "error 1:1 imaginary types are not supported"},
  };
  const char *const targets[] = {
      "x86_64-linux-gnu", "aarch64-linux-gnu", "arm64-apple-macos", "x86_64-apple-macos"};
  for (size_t i = 0; i < 4; ++i)
    checkDeclRows(targets[i], rows, sizeof(rows) / sizeof(rows[0]), 0);
}

/// `__extension__` silences the extensions of its declaration, those the preprocessor reports
/// for the tokens it reads included, and only of its declaration; and under -pedantic, the
/// recovery that skips a braced block takes the `;` after it.
static void testExtension(void) {
  static const DeclRow rows[] = {
      // The preprocessor's text is its own (Clang: `must specify at least one argument for '...'
      // parameter of variadic macro`, with a note at the macro).
      {"#define VM(x, ...) x\n__extension__ int a[VM(1)];\nint x[VM(2)];",
       "x",
       "int[2]",
       false,
       "warning 3:11 ISO C requires at least one argument for the \"...\" in a variadic macro"},
      // The token after `__extension__` is read silenced, and so is the one after its
      // declaration (Clang's lookahead has read it by then), but not the next.
      {"#define VT(t, ...) t\n__extension__ VT(int) y;\nint z;\nVT(int) x;",
       "x",
       "int",
       false,
       "warning 4:7 ISO C requires at least one argument for the \"...\" in a variadic macro"},
      {"#define VT(t, ...) t\n__extension__ int y;\nVT(int) x;", "x", "int", false, ""},
      {"__extension__ _Complex int x;", "x", "_Complex int", false, ""},
      // The `;` after a skipped braced block is skipped with it: no `extra ';'`.
      {"int (void) { return 0; }; int x;",
       "x",
       "int",
       false,
       "error 1:6 expected identifier or '(' / error 1:6 expected ')' / "
       "note 1:5 to match this '('"},
      {"__extension__ __extension__ _Complex int y; _Complex int x;",
       "x",
       "_Complex int",
       false,
       "warning 1:54 complex integer types are a GNU extension"},
      {"__extension__ int y; _Complex int x;",
       "x",
       "_Complex int",
       false,
       "warning 1:31 complex integer types are a GNU extension"},
  };
  checkDeclRows("x86_64-linux-gnu", rows, sizeof(rows) / sizeof(rows[0]), PARSER_FIXTURE_PEDANTIC);
}

/// Identifier lists: allowed only as the first derivation of a definition's declarator, so a
/// nested one is an error wherever it is (a parameter, a type name, a pointer to function);
/// Clang's recovery from an error in one; and the specifier errors after which no declarator
/// follows.
static void testIdentifierListsAndSpecifierErrors(void) {
  static const DeclRow rows[] = {
      {"void x(int (*h)(a, b));",
       "x",
       "void (int (*)())",
       true,
       "error 1:17 a parameter list without types is only allowed in a function definition"},
      {"int (*x)(a);",
       "x",
       "int (*)()",
       true,
       "error 1:10 a parameter list without types is only allowed in a function definition"},
      {"int a[sizeof(int (*)(y))]; int x;",
       "x",
       "int",
       false,
       "error 1:22 a parameter list without types is only allowed in a function definition"},
      {"void x(int h(a));",
       "x",
       "void (int (*)())",
       true,
       "error 1:14 a parameter list without types is only allowed in a function definition"},
      {"typedef int T; void x(int T, int (*h)(T));",
       "x",
       "void (int, int (*)())",
       true,
       "error 1:39 a parameter list without types is only allowed in a function definition"},
      {"void x(foo, int);", "x", "void ()", false, "error 1:13 expected identifier"},
      {"void x(y, int);", "x", "void ()", false, "error 1:11 expected identifier"},
      {"void x(a, b, a);",
       "x",
       "void ()",
       true,
       "error 1:14 redefinition of parameter 'a' / error 1:8 a parameter list without "
       "types is only allowed in a function definition"},
      {"typedef int T; void x(a, T);",
       "x",
       "void ()",
       true,
       "error 1:26 unexpected type name 'T': expected identifier / error 1:23 a parameter "
       "list without types is only allowed in a function definition"},
      {"typedef int T; void x(a, T, b);",
       "x",
       "void ()",
       true,
       "error 1:26 unexpected type name 'T': expected identifier / error 1:23 a parameter "
       "list without types is only allowed in a function definition"},
      {"foo const; int x;", "x", "int", false, "error 1:1 unknown type name 'foo'"},
      {"int int; int x;",
       "x",
       "int",
       false,
       "error 1:5 cannot combine with previous 'int' declaration specifier / warning 1:1 "
       "declaration does not declare anything"},
      {"long float; int x;",
       "x",
       "int",
       false,
       "error 1:1 'long float' is invalid / warning 1:1 declaration does not declare anything"},
      {"_Alignas int x;", "x", "int", false, "error 1:9 expected '('"},
      {"__typeof__ int x;", "x", "int", true, "error 1:12 expected '(' after '__typeof__'"},
      {"__typeof int x;", "x", "int", true, "error 1:10 expected '(' after '__typeof'"},
      // A nested identifier list.
      {"int (*x(a))(b) { return 0; }",
       "x",
       "int (*(int))()",
       true,
       "error 1:9 parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not "
       "support implicit int / "
       "error 1:13 a parameter list without types is only allowed in a function definition / "
       "warning 1:7 a function definition without a prototype is deprecated in all "
       "versions of C and is not supported in C23"},
      // Clang's warning is at the `_Atomic`, which starts the specifiers.
      {"_Atomic int; int x;",
       "x",
       "int",
       false,
       "warning 1:1 declaration does not declare anything"},
  };
  checkDeclRows("x86_64-linux-gnu", rows, sizeof(rows) / sizeof(rows[0]), 0);
}

// ---------------------------------------------------------------------------------------------
// #pragma pack

/// The current `#pragma pack` value after parsing \p src.
///
/// \param src The source.
/// \param diags Its expected diagnostics.
/// \return the value.
static unsigned packAfter(const char *src, const char *diags) {
  ParserFixture f;
  ParserFixture_init(&f, "x86_64-linux-gnu", src);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(&f, diags);
  unsigned value = PragmaPack_current(&f.sema.pack);
  ParserFixture_done(&f);
  return value;
}

/// A source, its diagnostics and the `#pragma pack` value after it.
typedef struct PackRow {
  /// The source.
  const char *src;
  /// Its diagnostics.
  const char *diags;
  /// The value after it: 0 if its pragma was not applied.
  unsigned value;
} PackRow;

/// A `#pragma pack` is applied where Clang applies it (measured with `_Static_assert` on the
/// size of `struct S { char c; int i; }` after each row): between declarations, among
/// declaration specifiers (at the start of a parameter declaration and in a type name
/// included), and in a skipped function body (GCC 13 and Clang 18 both lay it out in 5 bytes
/// after `void f(void) {\n#pragma pack(1)\n}`). Anywhere else it is a token the grammar does
/// not expect, with Clang's error, and it is not applied: in an expression, in a declarator,
/// after a declarator, and while a malformed declaration is skipped.
static void testPragmaPack(void) {
  static const PackRow rows[] = {
      {"#pragma pack(2)\nint a;\n", "", 2},
      {"int\n#pragma pack(1)\na;\n", "", 1},
      {"const\n#pragma pack(1)\nint a;\n", "", 1},
      {"void f(void) {\n#pragma pack(1)\n}\n", "", 1},
      {"int f(int\n#pragma pack(1)\n);\n", "", 1},
      {"int f(\n#pragma pack(1)\nint);\n", "", 1},
      {"typedef int T; int f(T\n#pragma pack(1)\n);\n", "", 1},
      {"int a[sizeof(int\n#pragma pack(1)\n)];\n", "", 1},
      {"foo\n#pragma pack(1)\n;\n", "error 1:1 unknown type name 'foo'", 1},
      {"int f(a\n#pragma pack(1)\n);\n", "error 1:7 unknown type name 'a'", 1},
      {"int a b c\n#pragma pack(8)\n;\n", "error 1:6 expected ';' after top level declarator", 0},
      {"int y[\n#pragma pack(2)\n3];\n", "error 2:9 expected expression", 0},
      {"int y[3 +\n#pragma pack(2)\n3];\n", "error 2:9 expected expression", 0},
      {"int a[sizeof(\n#pragma pack(1)\nint)];\n", "error 2:9 expected expression", 0},
      {"int *\n#pragma pack(1)\np;\n", "error 2:9 expected identifier or '('", 0},
      {"int (\n#pragma pack(1)\nx);\n",
       "error 2:9 expected identifier or '(' / error 2:9 expected ')' / note 1:5 to match this '('",
       0},
      {"int x\n#pragma pack(1)\n;\n", "error 1:6 expected ';' after top level declarator", 0},
      {"int x,\n#pragma pack(1)\ny;\n",
       "error 2:9 expected identifier or '(' / error 1:7 expected ';' after top level declarator",
       0},
      {"#pragma pack(push, 1)\nint a;\n#pragma pack(pop)\nint b;\n", "", 0},
  };
  for (size_t i = 0; i < sizeof(rows) / sizeof(rows[0]); ++i) {
    printf("  row: %s\n", rows[i].src);
    unsigned value = packAfter(rows[i].src, rows[i].diags);
    if (value != rows[i].value)
      printf("  pack %u, expected %u\n", value, rows[i].value);
    TEST_ASSERT(value == rows[i].value, "the pragma is applied where Clang applies it");
  }
}

/// Counts the events of the observer of included files set before the parser.
typedef struct OuterObserver {
  /// The files entered.
  unsigned entered;
  /// The files left.
  unsigned left;
} OuterObserver;

/// PPIncludeObserver::entered of testIncludeObserverChained().
static void outerEntered(void *context) {
  ++((OuterObserver *)context)->entered;
}

/// PPIncludeObserver::left of testIncludeObserverChained().
static void outerLeft(void *context, SMLoc includeLoc) {
  (void)includeLoc;
  ++((OuterObserver *)context)->left;
}

/// The parser compares `#pragma pack` around each #include, and tells the observer of included
/// files set before it of each event; Parser_done() sets that observer again.
static void testIncludeObserverChained(void) {
  OuterObserver counts = {0, 0};
  PPIncludeObserver outer = {.context = &counts, .entered = outerEntered, .left = outerLeft};
  ParserFixture f;
  ParserFixture_initFiles(
      &f,
      "x86_64-linux-gnu",
      "#include \"a.h\"\n#include \"b.h\"\nint x;\n",
      0,
      FILES(FILE_("a.h", "#pragma pack(2)\n"), FILE_("b.h", "int b;\n")),
      &outer);
  ParserFixture_parse(&f);
  ParserFixture_expectDiags(
      &f,
      "warning 1:10 the current #pragma pack alignment value is modified in the included file / "
      "note a.h:1:9 previous '#pragma pack' directive that modifies alignment is here");
  TEST_ASSERT(counts.entered == 2 && counts.left == 2, "the outer observer is told");
  PP *pp = &f.pp.pp;
  Parser_done(&f.parser);
  const PPIncludeObserver *restored = PP_getIncludeObserver(pp);
  TEST_ASSERT(restored && restored->context == &counts, "the outer observer is set again");
  // The rest of ParserFixture_done().
  Sema_done(&f.sema);
  TypeTable_done(&f.types);
  TokenStream_done(&f.ts);
  IdentTable_done(&f.idents);
  PPFixture_done(&f.pp);
}

int test_parse_decl_main(void) {
  testSpecifiers();
  testSpecifiersPedantic();
  testStorageRecorded();
  testAlignAs();
  testDeclarators();
  testParameters();
  testTypeNames();
  testTypedefNamesAndRecovery();
  testAtomic();
  testIdentifierLists();
  testBlocks();
  testFloat16();
  testIdentifierListsAndSpecifierErrors();
  testExtension();
  testPragmaPack();
  testIncludeObserverChained();
  return 0;
}
