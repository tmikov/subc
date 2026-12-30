// Null pointer constants of each form, on each side of each operator and in each place that
// converts, and integers that are none.

enum { ZERO };
struct S {
  int *m;
  int (*f)(int);
} s;
int *p;
const char *q;
void *v;
int (*f)(int);
int (*rows)[2];
_Bool b;
int n;
long l;
void take(int *, void *, int (*)(int));
void variadic(const char *, ...);
typedef union {
  int *const m;
  const char *volatile v;
} Qualified __attribute__((transparent_union));
void take_union(Qualified);

// Compared, on either side.
void compared(void) {
  p == 0;
  0 == p;
  p != (void *)0;
  (void *)0 != p;
  (void *)0 == p;
  p == 0L;
  0u == p;
  p == '\0';
  p == ZERO;
  ZERO != p;
  p == (0);
  p == (1 - 1);
  p == ((void *)0);
  p == (void *)ZERO;
  p == (char *)0;
  p == (int *)0;
  (int *)0 == p;
  v == 0;
  0 == v;
  v == (void *)0;
  (void *)0 == v;
  f == 0;
  0 == f;
  f == (void *)0;
  (void *)0 == f;
  (void *)0 != rows;
  (void *)0 == (void *)0;
  (void *)0 == 0;
  0 == (void *)0;
  (int *)0 == 0;
  s.m == 0;
  (void *)0 == s.f;
  "a" == 0;
  p &&0;
  p > 0;
  0 < p;
}

// Compared with an integer that is no null pointer constant.
void with_integers(void) {
  p == 5;
  5 == p;
  p != n;
  n == p;
  l == p;
  p == b;
  p < 5;
  f == 5;
  v == n;
}

// The operands of `?:`.
void selected(void) {
  n ? p : 0;
  n ? 0 : p;
  n ? p : (void *)0;
  n ? (void *)0 : p;
  n ? f : 0;
  n ? 0 : f;
  n ? f : (void *)0;
  n ? (void *)0 : f;
  n ? v : 0;
  n ? (void *)0 : v;
  n ? q : (void *)0;
  n ? ZERO : p;
  n ? 0L : p;
  n ? (void *)0 : (void *)0;
  n ? (void *)0 : 0;
  n ? 0 : (void *)0;
  n ? "a" : 0;
  n ? 0 : rows;
  n ? (int *)0 : p;
  n ? (void *)p : p;
  n ? p : 5;
  n ? n : p;
  n ? f : 5;
  p ?: 0;
  p ?: (void *)0;
  // No pointer: one side alone is of type void.
  n ? 1 : (void)0;
  n ? (void)0 : p;
  n ? (void)0 : (void)0;
}

// Stored, passed and returned.
int *returned(void) {
  return 0;
}
int *returned_void(void) {
  return (void *)0;
}
int (*returned_function(void))(int) {
  return (void *)0;
}
int *file_scope = 0, *file_scope_void = (void *)0, *file_scope_long = 0L;
int (*function_scope[])(int) = {0, (void *)0, ZERO};
struct S initialized = {0, (void *)0}, second = {.f = 0};
void stored(void) {
  p = 0;
  p = (void *)0;
  p = 0L;
  p = ZERO;
  p = '\0';
  p = (0, (void *)0);
  v = 0;
  f = 0;
  f = (void *)0;
  s.m = 0;
  s.f = (void *)0;
  b = (void *)0;
  int *a = 0, *c = (void *)0;
  int (*g)(int) = (void *)0;
  const void *w = 0;
  take(0, 0, 0);
  take((void *)0, (void *)0, (void *)0);
  take(0L, ZERO, '\0');
  take_union(0);
  take_union((void *)0);
  take_union(p);
  take_union("a");
  variadic(0, 0, (void *)0, 0L);
  variadic((void *)0);
  (int *)0;
  (int *)(void *)0;
  (int *)ZERO;
  (void *)0L;
  (int (*)(int))0;
  (int (*)(int))(void *)0;
  (long)(void *)0;
  (_Bool)(void *)0;
  !(void *)0;
  __builtin_assume_aligned(p, 16, n);
  __builtin_assume_aligned(p, 16, l);
  __builtin_assume_aligned((void *)0, 16);
}
