// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Declarations in a block that go wrong, and where the parse goes on after them.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp; const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; struct I; extern struct I inc; struct I *pi; enum E { EA, EB, EC = 5 } e; _Complex double cd; int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int); __attribute__((noreturn)) void die(void);
void f1(void) { int x1 int y1; y1 = 1; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:6: error: conflicting types for 'f1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:342: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: error: expected ';' at end of declaration{{$}}
void f2(void) { int x2 int y2; y2 = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected ';' at end of declaration{{$}}
void f3(void) { int x3 y3 = 1; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: expression is not assignable{{$}}
void f4(void) { int x4 if (i) j = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected ';' at end of declaration{{$}}
void f5(void) { int x5 struct S y5; y5.a = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: expression is not assignable{{$}}
void f6(void) { int x6 typedef int T6; T6 y6 = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: expression is not assignable{{$}}
void f7(void) { int x7 = 1 i = 2; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
void f8(void) { int x8; int y8 f1(1); f1(1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: expression is not assignable{{$}}
void f9(void) { int x9 { i = 1 = 2; } i = 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: expression is not assignable{{$}}
void f10(void) { int x10 return; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: expression is not assignable{{$}}
void f11(void) { int x11 { i = 1 = 2; } i = 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: expression is not assignable{{$}}
void f13(void) { int x13, y13 z13; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expression is not assignable{{$}}
void f14(void) { int x14, if (i) ; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: error: expression is not assignable{{$}}
void f15(void) { int x15 = , y15 = 1; y15 = 2 = 3; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: expression is not assignable{{$}}
void f18(void) { int x18(, y18 = 1; i = 2 = 3; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected parameter declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:25: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:43: error: expression is not assignable{{$}}
void f19(void) { int x19(int y19; i = 2 = 3; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: expression is not assignable{{$}}
void f20(void) { int *; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
void f21(void) { int (; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:31: error: expression is not assignable{{$}}
void f22(void) { int (*x22; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: expression is not assignable{{$}}
void f23(void) { struct S { int a } x23; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: expected ';' at end of declaration list{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: expression is not assignable{{$}}
void f25(void) { struct { ; } x25; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: expression is not assignable{{$}}
void f26(void) { enum { A926, , B926 } x26; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: expression is not assignable{{$}}
void f27(void) { int x27 = (1; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: error: expression is not assignable{{$}}
void f31(void) { int x31 = 1 2; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
void f32(void) { typedef int T32; T32 T232 T332; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: expression is not assignable{{$}}
void f33(void) { unsigned nope33 x33; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: expression is not assignable{{$}}
void f35(void) { struct S x35 y35; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expression is not assignable{{$}}
void f36(void) { int x36 static; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: warning: declaration does not declare anything{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: expression is not assignable{{$}}
void f37(void) { int i const = 1; i = 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: expression is not assignable{{$}}
void f9(void) { int i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: redefinition of 'f9'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-76]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: error: expression is not assignable{{$}}
void f10(void) { int; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: redefinition of 'f10'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-77]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: warning: declaration does not declare anything{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: error: expression is not assignable{{$}}
void f11(void) { struct S; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: redefinition of 'f11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-79]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: expression is not assignable{{$}}
void f12(void) { int else; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expression is not assignable{{$}}
void f13(void) { int if; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: redefinition of 'f13'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-83]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:33: error: expression is not assignable{{$}}
void f14(void) { int 1; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: redefinition of 'f14'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-85]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:32: error: expression is not assignable{{$}}
void f75(void) { nope75; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'nope75'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: expression is not assignable{{$}}
void f76(void) { nope76 i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'nope76'{{$}}
void f77(void) { nope77 x77; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'nope77'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expression is not assignable{{$}}
void f78(void) { nope78 x78 = 1; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'nope78'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
void f79(void) { nope79 *x79; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'nope79'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: use of undeclared identifier 'x79'; did you mean 'f79'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:6: note: 'f79' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:38: error: expression is not assignable{{$}}
void f80(void) { nope80 * i; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'nope80'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expression is not assignable{{$}}
void f81(void) { nope81(1) i; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'nope81'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:28: warning: expression result unused{{$}}
void f82(void) { undef_t82 x82, y82; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'undef_t82'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: expression is not assignable{{$}}
void f83(void) { int nope83; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expression is not assignable{{$}}
void f98(void) { static i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expression is not assignable{{$}}
void f99(void) { static; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: declaration does not declare anything{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: expression is not assignable{{$}}
void f100(void) { static x100; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
void f101(void) { extern; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: declaration does not declare anything{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void f102(void) { _Noreturn; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: '_Noreturn' can only appear on functions{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: warning: declaration does not declare anything{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: expression is not assignable{{$}}
void f103(void) { inline; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: 'inline' can only appear on functions{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: warning: declaration does not declare anything{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: error: expression is not assignable{{$}}
void f104(void) { const x104; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: expression is not assignable{{$}}
void f105(void) { const; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: declaration does not declare anything{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: expression is not assignable{{$}}
void f106(void) { auto x106; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expression is not assignable{{$}}
void f107(void) { register; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: declaration does not declare anything{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expression is not assignable{{$}}
void f108(void) { signed; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: declaration does not declare anything{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void f110(void) { typedef; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: typedef requires a name{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expression is not assignable{{$}}
void f111(void) { _Alignas(8); i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: declaration does not declare anything{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
void f112(void) { _Static_assert; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expected '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expression is not assignable{{$}}
void f113(void) { _Static_assert(; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: expression is not assignable{{$}}
void f114(void) { _Static_assert(0, "a"); i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: static assertion failed: a{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: expression is not assignable{{$}}
void f115(void) { _Static_assert(i, "a"); i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: expression is not assignable{{$}}
void f116(void) { _Static_assert(1); i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: '_Static_assert' with no message is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: expression is not assignable{{$}}
void f118(void) { __extension__; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
void f119(void) { __extension__ int x119; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: expression is not assignable{{$}}
void f120(void) { __extension__ x120; i = (3 = 4); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: use of undeclared identifier 'x120'; did you mean 'f120'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: 'f120' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}END{{$}}
