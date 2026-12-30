// The qualifiers of a type: kept by an lvalue, taken off a value.

struct Inner {
  int m;
  volatile int v;
  int arr[2];
  const int c;
  int *p;
  int *const cp;
};
struct Outer {
  struct Inner in;
  const struct Inner cin;
  struct Inner many[2];
  union {
    int u;
    volatile float f;
  };
};
int i;
const int ci = 1;
volatile int vi;
int *p;
const int *pc;
int *const cp = 0;
int *volatile vp;
_Atomic int ai;
const _Atomic int cai = 1;
_Bool b;

// The result of a call, a cast and a compound literal with a qualified type.
const int rc(void);
volatile int rv(void);
int *const rp(void);
const struct Inner rs(void);
_Atomic int *rap(void);
void results(void) {
  rc();
  rc() + 1;
  -rc();
  i = rc();
  i ? rc() : 1;
  rv();
  rp();
  *rp();
  rp() + 1;
  rs();
  rs().m;
  rs().arr[0];
  *rap();
  (const int)i;
  (const int)i + 1;
  (int *const)p;
  (volatile int)rc();
  (const struct Inner *)0;
  (const int){1};
  (const int){1} + 1;
  (const struct Inner){1}.m;
  &(const int){1};
}

// Members of qualified structures, and members with qualifiers of their own.
void members(const struct Outer *c, volatile struct Outer *v, struct Outer *n,
             const volatile struct Outer *cv, const struct Outer parameter) {
  c->in;
  c->in.m;
  c->in.v;
  c->in.arr;
  c->in.arr[1];
  &c->in.arr;
  &c->in.m;
  &c->in.v;
  c->in.c;
  c->in.p;
  *c->in.p;
  &c->in.p;
  c->in.cp;
  c->cin.m;
  c->many[1].m;
  c->many;
  c->u;
  c->f;
  &c->f;
  v->in.m;
  v->in.v;
  v->in.c;
  v->cin.m;
  &v->cin.m;
  v->in.arr[0] = 1;
  v->in.m = i;
  v->in.m += 1;
  v->in.m++;
  v->f;
  n->cin.m;
  n->cin.v;
  &n->cin;
  &n->cin.arr[1];
  n->in.v = 1;
  n->in.v++;
  &n->in.v;
  n->in.cp;
  cv->in.m;
  &cv->many[0].arr;
  parameter.in.m;
  &parameter.in;
  (*c).in.m;
  (&c->in)->m;
}

// Values of qualified objects in each kind of operator.
void values(void) {
  ci;
  vi;
  +ci;
  -vi;
  ~ci;
  !vi;
  ci + vi;
  ci << vi;
  ci < vi;
  ci &&vi;
  i ? ci : vi;
  i ? ci : ci;
  i ? cp : vp;
  i ? vp : p;
  i, ci;
  i, vi;
  i, cp;
  (ci);
  vi = ci;
  vi = vi;
  vi += ci;
  vi++;
  --vi;
  (vi = 1) + 1;
  (vi += 1) + 1;
  vp = p;
  vp += 1;
  vp++;
  *vp;
  *cp = 1;
  cp[1];
  cp + ci;
  cp - vp;
  cp == vp;
  __extension__ ci;
  _Generic(0, int: ci);
  __builtin_choose_expr(1, vi, 0);
  *&ci;
  &*&vi;
  sizeof ci;
}

// Atomic objects, which are read before anything else, and written as a whole.
void atomics(_Atomic int *pa, const _Atomic int *pca, _Atomic(int *) ap) {
  ai;
  ai + 1;
  -ai;
  !ai;
  cai + ci;
  *pa;
  *pca + 1;
  ap + 1;
  *ap;
  ap[1];
  i ? ai : 1;
  i ? ai : ai;
  i, ai;
  ai = ci;
  ai = ai;
  ai += ai;
  ai++;
  --ai;
  i = ai;
  b = ai;
  ap = p;
  ap = 0;
  ap++;
  ap == p;
  p == ap;
  !ap;
  (ai = 1) + 1;
  (ai += 1) + 1;
  ai++ + 1;
}

// Pointers to qualified types: which qualifiers the result of an operator points to.
void pointees(int n, const int *a, volatile int *v, int *q, const void *cvd, volatile void *vvd,
              void *vd, const int (*rows)[2], const struct Inner *s) {
  n ? a : v;
  n ? v : a;
  n ? a : q;
  n ? q : v;
  n ? cvd : q;
  n ? v : cvd;
  n ? vd : a;
  n ? cvd : vvd;
  n ? a : 0;
  n ? 0 : v;
  n ? (void *)0 : a;
  n ? cvd : (void *)0;
  *cvd;
  *vvd;
  *vd;
  &*cvd;
  a == v;
  a == q;
  q == a;
  vd == a;
  a == cvd;
  a - q;
  q - a;
  a < q;
  *rows;
  rows[1];
  rows[1][0];
  **rows;
  &rows[1][0];
  s->arr + 1;
  *s->arr;
  *s;
  s[1];
  (*s).arr;
  *(n ? a : v);
  a = q;
  cvd = q;
  cvd = a;
  vd = q;
  cvd = vd;
}

// Arrays of qualified elements, by themselves and by a typedef name.
typedef int Pair[2];
const Pair cpair = {1, 2};
volatile Pair vpairs[2];
const int numbers[] = {1, 2};
void arrays(const Pair parameter, const Pair *pointer) {
  cpair;
  cpair[0];
  &cpair;
  &cpair[1];
  *cpair;
  cpair + 1;
  vpairs[1];
  vpairs[1][0];
  *vpairs;
  numbers[1] + 1;
  &numbers;
  parameter;
  parameter[1];
  *pointer;
  (*pointer)[1];
  i ? cpair : numbers;
  __typeof__(cpair[0]) x = 1;
  __typeof__(cpair) y = {1};
  y[0];
  x;
}
