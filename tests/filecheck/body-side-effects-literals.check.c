// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A compound literal in an operand that is not evaluated has the side effects of its initializer.

struct S { int a; int b; }; struct T { struct S s; int c; struct S t[3]; };
extern int i, n; extern struct S s; extern struct S fs(int);
#define OPEN {
#define CLOSE }
#define INC i++
#define SET(x) (x = 3)

void f1(void) { (void)sizeof((int){i++}); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f2(void) { (void)_Alignof((int){i++}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f3(void) { (void)_Generic((int){i++}, int: 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f4(void) { (void)sizeof((struct S){1, i++}.b); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f5(void) { (void)sizeof((int[]){i, i++}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f6(void) { (void)sizeof((int[]){[0 ... 5] = i++}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f7(void) { (void)sizeof((int[]){[0 ... 100000] = i++}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f8(void) { (void)sizeof((struct T){.s = s, .s.a = i++}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f9(void) { (void)sizeof((struct T){.s = fs(i++), .s.a = 1}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f10(void) { (void)sizeof((struct T){1, 2, 3, {{4, 5}, {6, i = 7}}}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f11(void) { (void)sizeof((struct T){.s = {i++, 1}, .s = {1, 2}}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
void f12(void) { (void)sizeof((struct T){.s = {i++, 1}, .s.a = 5}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:64: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
void f13(void) { (void)sizeof((union { struct S s; int x; }){.s = fs(i++), .x = 5}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:76: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
void f14(void) { (void)sizeof((int) OPEN i++ CLOSE); }
void f15(void) { (void)sizeof((int){INC}); }
void f16(void) { (void)sizeof((int){SET(i)}); }
void f17(void) { (void)sizeof((int[2]) OPEN 1, i++ CLOSE); }
void f18(void) { (void)sizeof((struct S[2]) { OPEN 1, i++ CLOSE}); }
void f20(void) { (void)sizeof((char[]){"abc"}); }
void f21(void) { (void)sizeof((int){__builtin_offsetof(struct T, t[i++].a)}); }
void f22(void) { (void)sizeof(__typeof__((int){i++})); }
void f23(void) { (void)sizeof((int[sizeof(int[i++])]){1}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: variable-sized object may not be initialized{{$}}
void f24(void) { (void)sizeof(*(int[]){i++}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f25(void) { (void)sizeof(&(int){(int){(int){i++}}}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f26(void) { (void)sizeof((int[3]){[0 ... 2] = i++, [0 ... 2] = 1}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:69: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:52: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:69: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:52: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
void f27(void) { (void)_Alignof((int[3]){[0 ... 2] = (int){i++}}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f28(void) { (void)sizeof((int){sizeof(i++)}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f29(void) { (void)sizeof(i ? (int){1} : (int){i++}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f30(void) { (void)sizeof((struct T[3]){[0 ... 2].t[0 ... 1] = {1, i++}}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: expression with side effects has no effect in an unevaluated context{{$}}
void f31(void) { (void)sizeof((struct T[3]){[0 ... 2].t[0 ... 1] = s, [1].t[1].a = i++}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:79: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:68: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: warning: expression with side effects has no effect in an unevaluated context{{$}}

// Outside of a function, where an initializer that is no constant is an error, without them.
int x1 = sizeof((int){i++});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: initializer element is not a compile-time constant{{$}}
int x3 = _Generic((int){i++}, int: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: initializer element is not a compile-time constant{{$}}
int x4 = sizeof((struct S){1, i++}.b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: initializer element is not a compile-time constant{{$}}
int x5 = sizeof((int[]){i, i++});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: initializer element is not a compile-time constant{{$}}
int x10 = sizeof((struct T){1, 2, 3, {{4, 5}, {6, i = 7}}});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: initializer element is not a compile-time constant{{$}}
void g(void) { (void)sizeof(struct { int m : sizeof((int){i++}); }); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: initializer element is not a compile-time constant{{$}}
int y1 = sizeof((int){0 && i++});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
int y2 = _Alignof((int){0 && i++});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: expression with side effects has no effect in an unevaluated context{{$}}
int y3 = _Generic((int){0 && i++}, int: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: expression with side effects has no effect in an unevaluated context{{$}}
int y4 = sizeof((struct S[]){[3] = {1, 1 || i++}});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
int y5 = sizeof((int *[]){&(int){0 && i++}});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
int y6[sizeof((int){0 && i++})];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: warning: expression with side effects has no effect in an unevaluated context{{$}}
struct Y { int a[sizeof((int){0 && i++})]; int b : sizeof((int){1 || i++}); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: warning: expression with side effects has no effect in an unevaluated context{{$}}
void h(int a[sizeof((int){0 && i++})]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: expression with side effects has no effect in an unevaluated context{{$}}
void h1(void) { (void)sizeof(struct { int a[sizeof((struct S){1, 0 && i++})]; }); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: expression with side effects has no effect in an unevaluated context{{$}}
void h2(void) { (void)sizeof(enum { E = sizeof((int){0 && i++}) }); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: expression with side effects has no effect in an unevaluated context{{$}}

// Atomic members, and what another member of a union replaces.
struct A { _Atomic int k; _Atomic(struct S) s; };
union U { struct S s; int x; };
struct W { union U u; int c; };
extern union U fu(int);
extern struct S fs(int);
void u1(void) { (void)sizeof((struct A){i++}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void u2(void) { (void)sizeof((struct A){1, fs(i++)}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void u3(void) { (void)sizeof((struct W){.u = fu(i++), .u.x = 5}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void u4(void) { (void)sizeof((struct W){.u = fu(i++), .u.s.a = 5}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void u5(void) { (void)sizeof((struct W){.u = fu(i++), .u.s.a = 5, .u.x = 5}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:69: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:59: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void u6(void) { (void)sizeof((struct W){.u.s = fs(i++), .u.s.a = 5, .u.x = 5}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:71: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
void u7(void) { (void)sizeof((struct W){.u = fu(1), .u.s.a = i++}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}

// A base that items with elided braces change.
struct I { int x; };
struct H { struct I a[3]; int b; };
struct K { struct H h; int k; };
extern struct H fh(int);
void e1(void) { (void)sizeof((struct K){.h = fh(i++), .h.a = 1, 2, 3, 4}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void e2(void) { (void)sizeof((struct K){.h = fh(i++), .h = 1, 2, 3, 4, 5}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
void e3(void) { (void)sizeof((struct K){.h = fh(i++), .h = 1}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
void e4(void) { (void)sizeof((struct K){.h = fh(i++), .h.b = i++, .h = 1}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:72: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
void e5(void) { (void)sizeof((struct K){.h.b = i++, .h = 1}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void e6(void) { (void)sizeof((struct K){.h = fh(1), .h = 1, i++}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
void e7(void) { (void)sizeof((struct H[2]){[0 ... 1] = fh(i++), [0] = {{1, 2, 3}, 2}}); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:71: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}END{{$}}
