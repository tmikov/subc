// Parts of tests/trees/inputs: calls.c, complex.c, type-operators.c, atomics.c, anonymous-records.c
// and vla.c. What Apple's clang 21 wrote for these on a Mac, for arm64 with `-std=c11`, is in
// apple.clang-apple-21.json: the same declarations and statements cut from its outputs for the
// whole files, with new ids and this file as the place. With that option it folds no bound.
struct S {
  int a;
  int arr[2];
} sret(void);
int *ip(void);
float fl;
char c;
struct S st;
int n_ary;
int printf(const char *, ...);
void classes(void) {
  __builtin_classify_type(fl);
  __builtin_classify_type(ip);
  sret().arr[1] + sret().a;
  (n_ary ? sret() : st).a;
  __builtin_strlen("abc");
  __builtin_printf("%d", c);
  printf("%s", "a");
}

_Complex double cd;
int i;
void operators(void) {
  cd *i;
  cd -= i;
}

typedef int T;
void gnu_types(void) {
  __builtin_types_compatible_p(int, T);
}

void selected_builtins(char *flag) {
  (__extension__ __atomic_test_and_set)(flag, 5);
  (_Generic(0, int: __atomic_clear))(flag, 5);
}

typedef struct {
  int t;
} TD;
TD td;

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
