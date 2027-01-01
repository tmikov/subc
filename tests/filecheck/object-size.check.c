// RUN: test -z "$(%subc --target=x86_64-linux-gnu -w -fsyntax-only -DKNOWN_ONES %s 2>&1)"
// RUN: test -z "$(%subc --target=aarch64-linux-gnu -w -fsyntax-only -DKNOWN_ONES %s 2>&1)"
// RUN: test -z "$(%subc --target=arm64-apple-macos -w -fsyntax-only -DKNOWN_ONES %s 2>&1)"
// RUN: test -z "$(%subc --target=x86_64-apple-macos -w -fsyntax-only -DKNOWN_ONES %s 2>&1)"
// RUN: test -z "$(%subc --target=x86_64-linux-gnu -fsyntax-only -DKNOWN_ONES %s 2>&1 | grep -e 'shift count' -e overflow)"
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep 'error:' | %filecheck %s
// __builtin_object_size of what is known: of an object or a part of it, from a constant offset on;
// with side effects in its operand, also of what is not. Every value is Clang 18's, which are the
// same on the four targets.

typedef __SIZE_TYPE__ size_t;

struct S {
  int a;
  char b[4];
  int c;
  char d[8];
};
struct Flexible {
  int n;
  char d[];
};
struct One {
  int n;
  char d[1];
};
struct Nested {
  struct S s;
  struct {
    short x, y;
  } in[3];
  union {
    int i;
    char c[12];
  } u;
};
struct Anonymous {
  int n;
  struct {
    int p;
    char q[4];
  };
  union {
    long l;
    char m[16];
  };
};
struct BitsLast {
  int b;
  char c[3];
  int : 4;
};
struct Tail {
  int n;
  struct S t[2];
};
struct UnionLast {
  int n;
  union {
    char c[4];
    int i;
  } u;
};
union U {
  int i;
  char c[4];
  double d[2];
};
struct Incomplete;

extern int arr[4];
extern char ca[10];
extern int two[3][5];
extern int unknown[];
extern struct Incomplete incomplete;
extern int later[];
extern int later[7];
extern struct S unknownRecords[];
extern int weak[3] __attribute__((weak));
struct S s, sa[3];
struct Nested nested;
struct One one;
struct Anonymous anonymous;
struct BitsLast bitsLast;
union U u;
extern struct Flexible flexible;
struct Flexible full = {1, "abcd"}, bare = {1}, high = {1, {[6] = 1}};
static char *const constant = ca + 3;
_Atomic struct S atomicRecord;
void *allocate(int) __attribute__((alloc_size(1)));
void *allocate(int);
void *malloc(size_t);
int g(void);
struct S *gp;
struct Nested *np;
struct S *get(void);

// The four types of the size of E.
#define KNOWN(e, t0, t1, t2, t3) \
  _Static_assert(__builtin_object_size(e, 0) == (size_t)(t0), #e " 0"); \
  _Static_assert(__builtin_object_size(e, 1) == (size_t)(t1), #e " 1"); \
  _Static_assert(__builtin_object_size(e, 2) == (size_t)(t2), #e " 2"); \
  _Static_assert(__builtin_object_size(e, 3) == (size_t)(t3), #e " 3"); \
  _Static_assert(__builtin_dynamic_object_size(e, 1) == (size_t)(t1), #e " dynamic")
#define SAME(e, size) KNOWN(e, size, size, size, size)
// The types of which it is no constant are not in the mask.
#define PARTLY(e, t0, t1, t2, t3) \
  _Static_assert(__builtin_choose_expr(t0 < 0, 1, __builtin_object_size(e, 0) == t0), #e " 0"); \
  _Static_assert(__builtin_choose_expr(t1 < 0, 1, __builtin_object_size(e, 1) == t1), #e " 1"); \
  _Static_assert(__builtin_choose_expr(t2 < 0, 1, __builtin_object_size(e, 2) == t2), #e " 2"); \
  _Static_assert(__builtin_choose_expr(t3 < 0, 1, __builtin_object_size(e, 3) == t3), #e " 3")

#ifdef KNOWN_ONES
void known(int n, int *p, char *q, int par[4]) {
  int local[6], *pointer = local;
  static int kept[5];
  struct S localRecord;
  struct S variable[n];
  SAME(arr, 16);
  SAME(arr + 1, 12);
  SAME(&arr[2], 8);
  SAME(&1 [arr], 12);
  SAME(1 + arr, 12);
  SAME(arr + 4 - 1, 4);
  SAME((arr), 16);
  SAME(&*arr, 16);
  SAME(__extension__ arr, 16);
  SAME(__builtin_choose_expr(1, arr, 0), 16);
  SAME(_Generic(0, int: ca, default: 0), 10);
  SAME(1 ? arr : p, 16);
  SAME(arr ?: p, 16);
  SAME(&g ? arr : p, 16);
  SAME(weak, 12);
  SAME(constant, 7);
  SAME(&atomicRecord, 20);
  SAME(local + 1, 20);
  SAME(kept, 20);
  SAME(&n, 4);
  SAME(&par, 8);
  // Nothing is left at its end, nor before its start.
  SAME(arr + 4, 0);
  SAME(&arr + 1, 0);
  SAME(arr - 1, 0);
  SAME(arr + 0x7fffffffffffffffL, 0);
  // An element of an array of arrays is a part of it.
  SAME(two, 60);
  SAME(two + 1, 40);
  KNOWN(two[1], 40, 20, 40, 20);
  KNOWN(&two[1][2], 32, 12, 32, 12);
  // Members, and arrays at the end of a structure.
  SAME(&s, 20);
  KNOWN(&s.a, 20, 4, 20, 4);
  KNOWN(s.b, 16, 4, 16, 4);
  KNOWN(&s.b, 16, 4, 16, 4);
  KNOWN(s.b + 2, 14, 2, 14, 2);
  KNOWN(s.b + 4, 12, 0, 12, 0);
  SAME(s.d, 8);
  SAME(&s.d[3], 5);
  KNOWN(sa[1].b, 36, 4, 36, 4);
  KNOWN((&sa[0] + 1)->b, 36, 4, 36, 4);
  KNOWN(nested.in, 24, 12, 24, 12);
  KNOWN(&nested.in[1].y, 18, 2, 18, 2);
  KNOWN(one.d, 4, 1, 4, 1);
  KNOWN(bitsLast.c, 4, 3, 4, 3);
  KNOWN(localRecord.b, 16, 4, 16, 4);
  // Unions: a member is a part of one.
  KNOWN(u.c, 16, 4, 16, 4);
  SAME(u.d, 16);
  KNOWN(&nested.u.i, 12, 4, 12, 4);
  SAME(nested.u.c + 3, 9);
  KNOWN(anonymous.q, 24, 4, 24, 4);
  SAME(anonymous.m, 16);
  // Compound literals.
  SAME(((int[3]){1, 2}), 12);
  SAME(((int[]){1, 2, 3, 4, n} + 1), 16);
  KNOWN((&(struct S){n})->b, 16, 4, 16, 4);
  // A flexible array member has what its initializer gives it.
  SAME(&flexible, 4);
  SAME(&full, 9);
  SAME(&bare, 4);
  SAME(&high, 11);
  KNOWN(&full.n, 9, 4, 9, 4);
  PARTLY(full.d, 5, 5, 5, -1);
  PARTLY(&full.d[2], 3, 3, 3, -1);
  PARTLY(flexible.d, 0, 0, 0, -1);
  // The casts around the whole operand change nothing; after one in it no part is known, and the
  // least there is of a part neither.
  SAME((char *)arr, 16);
  SAME((char *)(long *)arr, 16);
  KNOWN((int *)&s.b[1], 15, 3, 15, 3);
  PARTLY((char *)arr + 3, 13, 13, 13, -1);
  PARTLY((char *)arr + 17, 0, 0, 0, -1);
  PARTLY((long *)arr + 1, 8, 8, 8, -1);
  PARTLY((char *)&s + 5, 15, 15, 15, -1);
  PARTLY(((struct S *)arr)->b, 12, 12, 12, -1);
  PARTLY((int *)(long)&n, 4, 4, 4, -1);
  PARTLY(arr + 5, 0, 0, 0, -1);
  // The first declaration says whether the size of an object is known; the array has its bound.
  PARTLY(later, -1, 28, -1, 28);
  PARTLY(unknownRecords[2].b, -1, 4, -1, 4);
  PARTLY(variable[2].b, -1, 4, -1, 4);
  PARTLY("abc", -1, 4, -1, 4);
  PARTLY("abc" + 1, -1, 3, -1, 3);
  // A member of what nothing is known of has its own size, but an array at the end may be longer.
  PARTLY(gp->b, -1, 4, -1, 4);
  PARTLY(&gp->a, -1, 4, -1, 4);
  PARTLY(&gp->a + 1, -1, 0, -1, 0);
  PARTLY(&gp->b[1], -1, 3, -1, 3);
  PARTLY(gp[n].b, -1, 4, -1, 4);
  PARTLY((*gp).b, -1, 4, -1, 4);
  PARTLY((n, gp->b), -1, 4, -1, 4);
  PARTLY((1 ? gp->b : q), -1, 4, -1, 4);
  PARTLY((char *)gp->b, -1, 4, -1, 4);
  PARTLY(&((struct S *)0)->c, -1, 4, -1, 4);
  PARTLY(gp->d, -1, -1, -1, 8);
  PARTLY(gp->d + 1, -1, -1, -1, 7);
  PARTLY(&gp->d, -1, 8, -1, 8);
  PARTLY(np->s.d, -1, 8, -1, 8);
  PARTLY(np->in, -1, 12, -1, 12);
  PARTLY(&np->in[1], -1, 8, -1, 8);
  PARTLY(&np->u.i, -1, 4, -1, 4);
  PARTLY(np->u.c, -1, -1, -1, 12);
  PARTLY(((struct One *)q)->d, -1, -1, -1, 1);
  PARTLY(((struct BitsLast *)q)->c, -1, 3, -1, 3);
  PARTLY(((struct Anonymous *)q)->q, -1, 4, -1, 4);
  PARTLY(((struct Tail *)q)->t[0].d, -1, 8, -1, 8);
  PARTLY(((struct Tail *)q)->t[1].b, -1, 4, -1, 4);
  PARTLY(((struct Tail *)q)->t[1].d, -1, -1, -1, 8);
  PARTLY(((struct UnionLast *)q)->u.c, -1, -1, -1, 4);
  // Side effects before the address are ignored, in an index too; what they leave of the evaluation
  // around it is nothing.
  SAME((n++, arr), 16);
  SAME((g(), arr + 1), 12);
  SAME((n = 1, arr), 16);
  SAME(arr + (g(), 1), 12);
  SAME(&arr[(n, 2)], 8);
  SAME(arr + (n && 0), 16);
  SAME(arr + __builtin_constant_p(3), 12);
  _Static_assert(__builtin_object_size((g(), arr), 0) + __builtin_constant_p(3) == 17, "");
  // Any that are possible make it a constant: the most there may be, or the least.
  KNOWN(p++, -1, -1, 0, 0);
  KNOWN(get(), -1, -1, 0, 0);
  KNOWN(get()->b, -1, 4, 0, 4);
  KNOWN((gp++)->b, -1, 4, 0, 4);
  // Where the call is not evaluated, and where it is a condition.
  _Static_assert(1 || __builtin_object_size(arr, 0), "");
  _Static_assert(1 || __builtin_object_size(arr + (2147483647 + 1), 0), "");
  _Static_assert(__builtin_constant_p(__builtin_object_size(arr, 0)), "");
  _Static_assert(__builtin_constant_p(__builtin_object_size((n, arr), 0)), "");
  _Static_assert(!__builtin_constant_p(__builtin_object_size(p, 0)), "");
  _Static_assert(__builtin_object_size(&arr[__builtin_object_size(ca, 0) - 8], 0) == 8, "");
  (void)pointer;
}

int bound[__builtin_object_size(arr, 0)];
_Static_assert(sizeof(bound) == 64, "");
size_t size = __builtin_object_size(s.b, 1);
enum { SIZE = __builtin_object_size(sa, 0) };

// Control comes to neither shift.
int neverPast(int n) {
  if (__builtin_object_size(arr, 0) == 16)
    return n;
  return n << 40;
}
int neverIn(int n) {
  if (__builtin_object_size(arr, 0) != 16)
    n = n << 40;
  return n;
}
#else
#define REFUSED(e, t) _Static_assert(__builtin_object_size(e, t) | 1, "")
void refused(int n, int *p, char *q) {
  int variable[n];
  REFUSED(p, 0); // CHECK: :[[@LINE]]:3: {{.*}} static assertion expression is not an integral constant
  REFUSED(p, 3); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(p + 1, 1); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(arr + n, 0); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(&arr[n], 1); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(n ? arr : arr, 0); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(variable, 1); // CHECK-NEXT: :[[@LINE]]:11:
  REFUSED((void *)0, 0); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(g, 0); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED("abc", 0); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(&"abc", 1); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(unknown, 1); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(&incomplete, 0); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(later, 0); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(&later, 1); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED((char *)arr + 3, 3); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(full.d, 3); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(gp->b, 0); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(gp->b + n, 1); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(gp->d, 1); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(((struct Tail *)q)->t[1].d, 1); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(((struct UnionLast *)q)->u.c, 1); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED((char *)&gp->a + 1, 1); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(((struct Flexible *)q)->d, 3); // CHECK-NEXT: :[[@LINE]]:3:
  // Clang has the 16 bytes: a value that is not computed must not be taken for the -1 of a call.
  REFUSED(allocate(16), 0); // CHECK-NEXT: :[[@LINE]]:3:
  REFUSED(((char *)malloc(16) + 1), 0); // CHECK-NEXT: :[[@LINE]]:3:
}
#endif
