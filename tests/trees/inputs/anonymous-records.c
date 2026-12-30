// Anonymous structures and unions, those without a tag, and how their types are written.

struct A {
  int first;
  struct {
    int a;
    struct {
      int b;
    };
  };
  union {
    int c;
    float d;
  };
} a, *ap;
struct {
  int u;
} unt, *untp;
typedef struct {
  int t;
} TD;
TD td;
typedef struct {
  struct {
    int q;
  } in;
} TDN;
TDN tdn;
union {
  int m;
  struct {
    char lo, hi;
  };
} un;
struct {
  struct {
    int r;
  } arr[2];
  enum { X1 = 4 } en;
} nest;
typedef enum { TE1 } TE;
TE te;
enum { UE } ue;
struct WithTag {
  struct Named {
    int z;
  } n;
  struct {
    int y;
  } un;
} wt;
typedef struct {
  int k;
} *PTD;
PTD ptd;
typedef TD TD2;
TD2 td2;

// Members of anonymous members: each step is a node.
void uses(void) {
  a.first;
  a.a;
  a.b;
  a.c;
  ap->d;
  ap->b;
  (*ap).b;
  &a.b;
  a.b = 1;
  unt.u;
  untp->u;
  td.t;
  tdn.in.q;
  un.hi;
  un.m;
  nest.arr[1].r;
  nest.en;
  nest.en = X1;
  te = TE1;
  ue = UE;
  wt.n.z;
  wt.un.y;
  ptd->k;
  td2.t;
  const struct A ca = {0};
  ca.b;
  ca.d;
  volatile struct A *va = &a;
  va->b;
  unt = *untp;
  td = td2;
  &unt;
  &td;
  &nest.arr[0];
  &tdn.in;
}

// The same in a block; two structures without a tag are two types.
void locals(void) {
  struct {
    int l;
    struct {
      int m;
    };
  } x = {1, {2}}, *y = &x;
  x.m;
  y->m;
  typedef struct {
    int n;
  } LT;
  LT z = {1};
  z.n;
  struct {
    int l;
  } other;
  other.l;
  __typeof__(x) w = x;
  w.m;
  sizeof(struct { int l; });
  (struct { int l; } *)0;
}
