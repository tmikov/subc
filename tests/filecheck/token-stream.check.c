// RUN: { c() { for m in -fsyntax-only -c; do echo "== $1 $m"; %subc -Xsubc-token-stream $m $2 -DCASE=$1 %s 2>&1; echo "status=$?"; done; }; echo BEGIN; c 1; c 2; c 3; c 4; c 5; c 6 --debug; c 7 --debug; c 8; c 9; echo END; } | %filecheck %s

// With -Xsubc-token-stream, -fsyntax-only and -c run the token stream alone to the end of the
// file and print only its diagnostics; --debug prints the tokens it delivers.
// clang-format off

// CHECK: {{^}}BEGIN{{$}}
#if CASE == 1
int x;
#endif
// CHECK-NEXT: {{^}}== 1 -fsyntax-only{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== 1 -c{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// String literals with different prefixes cannot be joined.
#if CASE == 2
"a" L"b" u"c"
#endif
// CHECK-NEXT: {{^}}== 2 -fsyntax-only{{$}}
// CHECK-NEXT: {{.*}}token-stream.check.c:[[@LINE-3]]:10: error: unsupported non-standard concatenation of string literals
// CHECK-NEXT: {{^}}"a" L"b" u"c"{{$}}
// CHECK-NEXT: {{^}}         ^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== 2 -c{{$}}
// CHECK-NEXT: {{.*}}token-stream.check.c:[[@LINE-8]]:10: error: unsupported non-standard concatenation of string literals
// CHECK-NEXT: {{^}}"a" L"b" u"c"{{$}}
// CHECK-NEXT: {{^}}         ^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

#if CASE == 3
'ab'
#endif
// CHECK-NEXT: {{^}}== 3 -fsyntax-only{{$}}
// CHECK-NEXT: {{.*}}token-stream.check.c:[[@LINE-3]]:1: warning: multi-character character constant
// CHECK-NEXT: {{^}}'ab'{{$}}
// CHECK-NEXT: {{^}}^~~~{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== 3 -c{{$}}
// CHECK-NEXT: {{.*}}token-stream.check.c:[[@LINE-8]]:1: warning: multi-character character constant
// CHECK-NEXT: {{^}}'ab'{{$}}
// CHECK-NEXT: {{^}}^~~~{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

#if CASE == 4
_Pragma("ms_struct on")
#endif
// CHECK-NEXT: {{^}}== 4 -fsyntax-only{{$}}
// CHECK-NEXT: {{.*}}token-stream.check.c:[[@LINE-3]]:1: error: #pragma ms_struct is not supported
// CHECK-NEXT: {{^}}_Pragma("ms_struct on"){{$}}
// CHECK-NEXT: {{^}}^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== 4 -c{{$}}
// CHECK-NEXT: {{.*}}token-stream.check.c:[[@LINE-8]]:1: error: #pragma ms_struct is not supported
// CHECK-NEXT: {{^}}_Pragma("ms_struct on"){{$}}
// CHECK-NEXT: {{^}}^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

#if CASE == 5
#pragma pack(3)
#endif
// CHECK-NEXT: {{^}}== 5 -fsyntax-only{{$}}
// CHECK-NEXT: {{.*}}token-stream.check.c:[[@LINE-3]]:9: warning: expected #pragma pack parameter to be '1', '2', '4', '8', or '16'
// CHECK-NEXT: {{^}}#pragma pack(3){{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== 5 -c{{$}}
// CHECK-NEXT: {{.*}}token-stream.check.c:[[@LINE-8]]:9: warning: expected #pragma pack parameter to be '1', '2', '4', '8', or '16'
// CHECK-NEXT: {{^}}#pragma pack(3){{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// A keyword from a macro, with the location of the invocation.
#if CASE == 6
#define T int
T x = 1;
#endif
// CHECK-NEXT: {{^}}== 6 -fsyntax-only{{$}}
// CHECK-NEXT: {{^}}ctok KEYWORD  at {{.*}}token-stream.check.c:{{ *}}[[@LINE-4]]: 11: 'int'{{$}}
// CHECK-NEXT: {{^}}  macro invocation at {{.*}}token-stream.check.c:{{ *}}[[@LINE-4]]:  1{{$}}
// CHECK-NEXT: {{^}}ctok IDENT    at {{.*}}token-stream.check.c:{{ *}}[[@LINE-5]]:  3: 'x'{{$}}
// CHECK-NEXT: {{^}}ctok EQ       at {{.*}}token-stream.check.c:{{ *}}[[@LINE-6]]:  5: '='{{$}}
// CHECK-NEXT: {{^}}ctok INT_CONST at {{.*}}token-stream.check.c:{{ *}}[[@LINE-7]]:  7: '1'{{$}}
// CHECK-NEXT: {{^}}ctok SEMI     at {{.*}}token-stream.check.c:{{ *}}[[@LINE-8]]:  8: ';'{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== 6 -c{{$}}
// CHECK-NEXT: {{^}}ctok KEYWORD  at {{.*}}token-stream.check.c:{{ *}}[[@LINE-12]]: 11: 'int'{{$}}
// CHECK-NEXT: {{^}}  macro invocation at {{.*}}token-stream.check.c:{{ *}}[[@LINE-12]]:  1{{$}}
// CHECK-NEXT: {{^}}ctok IDENT    at {{.*}}token-stream.check.c:{{ *}}[[@LINE-13]]:  3: 'x'{{$}}
// CHECK-NEXT: {{^}}ctok EQ       at {{.*}}token-stream.check.c:{{ *}}[[@LINE-14]]:  5: '='{{$}}
// CHECK-NEXT: {{^}}ctok INT_CONST at {{.*}}token-stream.check.c:{{ *}}[[@LINE-15]]:  7: '1'{{$}}
// CHECK-NEXT: {{^}}ctok SEMI     at {{.*}}token-stream.check.c:{{ *}}[[@LINE-16]]:  8: ';'{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// A joined string: its first piece, then each further one.
#if CASE == 7
"a"
"b"
#endif
// CHECK-NEXT: {{^}}== 7 -fsyntax-only{{$}}
// CHECK-NEXT: {{^}}ctok STRING   at {{.*}}token-stream.check.c:{{ *}}[[@LINE-4]]:  1: '"a"'{{$}}
// CHECK-NEXT: {{^}}  piece at {{.*}}token-stream.check.c:{{ *}}[[@LINE-4]]:  1: '"b"'{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== 7 -c{{$}}
// CHECK-NEXT: {{^}}ctok STRING   at {{.*}}token-stream.check.c:{{ *}}[[@LINE-8]]:  1: '"a"'{{$}}
// CHECK-NEXT: {{^}}  piece at {{.*}}token-stream.check.c:{{ *}}[[@LINE-8]]:  1: '"b"'{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// The operand of #pragma pack is macro-expanded.
#if CASE == 8
#define N 2
#pragma pack(N)
#endif
// CHECK-NEXT: {{^}}== 8 -fsyntax-only{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== 8 -c{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// Binary constants are accepted silently; a malformed one is an error.
#if CASE == 9
int a = 0b101, b = 0B11u;
int c = 0b12;
#endif
// CHECK-NEXT: {{^}}== 9 -fsyntax-only{{$}}
// CHECK-NEXT: {{.*}}token-stream.check.c:[[@LINE-3]]:9: error: invalid binary constant
// CHECK-NEXT: {{^}}int c = 0b12;{{$}}
// CHECK-NEXT: {{^}}        ^~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== 9 -c{{$}}
// CHECK-NEXT: {{.*}}token-stream.check.c:[[@LINE-8]]:9: error: invalid binary constant
// CHECK-NEXT: {{^}}int c = 0b12;{{$}}
// CHECK-NEXT: {{^}}        ^~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// CHECK-NEXT: {{^}}END{{$}}
