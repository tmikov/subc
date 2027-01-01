// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The scopes of blocks, of the parameters of a function and of the parts of statements (C11 6.2.1),
// for objects and typedef names.
// clang-format off
void f1(int a) { int a; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:22: error: redefinition of 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: note: previous definition is here{{$}}
void f2(int a) { { int a; } }
void f3(int a) { extern int a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: extern declaration of 'a' follows non-extern declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: note: previous definition is here{{$}}
void f4(int a) { typedef int a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: redefinition of 'a' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: note: previous definition is here{{$}}
void f5(int a) { int b = a; float a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: redefinition of 'a' with a different type: 'float' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: note: previous definition is here{{$}}
void f6(int a) { for (int a = 0; ; ) ; }
void f7(int a) { struct a { int x7; } b; }
void f8(int a) { enum { a }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: redefinition of 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: note: previous definition is here{{$}}
void f10(struct S10 { int x10; } *a) { struct S10 b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: declaration of 'struct S10' will not be visible outside of this function{{$}}
void f11(struct S11 { int x11; } *a) { struct S11 { int y11; } b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: declaration of 'struct S11' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: redefinition of 'S11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: previous definition is here{{$}}
void f12(struct S12 { int x12; } *a) { { struct S12 { int y12; } b; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: declaration of 'struct S12' will not be visible outside of this function{{$}}
void f13(struct S13 *a) { struct S13 { int y13; } b; a = &b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: declaration of 'struct S13' will not be visible outside of this function{{$}}
void f14(struct S14 *a) { a->x14; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: declaration of 'struct S14' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: incomplete definition of type 'struct S14'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: forward declaration of 'struct S14'{{$}}
void f15(enum E15 { A15, B15 } a) { a = A15; int A15; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: warning: declaration of 'enum E15' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: redefinition of 'A15' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:21: note: previous definition is here{{$}}
int f16(int a, int b[a]) { return a; int b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: redefinition of 'b' with a different type: 'int' vs 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: note: previous definition is here{{$}}
typedef int T17; void f17(void) { int T17; T17 = 1; }
typedef int T18; void f18(void) { T18 T18; T18 = 1; }
typedef int T19; void f19(void) { T19 T19 = 1, x19; T19 y19; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: error: use of undeclared identifier 'y19'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: warning: expression result unused{{$}}
typedef int T20; void f20(void) { int T20; T20 x20; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: use of undeclared identifier 'x20'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: warning: expression result unused{{$}}
typedef int T21; void f21(void) { { int T21; } T21 x21; }
void f22(void) { int T22; typedef int T22; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: redefinition of 'T22' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous definition is here{{$}}
void f23(void) { typedef int T23; int T23; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: redefinition of 'T23' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: previous definition is here{{$}}
void f24(void) { typedef int T24; typedef int T24; }
void f25(void) { typedef int T25; typedef float T25; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: typedef redefinition with different types ('float' vs 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: previous definition is here{{$}}
void f26(void) { typedef int T26; { typedef float T26; T26 x26; } T26 y26; }
void f27(void) { int T27; { typedef int T27; T27 x27; } T27 = 1; }
typedef int T28; void f28(void) { for (int T28 = 0; T28 < 1; T28++) T28 = 2; T28 x28; }
typedef int T30; void f30(int T30) { T30 = 1; }
typedef int T31; void f31(T31 T31) { T31 = 1; }
typedef int T32; void f32(void) { if (sizeof(enum { T32 })) T32; T32 x32; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: warning: expression result unused{{$}}
typedef int T33; void f33(void) { sizeof(enum { T33 }); T33 x33; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:61: error: use of undeclared identifier 'x33'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: warning: expression result unused{{$}}
typedef int T34; void f34(void) { T34(x34); x34 = 1; }
typedef int T35; void f35(void) { T35(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: note: to match this '('{{$}}
typedef int T36; void f36(void) { T36 * x36; x36 = 0; }
typedef int T37; void f37(void) { (T37)+1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: expression result unused{{$}}
typedef int T38; void f38(void) { T38; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: declaration does not declare anything{{$}}
typedef int T39; void f39(void) { const T39; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: declaration does not declare anything{{$}}
typedef int T40; void f40(void) { unsigned T40; T40 = 1; }
typedef int T41; void f41(void) { const T41 = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: expected identifier or '('{{$}}
typedef int T42; void f42(void) { int x42 = T42; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: unexpected type name 'T42': expected expression{{$}}
typedef int T43; void f43(void) { T43 = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: expected identifier or '('{{$}}
typedef int T44; void f44(void) { T44.a = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: expected identifier or '('{{$}}
typedef int T45; void f45(void) { T45 ? 1 : 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: expected identifier or '('{{$}}
typedef struct T46 T46; void f46(void) { T46 *T46; T46->a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: incomplete definition of type 'struct T46'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: forward declaration of 'struct T46'{{$}}
typedef int T47; void f47(void) { T47 x47, T47; T47 y47; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: use of undeclared identifier 'y47'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: warning: expression result unused{{$}}
typedef int T48; void f48(void) { static T48, y48; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: expected identifier or '('{{$}}
typedef int Ta1; void sa1(void) { Ta1 a, Ta1, b; Ta1 c; { extern int Ta1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: use of undeclared identifier 'c'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: warning: expression result unused{{$}}
typedef int Ta2; void sa2(void) { { typedef char Ta2; _Static_assert(sizeof(Ta2) == 1, ""); } _Static_assert(sizeof(Ta2) == 4, ""); }
void sa3(int n) { int m = n; { int n = m; { int m = n; int n = m; n = m; } } }
enum { Ea4 = 1 }; void sa4(void) { _Static_assert(Ea4 == 1, ""); enum { Ea4 = 2 }; _Static_assert(Ea4 == 2, ""); { enum { Ea4 = Ea4 + 1 }; _Static_assert(Ea4 == 3, ""); } _Static_assert(Ea4 == 2, ""); int Ea4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:206: error: redefinition of 'Ea4' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:73: note: previous definition is here{{$}}
struct Sa5 { char c; }; void sa5(void) { struct Sa5 a; { struct Sa5 { int i; } b; _Static_assert(sizeof(struct Sa5) == 4, ""); } _Static_assert(sizeof(struct Sa5) == 1, ""); struct Sa5; struct Sa5 c; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:198: error: variable has incomplete type 'struct Sa5'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:182: note: forward declaration of 'struct Sa5'{{$}}
void sa6(void) { for (struct Sa6 { int i; } *a = 0; ; ) { struct Sa6 b; } struct Sa6 c; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:86: error: variable has incomplete type 'struct Sa6'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:82: note: forward declaration of 'struct Sa6'{{$}}
void sa7(int a) { if (a) { int a = 1; } else { float a = 1; a = 2; } a << 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:72: warning: expression result unused{{$}}
void sa8(void) { int x = x; int y[sizeof y]; int *z = &z; struct { int x; } w = {w.x}; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: use of undeclared identifier 'y'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: warning: incompatible pointer types initializing 'int *' with an expression of type 'int **'; remove &{{$}}
int sa9(int sa9) { return sa9; } int sb9(void) { int sa9 = 1; return sa9(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:73: error: called object type 'int' is not a function or function pointer{{$}}
void sa10(void) { int a, a; char a; { int a, a; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: redefinition of 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: error: redefinition of 'a' with a different type: 'char' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:23: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:46: error: redefinition of 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:43: note: previous definition is here{{$}}
void sa11(void) { sizeof(struct Sa11 { int a; }); struct Sa11 x; { enum Ea11 { Ea11x }; } enum Ea11 y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:101: error: variable has incomplete type 'enum Ea11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:96: note: forward declaration of 'enum Ea11'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: warning: expression result unused{{$}}
void sa12(void) { _Static_assert(sizeof(int) == 5, "no"); { _Static_assert(1, ""); } struct { _Static_assert(0, "in"); int a; } x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: static assertion failed due to requirement 'sizeof(int) == 5': no{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: expression evaluates to '4 == 5'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:110: error: static assertion failed: in{{$}}
// CHECK-NEXT: {{^}}END{{$}}
