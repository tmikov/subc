// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -w -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A `;` right before the closer of a bracket is reported and dropped, but not in the arguments of
// an attribute, nor where something else is wanted.
// clang-format off
struct S { int a; } s;
int i, arr[3], *p;
int f1(int);
void fv(void);
int x01 = (1;);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:13: error: unexpected ';' before ')'{{$}}
int x02 = ((1;));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unexpected ';' before ')'{{$}}
int x03 = arr[1;];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: unexpected ';' before ']'{{$}}
int x04 = f1(1;);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: unexpected ';' before ')'{{$}}
int x05 = f1(;);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expected expression{{$}}
int x06 = (;);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: expected identifier or '('{{$}}
int x07 = sizeof(int;);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: unexpected ';' before ')'{{$}}
int x08 = sizeof(1;);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: unexpected ';' before ')'{{$}}
int x09 = (int;) 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: unexpected ';' before ')'{{$}}
int x10 = _Generic(1, int: 1;);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: unexpected ';' before ')'{{$}}
int x11 = __builtin_offsetof(struct S, a;);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: unexpected ';' before ')'{{$}}
int x12 = __builtin_choose_expr(1, 1, 2;);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expected identifier or '('{{$}}
int x13 = __builtin_types_compatible_p(int, int;);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: unexpected ';' before ')'{{$}}
int x14 = (1;;);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: error: expected identifier or '('{{$}}
int x15 = (int){1;};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: unexpected ';' before '}'{{$}}
int y01[1;];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: unexpected ';' before ']'{{$}}
int y02[(1;)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: unexpected ';' before ')'{{$}}
int y03[] = {1;}; _Static_assert(sizeof(y03) == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: unexpected ';' before '}'{{$}}
struct T { int a; } y04 = {1;};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: unexpected ';' before '}'{{$}}
int y05(int;);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: unexpected ';' before ')'{{$}}
int y06(int a;);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unexpected ';' before ')'{{$}}
int (*y07;);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: unexpected ';' before ')'{{$}}
int (*y08(void;))[2];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: unexpected ';' before ')'{{$}}
enum E {EA;};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: expected '= constant-expression' or end of enumerator definition{{$}}
_Static_assert(1, "";);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: unexpected ';' before ')'{{$}}
_Static_assert(1;);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected ','{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: expected identifier or '('{{$}}
int y09 __attribute__((aligned(4;)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:34: error: expected identifier or '('{{$}}
int y10 __asm__("a";);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: unexpected ';' before ')'{{$}}
_Alignas(8;) int y11; _Static_assert(_Alignof(y11) == 8, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: unexpected ';' before ')'{{$}}
_Atomic(int;) y12; _Static_assert(sizeof(y12) == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: unexpected ';' before ')'{{$}}
__typeof__(char;) y13; _Static_assert(sizeof(y13) == 1, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: unexpected ';' before ')'{{$}}
__typeof__(1;) y14; _Static_assert(sizeof(y14) == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: unexpected ';' before ')'{{$}}
char y15[sizeof(char[2;])]; _Static_assert(sizeof(y15) == 2, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: unexpected ';' before ']'{{$}}
// In bodies.
void a01(void) { f1(1;); nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: use of undeclared identifier 'nope'{{$}}
void a02(void) { (1;); nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: use of undeclared identifier 'nope'{{$}}
void a03(void) { (int[]){1;}; nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: unexpected ';' before '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: use of undeclared identifier 'nope'{{$}}
void a04(void) { if (i;) nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: use of undeclared identifier 'nope'{{$}}
void a05(void) { do ; while (i;); nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
