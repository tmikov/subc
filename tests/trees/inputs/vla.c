// Variably modified types: their bounds, `[*]`, `sizeof`, typedefs, parameters and casts.

int g(void);
extern int n;

// `[*]`, in a declaration alone.
void star(int n, int a[*], int b[*][*], int (*c)[*]);

// Parameters that are arrays, with bounds, qualifiers and `static`.
void parameters(
    int n,
    int a[n],
    int b[n][n + 1],
    int c[static n],
    int d[const],
    int e[static const 3],
    int (*f)[n],
    int h[restrict static 4],
    int k[n++],
    int m[g()],
    int o[]) {
  a[1];
  b[1][2];
  c;
  d;
  f[1][2];
  sizeof a;
  sizeof *f;
  sizeof b[0];
}

// A bound that is an object of the file scope, and one that is a call.
void outer_bound(int a[n], int (*b)[g()]) {
  sizeof b[0];
}

// Objects, and pointers to such arrays; subscripts and the arithmetic of these.
void locals(int n, long l, unsigned char c) {
  int a[n];
  int b[n + 1];
  int c1[n][3];
  int d[3][n];
  int e[n][n];
  int(*f)[n];
  int(*h)[n] = &a;
  int *k[n];
  int m[l];
  int o[c];
  int q[g()];
  int r[(int)1.5 * n];
  char s[sizeof a];
  int t[n++];
  f = &a;
  f++;
  a[1] = 2;
  b[n - 1];
  e[1][2];
  *a;
  &a;
  &e[1];
  f[1][2];
  *f;
  h - h;
  f == h;
  f + 1;
  e + 1;
  static int(*st)[n];
  extern int ext[];
  struct S {
    int x;
  } u[n];
  int a1[n], a2[n], *a3, a4[2];
  double m2[2][n][3];
  {
    int v[n];
    goto end;
  }
end:;
}

// Typedef names: the bounds are nodes there.
void typedefs(int n) {
  typedef int T[n];
  T a;
  T b, *c = &a;
  typedef T U[2];
  U d;
  n = 5;
  T e;
  sizeof(T);
  sizeof a;
  sizeof(U);
  typedef int(*F)[n];
  F f = &a;
  (F) f;
  typedef int (*FN)(int(*)[n]);
  FN fn;
}

// `sizeof`: the bounds of its operand are nodes too, if it is a type written there.
void sizeofs(int n) {
  sizeof(int[n]);
  sizeof(int[n++]);
  sizeof(int[2][n]);
  sizeof(int(*)[n]);
  sizeof(int[g()][3]);
  int a[n];
  sizeof a;
  sizeof(a);
  sizeof a[0];
  sizeof *&a;
  sizeof(*(int(*)[n])0);
  _Alignof(int[n]);
  __alignof__(a);
  sizeof(struct { int x; }[n]);
  sizeof(int (*)(int[n]));
  int b[2][n];
  sizeof b;
  sizeof b[g()];
  sizeof(__typeof__(a));
  sizeof(__typeof__(int[n++]));
}

// Pointers to such arrays in casts.
void casts(int n, void *p) {
  (int(*)[n]) p;
  (int(*)[n]) p + 1;
  (*(int(*)[n])p)[1];
  ((int(*)[n + 1]) p)[1][2];
  __builtin_va_list ap;
  __builtin_va_arg(ap, int(*)[n]);
  __builtin_types_compatible_p(int[2], int[2]);
  1 ? (int(*)[n])p : (int(*)[3])p;
}

// Bounds that are constants.
void statics(void) {
  const int k = 3;
  enum { E = 4 };
  int a[k];
  int b[E];
  static int c[E + 1];
  int d[k];
  int e[(int)3.5];
  int f[sizeof(int) * 2];
  int h[(1, 2)];
}

// Bounds that are no constant expression, and folded all the same.
void folded(void) {
  const int k = 3;
  static int a[k];
  extern int b[k];
  int c[k] = {1};
  struct {
    int x[(int)(2 * 1.5)];
  } s;
}

// Arrays in the blocks of loops.
void loops(int n) {
  for (int a[n]; n; n--)
    a[0] = 1;
  while (n--) {
    int b[n];
    b[0] = n;
  }
  switch (n) {
  case 1:;
    int z[3];
  }
  for (int i = 0; i < n; i++) {
    int(*q)[i + 1];
  }
}

// A parameter used for the bounds of another.
int returned(int n, int a[n][n]) {
  return a[n - 1][n - 1];
}
