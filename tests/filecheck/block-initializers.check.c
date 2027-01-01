// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The initializers of objects in blocks: an object is in scope in its own; a `static` one has a
// constant, which may be read from a `const` object of the block, automatic too.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp; const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; struct I; extern struct I inc; struct I *pi; enum E { EA, EB, EC = 5 } e; _Complex double cd; int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int); __attribute__((noreturn)) void die(void);
void f1(void) { int x1 = i; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:6: error: conflicting types for 'f1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:342: note: previous declaration is here{{$}}
void f2(void) { const int cx2 = i; int y2 = cx2; }
void f3(void) { static int x3 = ci + 1; }
void f4(void) { const int cx4 = 3; static int y4 = cx4 + 1; }
void f5(void) { const int cx5 = 3; static int *y5 = &cx5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: warning: initializing 'int *' with an expression of type 'const int *' discards qualifiers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: initializer element is not a compile-time constant{{$}}
void f6(void) { static const int cx6 = 3; static const int *y6 = &cx6; }
void f7(void) { static int x7; static int *y7 = &x7 + 1; }
void f8(void) { static int x8[3]; static int *y8 = &x8[1]; }
void f9(void) { static int x9[3]; static long y9 = &x9[1] - &x9[0]; }
void f10(void) { static int x10; static int y10 = x10; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: initializer element is not a compile-time constant{{$}}
void f11(void) { extern int x11; static int *y11 = &x11; }
void f12(void) { static int *y12 = &(*p); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: initializer element is not a compile-time constant{{$}}
void f13(void) { static int y13 = sizeof(struct S); }
void f14(void) { static int (*y14)(int) = f1; }
void f15(void) { static void (*y15)(void) = f15; }
void f16(void) { static struct S x16 = { 1, 2 }; static int *y16 = &x16.b; }
void f17(void) { const struct S cx17 = { 1, 2 }; static int y17 = cx17.b; }
void f18(void) { const int cx18[2] = { 1, 2 }; static int y18 = cx18[1]; }
void f19(void) { static const double cd219 = 1.5; static int y19 = cd219; }
void f21(void) { enum { A921 = 3 }; static int y21 = A921; }
void f25(void) { static int y25 = i++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: initializer element is not a compile-time constant{{$}}
void f26(void) { static int y26 = (i, 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: left operand of comma operator has no effect{{$}}
void f27(void) { static _Bool y27 = &i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: address of 'i' will always evaluate to 'true'{{$}}
void f28(void) { static int y28 = &i != 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: comparison of address of 'i' not equal to a null pointer is always true{{$}}
void f29(void) { static char *y29 = "abc" + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: adding 'int' to a string does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: note: use array indexing to silence this warning{{$}}
void f31(void) { const int cx31 = 3; struct { int a : cx31; } y31; }
void f32(void) { const int cx32 = 3; enum { A932 = cx32 }; }
void f33(void) { const int cx33 = 3; _Static_assert(cx33 == 3, ""); }
void f34(void) { const int cx34 = i; _Static_assert(cx34 == 3, ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: note: initializer of 'cx34' is not a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: note: declared here{{$}}
void f35(void) { const int cx35 = 3; int y35[] = { [cx35] = 1 }; }
void f36(void) { const int cx36 = 3; int y36 = 1 << (cx36 * 20); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: warning: shift count >= width of type{{$}}
void f37(void) { const int cx37 = 0; i = 1 / cx37; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: division by zero is undefined{{$}}
void f38(void) { const int cx38 = 5; i = arr[cx38]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: array index 5 is past the end of the array (that has type 'int[3]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-53]]:150: note: array 'arr' declared here{{$}}
void f39(void) { int cx39 = 5; i = arr[cx39]; }
void f40(void) { static const int cx40 = 5; i = arr[cx40]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: warning: array index 5 is past the end of the array (that has type 'int[3]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-57]]:150: note: array 'arr' declared here{{$}}
void f41(void) { const int cx41; static int y41 = cx41; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: initializer element is not a compile-time constant{{$}}
void f42(void) { int x42; const int cx42 = x42; static int y42 = cx42; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: error: initializer element is not a compile-time constant{{$}}
void f43(void) { const int cx43 = 300; char y43 = cx43; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: implicit conversion from 'const int' to 'char' changes value from 300 to 44{{$}}
void f44(void) { int cx44 = 300; char y44 = cx44; }
void f45(void) { const int cx45 = cx45; }
void f46(void) { const int cx46 = 3; int *q46 = cx46 - 3; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'{{$}}
void f47(void) { const int cx47 = 0; int *q47 = cx47; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'const int'{{$}}
void f48(void) { volatile const int cx48 = 3; static int y48 = cx48; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:64: error: initializer element is not a compile-time constant{{$}}
void f49(void) { const int cx49 = 3; __builtin_choose_expr(cx49, 1, 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: error: '__builtin_choose_expr' requires a constant expression{{$}}
void f50(void) { const float cx50 = 3; static int y50[(int)cx50]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: variable length array folded to constant array as an extension{{$}}
void f1(void) { i = i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: conflicting types for 'f1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-78]]:342: note: previous declaration is here{{$}}
void f502(void) { (i) = i; }
void f503(void) { i = (i); }
void f504(void) { i = (int)i; }
void f505(void) { s = s; }
void f506(void) { s.a = s.a; }
void f507(void) { ps->a = ps->a; }
void f508(void) { arr[1] = arr[1]; }
void f509(void) { arr[i] = arr[i]; }
void f510(void) { *p = *p; }
void f511(void) { p = p; }
void f512(void) { vi = vi; }
void f513(void) { i += i; }
void f514(void) { i -= i; }
void f515(void) { i &= i; }
void f516(void) { i |= i; }
void f517(void) { i ^= i; }
void f518(void) { i /= i; }
void f519(void) { int x519 = 1; x519 = x519; }
void f520(void) { int x520 = x520; }
void f521(void) { int x521 = x521 + 1; }
void f522(void) { int x522 = sizeof x522; }
void f523(void) { int x523 = (x523); }
void f524(void) { int *q524 = &q524[1]; }
void f525(void) { int *q525 = q525; }
void f526(void) { int x526 = f1(x526); }
void f527(void) { static int x527 = x527; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: initializer element is not a compile-time constant{{$}}
void f528(void) { int x528 = x528 = 1; }
void f529(void) { int x529 = (int)x529; }
void f530(void) { struct S t530 = t530; }
void f531(void) { struct S t531 = { .a = t531.b }; }
void f532(void) { int x532[2] = { x532[0] }; }
void f533(void) { k = i == i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: self-comparison always evaluates to true{{$}}
void f534(void) { k = i != i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: self-comparison always evaluates to false{{$}}
void f535(void) { k = i < i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: self-comparison always evaluates to false{{$}}
void f536(void) { k = i - i; }
void f537(void) { k = i & i; }
void f538(void) { k = arr == arr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: self-comparison always evaluates to true{{$}}
void f539(void) { k = arr[1] == arr[1]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: self-comparison always evaluates to true{{$}}
void f540(void) { k = p == p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: self-comparison always evaluates to true{{$}}
void f541(void) { k = d == d; }
void f542(void) { k = ps->a == ps->a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: self-comparison always evaluates to true{{$}}
void f543(void) { k = vi == vi; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: self-comparison always evaluates to true{{$}}
void f544(void) { k = i && i; }
void f545(void) { if (i == i) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: self-comparison always evaluates to true{{$}}
void f546(void) { while (i == i) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: self-comparison always evaluates to true{{$}}
void f547(void) { s = s, i = j; }
void f548(void) { ai = ai; }
void f549(void) { (void)(i = i); }
void f550(void) { i = i = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: multiple unsequenced modifications to 'i'{{$}}
void f551(void) { k = arr == p; }
void f552(void) { int a[2], b5252[2]; k = a == b5252; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: warning: array comparison always evaluates to false{{$}}
void f553(void) { k = f0 == f0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: self-comparison always evaluates to true{{$}}
void f554(void) { k = &i == &i; }
void f555(void) { k = &i == 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: comparison of address of 'i' equal to a null pointer is always false{{$}}
void f556(void) { k = arr == 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: comparison of array 'arr' equal to a null pointer is always false{{$}}
struct Sb1 { int a[3]; }; void ini1(void) { const struct Sb1 s = {{1, 2, 3}}; static const struct Sb1 s2 = s; static int x = s2.a[1]; static int k[s2.a[2] == 3 ? 1 : -1]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:146: warning: variable length array folded to constant array as an extension{{$}}
struct Sb2 { int a[3]; }; void ini2(void) { static const struct Sb2 s = {{1, 2, 3}}; static struct Sb2 s2 = s; static int x = s.a[1]; _Static_assert(s.a[1] == 2, ""); }
void ini3(void) { char *const q = "abc"; static char *const r = q; static int k = r[0] == 97; static int l = r[1] == 'b' ? 1 : i; }
struct Sg4 { int a, b[3]; } g4; void ini4(void) { int *const p = &g4.b[1]; static int *const p2 = p; static int *p3 = p2 + 1, *p4 = p + 5; static int k = p2 == &g4.b[1]; }
void ini5(void) { const int a = 3, b = a + 1; static int c = b; static int d[b]; int e = i; const int f = i; static int g = f; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:76: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:125: error: initializer element is not a compile-time constant{{$}}
void ini6(void) { volatile const int a = 3; static int c = a; register const int d = 4; static int e = d; const int h; static int k = h; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:135: error: initializer element is not a compile-time constant{{$}}
void ini7(void) { static int a[] = {1, 2, [5] = 3}, *b = a + 2, c = sizeof a; _Static_assert(sizeof a == 24, ""); char d[] = {"abc"}; _Static_assert(sizeof d == 4, ""); }
void ini8(void) { static int a = i++, b = f0(), *c = &(int){1}; int *d = &(int){1}; static int *const e = d; static char *g = __func__; const char *h = __func__; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:107: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:123: warning: initializing 'char *' with an expression of type 'const char[5]' discards qualifiers{{$}}
void ini9(void) { double d = 1e400; float fl = 1e40; char c = 300; unsigned char u = -1; static char sc = 300; int n = 3.5; _Bool bb = 2; char *cp2 = 1; int *ip = cp; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: magnitude of floating-point constant too large for type 'double'; maximum is 1.7976931348623157E+308{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:120: warning: implicit conversion from 'double' to 'int' changes value from 3.5 to 3{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:145: error: incompatible integer to pointer conversion initializing 'char *' with an expression of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:159: warning: incompatible pointer types initializing 'int *' with an expression of type 'char *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:63: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:107: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
void ini10(int n) { int a[3] = {n, n + 1, n = 2}; int b[2] = {1, 2, 3}; struct S x = {n}, y = x, z = {x, 1}; struct S *pz = &y, w = *pz; int k[] = {}; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:69: warning: excess elements in array initializer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:103: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: warning: unsequenced modification and access to 'n'{{$}}
void ini11(void) { const int a = 1 / 0; static int b = a; static int c = 1 / 0; int d = 1 / 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:76: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:76: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:91: warning: division by zero is undefined{{$}}
void ini12(void) { const int a = 2147483647 + 1; static int b = a; const long l2 = 1L << 70; const unsigned u2 = 4294967295u + 1; static int e = u2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:87: warning: shift count >= width of type{{$}}
void ini13(void) { const float f = 0.1f; static float g = f; const double e = f; static double h = e + 1; _Static_assert(1, ""); static int k = f > 0.05; }
void ini14(void) { union { int a; float b; } const u2 = {1}; static int a = u2.a; static float b = u2.b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:103: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}END{{$}}
