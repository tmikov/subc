// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The members of records of a type, a width or an alignment with an error, and what an invalid
// record says of itself, as Clang.
// clang-format off
struct S { int a; } s; struct Inc; int i;
#define G _Generic(1, int: 7, default: (1 = 2))
// `_Alignas` on a bit-field whose type or width has an error: the width is gone.
struct A01 { _Alignas(8) nosuch m : (1 = 2); }; struct A02 { _Alignas(8) nosuch m : 3; };
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:26: error: unknown type name 'nosuch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:74: error: unknown type name 'nosuch'{{$}}
struct A03 { _Alignas(8) struct Inc m : (1 = 2); }; struct A04 { _Alignas(8) struct Inc m : 3; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: field has incomplete type 'struct Inc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:31: note: forward declaration of 'struct Inc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:89: error: field has incomplete type 'struct Inc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:31: note: forward declaration of 'struct Inc'{{$}}
struct A05 { _Alignas(8) __typeof__((1 = 2)) m : (1 = 2); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: expression is not assignable{{$}}
struct A06 { _Alignas(8) __typeof__((1 = 2)) m : 1; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: expression is not assignable{{$}}
struct A07 { _Alignas(8) int *m[(1 = 2)] : 2; }; struct A08 { _Alignas(8) int m[i] : 2; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:79: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
struct A09 { _Alignas(8) int m : -1; }; struct A10 { _Alignas(8) double m : 3; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: bit-field 'm' has negative width (-1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:73: error: bit-field 'm' has non-integral type 'double'{{$}}
struct A11 { _Alignas(8) int m : 2; }; struct A12 { _Alignas(8) int m : G; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: '_Alignas' attribute cannot be applied to a bit-field{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:73: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:43: note: expanded from macro 'G'{{$}}
// An alignment less than the type's is reported whatever else is wrong.
struct A20 { _Alignas(4) long m : (1 = 2); }; struct A21 { _Alignas(4) long m : -1; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: requested alignment is less than minimum alignment of 8 for type 'long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:77: error: bit-field 'm' has negative width (-1){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:60: error: requested alignment is less than minimum alignment of 8 for type 'long'{{$}}
struct A22 { _Alignas(4) long m : 100; }; struct A23 { _Alignas(1) double m : 3; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: width of bit-field 'm' (100 bits) exceeds the width of its type (64 bits){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: requested alignment is less than minimum alignment of 8 for type 'long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:75: error: bit-field 'm' has non-integral type 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:56: error: requested alignment is less than minimum alignment of 8 for type 'double'{{$}}
struct A24 { _Alignas(1) long m[-1]; }; struct A25 { _Alignas(1) long m[i]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: 'm' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: requested alignment is less than minimum alignment of 4 for type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:71: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:54: error: requested alignment is less than minimum alignment of 8 for type 'long[i]'{{$}}
struct A26 { _Alignas(1) long m, m; }; struct A27 { _Alignas(1) long m : nope; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: requested alignment is less than minimum alignment of 8 for type 'long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: duplicate member 'm'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:14: error: requested alignment is less than minimum alignment of 8 for type 'long'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:74: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:53: error: requested alignment is less than minimum alignment of 8 for type 'long'{{$}}
struct A28 { _Alignas(1) long : (1 = 2); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: requested alignment is less than minimum alignment of 8 for type 'long'{{$}}
// Not of a type that is unknown, incomplete or has an error in it.
struct A30 { _Alignas(1) nosuch m : 2; }; struct A31 { _Alignas(1) struct Inc m; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: unknown type name 'nosuch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: requested alignment is less than minimum alignment of 4 for type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:79: error: field has incomplete type 'struct Inc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-59]]:31: note: forward declaration of 'struct Inc'{{$}}
struct A32 { _Alignas(1) long m[(1 = 2)]; }; struct A33 { _Alignas(1) __typeof__((1 = 2)) m; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: requested alignment is less than minimum alignment of 4 for type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:85: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:59: error: requested alignment is less than minimum alignment of 4 for type 'int'{{$}}
struct A34 { _Alignas((1 = 2)) long m : (1 = 2); }; struct A35 { _Alignas(3) long m : (1 = 2); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:90: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:66: error: requested alignment is not a power of 2{{$}}
// The alignment of a function type is 4, or that of its typedef.
typedef int F1(int); typedef F1 F2 __attribute__((aligned(2)));
typedef F1 F16 __attribute__((aligned(16)));
struct A40 { _Alignas(1) long m(int); }; struct A41 { _Alignas(4) long m(int); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: requested alignment is less than minimum alignment of 4 for type 'long (int)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: field 'm' declared as a function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:72: error: field 'm' declared as a function{{$}}
struct A42 { _Alignas(2) F1 m; }; struct A43 { _Alignas(2) F2 m; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: requested alignment is less than minimum alignment of 4 for type 'F1' (aka 'int (int)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: field 'm' declared as a function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:63: error: field 'm' declared as a function{{$}}
struct A44 { _Alignas(1) F2 m; }; struct A45 { _Alignas(8) F16 m; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: requested alignment is less than minimum alignment of 2 for type 'F2' (aka 'int (int)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: field 'm' declared as a function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: error: requested alignment is less than minimum alignment of 16 for type 'F16' (aka 'int (int)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:64: error: field 'm' declared as a function{{$}}
struct A46 { _Alignas(2) F1 m : 2; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: bit-field 'm' has non-integral type 'F1' (aka 'int (int)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: requested alignment is less than minimum alignment of 4 for type 'F1' (aka 'int (int)'){{$}}
// A variable length array is no second error of an invalid member.
struct B01 { nosuch m[i]; }; struct B02 { nosuch m[(int)(1.5 + 2)]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: unknown type name 'nosuch'{{$}}
struct B03 { struct Inc m[i]; }; struct B04 { int m[i]; }; struct B05 { nosuch m; int n[i]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: array has incomplete element type 'struct Inc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-95]]:31: note: forward declaration of 'struct Inc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:73: error: unknown type name 'nosuch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:87: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
struct B06 { int m[(int)(1.5 + 2)]; }; struct B07 { __typeof__((1 = 2)) m[i]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: error: expression is not assignable{{$}}
// A record that has an error already does not say that it is incomplete.
union C01 { int m0 : (1 = 2); union C01 m1; }; struct C02 { int m0 : -1; struct C02 m1[2]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: error: bit-field 'm0' has negative width (-1){{$}}
struct C03 { nosuch m0; struct C03 m1; }; struct C04 { struct C04 m1; struct C04 m2; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: error: field has incomplete type 'struct C04'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: note: definition of 'struct C04' is not complete until the closing '}'{{$}}
struct C05 { int m0; int m0; struct C05 m1; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: duplicate member 'm0'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: previous declaration is here{{$}}
struct C06 { nosuch m0; int m1[sizeof(struct C06)]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
struct C07 { nosuch m0; struct V { struct C07 m1; } v; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
struct C08 { nosuch m0; _Alignas(struct C08) int m1; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
struct C09 { nosuch m0; _Atomic(struct C09) m1; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
struct C10 { nosuch m0; __typeof__(struct C10) m1; struct C10 m2[]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
struct C11 { nosuch m0; struct C11 *p; int k[sizeof(p[0])]; int o[sizeof(((struct C11 *)0)[1])]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: use of undeclared identifier 'p'{{$}}
struct C12 { nosuch m0; int k[(struct C12 *)0 + 1 - (struct C12 *)0]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
struct C13 { struct { nosuch q; }; struct C13 m1; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: unknown type name 'nosuch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: field has incomplete type 'struct C13'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: definition of 'struct C13' is not complete until the closing '}'{{$}}
struct C14 { nosuch m; enum { AA = sizeof(struct C14) }; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
struct C15 { nosuch m0; int m4 : __builtin_offsetof(struct C15, m0); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
struct C16 { nosuch m0; int x : ((struct C16){1}).m0; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
struct C17 { nosuch m0; int m[sizeof(int (*)(struct C17 a))]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
struct C18 { nosuch m0; _Static_assert(_Generic(1, struct C18: 1, int: 2), ""); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: type 'struct C18' in generic association incomplete{{$}}
struct C21 { nosuch m0; int k[sizeof(((struct C21 (*)(void))0)())]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nosuch'{{$}}
struct C22 { int ok; int k[sizeof(((struct C22 (*)(void))0)())]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: calling function with incomplete return type 'struct C22'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: note: definition of 'struct C22' is not complete until the closing '}'{{$}}
struct C19 { int ok; struct C19 m1; }; struct C20 { int ok; int m4 : sizeof(struct C20); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: field has incomplete type 'struct C19'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: note: definition of 'struct C19' is not complete until the closing '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: error: invalid application of 'sizeof' to an incomplete type 'struct C20'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: note: definition of 'struct C20' is not complete until the closing '}'{{$}}
// A member of an invalid record has no value, and nothing says so: nothing after it is evaluated,
// and the error is at the start of the expression. A problem found before it stays.
struct W { int m0; int o0[nosuch]; int *p; } w;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'nosuch'{{$}}
_Static_assert(w.m0 + 1 / 0, "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
_Static_assert(w.m0 + i, "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
_Static_assert(i + w.m0, "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
_Static_assert(1 / 0 + w.m0, "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: division by zero{{$}}
_Static_assert((int)(int *)1 + w.m0 + 1 / 0, "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: cast to smaller integer type 'int' from 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:16: note: this conversion is not allowed in a constant expression{{$}}
_Static_assert(w.p == (int *)1, "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
_Static_assert((int *)1 == w.p, "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: this conversion is not allowed in a constant expression{{$}}
_Static_assert(&w.m0 + 1 == (int *)1, "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
_Static_assert(__builtin_offsetof(struct W, m0) + 1 / 0, "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
_Static_assert(__builtin_offsetof(struct W, m0) + i, "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
_Static_assert((int)(int *)1 + __builtin_offsetof(struct W, m0), "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: cast to smaller integer type 'int' from 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:16: note: this conversion is not allowed in a constant expression{{$}}
// CHECK-NEXT: {{^}}END{{$}}
