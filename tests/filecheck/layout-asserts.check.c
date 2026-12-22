// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-layout-asserts %s | %filecheck %s

// The layout assertions: `_Static_assert`s on the size and alignment of each tag and typedef, the
// offset of each named member that is not a bit-field, and the value and type of each
// enumeration constant (two assertions on the type, for the Clangs of the two typing rules,
// where the rules differ: a constant that fits `int` beside one that does not).
// tests/layout/check_layout_assertions.py compiles them after this file's preprocessed text with
// GCC and Clang, which must accept every one except those named here, where Clang differs from
// GCC, subc's reference on Linux (Clang makes the enumeration 8 bytes):
// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof enum N
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof enum N

struct A {
  char c;
  struct { int x; int y; };
  union { int u; float f; };
  struct { int b; int c4[4]; } m;
  struct { short s; } arr[3];
};
struct A;
struct Incomplete;
struct P {
  char c;
  int i __attribute__((packed));
  long l __attribute__((aligned(16)));
} __attribute__((packed));
#pragma pack(push, 2)
struct Q { char c; double d; };
#pragma pack(pop)
struct Z { int n; char zero[0]; };
struct Empty {};
struct F { int n; char data[]; };
struct B { int a : 3; int : 0; char c; int bb : 5; _Bool flag; };
typedef struct { int a; } T;
typedef T T2;
typedef const struct { char a; short b; } CV;
typedef struct { int a; } *PT;
typedef int A16 __attribute__((aligned(16)));
typedef struct F FA __attribute__((aligned(16)));
typedef __builtin_va_list VL;
typedef int Arr[3];
typedef volatile long VLong;
typedef void Void;
typedef int Fn(int);
enum G { G0 = 0, G1 = 0x80000000 };
enum K { K0 = -1, K1 = 0x100000000 };
enum __attribute__((packed)) Q8 { Q0 = 1, Q1 = 200 };
enum N { N0 = -1, N1 = 0x7fffffffffffffffL + 1UL };
enum { H0 = -0x7fffffffffffffffL - 1, H1 = 0x7fffffffffffffffL };
typedef enum { TE0 } TE;
enum Big { Big0 = 0, Big1 = 1L << 40 };
enum Fixed : unsigned long { Fixed0 = 0, Fixed1 = 1L << 40 };

// CHECK: # 1 "subc-assertions"
// CHECK-NEXT: _Static_assert(sizeof(struct A) == 44, "sizeof struct A");
// CHECK-NEXT: _Static_assert(_Alignof(struct A) == 4, "_Alignof struct A");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct A, c) == 0, "offsetof struct A c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct A *)0)->c), char), "type struct A c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct A, x) == 4, "offsetof struct A x");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct A *)0)->x), int), "type struct A x");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct A, y) == 8, "offsetof struct A y");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct A *)0)->y), int), "type struct A y");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct A, u) == 12, "offsetof struct A u");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct A *)0)->u), int), "type struct A u");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct A, f) == 12, "offsetof struct A f");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct A *)0)->f), float), "type struct A f");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct A, m) == 16, "offsetof struct A m");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct A, m.b) == 16, "offsetof struct A m.b");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct A *)0)->m.b), int), "type struct A m.b");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct A, m.c4) == 20, "offsetof struct A m.c4");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct A *)0)->m.c4), int[4]), "type struct A m.c4");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct A, arr) == 36, "offsetof struct A arr");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct A, arr[0].s) == 36, "offsetof struct A arr[0].s");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct A *)0)->arr[0].s), short), "type struct A arr[0].s");
// CHECK-NEXT: _Static_assert(sizeof(struct P) == 32, "sizeof struct P");
// CHECK-NEXT: _Static_assert(_Alignof(struct P) == 16, "_Alignof struct P");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct P, c) == 0, "offsetof struct P c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct P *)0)->c), char), "type struct P c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct P, i) == 1, "offsetof struct P i");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct P *)0)->i), int), "type struct P i");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct P, l) == 16, "offsetof struct P l");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct P *)0)->l), long), "type struct P l");
// CHECK-NEXT: _Static_assert(sizeof(struct Q) == 10, "sizeof struct Q");
// CHECK-NEXT: _Static_assert(_Alignof(struct Q) == 2, "_Alignof struct Q");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Q, c) == 0, "offsetof struct Q c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Q *)0)->c), char), "type struct Q c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Q, d) == 2, "offsetof struct Q d");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Q *)0)->d), double), "type struct Q d");
// CHECK-NEXT: _Static_assert(sizeof(struct Z) == 4, "sizeof struct Z");
// CHECK-NEXT: _Static_assert(_Alignof(struct Z) == 4, "_Alignof struct Z");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Z, n) == 0, "offsetof struct Z n");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Z *)0)->n), int), "type struct Z n");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Z, zero) == 4, "offsetof struct Z zero");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Z *)0)->zero), char[0]), "type struct Z zero");
// CHECK-NEXT: _Static_assert(sizeof(struct Empty) == 0, "sizeof struct Empty");
// CHECK-NEXT: _Static_assert(_Alignof(struct Empty) == 1, "_Alignof struct Empty");
// CHECK-NEXT: _Static_assert(sizeof(struct F) == 4, "sizeof struct F");
// CHECK-NEXT: _Static_assert(_Alignof(struct F) == 4, "_Alignof struct F");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct F, n) == 0, "offsetof struct F n");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct F *)0)->n), int), "type struct F n");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct F, data) == 4, "offsetof struct F data");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct F *)0)->data), char[]), "type struct F data");
// CHECK-NEXT: _Static_assert(sizeof(struct B) == 8, "sizeof struct B");
// CHECK-NEXT: _Static_assert(_Alignof(struct B) == 4, "_Alignof struct B");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct B, c) == 4, "offsetof struct B c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct B *)0)->c), char), "type struct B c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct B, flag) == 6, "offsetof struct B flag");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct B *)0)->flag), _Bool), "type struct B flag");
// CHECK-NEXT: _Static_assert(sizeof(T) == 4, "sizeof T");
// CHECK-NEXT: _Static_assert(_Alignof(T) == 4, "_Alignof T");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(T, T), "name T"); /* struct (unnamed) */
// CHECK-NEXT: _Static_assert(__builtin_offsetof(T, a) == 0, "offsetof T a");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((T *)0)->a), int), "type T a");
// CHECK-NEXT: _Static_assert(sizeof(T2) == 4, "sizeof T2");
// CHECK-NEXT: _Static_assert(_Alignof(T2) == 4, "_Alignof T2");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(T2, T), "type T2");
// CHECK-NEXT: _Static_assert(sizeof(CV) == 4, "sizeof CV");
// CHECK-NEXT: _Static_assert(_Alignof(CV) == 2, "_Alignof CV");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(CV, CV), "name CV"); /* const struct (unnamed) */
// CHECK-NEXT: _Static_assert(__builtin_offsetof(CV, a) == 0, "offsetof CV a");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((CV *)0)->a), char), "type CV a");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(CV, b) == 2, "offsetof CV b");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((CV *)0)->b), short), "type CV b");
// CHECK-NEXT: _Static_assert(sizeof(PT) == 8, "sizeof PT");
// CHECK-NEXT: _Static_assert(_Alignof(PT) == 8, "_Alignof PT");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(PT, PT), "name PT"); /* struct (unnamed) * */
// CHECK-NEXT: _Static_assert(sizeof(A16) == 4, "sizeof A16");
// CHECK-NEXT: _Static_assert(_Alignof(A16) == 16, "_Alignof A16");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(A16, int), "type A16");
// CHECK-NEXT: _Static_assert(sizeof(FA) == 4, "sizeof FA");
// CHECK-NEXT: _Static_assert(_Alignof(FA) == 16, "_Alignof FA");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(FA, struct F), "type FA");
// CHECK-NEXT: _Static_assert(sizeof(VL) == 24, "sizeof VL");
// CHECK-NEXT: _Static_assert(_Alignof(VL) == 8, "_Alignof VL");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(VL, __builtin_va_list), "type VL");
// CHECK-NEXT: _Static_assert(sizeof(Arr) == 12, "sizeof Arr");
// CHECK-NEXT: _Static_assert(_Alignof(Arr) == 4, "_Alignof Arr");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Arr, int[3]), "type Arr");
// CHECK-NEXT: _Static_assert(sizeof(VLong) == 8, "sizeof VLong");
// CHECK-NEXT: _Static_assert(_Alignof(VLong) == 8, "_Alignof VLong");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(VLong, volatile long), "type VLong");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Void, void), "type Void");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Fn, int (int)), "type Fn");
// CHECK-NEXT: _Static_assert(sizeof(enum G) == 4, "sizeof enum G");
// CHECK-NEXT: _Static_assert(_Alignof(enum G) == 4, "_Alignof enum G");
// CHECK-NEXT: _Static_assert(((enum G)-1 < 0) == 0, "signedness enum G");
// CHECK-NEXT: _Static_assert((unsigned long long)(G0) == 0x0ULL && ((G0) <= 0) == 1, "value G0");
// CHECK-NEXT: _Static_assert(_Generic(G0, int: 1, default: 0), "clang18: type G0");
// CHECK-NEXT: _Static_assert(_Generic(G0, unsigned int: 1, default: 0), "clang23: type G0");
// CHECK-NEXT: _Static_assert((unsigned long long)(G1) == 0x80000000ULL && ((G1) <= 0) == 0, "value G1");
// CHECK-NEXT: _Static_assert(_Generic(G1, unsigned int: 1, default: 0), "clang: type G1");
// CHECK-NEXT: _Static_assert(sizeof(enum K) == 8, "sizeof enum K");
// CHECK-NEXT: _Static_assert(_Alignof(enum K) == 8, "_Alignof enum K");
// CHECK-NEXT: _Static_assert(((enum K)-1 < 0) == 1, "signedness enum K");
// CHECK-NEXT: _Static_assert((unsigned long long)(K0) == 0xffffffffffffffffULL && ((K0) <= 0) == 1, "value K0");
// CHECK-NEXT: _Static_assert(_Generic(K0, int: 1, default: 0), "clang18: type K0");
// CHECK-NEXT: _Static_assert(_Generic(K0, long: 1, default: 0), "clang23: type K0");
// CHECK-NEXT: _Static_assert((unsigned long long)(K1) == 0x100000000ULL && ((K1) <= 0) == 0, "value K1");
// CHECK-NEXT: _Static_assert(_Generic(K1, long: 1, default: 0), "clang: type K1");
// CHECK-NEXT: _Static_assert(sizeof(enum Q8) == 1, "sizeof enum Q8");
// CHECK-NEXT: _Static_assert(_Alignof(enum Q8) == 1, "_Alignof enum Q8");
// CHECK-NEXT: _Static_assert(((enum Q8)-1 < 0) == 0, "signedness enum Q8");
// CHECK-NEXT: _Static_assert((unsigned long long)(Q0) == 0x1ULL && ((Q0) <= 0) == 0, "value Q0");
// CHECK-NEXT: _Static_assert(_Generic(Q0, int: 1, default: 0), "clang: type Q0");
// CHECK-NEXT: _Static_assert((unsigned long long)(Q1) == 0xc8ULL && ((Q1) <= 0) == 0, "value Q1");
// CHECK-NEXT: _Static_assert(_Generic(Q1, int: 1, default: 0), "clang: type Q1");
// CHECK-NEXT: _Static_assert(sizeof(enum N) == 16, "sizeof enum N");
// CHECK-NEXT: _Static_assert(_Alignof(enum N) == 16, "_Alignof enum N");
// CHECK-NEXT: _Static_assert(((enum N)-1 < 0) == 1, "signedness enum N");
// CHECK-NEXT: _Static_assert((unsigned long long)(N0) == 0xffffffffffffffffULL && ((N0) <= 0) == 1, "clang: value N0");
// CHECK-NEXT: _Static_assert(_Generic(N0, int: 1, default: 0), "clang18: type N0");
// CHECK-NEXT: _Static_assert(_Generic(N0, long long: 1, default: 0), "clang23: type N0");
// CHECK-NEXT: _Static_assert((unsigned long long)(N1) == 0x8000000000000000ULL && ((N1) <= 0) == 1, "clang: value N1");
// CHECK-NEXT: _Static_assert(_Generic(N1, long long: 1, default: 0), "clang: type N1");
// CHECK-NEXT: _Static_assert((unsigned long long)(H0) == 0x8000000000000000ULL && ((H0) <= 0) == 1, "value H0");
// CHECK-NEXT: _Static_assert(_Generic(H0, long: 1, default: 0), "clang: type H0");
// CHECK-NEXT: _Static_assert((unsigned long long)(H1) == 0x7fffffffffffffffULL && ((H1) <= 0) == 0, "value H1");
// CHECK-NEXT: _Static_assert(_Generic(H1, long: 1, default: 0), "clang: type H1");
// CHECK-NEXT: _Static_assert((unsigned long long)(TE0) == 0x0ULL && ((TE0) <= 0) == 1, "value TE0");
// CHECK-NEXT: _Static_assert(_Generic(TE0, int: 1, default: 0), "clang: type TE0");
// CHECK-NEXT: _Static_assert(sizeof(TE) == 4, "sizeof TE");
// CHECK-NEXT: _Static_assert(_Alignof(TE) == 4, "_Alignof TE");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(TE, TE), "name TE"); /* enum (unnamed) */
// CHECK-NEXT: _Static_assert(sizeof(enum Big) == 8, "sizeof enum Big");
// CHECK-NEXT: _Static_assert(_Alignof(enum Big) == 8, "_Alignof enum Big");
// CHECK-NEXT: _Static_assert(((enum Big)-1 < 0) == 0, "signedness enum Big");
// CHECK-NEXT: _Static_assert((unsigned long long)(Big0) == 0x0ULL && ((Big0) <= 0) == 1, "value Big0");
// CHECK-NEXT: _Static_assert(_Generic(Big0, int: 1, default: 0), "clang18: type Big0");
// CHECK-NEXT: _Static_assert(_Generic(Big0, unsigned long: 1, default: 0), "clang23: type Big0");
// CHECK-NEXT: _Static_assert((unsigned long long)(Big1) == 0x10000000000ULL && ((Big1) <= 0) == 0, "value Big1");
// CHECK-NEXT: _Static_assert(_Generic(Big1, unsigned long: 1, default: 0), "clang: type Big1");
// CHECK-NEXT: _Static_assert(sizeof(enum Fixed) == 8, "sizeof enum Fixed");
// CHECK-NEXT: _Static_assert(_Alignof(enum Fixed) == 8, "_Alignof enum Fixed");
// CHECK-NEXT: _Static_assert(((enum Fixed)-1 < 0) == 0, "signedness enum Fixed");
// CHECK-NEXT: _Static_assert((unsigned long long)(Fixed0) == 0x0ULL && ((Fixed0) <= 0) == 1, "value Fixed0");
// CHECK-NEXT: _Static_assert(_Generic(Fixed0, unsigned long: 1, default: 0), "clang: type Fixed0");
// CHECK-NEXT: _Static_assert((unsigned long long)(Fixed1) == 0x10000000000ULL && ((Fixed1) <= 0) == 0, "value Fixed1");
// CHECK-NEXT: _Static_assert(_Generic(Fixed1, unsigned long: 1, default: 0), "clang: type Fixed1");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__(*(PT)0), a) == 0, "offsetof PT *.a");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__(*(PT)0) *)0)->a), int), "type PT *.a");
