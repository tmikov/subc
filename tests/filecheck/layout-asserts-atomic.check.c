// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-layout-asserts -Xsubc-bit-field-objects %s | %filecheck %s
// RUN: %subc --target=aarch64-linux-gnu -fsyntax-only -Xsubc-layout-asserts -Xsubc-bit-field-objects %s >/dev/null
// RUN: %subc --target=x86_64-apple-macos -fsyntax-only -Xsubc-layout-asserts -Xsubc-bit-field-objects %s >/dev/null
// RUN: %subc --target=arm64-apple-macos -fsyntax-only -Xsubc-layout-asserts -Xsubc-bit-field-objects %s >/dev/null

// The layout assertions and the bit-field objects of atomic types: of the type itself as of any
// other; of the members of a structure without a tag that only its atomic type leads to, in the
// type of a value read from it, `@` in the messages, as no member of an atomic structure can be
// named. tests/layout/check_layout_assertions.py compiles them after this file's preprocessed text
// with GCC and Clang.
//
// On Linux Clang rounds up a size of 3, does not align an anonymous `_Atomic struct`, and does not
// keep the alignment of an `aligned` typedef.
// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof struct N
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof struct N
// LAYOUT-DIFFERS: x86_64-linux-gnu offsetof struct N aa
// LAYOUT-DIFFERS: x86_64-linux-gnu offsetof struct N bb
// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof struct M
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof struct M
// LAYOUT-DIFFERS: x86_64-linux-gnu offsetof struct M r
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof ACT
// LAYOUT-DIFFERS: x86_64-linux-gnu sizeof struct Over
// LAYOUT-DIFFERS: x86_64-linux-gnu _Alignof struct Over
// LAYOUT-DIFFERS: x86_64-linux-gnu offsetof struct Over d
// LAYOUT-DIFFERS: aarch64-linux-gnu sizeof struct N
// LAYOUT-DIFFERS: aarch64-linux-gnu _Alignof struct N
// LAYOUT-DIFFERS: aarch64-linux-gnu offsetof struct N aa
// LAYOUT-DIFFERS: aarch64-linux-gnu offsetof struct N bb
// LAYOUT-DIFFERS: aarch64-linux-gnu sizeof struct M
// LAYOUT-DIFFERS: aarch64-linux-gnu _Alignof struct M
// LAYOUT-DIFFERS: aarch64-linux-gnu offsetof struct M r
// LAYOUT-DIFFERS: aarch64-linux-gnu _Alignof ACT
// LAYOUT-DIFFERS: aarch64-linux-gnu sizeof struct Over
// LAYOUT-DIFFERS: aarch64-linux-gnu _Alignof struct Over
// LAYOUT-DIFFERS: aarch64-linux-gnu offsetof struct Over d
// GCC aligns an array of atomic elements as if they were not atomic.
// LAYOUT-FOLLOWS-CLANG: x86_64-linux-gnu _Alignof T
// LAYOUT-FOLLOWS-CLANG: x86_64-linux-gnu offsetof struct L arr
// LAYOUT-FOLLOWS-CLANG: x86_64-linux-gnu sizeof struct L
// LAYOUT-FOLLOWS-CLANG: x86_64-linux-gnu _Alignof struct L
// LAYOUT-FOLLOWS-CLANG: x86_64-linux-gnu _Alignof TagArray
// LAYOUT-FOLLOWS-CLANG: x86_64-linux-gnu offsetof struct O a
// LAYOUT-FOLLOWS-CLANG: x86_64-linux-gnu _Alignof EightArray
// LAYOUT-FOLLOWS-CLANG: x86_64-linux-gnu sizeof struct OverEight
// LAYOUT-FOLLOWS-CLANG: x86_64-linux-gnu _Alignof struct OverEight
// LAYOUT-FOLLOWS-CLANG: x86_64-linux-gnu offsetof struct OverEight e
// LAYOUT-FOLLOWS-CLANG: aarch64-linux-gnu _Alignof T
// LAYOUT-FOLLOWS-CLANG: aarch64-linux-gnu offsetof struct L arr
// LAYOUT-FOLLOWS-CLANG: aarch64-linux-gnu sizeof struct L
// LAYOUT-FOLLOWS-CLANG: aarch64-linux-gnu _Alignof struct L
// LAYOUT-FOLLOWS-CLANG: aarch64-linux-gnu _Alignof TagArray
// LAYOUT-FOLLOWS-CLANG: aarch64-linux-gnu offsetof struct O a
// LAYOUT-FOLLOWS-CLANG: aarch64-linux-gnu _Alignof EightArray
// LAYOUT-FOLLOWS-CLANG: aarch64-linux-gnu sizeof struct OverEight
// LAYOUT-FOLLOWS-CLANG: aarch64-linux-gnu _Alignof struct OverEight
// LAYOUT-FOLLOWS-CLANG: aarch64-linux-gnu offsetof struct OverEight e

typedef _Atomic(struct { char c; int i; }) A;
struct S {
  char h;
  _Atomic(struct { char c; int i; }) m;
  _Atomic struct { char d; struct { short e, f; } g[2]; unsigned bf : 3, bg : 7; int last; } n;
  _Atomic int i;
  int *const _Atomic p;
  _Atomic(union { char k; _Atomic(struct { short z; int zb : 4; }) deep; }) u;
  _Atomic(struct { int hidden; } *) q;
};
struct L {
  char h;
  const _Atomic(struct { int x, y; }) arr[2][2];
};

typedef _Atomic(union { char c; long l; }) *P, *(*Q)[2];
typedef struct { int a; } *_Atomic R, *_Atomic *const R2[3];
typedef _Atomic(struct { int t; int tb : 5; }) T[2];
extern _Atomic struct { char a; _Atomic short s; struct { int b : 4, c : 5; } in[2]; } v;
extern _Atomic struct { int j; int k; } w[3];
extern _Atomic(struct { char a; short s; }) *pv, *const pw[3];

struct N { char x; _Atomic struct { int aa; char bb; }; };
struct M { char x; _Atomic(struct { char three[3]; }) r; };
struct Tag { int a, b; };
typedef _Atomic(struct Tag) TagArray[2];
struct O { char c; _Atomic(struct Tag) a[2]; _Atomic(struct Tag) one; };

typedef const int CT __attribute__((aligned(16)));
typedef _Atomic CT ACT;
typedef _Atomic(int) IA[3];
typedef int Int16 __attribute__((aligned(16)));
typedef struct { char a[3]; } Three8 __attribute__((aligned(8)));
typedef struct { char a[8]; } Eight16 __attribute__((aligned(16)));
typedef _Atomic(Int16) IntArray[2];
typedef _Atomic(Eight16) EightArray[2];
struct Over { char c; _Atomic(Int16) i[2]; _Atomic(Three8) t[2]; char d; _Atomic(Three8) one; };
struct OverEight { char c; _Atomic(Eight16) e[2][2]; };
enum E { E0, E1 };
_Atomic(enum E) e;
_Atomic _Bool flags[2];
extern const volatile _Atomic(int) *q;
extern _Atomic(int) (*fp)(_Atomic(int), int *_Atomic);
_Atomic(int) fn(const _Atomic(long) *, _Atomic(struct Tag));

// CHECK: # 1 "subc-assertions"
// CHECK-NEXT: _Static_assert(sizeof(A) == 8, "sizeof A");
// CHECK-NEXT: _Static_assert(_Alignof(A) == 8, "_Alignof A");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(A, A), "name A"); /* _Atomic(struct (unnamed)) */
// CHECK-NEXT: _Static_assert(sizeof(struct S) == 64, "sizeof struct S");
// CHECK-NEXT: _Static_assert(_Alignof(struct S) == 16, "_Alignof struct S");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, h) == 0, "offsetof struct S h");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->h), char), "type struct S h");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, m) == 8, "offsetof struct S m");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, ((struct S *)0)->m)), c) == 0, "offsetof struct S m@.c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, ((struct S *)0)->m)) *)0)->c), char), "type struct S m@.c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, ((struct S *)0)->m)), i) == 4, "offsetof struct S m@.i");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, ((struct S *)0)->m)) *)0)->i), int), "type struct S m@.i");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, n) == 16, "offsetof struct S n");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, ((struct S *)0)->n)), d) == 0, "offsetof struct S n@.d");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, ((struct S *)0)->n)) *)0)->d), char), "type struct S n@.d");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, ((struct S *)0)->n)), g) == 2, "offsetof struct S n@.g");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, ((struct S *)0)->n)), g[0].e) == 2, "offsetof struct S n@.g[0].e");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, ((struct S *)0)->n)) *)0)->g[0].e), short), "type struct S n@.g[0].e");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, ((struct S *)0)->n)), g[0].f) == 4, "offsetof struct S n@.g[0].f");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, ((struct S *)0)->n)) *)0)->g[0].f), short), "type struct S n@.g[0].f");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, ((struct S *)0)->n)), last) == 12, "offsetof struct S n@.last");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, ((struct S *)0)->n)) *)0)->last), int), "type struct S n@.last");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, i) == 32, "offsetof struct S i");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->i), _Atomic(int)), "type struct S i");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, p) == 40, "offsetof struct S p");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->p), const _Atomic(int *)), "type struct S p");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, u) == 48, "offsetof struct S u");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, ((struct S *)0)->u)), k) == 0, "offsetof struct S u@.k");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, ((struct S *)0)->u)) *)0)->k), char), "type struct S u@.k");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, ((struct S *)0)->u)), deep) == 0, "offsetof struct S u@.deep");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, ((__typeof__((0, ((struct S *)0)->u)) *)0)->deep)), z) == 0, "offsetof struct S u@.deep@.z");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, ((__typeof__((0, ((struct S *)0)->u)) *)0)->deep)) *)0)->z), short), "type struct S u@.deep@.z");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, q) == 56, "offsetof struct S q");
// CHECK-NEXT: _Static_assert(sizeof(struct L) == 40, "sizeof struct L");
// CHECK-NEXT: _Static_assert(_Alignof(struct L) == 8, "_Alignof struct L");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct L, h) == 0, "offsetof struct L h");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct L *)0)->h), char), "type struct L h");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct L, arr) == 8, "offsetof struct L arr");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, ((struct L *)0)->arr[0][0])), x) == 0, "offsetof struct L arr[0][0]@.x");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, ((struct L *)0)->arr[0][0])) *)0)->x), int), "type struct L arr[0][0]@.x");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, ((struct L *)0)->arr[0][0])), y) == 4, "offsetof struct L arr[0][0]@.y");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, ((struct L *)0)->arr[0][0])) *)0)->y), int), "type struct L arr[0][0]@.y");
// CHECK-NEXT: _Static_assert(sizeof(P) == 8, "sizeof P");
// CHECK-NEXT: _Static_assert(_Alignof(P) == 8, "_Alignof P");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(P, P), "name P"); /* _Atomic(union (unnamed)) * */
// CHECK-NEXT: _Static_assert(sizeof(Q) == 8, "sizeof Q");
// CHECK-NEXT: _Static_assert(_Alignof(Q) == 8, "_Alignof Q");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Q, Q), "name Q"); /* _Atomic(union (unnamed)) *(*)[2] */
// CHECK-NEXT: _Static_assert(sizeof(R) == 8, "sizeof R");
// CHECK-NEXT: _Static_assert(_Alignof(R) == 8, "_Alignof R");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(R, R), "name R"); /* _Atomic(struct (unnamed) *) */
// CHECK-NEXT: _Static_assert(sizeof(R2) == 24, "sizeof R2");
// CHECK-NEXT: _Static_assert(_Alignof(R2) == 8, "_Alignof R2");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(R2, R2), "name R2"); /* _Atomic(struct (unnamed) *) *const [3] */
// CHECK-NEXT: _Static_assert(sizeof(T) == 16, "sizeof T");
// CHECK-NEXT: _Static_assert(_Alignof(T) == 8, "_Alignof T");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(T, T), "name T"); /* _Atomic(struct (unnamed))[2] */
// CHECK-NEXT: extern __typeof__(v) v; /* name v: _Atomic(struct (unnamed)) */
// CHECK-NEXT: extern __typeof__(w) w; /* name w: _Atomic(struct (unnamed))[3] */
// CHECK-NEXT: extern __typeof__(pv) pv; /* name pv: _Atomic(struct (unnamed)) * */
// CHECK-NEXT: extern __typeof__(pw) pw; /* name pw: _Atomic(struct (unnamed)) *const [3] */
// CHECK-NEXT: _Static_assert(sizeof(struct N) == 16, "sizeof struct N");
// CHECK-NEXT: _Static_assert(_Alignof(struct N) == 8, "_Alignof struct N");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct N, x) == 0, "offsetof struct N x");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct N *)0)->x), char), "type struct N x");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct N, aa) == 8, "offsetof struct N aa");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct N *)0)->aa), int), "type struct N aa");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct N, bb) == 12, "offsetof struct N bb");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct N *)0)->bb), char), "type struct N bb");
// CHECK-NEXT: _Static_assert(sizeof(struct M) == 4, "sizeof struct M");
// CHECK-NEXT: _Static_assert(_Alignof(struct M) == 1, "_Alignof struct M");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct M, x) == 0, "offsetof struct M x");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct M *)0)->x), char), "type struct M x");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct M, r) == 1, "offsetof struct M r");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, ((struct M *)0)->r)), three) == 0, "offsetof struct M r@.three");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, ((struct M *)0)->r)) *)0)->three), char[3]), "type struct M r@.three");
// CHECK-NEXT: _Static_assert(sizeof(struct Tag) == 8, "sizeof struct Tag");
// CHECK-NEXT: _Static_assert(_Alignof(struct Tag) == 4, "_Alignof struct Tag");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Tag, a) == 0, "offsetof struct Tag a");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Tag *)0)->a), int), "type struct Tag a");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Tag, b) == 4, "offsetof struct Tag b");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Tag *)0)->b), int), "type struct Tag b");
// CHECK-NEXT: _Static_assert(sizeof(TagArray) == 16, "sizeof TagArray");
// CHECK-NEXT: _Static_assert(_Alignof(TagArray) == 8, "_Alignof TagArray");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(TagArray, _Atomic(struct Tag)[2]), "type TagArray");
// CHECK-NEXT: _Static_assert(sizeof(struct O) == 32, "sizeof struct O");
// CHECK-NEXT: _Static_assert(_Alignof(struct O) == 8, "_Alignof struct O");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct O, c) == 0, "offsetof struct O c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct O *)0)->c), char), "type struct O c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct O, a) == 8, "offsetof struct O a");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct O *)0)->a), _Atomic(struct Tag)[2]), "type struct O a");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct O, one) == 24, "offsetof struct O one");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct O *)0)->one), _Atomic(struct Tag)), "type struct O one");
// CHECK-NEXT: _Static_assert(sizeof(CT) == 4, "sizeof CT");
// CHECK-NEXT: _Static_assert(_Alignof(CT) == 16, "_Alignof CT");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(CT, const int), "type CT");
// CHECK-NEXT: _Static_assert(sizeof(ACT) == 4, "sizeof ACT");
// CHECK-NEXT: _Static_assert(_Alignof(ACT) == 16, "_Alignof ACT");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(ACT, const _Atomic(int)), "type ACT");
// CHECK-NEXT: _Static_assert(sizeof(IA) == 12, "sizeof IA");
// CHECK-NEXT: _Static_assert(_Alignof(IA) == 4, "_Alignof IA");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(IA, _Atomic(int)[3]), "type IA");
// CHECK-NEXT: _Static_assert(sizeof(Int16) == 4, "sizeof Int16");
// CHECK-NEXT: _Static_assert(_Alignof(Int16) == 16, "_Alignof Int16");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Int16, int), "type Int16");
// CHECK-NEXT: _Static_assert(sizeof(Three8) == 3, "sizeof Three8");
// CHECK-NEXT: _Static_assert(_Alignof(Three8) == 8, "_Alignof Three8");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Three8, Three8), "name Three8"); /* struct (unnamed) */
// CHECK-NEXT: _Static_assert(__builtin_offsetof(Three8, a) == 0, "offsetof Three8 a");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((Three8 *)0)->a), char[3]), "type Three8 a");
// CHECK-NEXT: _Static_assert(sizeof(Eight16) == 8, "sizeof Eight16");
// CHECK-NEXT: _Static_assert(_Alignof(Eight16) == 16, "_Alignof Eight16");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Eight16, Eight16), "name Eight16"); /* struct (unnamed) */
// CHECK-NEXT: _Static_assert(__builtin_offsetof(Eight16, a) == 0, "offsetof Eight16 a");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((Eight16 *)0)->a), char[8]), "type Eight16 a");
// CHECK-NEXT: _Static_assert(sizeof(IntArray) == 8, "sizeof IntArray");
// CHECK-NEXT: _Static_assert(_Alignof(IntArray) == 4, "_Alignof IntArray");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(IntArray, _Atomic(Int16)[2]), "type IntArray");
// CHECK-NEXT: _Static_assert(sizeof(EightArray) == 16, "sizeof EightArray");
// CHECK-NEXT: _Static_assert(_Alignof(EightArray) == 8, "_Alignof EightArray");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(EightArray, _Atomic(Eight16)[2]), "type EightArray");
// CHECK-NEXT: _Static_assert(sizeof(struct Over) == 32, "sizeof struct Over");
// CHECK-NEXT: _Static_assert(_Alignof(struct Over) == 8, "_Alignof struct Over");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Over, c) == 0, "offsetof struct Over c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Over *)0)->c), char), "type struct Over c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Over, i) == 4, "offsetof struct Over i");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Over *)0)->i), _Atomic(Int16)[2]), "type struct Over i");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Over, t) == 12, "offsetof struct Over t");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Over *)0)->t), _Atomic(Three8)[2]), "type struct Over t");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Over, d) == 18, "offsetof struct Over d");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Over *)0)->d), char), "type struct Over d");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct Over, one) == 24, "offsetof struct Over one");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct Over *)0)->one), _Atomic(Three8)), "type struct Over one");
// CHECK-NEXT: _Static_assert(sizeof(struct OverEight) == 40, "sizeof struct OverEight");
// CHECK-NEXT: _Static_assert(_Alignof(struct OverEight) == 8, "_Alignof struct OverEight");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct OverEight, c) == 0, "offsetof struct OverEight c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct OverEight *)0)->c), char), "type struct OverEight c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct OverEight, e) == 8, "offsetof struct OverEight e");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct OverEight *)0)->e), _Atomic(Eight16)[2][2]), "type struct OverEight e");
// CHECK-NEXT: _Static_assert(sizeof(enum E) == 4, "sizeof enum E");
// CHECK-NEXT: _Static_assert(_Alignof(enum E) == 4, "_Alignof enum E");
// CHECK-NEXT: _Static_assert(((enum E)-1 < 0) == 0, "signedness enum E");
// CHECK-NEXT: _Static_assert((unsigned long long)(E0) == 0x0ULL && ((E0) <= 0) == 1, "value E0");
// CHECK-NEXT: _Static_assert(_Generic(E0, int: 1, default: 0), "type E0");
// CHECK-NEXT: _Static_assert((unsigned long long)(E1) == 0x1ULL && ((E1) <= 0) == 0, "value E1");
// CHECK-NEXT: _Static_assert(_Generic(E1, int: 1, default: 0), "type E1");
// CHECK-NEXT: extern __typeof__(_Atomic(enum E)) e; /* type e */
// CHECK-NEXT: extern __typeof__(_Atomic(_Bool)[2]) flags; /* type flags */
// CHECK-NEXT: extern __typeof__(const volatile _Atomic(int) *) q; /* type q */
// CHECK-NEXT: extern __typeof__(_Atomic(int) (*)(_Atomic(int), _Atomic(int *))) fp; /* type fp */
// CHECK-NEXT: extern __typeof__(_Atomic(int) (const _Atomic(long) *, _Atomic(struct Tag))) fn; /* type fn */
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, *(A *)0)), c) == 0, "offsetof A @.c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, *(A *)0)) *)0)->c), char), "type A @.c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, *(A *)0)), i) == 4, "offsetof A @.i");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, *(A *)0)) *)0)->i), int), "type A @.i");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, *(P)0)), c) == 0, "offsetof P *@.c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, *(P)0)) *)0)->c), char), "type P *@.c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, *(P)0)), l) == 0, "offsetof P *@.l");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, *(P)0)) *)0)->l), long), "type P *@.l");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__(*(0, *(R *)0)), a) == 0, "offsetof R @*.a");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__(*(0, *(R *)0)) *)0)->a), int), "type R @*.a");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, (*(T *)0)[0])), t) == 0, "offsetof T [0]@.t");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, (*(T *)0)[0])) *)0)->t), int), "type T [0]@.t");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, v)), a) == 0, "offsetof v @.a");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, v)) *)0)->a), char), "type v @.a");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, v)), s) == 2, "offsetof v @.s");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, v)) *)0)->s), _Atomic(short)), "type v @.s");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, v)), in) == 4, "offsetof v @.in");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, w[0])), j) == 0, "offsetof w [0]@.j");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, w[0])) *)0)->j), int), "type w [0]@.j");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, w[0])), k) == 4, "offsetof w [0]@.k");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, w[0])) *)0)->k), int), "type w [0]@.k");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, *pv)), a) == 0, "offsetof pv *@.a");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, *pv)) *)0)->a), char), "type pv *@.a");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((0, *pv)), s) == 2, "offsetof pv *@.s");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((0, *pv)) *)0)->s), short), "type pv *@.s");
// CHECK-NEXT: # 1 "subc-bit-fields"
// CHECK-NEXT: const __typeof__((0, ((struct S *)0)->n)) subc_ones_0 = {.bf = -1}; /* 80 3 struct S n@.bf: unsigned int */
// CHECK-NEXT: const __typeof__((0, ((struct S *)0)->n)) subc_bit_0_0 = {.bf = (unsigned __int128)1 << 0};
// CHECK-NEXT: const __typeof__((0, ((struct S *)0)->n)) subc_bit_0_1 = {.bf = (unsigned __int128)1 << 1};
// CHECK-NEXT: const __typeof__((0, ((struct S *)0)->n)) subc_bit_0_2 = {.bf = (unsigned __int128)1 << 2};
// CHECK-NEXT: const __typeof__((0, ((struct S *)0)->n)) subc_ones_1 = {.bg = -1}; /* 83 7 struct S n@.bg: unsigned int */
// CHECK-NEXT: const __typeof__((0, ((struct S *)0)->n)) subc_bit_1_0 = {.bg = (unsigned __int128)1 << 0};
// CHECK-NEXT: const __typeof__((0, ((struct S *)0)->n)) subc_bit_1_1 = {.bg = (unsigned __int128)1 << 1};
// CHECK-NEXT: const __typeof__((0, ((struct S *)0)->n)) subc_bit_1_2 = {.bg = (unsigned __int128)1 << 2};
// CHECK-NEXT: const __typeof__((0, ((struct S *)0)->n)) subc_bit_1_3 = {.bg = (unsigned __int128)1 << 3};
// CHECK-NEXT: const __typeof__((0, ((struct S *)0)->n)) subc_bit_1_4 = {.bg = (unsigned __int128)1 << 4};
// CHECK-NEXT: const __typeof__((0, ((struct S *)0)->n)) subc_bit_1_5 = {.bg = (unsigned __int128)1 << 5};
// CHECK-NEXT: const __typeof__((0, ((struct S *)0)->n)) subc_bit_1_6 = {.bg = (unsigned __int128)1 << 6};
// CHECK-NEXT: const __typeof__((0, ((__typeof__((0, ((struct S *)0)->u)) *)0)->deep)) subc_ones_2 = {.zb = -1}; /* 16 4 struct S u@.deep@.zb: int */
// CHECK-NEXT: const __typeof__((0, ((__typeof__((0, ((struct S *)0)->u)) *)0)->deep)) subc_bit_2_0 = {.zb = (unsigned __int128)1 << 0};
// CHECK-NEXT: const __typeof__((0, ((__typeof__((0, ((struct S *)0)->u)) *)0)->deep)) subc_bit_2_1 = {.zb = (unsigned __int128)1 << 1};
// CHECK-NEXT: const __typeof__((0, ((__typeof__((0, ((struct S *)0)->u)) *)0)->deep)) subc_bit_2_2 = {.zb = (unsigned __int128)1 << 2};
// CHECK-NEXT: const __typeof__((0, ((__typeof__((0, ((struct S *)0)->u)) *)0)->deep)) subc_bit_2_3 = {.zb = (unsigned __int128)1 << 3};
// CHECK-NEXT: const __typeof__((0, (*(T *)0)[0])) subc_ones_3 = {.tb = -1}; /* 32 5 T [0]@.tb: int */
// CHECK-NEXT: const __typeof__((0, (*(T *)0)[0])) subc_bit_3_0 = {.tb = (unsigned __int128)1 << 0};
// CHECK-NEXT: const __typeof__((0, (*(T *)0)[0])) subc_bit_3_1 = {.tb = (unsigned __int128)1 << 1};
// CHECK-NEXT: const __typeof__((0, (*(T *)0)[0])) subc_bit_3_2 = {.tb = (unsigned __int128)1 << 2};
// CHECK-NEXT: const __typeof__((0, (*(T *)0)[0])) subc_bit_3_3 = {.tb = (unsigned __int128)1 << 3};
// CHECK-NEXT: const __typeof__((0, (*(T *)0)[0])) subc_bit_3_4 = {.tb = (unsigned __int128)1 << 4};
// CHECK-NEXT: const __typeof__(((__typeof__((0, v)) *)0)->in[0]) subc_ones_4 = {.b = -1}; /* 0 4 v @.in[0].b: int */
// CHECK-NEXT: const __typeof__(((__typeof__((0, v)) *)0)->in[0]) subc_bit_4_0 = {.b = (unsigned __int128)1 << 0};
// CHECK-NEXT: const __typeof__(((__typeof__((0, v)) *)0)->in[0]) subc_bit_4_1 = {.b = (unsigned __int128)1 << 1};
// CHECK-NEXT: const __typeof__(((__typeof__((0, v)) *)0)->in[0]) subc_bit_4_2 = {.b = (unsigned __int128)1 << 2};
// CHECK-NEXT: const __typeof__(((__typeof__((0, v)) *)0)->in[0]) subc_bit_4_3 = {.b = (unsigned __int128)1 << 3};
// CHECK-NEXT: const __typeof__(((__typeof__((0, v)) *)0)->in[0]) subc_ones_5 = {.c = -1}; /* 4 5 v @.in[0].c: int */
// CHECK-NEXT: const __typeof__(((__typeof__((0, v)) *)0)->in[0]) subc_bit_5_0 = {.c = (unsigned __int128)1 << 0};
// CHECK-NEXT: const __typeof__(((__typeof__((0, v)) *)0)->in[0]) subc_bit_5_1 = {.c = (unsigned __int128)1 << 1};
// CHECK-NEXT: const __typeof__(((__typeof__((0, v)) *)0)->in[0]) subc_bit_5_2 = {.c = (unsigned __int128)1 << 2};
// CHECK-NEXT: const __typeof__(((__typeof__((0, v)) *)0)->in[0]) subc_bit_5_3 = {.c = (unsigned __int128)1 << 3};
// CHECK-NEXT: const __typeof__(((__typeof__((0, v)) *)0)->in[0]) subc_bit_5_4 = {.c = (unsigned __int128)1 << 4};
// CHECK-NOT: {{.}}
