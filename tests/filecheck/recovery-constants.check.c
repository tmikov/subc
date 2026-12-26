// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A constant expression with an error in it, and one that reads an object whose initializer has an
// error: what enumerators, widths, alignments, assertions, bounds and designators make of it, as
// Clang.
// clang-format off
struct S { int a; int b[3]; } s; int i, arr[3];
int bad[nope];
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:9: error: use of undeclared identifier 'nope'{{$}}
#define G _Generic(1, int: 7, default: (1 = 2))
#define G8 _Generic(1, int: 8, default: (1 = 2))
#define G3 _Generic(1, int: 3, default: (1 = 2))
#define G0 _Generic(1, int: 0, default: (1 = 2))
// An enumerator with an error, also one with a value, is 0, and the next one 1. Inside the
// enumeration a reference to it is not checked, after it it is as any other.
enum { A00 = 7, A01 = (1 = 2), A02, A03 = A01 + s, A04 = A02 + s };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
_Static_assert(A01 == 0 && A02 == 1, ""); int a01 = A01 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
enum { A10 = 7, A11 = (int)bad, A12, A13 = 1 || bad, A14, A15 = G, A16, A17 = A15 + s, A18 = -A16 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:43: note: expanded from macro 'G'{{$}}
_Static_assert(A11 == 0 && A12 == 1 && A13 == 0 && A14 == 1 && A15 == 0 && A16 == 1 &&
     A18 == -1, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: static assertion failed due to requirement 'A18 == -1': {{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:10: note: expression evaluates to '0 == -1'{{$}}
enum { A20 = 7, A21 = bad, A22 = A21, A23, A24 = A22 + 5, A25 };
_Static_assert(A23 == 1 && A25 == 1, "");
// One of which nothing is left is the previous one plus 1,
enum { A30 = 7, A31 = nope, A32, A33 = i[1], A34, A35 = (1 +), A36 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:61: error: expected expression{{$}}
_Static_assert(A32 == 9 && A34 == 11 && A36 == 13, "");
// as is one whose value is only wrong.
enum { A40 = 7, A41 = s, A42, A43 = i, A44 }; _Static_assert(A42 == 9 && A44 == 11, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: integer constant expression must have integer type, not 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expression is not an integer constant expression{{$}}
// The width of a bit-field with an error, also one with a value, makes the member and its structure
// invalid; one of which nothing is left makes a plain member.
struct B1 { int m : (1 = 2); int n; } b1 = {1, s}; int b2 = b1.m + s; int b3 = b1.n + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:85: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int b4 = sizeof b1 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
_Static_assert(sizeof b1 == 1, "");
struct B2 { int m : (int)bad; int n; } b5 = {1, s}; int b6 = b5.m + s;
struct B3 { int m : G; int n; } b7 = {1, s}; int b8 = b7.m + s; int b9 = b7.n + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-40]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:79: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
struct B4 { int m : nope; int n; } b10 = {1, 2}; _Static_assert(sizeof b10 == 8, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
int *b11 = &b10.m;
struct B5 { int m : i[1]; int n; } b12 = {1, s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
struct B6 { int m : s; int n; } b13 = {1, s}; int b14 = b13.m + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: integer constant expression must have integer type, not 'struct S'{{$}}
struct B7 { int : (1 = 2); int n; } b15 = {s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expression is not assignable{{$}}
struct B8 { _Bool m : (1 = 2); struct { int k : (1 = 2); }; int n; } b16; int b17 = b16.k + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:89: error: no member named 'k' in 'struct B8'{{$}}
// An assertion without a value is silent, one with a value is checked.
_Static_assert((1 = 2), ""); _Static_assert(bad, ""); _Static_assert((int)bad, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
_Static_assert(sizeof bad == 4, ""); _Static_assert(1 || (int)bad, "");
_Static_assert(0 && bad, "");
_Static_assert(nope, ""); _Static_assert(i[1], "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: subscripted value is not an array, pointer, or vector{{$}}
_Static_assert(G == 7, ""); _Static_assert(G == 8, "checked"); _Static_assert(1 ? G0 : bad, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-66]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-68]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:44: error: static assertion failed due to requirement '_Generic(1, int: 7, default: (<recovery-expr>(1, 2))) == 8': checked{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-70]]:11: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:83: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-69]]:44: note: expanded from macro 'G0'{{$}}
int c01 = __builtin_choose_expr(G, 1, s) + s; int c02 = __builtin_choose_expr(G0, 1, s) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-75]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:79: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-75]]:44: note: expanded from macro 'G0'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:89: error: invalid operands to binary expression ('struct S' and 'struct S'){{$}}
int c03 = __builtin_choose_expr((int)bad, 1, s) + s;
// An alignment that is not known makes `_Alignof` of the object not known.
_Alignas((1 = 2)) int d01; int d02 = _Alignof(d01); int d03 = _Alignof(d01) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:63: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:77: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
_Static_assert(_Alignof(d01) == 1, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
_Alignas((int)bad) int d04; _Static_assert(_Alignof(d04) == 1, ""); int d05 = d04 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:83: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
_Alignas(int[(1 = 2)]) int d06; _Static_assert(_Alignof(d06) == 1, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
int d07 __attribute__((aligned((1 = 2)))); _Static_assert(_Alignof(d07) == 1, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
struct D1 { _Alignas((1 = 2)) char m; int n __attribute__((aligned((int)bad))); } d08 = {1, s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:93: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
_Static_assert(sizeof d08 == 8, "");
struct D2 { int m; } __attribute__((aligned((1 = 2)))) d09; _Static_assert(sizeof d09 == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: expression is not assignable{{$}}
typedef int D3 __attribute__((aligned((int)bad))); D3 d10; _Static_assert(_Alignof(D3) == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: requested alignment is dependent but declaration is not dependent{{$}}
// One with a value is checked, but does not count,
_Alignas(G) int d20; _Alignas(G3) int d21; _Alignas(_Generic(1, int: 2, default: (1 = 2))) int d22;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-109]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:1: error: requested alignment is not a power of 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:31: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-110]]:44: note: expanded from macro 'G3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:22: error: requested alignment is not a power of 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:85: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:44: error: requested alignment is less than minimum alignment of 4 for type 'int'{{$}}
_Alignas(G8) int d23; _Static_assert(_Alignof(d23) == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-117]]:44: note: expanded from macro 'G8'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
_Alignas(G0) int d24; _Static_assert(_Alignof(d24) == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-119]]:44: note: expanded from macro 'G0'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
int d25 __attribute__((aligned(G8))); _Static_assert(_Alignof(d25) == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-125]]:44: note: expanded from macro 'G8'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
int d26 __attribute__((aligned(G)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-130]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: error: requested alignment is not a power of 2{{$}}
struct D4 { _Alignas(G8) int m; char n; }; _Static_assert(sizeof(struct D4) == 8, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-133]]:44: note: expanded from macro 'G8'{{$}}
struct D5 { char m; } __attribute__((aligned(G8))); _Static_assert(sizeof(struct D5) == 1, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-136]]:44: note: expanded from macro 'G8'{{$}}
// and one of which nothing is left is dropped.
_Alignas(nope) int d30; _Alignas(i[1]) int d31; int d32 __attribute__((aligned(nope)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:80: error: use of undeclared identifier 'nope'{{$}}
_Alignas(int[nope]) int d33;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: use of undeclared identifier 'nope'{{$}}
_Static_assert(_Alignof(d30) == 4 && _Alignof(d31) == 4 && _Alignof(d32) == 4 &&
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
     _Alignof(d33) == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// Nothing is compared with one that is not known, nor inherited; one with a value is.
_Alignas(8) extern int d40; _Alignas((int)bad) extern int d40; int d40;
_Alignas((1 = 2)) extern int d41; int d41;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expression is not assignable{{$}}
_Alignas(8) extern int d42; _Alignas(G8) extern int d42; _Alignas(16) extern int d42;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-156]]:44: note: expanded from macro 'G8'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:58: error: redeclaration has different alignment requirement (16 vs 8){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: note: previous declaration is here{{$}}
int d43 __attribute__((aligned((1 = 2)))); int d43 = 1; int d43 __attribute__((aligned(8)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:80: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: note: previous definition is here{{$}}
// Alignments merged: not one that is not known, nor with one.
int d50 __attribute__((aligned(16))); extern int d50 __attribute__((aligned((1 = 2))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:80: error: expression is not assignable{{$}}
_Static_assert(_Alignof(d50) == 1, ""); extern int d50; _Static_assert(_Alignof(d50) == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:72: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
extern int d51 __attribute__((aligned((1 = 2)))); extern int d51 __attribute__((aligned(16)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: expression is not assignable{{$}}
_Static_assert(_Alignof(d51) == 16, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
_Alignas(16) extern int d52; extern int d52 __attribute__((aligned((1 = 2))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:71: error: expression is not assignable{{$}}
_Static_assert(_Alignof(d52) == 1, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
struct D6 { int a; }; struct __attribute__((aligned((1 = 2)))) D6;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: previous definition is here{{$}}
// A bound without a value makes a type of its own, one with a value is a bound.
int e01[(1 = 2)]; int e02 = sizeof e01 + s; int e03[G]; _Static_assert(sizeof e03 == 28, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-187]]:43: note: expanded from macro 'G'{{$}}
int e04[G - 8]; int e05[1 + (int)bad]; int e06 = e05 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-190]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: error: 'e04' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-192]]:11: note: expanded from macro 'G'{{$}}
int e07[_Generic(1, int: s, default: (1 = 2))]; int e08[1 ? 2 : (int)bad]; int e09 = e08 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: size of array has non-integer type 'struct S'{{$}}
// A designator whose index has no value leaves the list unchecked, one with a value is checked.
int f01[2] = {[(1 = 2)] = s, s, 3, 4}; int f02[] = {[(int)bad] = 1}; int f03 = sizeof f02 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:91: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
int f04[] = {[G] = 1, s}; _Static_assert(sizeof f04 == 32, ""); int f05[3] = {[G] = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-202]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:49: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:80: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-206]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:80: error: array designator index (7) exceeds array bounds (3){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-208]]:11: note: expanded from macro 'G'{{$}}
int f06[] = {[1 ... G] = 2}; _Static_assert(sizeof f06 == 32, ""); int f07[] = {[G ... 3] = 2};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-211]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:82: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-213]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:84: error: array designator range [7, 3] is empty{{$}}
int f08[3] = {[nope] = s, s}; int f09[] = {[i[1]] = 1, s}; int f10 = sizeof f09;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:77: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
struct S f11 = {.b[(1 = 2)] = s, .zz = 1}; struct S f12 = {.b[G] = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-222]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:63: error: array designator index (7) exceeds array bounds (3){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-224]]:11: note: expanded from macro 'G'{{$}}
int f13 = __builtin_offsetof(struct S, b[(1 = 2)]); int f14 = __builtin_offsetof(struct S, b[G0]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:94: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-225]]:44: note: expanded from macro 'G0'{{$}}
_Static_assert(__builtin_offsetof(struct S, b[G0]) == 4, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-228]]:44: note: expanded from macro 'G0'{{$}}
// An object whose initializer has an error and no value has its type, and no value in a constant.
const int g01 = (1 = 2); int g02 = g01 + s; int g03 = g01; int g04[g01]; int g05 = g04 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: invalid operands to binary expression ('const int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:64: error: variable length array declaration not allowed at file scope{{$}}
_Static_assert(g01, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: read of variable 'g01' of non-integral, non-enumeration type 'const int' is not allowed in a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:11: note: declared here{{$}}
_Static_assert(g01 == 1, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: read of variable 'g01' of non-integral, non-enumeration type 'const int' is not allowed in a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:11: note: declared here{{$}}
int g06 = __builtin_choose_expr(g01, 1, 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: note: read of variable 'g01' of non-integral, non-enumeration type 'const int' is not allowed in a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:11: note: declared here{{$}}
int g07 = 1 ? 2 : g01; int g08 = g01 + 1; static int g09 = sizeof g01;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: initializer element is not a compile-time constant{{$}}
// It is silent in an enumerator, a width and `__typeof__`: they ask for an error alone.
enum { G10 = g01, G11, G12 = g01 + 1, G13 }; _Static_assert(G10 == 0 && G11 == 1 && G13 == 1, "");
struct G1 { int m : g01; int n; } g14 = {1, s}; int g15 = g14.m + s; int g16 = g14.n + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:86: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
__typeof__(g01) g17; int g18 = g17 + s; __typeof__(g01 + 1) g19; int g20 = g19 + s;
_Alignas(g01) int g21; int g22 __attribute__((aligned(g01)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: 'aligned' attribute requires integer constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:10: note: read of variable 'g01' of non-integral, non-enumeration type 'const int' is not allowed in a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-27]]:11: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: error: 'aligned' attribute requires integer constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:55: note: read of variable 'g01' of non-integral, non-enumeration type 'const int' is not allowed in a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:11: note: declared here{{$}}
int g23[] = {[g01] = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: note: read of variable 'g01' of non-integral, non-enumeration type 'const int' is not allowed in a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-34]]:11: note: declared here{{$}}
const struct S g24 = {(1 = 2)}; enum { G25 = g24, G26 = g24.a, G27 = g24.b };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
_Static_assert(g24.a, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: read of variable 'g24' of non-integral, non-enumeration type 'const struct S' is not allowed in a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:16: note: declared here{{$}}
const int g28[] = {bad, 1}; enum { G29 = g28[1], G30 = g28 }; _Static_assert(g28[1], "");
int g31 = (1 = 2); enum { G32 = g31 }; _Static_assert(g31, ""); int g33 = g31;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:75: error: initializer element is not a compile-time constant{{$}}
extern const int g34 = (int)bad; enum { G35 = g34 }; _Static_assert(g34, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: 'extern' variable has an initializer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: note: read of variable 'g34' of non-integral, non-enumeration type 'const int' is not allowed in a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:18: note: declared here{{$}}
const double g36 = (int)bad; enum { G37 = (int)g36 }; _Static_assert((int)g36, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:75: note: read of variable 'g36' of non-integral, non-enumeration type 'const double' is not allowed in a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: declared here{{$}}
// One with a value is read, and is as silent in the same places.
const int g40 = G; int g41 = g40; _Static_assert(g40 == 7, ""); int g42[g40];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-291]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: warning: variable length array folded to constant array as an extension{{$}}
_Static_assert(sizeof g42 == 28, "");
enum { G43 = g40, G44 }; _Static_assert(G43 == 0 && G44 == 1, "");
struct G2 { int m : g40; int n; } g45 = {1, s}; __typeof__(g40) g46; int g47 = g46 + s;
int g48 = __builtin_choose_expr(g40, 1, s) + s; int g49[] = {[g40] = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: '__builtin_choose_expr' requires a constant expression{{$}}
_Static_assert(sizeof g49 == 32, "");
const struct S g50 = {G, {1}}; enum { G51 = g50.b[0], G52 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-301]]:43: note: expanded from macro 'G'{{$}}
_Static_assert(G51 == 0 && G52 == 1, "");
// One left without an initializer is as any object without one.
const int g60 = i[1]; enum { G61 = g60 }; _Static_assert(g60, ""); __typeof__(g60) g62;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: note: initializer of 'g60' is unknown{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:11: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:58: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:58: note: initializer of 'g60' is unknown{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:11: note: declared here{{$}}
int g63 = g62 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: invalid operands to binary expression ('typeof (g60)' (aka 'const int') and 'struct S'){{$}}
// So are objects that read one, through any number of them.
int g70 = undeclared; const int g71 = g01 + 1; enum { G72 = g71, G73 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: use of undeclared identifier 'undeclared'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: initializer element is not a compile-time constant{{$}}
_Static_assert(G73 == 1, "");
const int g74 = g40 + 1; enum { G75 = g74, G76 }; _Static_assert(g74 == 8 && G76 == 1, "");
// CHECK-NEXT: {{^}}END{{$}}
