// Calls: callees, promotions, library functions, transparent unions and variable arguments.

int f(int);
int none(void);
int vari(const char *, ...);
void vd(void);
struct S {
  int a;
  int arr[2];
} sret(void);
int (*fp)(int);
int (**fpp)(int);
int (*table[2])(int);
struct V {
  int (*call)(int);
} v, *vp;
int (*getf(void))(int);
int *ip(void);
float fl;
char c;
short s;
struct S st;
int n_ary;
union U {
  int i;
  char c;
};

// Callees that are functions, pointers to them, members, results of calls, conditional expressions.
void calls(int n) {
  f(1);
  (f)(1);
  (&f)(1);
  (*f)(1);
  (**f)(1);
  fp(1);
  (*fp)(1);
  (**fpp)(1);
  (*fpp)(1);
  table[0](1);
  v.call(1);
  vp->call(1);
  (*vp->call)(1);
  getf()(1);
  (n ? f : fp)(1);
  ((int (*)(int))0)(1);
  (n, f)(1);
  f(f(1));
  vari("a");
  vari("a", c, s, fl, 1.0L, 'c', n, st, (union U){1}, "s", vd, 1.0, 1u, 1L, 0, (void *)0, (float)1);
  none();
  vd();
  sret();
  sret().a;
  sret().arr[1];
  sret().arr;
  *ip();
  ip()[1];
  *ip() = 1;
  f((1, 2));
  (void)f(1);
  f(c);
  f(fl);
  f(1L);
  f(n = 2);
}

// An argument for a transparent union initializes one of its members.
typedef union {
  int *ip;
  const char *cp;
  long l;
} TU __attribute__((transparent_union));
void tu(TU);
void transparent(int *i, char *cp) {
  tu(i);
  tu(cp);
  tu(0);
  TU t;
  tu(t);
  tu("s");
}

// Functions of the library: Clang knows them as builtins.
void *malloc(__SIZE_TYPE__);
void free(void *);
void *memcpy(void *, const void *, __SIZE_TYPE__);
int printf(const char *, ...);
double sqrt(double);
__SIZE_TYPE__ strlen(const char *);
void abort(void);
int abs(int);
double fabs(double);
void exit(int);
int setjmp(int *);
void library(char *p) {
  p = malloc(10);
  free(p);
  memcpy(p, "abc", 4);
  printf("%d", c);
  sqrt(2);
  strlen(p);
  abs(c);
  fabs(1);
  void *(*m)(__SIZE_TYPE__) = malloc;
  m(1);
  &memcpy;
  (memcpy)(p, p, 1);
  abort();
  exit(1);
}

// The `__builtin_va_` functions; what a `va_list` is, the target tells.
void varargs(int n, ...) {
  __builtin_va_list ap, ap2;
  __builtin_va_start(ap, n);
  __builtin_va_arg(ap, int);
  __builtin_va_arg(ap, struct S);
  __builtin_va_arg(ap, double) + 1;
  __builtin_va_arg(ap, int *)[1];
  __builtin_va_arg(ap, struct S).a;
  __builtin_va_copy(ap2, ap);
  __builtin_va_end(ap);
  __builtin_va_end(ap2);
  __builtin_va_list *pp = &ap;
  __builtin_va_arg(*pp, long);
}
void selected_varargs(int n, ...) {
  __builtin_va_list ap, ap2;
  (__extension__ __builtin_va_start)(ap, n);
  (_Generic(0, int: __builtin_va_copy))(ap2, ap);
  (__builtin_choose_expr(1, __builtin_va_end, 0))(ap);
  (__extension__(__builtin_va_end))(ap2);
}
void passes(__builtin_va_list ap);
void takes_ap(__builtin_va_list ap) {
  __builtin_va_arg(ap, int);
  passes(ap);
  __builtin_va_list copy;
  __builtin_va_copy(copy, ap);
}

// Parameters that are arrays and functions are pointers.
void array_parameters(int a[3], int b[], int c[2][3], int fnp(int), const int d[2], char *argv[]) {
  a[0];
  b;
  c[1][2];
  fnp(1);
  *a = 1;
  a = b;
  a++;
  d[0];
  argv[1][2];
  &a;
  sizeof a;
}

// A function that calls itself.
int recursive(int n) {
  return n ? recursive(n - 1) : 0;
}

// The arguments of a builtin that asks for the class of one, and the member of a result.
void classes(void) {
  __builtin_classify_type(fl);
  __builtin_classify_type(ip);
  sret().arr[1] + sret().a;
  (n_ary ? sret() : st).a;
  __builtin_strlen("abc");
  __builtin_printf("%d", c);
  printf("%s", "a");
}
