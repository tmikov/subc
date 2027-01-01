// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The storage classes of declarations in a block, each with and without an initializer (C11 6.7.1,
// 6.7.9).
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp; const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; struct I; extern struct I inc; struct I *pi; enum E { EA, EB, EC = 5 } e; _Complex double cd; int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int); __attribute__((noreturn)) void die(void);
void f1(void) { int x1; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:6: error: conflicting types for 'f1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:342: note: previous declaration is here{{$}}
void f2(void) { int x2 = 1; }
void f3(void) { auto int x3; }
void f4(void) { auto int x4 = 1; }
void f5(void) { register int x5 = 1; }
void f6(void) { static int x6; }
void f7(void) { static int x7 = 1; }
void f8(void) { static int x8 = i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: initializer element is not a compile-time constant{{$}}
void f9(void) { static int x9 = ci; }
void f10(void) { static int *x10 = &i; }
void f11(void) { int y11; static int *x11 = &y11; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: initializer element is not a compile-time constant{{$}}
void f12(void) { static int y12; static int *x12 = &y12; }
void f13(void) { static int y13[3]; static int *x13 = y13 + 1; }
void f14(void) { extern int x14; }
void f15(void) { extern int x15 = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: declaration of block scope identifier with linkage cannot have an initializer{{$}}
void f16(void) { extern int x16 = i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: declaration of block scope identifier with linkage cannot have an initializer{{$}}
void f17(void) { extern int x17[]; }
void f18(void) { static int x18[]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: definition of variable with array type needs an explicit size or an initializer{{$}}
void f19(void) { int x19[]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: definition of variable with array type needs an explicit size or an initializer{{$}}
void f20(void) { int x20[] = { 1, 2 }; }
void f21(void) { static int x21[] = { 1, 2 }; }
void f22(void) { extern int x22[] = { 1, 2 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: declaration of block scope identifier with linkage cannot have an initializer{{$}}
void f23(void) { _Thread_local int x23; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: '_Thread_local' variables must have global storage{{$}}
void f24(void) { static _Thread_local int x24; }
void f25(void) { extern _Thread_local int x25; }
void f26(void) { _Thread_local static int x26 = 1; }
void f27(void) { static _Thread_local int x27 = i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: initializer element is not a compile-time constant{{$}}
void f28(void) { auto _Thread_local int x28; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: cannot combine with previous 'auto' declaration specifier{{$}}
void f29(void) { register _Thread_local int x29; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: cannot combine with previous 'register' declaration specifier{{$}}
void f30(void) { typedef int x30 = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: illegal initializer (only variables can be initialized){{$}}
void f31(void) { static extern int x31; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: cannot combine with previous 'static' declaration specifier{{$}}
void f32(void) { auto register int x32; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: cannot combine with previous 'auto' declaration specifier{{$}}
void f33(void) { auto static int x33; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: cannot combine with previous 'auto' declaration specifier{{$}}
void f34(void) { typedef static int x34; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: cannot combine with previous 'typedef' declaration specifier{{$}}
void f35(void) { register int x35; &x35; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: address of register variable requested{{$}}
void f36(void) { register int x36[3]; x36[1] = 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: address of register variable requested{{$}}
void f37(void) { register int x37[3]; p = x37; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: address of register variable requested{{$}}
void f38(void) { register int x38[3]; p = &x38[0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: address of register variable requested{{$}}
void f39(void) { register int x39[3]; sizeof x39; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: warning: expression result unused{{$}}
void f40(void) { register struct S t40; t40.a = 1; }
void f41(void) { register struct S t41; &t41.a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: address of register variable requested{{$}}
void f42(void) { register struct { int a[3]; } t42; t42.a[1] = 1; }
void f43(void) { register int (*x43)[3]; &*x43; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: expression result unused{{$}}
void f44(void) { register int x44; int *y44 = &x44; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: address of register variable requested{{$}}
void f45(void) { register int x45; (void)&(x45); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: address of register variable requested{{$}}
void f46(void) { register static int x46; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: cannot combine with previous 'register' declaration specifier{{$}}
void f47(void) { inline int x47; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'inline' can only appear on functions{{$}}
void f48(void) { inline int g48(void); }
void f49(void) { _Noreturn int x49; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: '_Noreturn' can only appear on functions{{$}}
void f50(void) { _Noreturn void g50(void); }
void f51(void) { inline void g51(void); g51(); }
void f52(void) { static inline int g52(void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: function declared in block scope cannot have 'static' storage class{{$}}
void f53(void) { auto int g53(void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: illegal storage class on function{{$}}
void f54(void) { register int g54(void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: illegal storage class on function{{$}}
void f55(void) { static int g55(void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: function declared in block scope cannot have 'static' storage class{{$}}
void f56(void) { static int g56(void); g56(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: function declared in block scope cannot have 'static' storage class{{$}}
void f57(void) { extern int g57(void); }
void f58(void) { extern inline int g58(void); }
void f59(void) { _Thread_local int g59(void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: '_Thread_local' is only allowed on variable declarations{{$}}
void f60(void) { int g60(void) = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: illegal initializer (only variables can be initialized){{$}}
void f61(void) { int g61(void); }
void f62(void) { int g62(); }
void f63(void) { int g63(a); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: a parameter list without types is only allowed in a function definition{{$}}
void f64(void) { int g64(), x64; }
void f65(void) { _Alignas(16) int x65; }
void f66(void) { _Alignas(1) int x66; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: requested alignment is less than minimum alignment of 4 for type 'int'{{$}}
void f67(void) { register _Alignas(16) int x67; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: '_Alignas' attribute cannot be applied to a variable with 'register' storage class{{$}}
void f68(void) { _Alignas(3) int x68; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: requested alignment is not a power of 2{{$}}
void f69(void) { x69; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'x69'; did you mean 'f69'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: 'f69' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: warning: expression result unused{{$}}
void f70(void) { const x70 = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
void f71(void) { static x71 = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
void f72(void) { long; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: declaration does not declare anything{{$}}
void f73(void) { int int x73; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: cannot combine with previous 'int' declaration specifier{{$}}
void f74(void) { void x74; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: variable has incomplete type 'void'{{$}}
void f75(void) { struct I x75; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: variable has incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-126]]:237: note: forward declaration of 'struct I'{{$}}
void f76(void) { struct Nope76 x76; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: variable has incomplete type 'struct Nope76'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: forward declaration of 'struct Nope76'{{$}}
void f77(void) { extern struct I x77; }
void f78(void) { static struct I x78; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: variable has incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-133]]:237: note: forward declaration of 'struct I'{{$}}
void f79(void) { struct I x79 = { 1 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: variable has incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-136]]:237: note: forward declaration of 'struct I'{{$}}
void f80(void) { struct I *x80; }
void f81(void) { struct I x81[2]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: array has incomplete element type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-140]]:237: note: forward declaration of 'struct I'{{$}}
void f82(void) { extern struct I x82[2]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: array has incomplete element type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-143]]:237: note: forward declaration of 'struct I'{{$}}
void f83(void) { extern void x83; }
void f84(void) { extern struct Nope84 x84; }
void f85(void) { enum Nope85 x85; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: variable has incomplete type 'enum Nope85'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: forward declaration of 'enum Nope85'{{$}}
void f86(void) { extern enum Nope86 x86; }
void f87(void) { int x87(void)[3]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: function cannot return array type 'int[3]'{{$}}
void f88(void) { int x88[2](void); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: 'x88' declared as array of functions of type 'int (void)'{{$}}
void f89(void) { const int x89; }
void f90(void) { volatile int x90 = 1, *y90 = &x90; }
void f91(void) { _Atomic int x91 = 1; x91++; }
void f92(void) { _Atomic struct S x92; x92.a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: warning: expression result unused{{$}}
void f93(void) { int x93, x93; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: redefinition of 'x93'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous definition is here{{$}}
void f94(void) { int x94 = x94 + 1; }
void f95(void) { int x95 : 3; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: warning: expression result unused{{$}}
void f99(void) { int x99 asm("eax"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected ';' at end of declaration{{$}}
void f100(void) { register int x100 asm("eax"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expected ';' at end of declaration{{$}}
void f101(void) { extern int x101 asm("y"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expected ';' at end of declaration{{$}}
void f102(void) { static int x102 asm("y"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expected ';' at end of declaration{{$}}
void f103(void) { int x103 __attribute__((aligned(16))); }
void f106(void) { static int x106 __attribute__((section("a"))); }
void f108(void) { extern int x108 __attribute__((weak)); }
void f110(void) { int x110 __attribute__((common)); }
void f111(void) { int x111 __attribute__((noreturn)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: 'noreturn' only applies to function types; type here is 'int'{{$}}
void f112(void) { int x112 __attribute__((unused)); }
void f113(void) { struct S x113 = { 1, 2, 3 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: excess elements in struct initializer{{$}}
void f114(void) { struct S x114 = s; }
void f115(void) { struct S x115 = { s }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
void f116(void) { struct S x116 = { fs() }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
void f117(void) { int x117[3] = arr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: array initializer must be an initializer list or wide string literal{{$}}
void f118(void) { int x118[2] = { i, j }; }
void f119(void) { static int x119[2] = { i }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: initializer element is not a compile-time constant{{$}}
void f120(void) { int x120 = { 1 }; }
void f121(void) { int x121 = { }; }
void f122(void) { int x122 = { 1, 2 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: excess elements in scalar initializer{{$}}
void f123(void) { int x123 = fv(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: initializing 'int' with an expression of incompatible type 'void'{{$}}
void f124(void) { char x124[2] = "abc"; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: initializer-string for char array is too long{{$}}
void f125(void) { char x125[] = "abc"; }
void f126(void) { char x126[3] = "abc"; }
void f127(void) { char *x127 = "abc"; }
void f128(void) { char x128[] = { "abc" }; }
void f129(void) { struct { int a; int b[]; } x129 = { 1, { 2 } }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: initialization of flexible array member is not allowed{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: note: initialized flexible array member 'b' is here{{$}}
void f130(void) { static struct { int a; int b[]; } x130 = { 1, { 2 } }; }
void f131(void) { int x131 = 1, y131 = x131; }
void f132(void) { int x132[sizeof x132]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: use of undeclared identifier 'x132'; did you mean 'f132'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:6: note: 'f132' declared here{{$}}
void f133(void) { int f133; }
void f134(void) { int f0 = f0(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: called object type 'int' is not a function or function pointer{{$}}
void f135(void) { static int x135 = sizeof x135; }
void f136(void) { static const int y136 = 1; static int x136 = y136; }
void f137(void) { const int y137 = 1; static int x137 = y137; }
void f138(void) { static char x138[] = __func__; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: array initializer must be an initializer list or string literal{{$}}
void f139(void) { static double x139 = 1.0 / 3; }
void f140(void) { static double x140 = 1 / 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: warning: division by zero is undefined{{$}}
void f141(void) { static int x141 = (int){1}; }
void f142(void) { static int *x142 = &(int){1}; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: initializer element is not a compile-time constant{{$}}
void f143(void) { static int *x143 = (int[]){1}; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: initializer element is not a compile-time constant{{$}}
void f144(void) { static int x144 = f0(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: initializer element is not a compile-time constant{{$}}
void f146(void) { static void *x146 = &x146; }
void q1(void) { register int a[3]; a[1]; int *p = a; &a[0]; *a; sizeof a; a; a == p; (a)[1]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:75: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:78: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:65: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:75: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:91: warning: expression result unused{{$}}
void q2(void) { register struct { int a[3]; } s; s.a[1]; int *p = s.a; &s; &s.a; &s.a[1]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:72: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:76: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:82: error: address of register variable requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: warning: expression result unused{{$}}
struct Fam { int a; int b[]; }; void q3(void) { struct Fam x = {1, {2}}; static struct Fam y = {1, {2}}; struct Fam z = {1}, w = {1, {}}; struct Fam v = {.b = {1}}; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:68: error: initialization of flexible array member is not allowed{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: initialized flexible array member 'b' is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:160: error: initialization of flexible array member is not allowed{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:25: note: initialized flexible array member 'b' is here{{$}}
void q4(void) { int register a; int const static b; long auto unsigned c; }
void q5(void) { static int a[ci]; extern int b[i]; static int c[i]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: variable length array declaration cannot have 'extern' linkage{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:63: error: variable length array declaration cannot have 'static' storage duration{{$}}
void q6(void) { static int a = 1, b = a, *c = &a, d = i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: initializer element is not a compile-time constant{{$}}
void q7(void) { int a, *b, c[2], d(void), (*e)(void) = d, g = 2; b = &g; a = c[0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: redefinition of 'd' as different kind of symbol{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-264]]:58: note: previous definition is here{{$}}
void q8(void) { int a = zz, b = a, c[] = zz; static int d = zz, e = d; a = b; sizeof c; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'zz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: use of undeclared identifier 'zz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:61: error: use of undeclared identifier 'zz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:69: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:86: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
void q9(void) { inline int q9i; _Noreturn int q9n; _Alignas(16) int q9a; _Alignas(1) int q9b; _Alignas(16) register int q9r; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: 'inline' can only appear on functions{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: '_Noreturn' can only appear on functions{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:74: error: requested alignment is less than minimum alignment of 4 for type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:95: error: '_Alignas' attribute cannot be applied to a variable with 'register' storage class{{$}}
// CHECK-NEXT: {{^}}END{{$}}
