/// \file test_parse_body_errors.c
/// Unit tests of the parser of function bodies over broken text: valid functions with one token
/// deleted, doubled or replaced by a bracket or a semicolon. Whatever the error, the parse goes to
/// the end of the file and leaves nothing open.

#include "BodyReader.h"

#include "test_common.h"

#include <string.h>

/// What the functions use.
static const char kPrologue[] =
    "typedef int T; struct S { int m; int n[3]; struct S *next; }; enum E { E1, E2 };\n"
    "int i, j, *p, a[9]; double d; struct S s, *q; int f1(int); void f0(void); int fv(int, ...);\n";

/// The valid functions, a space between any two tokens. They have the forms of the grammar of
/// function bodies: the statements, the declarations in blocks and the expressions with brackets.
// clang-format off
static const char *const kFunctions[] = {
    "void f ( void ) { }",
    "void f ( void ) { ; ; { } { ; } }",
    "int f ( void ) { return 0 ; }",
    "int f ( int x , int y ) { return x * ( y + 1 ) - f1 ( x ) ; }",
    "void f ( void ) { if ( i ) f0 ( ) ; }",
    "void f ( void ) { if ( i ) { j = 1 ; } else { j = 2 ; } }",
    "void f ( void ) { if ( i ) if ( j ) i = 1 ; else j = 1 ; else f0 ( ) ; }",
    "void f ( void ) { if ( i ) return ; else if ( j ) { return ; } i = j ; }",
    "void f ( void ) { while ( i ) i -- ; }",
    "void f ( void ) { while ( i < 3 ) { if ( j ) break ; ++ i ; continue ; } }",
    "void f ( void ) { do i ++ ; while ( i < 9 ) ; }",
    "void f ( void ) { do { if ( j ) continue ; } while ( ( i = f1 ( j ) ) != 0 ) ; }",
    "void f ( void ) { for ( ; ; ) { break ; } }",
    "void f ( void ) { for ( i = 0 ; i < 9 ; ++ i ) a [ i ] = i ; }",
    "void f ( void ) { for ( int k = 0 , n = 9 ; k < n ; k ++ ) { a [ k ] = n ; } }",
    "void f ( void ) { for ( struct S * r = q ; r ; r = r -> next ) r -> m = 0 ; }",
    "void f ( void ) { for ( T k = 0 ; k < 3 ; k += 1 ) for ( j = k ; j ; j -- ) f0 ( ) ; }",
    "void f ( void ) { switch ( i ) { case 1 : break ; default : f0 ( ) ; } }",
    "int f ( void ) { switch ( i ) { case 1 : case 2 : return 1 ; case E2 + 5 : { return 2 ; } } return 0 ; }",
    "void f ( void ) { switch ( i ) case 3 : default : j = 1 ; }",
    "void f ( void ) { switch ( i ) { case 0 : do { j ++ ; case 1 : j -- ; } while ( j ) ; } }",
    "void f ( void ) { while ( i ) switch ( j ) { case 1 : continue ; case 2 : break ; } }",
    "void f ( void ) { goto end ; end : ; }",
    "void f ( void ) { again : if ( i ) goto again ; else goto out ; out : return ; }",
    "void f ( void ) { l1 : l2 : i = 1 ; { l3 : { goto l1 ; } goto l2 ; } goto l3 ; }",
    "void f ( void ) { int x ; x = 1 ; i = x ; }",
    "void f ( void ) { int x = 1 , * y = & x , z [ 3 ] ; z [ 0 ] = * y ; i = z [ 0 ] ; }",
    "void f ( void ) { static int n ; extern int j ; register int r = 1 ; auto int u = r ; n = u + j ; }",
    "void f ( void ) { typedef struct { int u ; } U ; U v = { 1 } ; i = v . u ; }",
    "void f ( void ) { struct L { int u ; struct L * n ; } v ; v . u = 1 ; v . n = & v ; }",
    "void f ( void ) { enum { A , B = 3 , C } e = B ; union { int u ; char c ; } w ; w . u = e + C ; }",
    "void f ( void ) { T T = 1 ; { int i = T ; T = i ; } }",
    "void f ( void ) { int ( * g ) ( int ) = f1 ; i = g ( 2 ) + ( * g ) ( 3 ) ; }",
    "void f ( void ) { int f2 ( int x , ... ) ; i = f2 ( 1 , 2 , 3 ) ; }",
    "void f ( void ) { int v [ ] = { 1 , 2 , [ 5 ] = 3 , } ; i = v [ 5 ] ; }",
    "void f ( void ) { struct S v = { . m = 1 , . n = { 1 , [ 2 ] = 3 } , . next = q } ; i = v . n [ 2 ] ; }",
    "void f ( void ) { struct S v [ 2 ] = { [ 0 ] . m = 1 , [ 1 ] = { 2 , { 3 } } } ; s = v [ 1 ] ; }",
    "void f ( void ) { s = ( struct S ) { 1 , { 2 , 3 } , 0 } ; p = ( int [ ] ) { 1 , 2 } ; }",
    "void f ( void ) { char v [ ] = \"abc\" \"d\" ; const char * w = \"e\" ; i = v [ 1 ] + * w ; }",
    "void f ( int n ) { int v [ n ] [ n + 1 ] ; v [ 0 ] [ n ] = 1 ; i = sizeof v + sizeof ( int [ n ] ) ; }",
    "int f ( int n , int v [ static n ] , int ( * w ) [ n ] ) { return v [ 0 ] + w [ 1 ] [ 2 ] ; }",
    "int f ( x , y ) int x ; char * y ; { return x + * y ; }",
    "int f ( x , g , z ) double x , z ; int ( * g ) ( int ) ; { return g ( ( int ) ( x + z ) ) ; }",
    "static inline int f ( const T x ) { return x ? x : - x ; }",
    "struct S * f ( struct S * x ) { return x -> next ? x -> next : ( x -> m = 1 , x ) ; }",
    "int ( * f ( int x ) ) ( int ) { i = x ; return & f1 ; }",
    "void f ( void ) { i = ( j , 2 ) ; i += j << 1 | j >> 2 & 3 ^ ~ j ; j = ! i && j || i == j ; }",
    "void f ( void ) { d = ( double ) i / 2.0 ; i = ( int ) d % 3 ; ( void ) d ; ( void ) sizeof ( T ) ; }",
    "void f ( void ) { i = _Generic ( d , int : 1 , double : f1 ( 2 ) , default : 3 ) ; }",
    "void f ( void ) { i = __builtin_offsetof ( struct S , n [ 1 ] ) + _Alignof ( struct S ) ; }",
    "void f ( void ) { i = __builtin_choose_expr ( 1 , j , d ) + __builtin_types_compatible_p ( int , T ) ; }",
    "int f ( int n , ... ) { __builtin_va_list l ; __builtin_va_start ( l , n ) ; n = __builtin_va_arg ( l , int ) ; __builtin_va_end ( l ) ; return n ; }",
    "void f ( void ) { _Static_assert ( sizeof ( int ) == 4 , \"int\" ) ; _Alignas ( 16 ) int v = 1 ; i = v ; }",
    "void f ( void ) { __extension__ int v = 1 ; __extension__ ( i = v ) ; }",
    "void f ( void ) { int v __attribute__ ( ( aligned ( 8 ) , unused ) ) = 1 ; __attribute__ ( ( unused ) ) int w ; }",
    "__attribute__ ( ( noinline ) ) void f ( int x __attribute__ ( ( unused ) ) ) { l : __attribute__ ( ( unused ) ) ; goto l ; }",
    "void f ( void ) { switch ( i ) { case 1 : j = 1 ; __attribute__ ( ( fallthrough ) ) ; default : ; } }",
    "void f ( void ) { __typeof__ ( i ) v = 1 ; __typeof__ ( int * ) w = & v ; * w = 2 ; }",
    "void f ( void ) { _Atomic ( int ) v ; _Atomic int w ; v = 1 ; w = v ; volatile int u ; u = w ; }",
    "void f ( void ) { for ( i = 0 ; i < 3 ; i ++ ) { int k = i ; while ( k ) { switch ( k -- ) { default : break ; } } } { ( ( f0 ) ) ( ) ; } }",
};
// clang-format on

/// What takes the place of a token, besides nothing and the token twice.
static const char *const kReplacements[] = {";", "}", ")", "{"};

/// Parse one text and check that the parse ends with nothing open.
///
/// \param src The text.
static void checkEnds(const char *src) {
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, src, &r, NULL);
  bool closed = Parser_atEnd(&f.parser) &&
      Scope_currentKind(&f.sema.scopes) == SCOPE_FILE && !f.sema.function;
  if (!closed)
    printf("  text: %s\n", src);
  BodyReader_expectClosed(&f);
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
}

/// Break one function in every way, one token at a time.
///
/// \param function The function.
/// \return the number of texts parsed.
static size_t breakFunction(const char *function) {
  size_t count = 0;
  StringBuffer src;
  StringBuffer_init(&src);
  for (const char *token = function; *token;) {
    int len = (int)strcspn(token, " ");
    const char *rest = token + len;
    int before = (int)(token - function);
    for (size_t k = 0; k < 2 + sizeof(kReplacements) / sizeof(kReplacements[0]); ++k) {
      StringBuffer_clear(&src);
      StringBuffer_appendSprintf(&src, "%s%.*s", kPrologue, before, function);
      if (k == 1)
        StringBuffer_appendSprintf(&src, "%.*s %.*s", len, token, len, token);
      else if (k > 1)
        StringBuffer_append(&src, kReplacements[k - 2]);
      // A function follows, for what is left open to swallow.
      StringBuffer_appendSprintf(&src, "%s\nvoid after(void) { i = 1; }\n", rest);
      checkEnds(src.data);
      ++count;
    }
    token = *rest ? rest + 1 : rest;
  }
  StringBuffer_done(&src);
  return count;
}

/// Every function is valid as it is, or the errors tested would not be those of one token.
static void testValid(void) {
  for (size_t k = 0; k < sizeof(kFunctions) / sizeof(kFunctions[0]); ++k) {
    StringBuffer src;
    StringBuffer_init(&src);
    StringBuffer_appendSprintf(&src, "%s%s\n", kPrologue, kFunctions[k]);
    ParserFixture f;
    BodyReader r;
    BodyReader_parse(&f, src.data, &r, NULL);
    printf("  valid: %s\n", kFunctions[k]);
    TEST_ASSERT(SourceMgr_getErrorCount(&f.pp.tsm.sm) == 0, "the function has no error");
    BodyReader_expectClosed(&f);
    TEST_ASSERT(r.bodies == 1, "the function has a body");
    StringBuffer_done(&r.text);
    ParserFixture_done(&f);
    StringBuffer_done(&src);
  }
}

/// No error leaves anything open.
static void testBroken(void) {
  size_t count = 0;
  for (size_t k = 0; k < sizeof(kFunctions) / sizeof(kFunctions[0]); ++k)
    count += breakFunction(kFunctions[k]);
  printf("  %zu broken texts\n", count);
}

int test_parse_body_errors_main(void) {
  printf("Testing function bodies with a token broken...\n");
  testValid();
  testBroken();
  printf("All body error tests passed!\n");
  return 0;
}
