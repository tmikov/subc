// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-layout-asserts -Xsubc-bit-field-objects %s 2>/dev/null | %filecheck %s
// RUN: %subc --target=aarch64-linux-gnu -fsyntax-only -Xsubc-layout-asserts -Xsubc-bit-field-objects %s >/dev/null 2>&1

// The declared types: an assertion for each typedef name and each named member that is not a
// bit-field, and each object and function declared once more, with the type as declared; and the
// signedness of each enumeration with a tag. What has an unnamed structure, union or enumeration
// in its type, or the tag of a prototype, has only a line that it is there, with the type in the
// comment, and a member none. The structures without a tag that only a typedef name of an array or
// a pointer, or an object, leads to come after everything else, their types written with
// `__typeof__`. tests/layout/check_layout_assertions.py compiles them after this file's
// preprocessed text with GCC and Clang.

typedef unsigned long size_t;
struct S {
  size_t n;
  int (*g)(long);
  const char *const names[3];
  enum { K1 } an;
  struct { short x; struct { int e; } y[2]; } m;
  union { float f; int *restrict r; };
  int b : 3;
  struct S *next;
  char fam[];
};
typedef struct { int m; const struct S *s; } N;
typedef struct S ST;
typedef N *PN;
typedef void V;
typedef int F(int, ...);
typedef F *PF;
typedef int IA[];
typedef const N CN[2];
typedef long AL __attribute__((aligned(16)));
typedef enum E { E0, E1 } ET;
enum G { G0 = -1 };
enum __attribute__((packed)) Q { Q0 = 200 };
typedef enum { U0 } UE;
typedef struct Incomplete Inc;
typedef __builtin_va_list VL;

// Functions: the parameters without names, an array as a pointer, no prototype, a pointer to a
// function without one, and the last declaration's type.
extern int f(int count, const char *restrict text, ...) __attribute__((unavailable));
static inline size_t g(void) { return 1; }
void *memcpy(void *restrict, const void *restrict, size_t);
int old();
int (*returns(void))();
int (*pointer)();
int composite();
int composite(int, char *);
void arrays(int[3], const N[], F);
int print(const char *, VL);
void bounds(int n, int a[n][n], int (*)[*]);
void mixed(int n, int (*a)[2][n], int b[n][2][n], int (*)[*][3]);
void prototype(struct OnlyHere *);
void again(struct S *, ST, Inc *, enum E, UE);
void exit_(int) __attribute__((noreturn));

// Objects: qualified arrays, one completed by a declaration, by its initializer and by the end.
extern const char *const tab[];
extern const char *const tab[4];
static const size_t sizes[] = {1, 2, 3};
extern volatile int vi;
int tentative[];
extern Inc inc;
extern _Thread_local int local;
extern __typeof__(sizes) alike;
__typeof__(sizes[0]) *elem;

// Records that only `__typeof__` names.
typedef struct { unsigned b : 3; size_t k; } A[2];
typedef struct { int z : 5; long q; struct { char c; int w : 2; } in[2][2]; } *P;
typedef const struct { int u; } *(*X)[3];
static const struct { int id; const char *name; unsigned w : 7; } cmds[] = {{1, "a"}};
struct { int one; } var, *late;
struct { int two; } *const *ptrs[2];
typedef struct { int t; } Other[2], First;

// CHECK: # 1 "subc-assertions"
// CHECK-NEXT: _Static_assert(sizeof(size_t) == 8, "sizeof size_t");
// CHECK-NEXT: _Static_assert(_Alignof(size_t) == 8, "_Alignof size_t");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(size_t, unsigned long), "type size_t");
// CHECK-NEXT: _Static_assert(sizeof(struct S) == 80, "sizeof struct S");
// CHECK-NEXT: _Static_assert(_Alignof(struct S) == 8, "_Alignof struct S");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, n) == 0, "offsetof struct S n");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->n), size_t), "type struct S n");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, g) == 8, "offsetof struct S g");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->g), int (*)(long)), "type struct S g");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, names) == 16, "offsetof struct S names");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->names), const char *const [3]), "type struct S names");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, an) == 40, "offsetof struct S an");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, m) == 44, "offsetof struct S m");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, m.x) == 44, "offsetof struct S m.x");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->m.x), short), "type struct S m.x");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, m.y) == 48, "offsetof struct S m.y");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, m.y[0].e) == 48, "offsetof struct S m.y[0].e");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->m.y[0].e), int), "type struct S m.y[0].e");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, f) == 56, "offsetof struct S f");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->f), float), "type struct S f");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, r) == 56, "offsetof struct S r");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->r), int *restrict), "type struct S r");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, next) == 72, "offsetof struct S next");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->next), struct S *), "type struct S next");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(struct S, fam) == 80, "offsetof struct S fam");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((struct S *)0)->fam), char[]), "type struct S fam");
// CHECK-NEXT: _Static_assert((unsigned long long)(K1) == 0x0ULL && ((K1) <= 0) == 1, "value K1");
// CHECK-NEXT: _Static_assert(_Generic(K1, int: 1, default: 0), "type K1");
// CHECK-NEXT: _Static_assert(sizeof(N) == 16, "sizeof N");
// CHECK-NEXT: _Static_assert(_Alignof(N) == 8, "_Alignof N");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(N, N), "name N"); /* struct (unnamed) */
// CHECK-NEXT: _Static_assert(__builtin_offsetof(N, m) == 0, "offsetof N m");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((N *)0)->m), int), "type N m");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(N, s) == 8, "offsetof N s");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((N *)0)->s), const struct S *), "type N s");
// CHECK-NEXT: _Static_assert(sizeof(ST) == 80, "sizeof ST");
// CHECK-NEXT: _Static_assert(_Alignof(ST) == 8, "_Alignof ST");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(ST, struct S), "type ST");
// CHECK-NEXT: _Static_assert(sizeof(PN) == 8, "sizeof PN");
// CHECK-NEXT: _Static_assert(_Alignof(PN) == 8, "_Alignof PN");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(PN, N *), "type PN");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(V, void), "type V");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(F, int (int, ...)), "type F");
// CHECK-NEXT: _Static_assert(sizeof(PF) == 8, "sizeof PF");
// CHECK-NEXT: _Static_assert(_Alignof(PF) == 8, "_Alignof PF");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(PF, F *), "type PF");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(IA, int[]), "type IA");
// CHECK-NEXT: _Static_assert(sizeof(CN) == 32, "sizeof CN");
// CHECK-NEXT: _Static_assert(_Alignof(CN) == 8, "_Alignof CN");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(CN, const N[2]), "type CN");
// CHECK-NEXT: _Static_assert(sizeof(AL) == 8, "sizeof AL");
// CHECK-NEXT: _Static_assert(_Alignof(AL) == 16, "_Alignof AL");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(AL, long), "type AL");
// CHECK-NEXT: _Static_assert(sizeof(enum E) == 4, "sizeof enum E");
// CHECK-NEXT: _Static_assert(_Alignof(enum E) == 4, "_Alignof enum E");
// CHECK-NEXT: _Static_assert(((enum E)-1 < 0) == 0, "signedness enum E");
// CHECK-NEXT: _Static_assert((unsigned long long)(E0) == 0x0ULL && ((E0) <= 0) == 1, "value E0");
// CHECK-NEXT: _Static_assert(_Generic(E0, int: 1, default: 0), "type E0");
// CHECK-NEXT: _Static_assert((unsigned long long)(E1) == 0x1ULL && ((E1) <= 0) == 0, "value E1");
// CHECK-NEXT: _Static_assert(_Generic(E1, int: 1, default: 0), "type E1");
// CHECK-NEXT: _Static_assert(sizeof(ET) == 4, "sizeof ET");
// CHECK-NEXT: _Static_assert(_Alignof(ET) == 4, "_Alignof ET");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(ET, enum E), "type ET");
// CHECK-NEXT: _Static_assert(sizeof(enum G) == 4, "sizeof enum G");
// CHECK-NEXT: _Static_assert(_Alignof(enum G) == 4, "_Alignof enum G");
// CHECK-NEXT: _Static_assert(((enum G)-1 < 0) == 1, "signedness enum G");
// CHECK-NEXT: _Static_assert((unsigned long long)(G0) == 0xffffffffffffffffULL && ((G0) <= 0) == 1, "value G0");
// CHECK-NEXT: _Static_assert(_Generic(G0, int: 1, default: 0), "type G0");
// CHECK-NEXT: _Static_assert(sizeof(enum Q) == 1, "sizeof enum Q");
// CHECK-NEXT: _Static_assert(_Alignof(enum Q) == 1, "_Alignof enum Q");
// CHECK-NEXT: _Static_assert(((enum Q)-1 < 0) == 0, "signedness enum Q");
// CHECK-NEXT: _Static_assert((unsigned long long)(Q0) == 0xc8ULL && ((Q0) <= 0) == 0, "value Q0");
// CHECK-NEXT: _Static_assert(_Generic(Q0, int: 1, default: 0), "type Q0");
// CHECK-NEXT: _Static_assert((unsigned long long)(U0) == 0x0ULL && ((U0) <= 0) == 1, "value U0");
// CHECK-NEXT: _Static_assert(_Generic(U0, int: 1, default: 0), "type U0");
// CHECK-NEXT: _Static_assert(sizeof(UE) == 4, "sizeof UE");
// CHECK-NEXT: _Static_assert(_Alignof(UE) == 4, "_Alignof UE");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(UE, UE), "name UE"); /* enum (unnamed) */
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Inc, struct Incomplete), "type Inc");
// CHECK-NEXT: _Static_assert(sizeof(VL) == 24, "sizeof VL");
// CHECK-NEXT: _Static_assert(_Alignof(VL) == 8, "_Alignof VL");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(VL, __builtin_va_list), "type VL");
// CHECK-NEXT: extern __typeof__(int (int, const char *restrict, ...)) f; /* type f */
// CHECK-NEXT: extern __typeof__(size_t (void)) g; /* type g */
// CHECK-NEXT: extern __typeof__(void *(void *restrict, const void *restrict, size_t)) memcpy; /* type memcpy */
// CHECK-NEXT: extern __typeof__(int ()) old; /* type old */
// CHECK-NEXT: extern __typeof__(int (*(void))()) returns; /* type returns */
// CHECK-NEXT: extern __typeof__(int (*)()) pointer; /* type pointer */
// CHECK-NEXT: extern __typeof__(int (int, char *)) composite; /* type composite */
// CHECK-NEXT: extern __typeof__(void (int *, const N *, F *)) arrays; /* type arrays */
// CHECK-NEXT: extern __typeof__(int (const char *, __typeof__((*(__builtin_va_list *)0)[0]) *)) print; /* type print */
// CHECK-NEXT: extern __typeof__(void (int, int (*)[*], int (*)[*])) bounds; /* type bounds */
// CHECK-NEXT: extern __typeof__(void (int, int (*)[2][*], int (*)[2][*], int (*)[*][3])) mixed; /* type mixed */
// CHECK-NEXT: extern __typeof__(prototype) prototype; /* name prototype: void (struct OnlyHere *) */
// CHECK-NEXT: extern __typeof__(void (struct S *, ST, Inc *, enum E, UE)) again; /* type again */
// CHECK-NEXT: extern __typeof__(void (int)) exit_; /* type exit_: void (int) __attribute__((noreturn)) */
// CHECK-NEXT: extern __typeof__(const char *const [4]) tab; /* type tab */
// CHECK-NEXT: extern __typeof__(const size_t[3]) sizes; /* type sizes */
// CHECK-NEXT: extern __typeof__(volatile int) vi; /* type vi */
// CHECK-NEXT: extern __typeof__(int[1]) tentative; /* type tentative */
// CHECK-NEXT: extern __typeof__(Inc) inc; /* type inc */
// CHECK-NEXT: extern _Thread_local __typeof__(int) local; /* type local */
// CHECK-NEXT: extern __typeof__(const size_t[3]) alike; /* type alike */
// CHECK-NEXT: extern __typeof__(const size_t *) elem; /* type elem */
// CHECK-NEXT: _Static_assert(sizeof(A) == 32, "sizeof A");
// CHECK-NEXT: _Static_assert(_Alignof(A) == 8, "_Alignof A");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(A, A), "name A"); /* struct (unnamed)[2] */
// CHECK-NEXT: _Static_assert(sizeof(P) == 8, "sizeof P");
// CHECK-NEXT: _Static_assert(_Alignof(P) == 8, "_Alignof P");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(P, P), "name P"); /* struct (unnamed) * */
// CHECK-NEXT: _Static_assert(sizeof(X) == 8, "sizeof X");
// CHECK-NEXT: _Static_assert(_Alignof(X) == 8, "_Alignof X");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(X, X), "name X"); /* const struct (unnamed) *(*)[3] */
// CHECK-NEXT: extern __typeof__(cmds) cmds; /* name cmds: const struct (unnamed)[1] */
// CHECK-NEXT: extern __typeof__(var) var; /* name var: struct (unnamed) */
// CHECK-NEXT: extern __typeof__(late) late; /* name late: struct (unnamed) * */
// CHECK-NEXT: extern __typeof__(ptrs) ptrs; /* name ptrs: struct (unnamed) *const *[2] */
// CHECK-NEXT: _Static_assert(sizeof(Other) == 8, "sizeof Other");
// CHECK-NEXT: _Static_assert(_Alignof(Other) == 4, "_Alignof Other");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(Other, Other), "name Other"); /* struct (unnamed)[2] */
// CHECK-NEXT: _Static_assert(sizeof(First) == 4, "sizeof First");
// CHECK-NEXT: _Static_assert(_Alignof(First) == 4, "_Alignof First");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(First, First), "name First"); /* struct (unnamed) */
// CHECK-NEXT: _Static_assert(__builtin_offsetof(First, t) == 0, "offsetof First t");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((First *)0)->t), int), "type First t");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__((*(A *)0)[0]), k) == 8, "offsetof A [0].k");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__((*(A *)0)[0]) *)0)->k), size_t), "type A [0].k");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__(*(P)0), q) == 8, "offsetof P *.q");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__(*(P)0) *)0)->q), long), "type P *.q");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__(*(P)0), in) == 16, "offsetof P *.in");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__(*(P)0), in[0][0].c) == 16, "offsetof P *.in[0][0].c");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__(*(P)0) *)0)->in[0][0].c), char), "type P *.in[0][0].c");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__(*(*(X)0)[0]), u) == 0, "offsetof X *[0]*.u");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__(*(*(X)0)[0]) *)0)->u), int), "type X *[0]*.u");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__(cmds[0]), id) == 0, "offsetof cmds [0].id");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__(cmds[0]) *)0)->id), int), "type cmds [0].id");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__(cmds[0]), name) == 8, "offsetof cmds [0].name");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__(cmds[0]) *)0)->name), const char *), "type cmds [0].name");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__(var), one) == 0, "offsetof var one");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__(var) *)0)->one), int), "type var one");
// CHECK-NEXT: _Static_assert(__builtin_offsetof(__typeof__(**ptrs[0]), two) == 0, "offsetof ptrs [0]**.two");
// CHECK-NEXT: _Static_assert(__builtin_types_compatible_p(__typeof__(((__typeof__(**ptrs[0]) *)0)->two), int), "type ptrs [0]**.two");
// CHECK-NEXT: # 1 "subc-bit-fields"
// CHECK-NEXT: const struct S subc_ones_0 = {.b = -1}; /* 512 3 struct S b: int */
// CHECK-NEXT: const struct S subc_bit_0_0 = {.b = (unsigned __int128)1 << 0};
// CHECK-NEXT: const struct S subc_bit_0_1 = {.b = (unsigned __int128)1 << 1};
// CHECK-NEXT: const struct S subc_bit_0_2 = {.b = (unsigned __int128)1 << 2};
// CHECK-NEXT: const __typeof__((*(A *)0)[0]) subc_ones_1 = {.b = -1}; /* 0 3 A [0].b: unsigned int */
// CHECK-NEXT: const __typeof__((*(A *)0)[0]) subc_bit_1_0 = {.b = (unsigned __int128)1 << 0};
// CHECK-NEXT: const __typeof__((*(A *)0)[0]) subc_bit_1_1 = {.b = (unsigned __int128)1 << 1};
// CHECK-NEXT: const __typeof__((*(A *)0)[0]) subc_bit_1_2 = {.b = (unsigned __int128)1 << 2};
// CHECK-NEXT: const __typeof__(*(P)0) subc_ones_2 = {.z = -1}; /* 0 5 P *.z: int */
// CHECK-NEXT: const __typeof__(*(P)0) subc_bit_2_0 = {.z = (unsigned __int128)1 << 0};
// CHECK-NEXT: const __typeof__(*(P)0) subc_bit_2_1 = {.z = (unsigned __int128)1 << 1};
// CHECK-NEXT: const __typeof__(*(P)0) subc_bit_2_2 = {.z = (unsigned __int128)1 << 2};
// CHECK-NEXT: const __typeof__(*(P)0) subc_bit_2_3 = {.z = (unsigned __int128)1 << 3};
// CHECK-NEXT: const __typeof__(*(P)0) subc_bit_2_4 = {.z = (unsigned __int128)1 << 4};
// CHECK-NEXT: const __typeof__(((__typeof__(*(P)0) *)0)->in[0][0]) subc_ones_3 = {.w = -1}; /* 8 2 P *.in[0][0].w: int */
// CHECK-NEXT: const __typeof__(((__typeof__(*(P)0) *)0)->in[0][0]) subc_bit_3_0 = {.w = (unsigned __int128)1 << 0};
// CHECK-NEXT: const __typeof__(((__typeof__(*(P)0) *)0)->in[0][0]) subc_bit_3_1 = {.w = (unsigned __int128)1 << 1};
// CHECK-NEXT: const __typeof__(cmds[0]) subc_ones_4 = {.w = -1}; /* 128 7 cmds [0].w: unsigned int */
// CHECK-NEXT: const __typeof__(cmds[0]) subc_bit_4_0 = {.w = (unsigned __int128)1 << 0};
// CHECK-NEXT: const __typeof__(cmds[0]) subc_bit_4_1 = {.w = (unsigned __int128)1 << 1};
// CHECK-NEXT: const __typeof__(cmds[0]) subc_bit_4_2 = {.w = (unsigned __int128)1 << 2};
// CHECK-NEXT: const __typeof__(cmds[0]) subc_bit_4_3 = {.w = (unsigned __int128)1 << 3};
// CHECK-NEXT: const __typeof__(cmds[0]) subc_bit_4_4 = {.w = (unsigned __int128)1 << 4};
// CHECK-NEXT: const __typeof__(cmds[0]) subc_bit_4_5 = {.w = (unsigned __int128)1 << 5};
// CHECK-NEXT: const __typeof__(cmds[0]) subc_bit_4_6 = {.w = (unsigned __int128)1 << 6};
