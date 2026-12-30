// Declarations in blocks: storage, linkage, what a name hides, tags, typedef names and
// `_Static_assert`.

int x;
typedef int T;
struct S {
  int file;
} gs;
enum E { FILE_E = 1 };
extern int ext;
static int sta;
static int fsta(void);
int fext(void);
int many, other;

// Storage classes, and several declarators in a declaration.
void storage(void) {
  auto int a;
  register int b = 1;
  static int c;
  extern int ext;
  int g;
  const int h = 1;
  volatile int i;
  int *restrict j;
  auto int *k;
  static const int l = 2;
  int fproto(int);
  extern int fproto2(void);
  int m, *n, o[3], (*p)(int), q(int);
  typedef int L;
  L r;
  extern int sta;
  ;
  a = b;
  c = b;
}

// Each name is that of the innermost declaration: of objects, tags, enumerators, typedefs, labels.
void shadows(int x) {
  x;
  {
    int x = 1;
    x;
    {
      extern int x;
      x;
    }
    {
      long x = sizeof x;
      x;
    }
  }
  struct S {
    int block;
  } s;
  s.block;
  {
    struct S {
      int inner;
    } s;
    s.inner;
    struct S *p = &s;
    p->inner;
  }
  gs.file;
  enum E { BLOCK_E = 2 };
  BLOCK_E;
  FILE_E;
  {
    enum { BLOCK_E = 3 };
    BLOCK_E;
  }
  typedef long T;
  T t;
  {
    T T = 1;
    T;
  }
  {
    typedef char T;
    T u;
  }
  {
    int f = 1;
    f;
  }
  goto x;
x:;
}

// Tags: declared again, defined later, without a name, in each other.
void tags(void) {
  struct L {
    int a;
    struct L *next;
  } l;
  struct M;
  struct M *m;
  struct M {
    int b;
  };
  m->b;
  union U {
    int i;
  } u;
  enum { A, B = 5, C } e = B;
  struct {
    int z;
  } anon, *anonp = &anon;
  anonp->z;
  struct S;
  struct S *own;
  struct S {
    char c;
  };
  own->c;
  struct Nested {
    struct Inner {
      int q;
    } in;
    enum { NE } ne;
  } nst;
  struct Inner alone;
  alone.q;
  NE;
  struct FWD *fwd;
  union {
    struct {
      int a1, a2;
    };
    int a3[2];
  } au;
  au.a2;
  struct {
    union {
      int o1;
      struct {
        int o2;
      };
    };
  } deep, *dp = &deep;
  dp->o2;
  struct S *s2;
  struct L;
  struct {
    int bits : 3;
    int : 0;
    unsigned wide : 31;
  } bf;
  bf.bits = 1;
  bf.wide;
}

// Declarations of functions and objects that are elsewhere, and the same ones in several functions.
void linkage(void) {
  extern int many;
  extern int other;
  {
    extern int many;
    many;
  }
  int g1(void);
  extern int g1(void);
  g1();
  fsta();
  fext();
  static int only;
  only;
  sta;
}
static int fsta(void) {
  return 1;
}
void linkage2(void) {
  extern int many;
  many;
g:;
  extern int newone;
  newone;
  int g1(void);
  g1();
  {
    static int only;
    only;
  }
  {
    static int only;
    only;
  }
}

// `_Static_assert`, in a structure too.
void asserts(void) {
  _Static_assert(1, "a");
  _Static_assert(sizeof(int) == 4, "int is 4");
  struct {
    int a;
    _Static_assert(1, "in record");
    int b;
  } s;
}

// Typedef names of each type, and types made of them.
void typedefs(void) {
  typedef int I, *PI, AI[3], FI(int);
  I i;
  PI pi = &i;
  AI ai;
  FI *fi;
  typedef struct {
    int a;
  } R;
  R r;
  r.a;
  typedef struct Tag {
    int a;
  } Tag;
  Tag tag;
  struct Tag tag2;
  tag.a;
  const I ci = 1;
  const PI cpi = &i;
  const AI cai = {1};
  typedef I II;
  II ii;
  typedef R *PR;
  PR pr = &r;
  pr->a;
  __builtin_va_list ap;
  __int128_t i128;
  typedef const PI CPI;
  CPI cpi2 = 0;
  I ui[2][3];
}

// Declarations in `for`.
void fors(void) {
  for (struct F { int a; } f = {1}; f.a; f.a--)
    ;
  for (int i = 0;;) {
    int i = 1;
    i;
    break;
  }
}
