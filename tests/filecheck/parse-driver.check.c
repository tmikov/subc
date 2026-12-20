// RUN: { c() { echo "== $*"; %subc "$@" %s 2>&1; echo "status=$?"; }; echo BEGIN; c -c -DCASE=1; c -fsyntax-only -DCASE=1; c -DCASE=1; c -c -DCASE=2; c -fsyntax-only -DCASE=2; c -c -E -DCASE=2; c -E -fsyntax-only -DCASE=2; c -c -DCASE=3; c -Xsubc-token-stream -DCASE=3; c -fsyntax-only -Xsubc-token-stream -DCASE=3; echo END; } | %filecheck %s

// -c and -fsyntax-only (and no mode option, which is -c) parse the translation unit; -E wins
// over both; -Xsubc-token-stream runs the token stream alone, without the parser.
// clang-format off

// CHECK: {{^}}BEGIN{{$}}

// A valid file: nothing is printed.
#if CASE == 1
int x;
struct S { int a : 3; char b[sizeof(int)]; } s;
typedef int T;
T f(T, struct S *);
static inline int g(void) { return 0; }
#endif
// CHECK-NEXT: {{^}}== -c -DCASE=1{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -fsyntax-only -DCASE=1{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -DCASE=1{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// An invalid file: Clang's diagnostics, and the declaration after the errors is parsed.
#if CASE == 2
int x y;
foo z;
int ok;
#endif
// CHECK-NEXT: {{^}}== -c -DCASE=2{{$}}
// CHECK-NEXT: {{.*}}parse-driver.check.c:[[@LINE-5]]:6: error: expected ';' after top level declarator
// CHECK-NEXT: {{^}}int x y;{{$}}
// CHECK-NEXT: {{^}}     ^{{$}}
// CHECK-NEXT: {{.*}}parse-driver.check.c:[[@LINE-7]]:1: error: unknown type name 'foo'
// CHECK-NEXT: {{^}}foo z;{{$}}
// CHECK-NEXT: {{^}}^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== -fsyntax-only -DCASE=2{{$}}
// CHECK-NEXT: {{.*}}parse-driver.check.c:[[@LINE-13]]:6: error: expected ';' after top level declarator
// CHECK-NEXT: {{^}}int x y;{{$}}
// CHECK-NEXT: {{^}}     ^{{$}}
// CHECK-NEXT: {{.*}}parse-driver.check.c:[[@LINE-15]]:1: error: unknown type name 'foo'
// CHECK-NEXT: {{^}}foo z;{{$}}
// CHECK-NEXT: {{^}}^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// -E wins, whatever the order: the text is printed and not parsed.
// CHECK-NEXT: {{^}}== -c -E -DCASE=2{{$}}
// CHECK: {{^}}int x y;{{$}}
// CHECK-NEXT: {{^}}foo z;{{$}}
// CHECK-NEXT: {{^}}int ok;{{$}}
// CHECK-NOT: error
// CHECK: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -E -fsyntax-only -DCASE=2{{$}}
// CHECK-NEXT: {{^}}Warning: argument unused during compilation: '-fsyntax-only'{{$}}
// CHECK: {{^}}int x y;{{$}}
// CHECK-NEXT: {{^}}foo z;{{$}}
// CHECK-NEXT: {{^}}int ok;{{$}}
// CHECK-NOT: error
// CHECK: {{^}}status=0{{$}}

// Bare tokens: the parser rejects them after the token stream's own error; the token stream
// alone reports only its own, with -c or -fsyntax-only.
#if CASE == 3
"\xZZ";
#endif
// CHECK-NEXT: {{^}}== -c -DCASE=3{{$}}
// CHECK-NEXT: {{.*}}parse-driver.check.c:[[@LINE-3]]:2: error: \x used with no following hex digits in string literal
// CHECK-NEXT: {{^}}"\xZZ";{{$}}
// CHECK-NEXT: {{^}} ^~{{$}}
// CHECK-NEXT: {{.*}}parse-driver.check.c:[[@LINE-6]]:1: error: expected identifier or '('
// CHECK-NEXT: {{^}}"\xZZ";{{$}}
// CHECK-NEXT: {{^}}^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== -Xsubc-token-stream -DCASE=3{{$}}
// CHECK-NEXT: {{.*}}parse-driver.check.c:[[@LINE-11]]:2: error: \x used with no following hex digits in string literal
// CHECK-NEXT: {{^}}"\xZZ";{{$}}
// CHECK-NEXT: {{^}} ^~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== -fsyntax-only -Xsubc-token-stream -DCASE=3{{$}}
// CHECK-NEXT: {{.*}}parse-driver.check.c:[[@LINE-16]]:2: error: \x used with no following hex digits in string literal
// CHECK-NEXT: {{^}}"\xZZ";{{$}}
// CHECK-NEXT: {{^}} ^~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// CHECK-NEXT: {{^}}END{{$}}
