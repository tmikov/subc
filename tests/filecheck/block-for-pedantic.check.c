// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -pedantic %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The declaration of a `for` (C11 6.8.5p3). What a declaration declares beside its objects, a
// function, a tag or a constant, is not an object: the last lines, silent in Clang 18.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp; const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; struct I; extern struct I inc; struct I *pi; enum E { EA, EB, EC = 5 } e; _Complex double cd; int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int); __attribute__((noreturn)) void die(void);
void f1(void) { for (int x1 = 0; x1 < 3; x1++) ; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:6: error: conflicting types for 'f1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:342: note: previous declaration is here{{$}}
void f2(void) { for (int x2 = 0; x2 < 3; x2++) { int x2 = 1; } }
void f3(void) { for (int x3 = 0; ; ) { } x3 = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: use of undeclared identifier 'x3'{{$}}
void f4(void) { int x4; for (int x4 = 0; ; ) { } }
void f5(void) { for (int x5 = 0, y5 = 1; ; ) { } }
void f6(void) { for (int x6 = 0, x6 = 1; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: redefinition of 'x6'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: note: previous definition is here{{$}}
void f7(void) { for (auto int x7 = 0; ; ) { } }
void f8(void) { for (register int x8 = 0; ; ) { } }
void f9(void) { for (static int x9 = 0; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: declaration of non-local variable in 'for' loop{{$}}
void f10(void) { for (extern int x10; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: declaration of non-local variable in 'for' loop{{$}}
void f11(void) { for (typedef int T11; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: non-variable declaration in 'for' loop{{$}}
void f12(void) { for (_Thread_local static int x12; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: declaration of non-local variable in 'for' loop{{$}}
void f13(void) { for (int g13(void); ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: non-variable declaration in 'for' loop{{$}}
void f16(void) { for (struct Q16 { int a; }; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: non-variable declaration in 'for' loop{{$}}
void f17(void) { for (struct Q17; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: non-variable declaration in 'for' loop{{$}}
void f19(void) { for (enum { X119 }; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: non-variable declaration in 'for' loop{{$}}
void f20(void) { for (int; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: declaration does not declare anything{{$}}
void f21(void) { for (_Static_assert(1, ""); ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: expected ';' in 'for' statement specifier{{$}}
void f23(void) { for (__extension__ int x23 = 0; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expected expression{{$}}
void f24(void) { for (__attribute__((unused)) int x24 = 0; ; ) { } }
void f25(void) { for (extern int x25, y25; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: declaration of non-local variable in 'for' loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: declaration of non-local variable in 'for' loop{{$}}
void f26(void) { for (static int x26, y26 = 1; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: declaration of non-local variable in 'for' loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: declaration of non-local variable in 'for' loop{{$}}
void f27(void) { for (nope27 x27; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'nope27'{{$}}
void f28(void) { typedef int T28; for (T28 x28 = 0; ; ) { } }
void f29(void) { typedef int T29; for (T29 = 0; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: expected ';' in 'for' statement specifier{{$}}
void f30(void) { for (x30; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'x30'; did you mean 'f30'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: 'f30' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: warning: expression result unused{{$}}
void f31(void) { for (i = 0, j = 0; i < 3; i++, j++) { } }
void f32(void) { for (;;) ; }
void f33(void) { for (int x33 = 0; int y33 = x33; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expected expression{{$}}
void f34(void) { for (int x34 = nope34; ; x34++) x34++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: use of undeclared identifier 'nope34'{{$}}
void f35(void) { for (int x35 = 0; ; ) for (int x35 = 1; ; ) ; }
void f36(void) { for (s; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: expression result unused{{$}}
void f37(void) { for (; ; s) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: expression result unused{{$}}
void f38(void) { for (fv(); ; fv()) { } }
void f39(void) { for (int x39 = 0; x39; ) { extern int x39; } }
void f40(void) { for (_Noreturn int x40; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: '_Noreturn' can only appear on functions{{$}}
void f41(void) { for (inline int x41; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: 'inline' can only appear on functions{{$}}
void f42(void) { for (int x42 : arr) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expected ';' in 'for' statement specifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expected expression{{$}}
void f43(void) { for (int f0 = 1; ; ) { f0++; } }
void e1(void) { for (int x, g(void); ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: non-variable declaration in 'for' loop{{$}}
void e2(void) { for (struct Q { int a; } q; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: non-variable declaration in 'for' loop{{$}}
void e3(void) { for (enum { X1, X2 } x = X1; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: non-variable declaration in 'for' loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: warning: non-variable declaration in 'for' loop{{$}}
void e4(void) { for (int g(void), x, h(int); ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: non-variable declaration in 'for' loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: warning: non-variable declaration in 'for' loop{{$}}
void e5(void) { for (struct { int a; } x = {1}; ; ) { } }
void e6(void) { for (struct S x; ; ) { } }
void e7(void) { for (struct New *x; ; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: non-variable declaration in 'for' loop{{$}}
// CHECK-NEXT: {{^}}END{{$}}
