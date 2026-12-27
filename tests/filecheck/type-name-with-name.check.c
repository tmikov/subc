// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -w -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A name in the parentheses of a type name is reported and dropped; without parentheses it is not
// taken for one.
// clang-format off
struct S { int a; } s;
int i, arr[3], *p;
int f1(int);
void fv(void);
int x01 = sizeof(int (x)); _Static_assert(sizeof(int (x)) == 4, "");
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:23: error: type-id cannot have a name{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: type-id cannot have a name{{$}}
_Static_assert(sizeof(char ((x))) == 1, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: type-id cannot have a name{{$}}
_Static_assert(sizeof(char (x)[3]) == 3, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: type-id cannot have a name{{$}}
_Static_assert(sizeof(char (*x)[3]) == 8, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: type-id cannot have a name{{$}}
char *y01 = (char *(EA))0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: type-id cannot have a name{{$}}
int y02 = (int x)0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: note: to match this '('{{$}}
int y03 = (int *x)0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int *'{{$}}
char *y04 = (char *(*(x)))0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: type-id cannot have a name{{$}}
_Alignas(int (x)) char y05;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: type-id cannot have a name{{$}}
_Atomic(int (x)) y06;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: type-id cannot have a name{{$}}
__typeof__(int (x)) y07;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: type-id cannot have a name{{$}}
typedef int T; int y08 = sizeof(int (T));
int y09 = _Generic(1, int (x): 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: type-id cannot have a name{{$}}
int y10 = sizeof(int (x y));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: type-id cannot have a name{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: to match this '('{{$}}
int y11 = __builtin_offsetof(struct S (x), a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: type-id cannot have a name{{$}}
int y12(int (x));
int y13 = sizeof(int (__attribute__((aligned(4))) (x)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: error: type-id cannot have a name{{$}}
int y14 = sizeof(int (__attribute__((aligned(4))) x y));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: type-id cannot have a name{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: to match this '('{{$}}
int y15 = sizeof(int (*(x))[3] x);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: type-id cannot have a name{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}END{{$}}
