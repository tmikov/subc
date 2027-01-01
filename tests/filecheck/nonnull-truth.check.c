// What the attributes `nonnull` and `returns_nonnull` say in the function itself and of the value
// of a call: it is not null, and so Clang warns about a comparison, or a use as a truth value; and
// a null pointer returned all the same.
//
// RUN: { %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

#define NONNULL __attribute__((nonnull))
#define NONNULL_AT(...) __attribute__((nonnull(__VA_ARGS__)))
#define RETURNS __attribute__((returns_nonnull))
#define IS_NULL(x) ((x) == 0)
#define ID(x) x
#define SAME(x) ID(x)
#define IS_NULL_TOO(x) ID((x) == 0)
#define P ID(p)
int n;
void sink(int, ...);
void take(int **);

// A parameter, by the attribute of the function or its own.
int truth(int *p, int i, int *q) NONNULL_AT(1) {
// CHECK: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:34: warning: GCC does not allow 'nonnull' attribute in this position on a function definition{{$}}
  if (p)
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:7: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-4]]:34: note: declared 'nonnull' here{{$}}
    sink(1);
  if (!p)
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:8: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-8]]:34: note: declared 'nonnull' here{{$}}
    sink(1);
  if ((p))
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:8: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-12]]:34: note: declared 'nonnull' here{{$}}
    sink(1);
  while (p == 0)
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:10: warning: comparison of nonnull parameter 'p' equal to a null pointer is 'false' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-16]]:34: note: declared 'nonnull' here{{$}}
    sink(1);
  sink(p != 0, p == (void *)0, 0 == p, (p) == 0, p && n, p || n, p ? 1 : 2, p ?: &n);
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:8: warning: comparison of nonnull parameter 'p' not equal to a null pointer is 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-20]]:34: note: declared 'nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:16: warning: comparison of nonnull parameter 'p' equal to a null pointer is 'false' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-22]]:34: note: declared 'nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-5]]:37: warning: comparison of nonnull parameter 'p' equal to a null pointer is 'false' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-24]]:34: note: declared 'nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-7]]:66: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-26]]:34: note: declared 'nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-9]]:58: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-28]]:34: note: declared 'nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-11]]:50: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-30]]:34: note: declared 'nonnull' here{{$}}
  sink(q == 0, q ? 1 : 2, !q);
  _Bool b = p;
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:13: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-34]]:34: note: declared 'nonnull' here{{$}}
  sink(&p == 0, p == q, p + 1 == 0, *p == 0, p < q, sizeof(!p));
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:9: warning: comparison of address of 'p' equal to a null pointer is always false{{$}}
  return !!p;
}
int own(int *p NONNULL, int *q) { return !p + !q; }
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:43: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-2]]:16: note: declared 'nonnull' here{{$}}
int every(int *p, int i, int a[], int f(void)) NONNULL { return !p + !a + !f + !i; }
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:48: warning: GCC does not allow 'nonnull' attribute in this position on a function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-2]]:76: warning: nonnull parameter 'f' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:48: note: declared 'nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-4]]:71: warning: nonnull parameter 'a' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-5]]:48: note: declared 'nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-6]]:66: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-7]]:48: note: declared 'nonnull' here{{$}}
int array(int a[4] NONNULL, int f(void) NONNULL) { return !a + (f == 0); }
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:65: warning: comparison of nonnull parameter 'f' equal to a null pointer is 'false' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-2]]:41: note: declared 'nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:60: warning: nonnull parameter 'a' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-4]]:20: note: declared 'nonnull' here{{$}}
int constant(int *const p NONNULL) { return p == 0; }
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:45: warning: comparison of nonnull parameter 'p' equal to a null pointer is 'false' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-2]]:27: note: declared 'nonnull' here{{$}}
int function(int (*f)(int *) NONNULL_AT(1)) { return !f; }
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:55: warning: nonnull parameter 'f' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-2]]:30: note: declared 'nonnull' here{{$}}

// Until the parameter is assigned to, or its address is taken.
int assigned(int *p NONNULL, int *q NONNULL, int *r NONNULL, int *s NONNULL, int *t NONNULL) {
  sink(!p);
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:9: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:21: note: declared 'nonnull' here{{$}}
  p = &n;
  sink(!p);
  ++q;
  q += 1;
  sink(!q);
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:9: warning: nonnull parameter 'q' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-10]]:37: note: declared 'nonnull' here{{$}}
  (r) = &n;
  sink(!r);
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:9: warning: nonnull parameter 'r' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-14]]:53: note: declared 'nonnull' here{{$}}
  take(&s);
  sink(!s);
  if (0)
    t = &n;
  sink(!t);
  return 0;
}
int notEvaluated(int *p NONNULL, int *q NONNULL) {
  sink(sizeof(p = 0));
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:14: warning: expression with side effects has no effect in an unevaluated context{{$}}
  sink(sizeof(&q));
  return !p + !q;
}
int later(int *p NONNULL) {
  while (n) {
    sink(!p);
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:11: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-4]]:18: note: declared 'nonnull' here{{$}}
    p = 0;
  }
  return 0;
}
int next(int *p NONNULL) { return !p; }
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:36: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-2]]:17: note: declared 'nonnull' here{{$}}

// In macros.
int macros(int *p NONNULL) {
  sink(IS_NULL(p), ID(p == 0), ID(!p), ID(p) == 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:23: warning: comparison of nonnull parameter 'p' equal to a null pointer is 'false' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:19: note: declared 'nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:43: warning: comparison of nonnull parameter 'p' equal to a null pointer is 'false' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-5]]:19: note: declared 'nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-5]]:36: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-7]]:19: note: declared 'nonnull' here{{$}}
  sink(ID(IS_NULL(p)), ID(ID(p == 0)), IS_NULL(ID(p)), ID(ID(IS_NULL(p))));
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:30: warning: comparison of nonnull parameter 'p' equal to a null pointer is 'false' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-10]]:19: note: declared 'nonnull' here{{$}}
  sink(IS_NULL_TOO(p), SAME(p == 0), SAME(IS_NULL(p)), ID(IS_NULL_TOO(p)));
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:29: warning: comparison of nonnull parameter 'p' equal to a null pointer is 'false' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-13]]:19: note: declared 'nonnull' here{{$}}
  sink(P == 0, SAME(P) == 0, ID(!P), ID(P) ? 1 : 2);
  return 0;
}

// Where the attribute is.
int redeclared(int *p) NONNULL;
int redeclared(int *p) { return !p; }
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:34: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:24: note: declared 'nonnull' here{{$}}
int redeclaredParam(int *p NONNULL);
int redeclaredParam(int *p) { return !p; }
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:39: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:28: note: declared 'nonnull' here{{$}}
int redeclaredBoth(int *p, int *q) NONNULL_AT(2);
int redeclaredBoth(int *p, int *q) NONNULL;
int redeclaredBoth(int *p, int *q) { return !p + !q; }
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:51: warning: nonnull parameter 'q' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-4]]:36: note: declared 'nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:46: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-5]]:36: note: declared 'nonnull' here{{$}}
int twice(int *p) NONNULL;
int twice(int *p NONNULL) { return !p; }
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:37: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-2]]:18: note: declared 'nonnull' here{{$}}
int listed(int *p) NONNULL;
int listed(p) int *p; { return !p; }
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-2]]:33: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-4]]:20: note: declared 'nonnull' here{{$}}
int unused(int *p) { return !p; }
int unused(int *p) NONNULL;
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:20: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:5: note: previous definition is here{{$}}

// The value of a call.
int *never(void) RETURNS;
int *maybe(void);
int calls(void) {
  if (never())
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:7: warning: nonnull function call 'never()' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-5]]:18: note: declared 'returns_nonnull' here{{$}}
    sink(1);
  if ((never)() == 0)
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:7: warning: comparison of nonnull function call '(never)()' equal to a null pointer is 'false' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-9]]:18: note: declared 'returns_nonnull' here{{$}}
    sink(1);
  sink(!never(), never() != 0, 0 == never(), never() && n, never() ? 1 : 2, !(never()));
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:18: warning: comparison of nonnull function call 'never()' not equal to a null pointer is 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-13]]:18: note: declared 'returns_nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:37: warning: comparison of nonnull function call 'never()' equal to a null pointer is 'false' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-15]]:18: note: declared 'returns_nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-5]]:60: warning: nonnull function call 'never()' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-17]]:18: note: declared 'returns_nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-7]]:79: warning: nonnull function call 'never()' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-19]]:18: note: declared 'returns_nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-9]]:46: warning: nonnull function call 'never()' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-21]]:18: note: declared 'returns_nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-11]]:9: warning: nonnull function call 'never()' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-23]]:18: note: declared 'returns_nonnull' here{{$}}
  sink((&never)() == 0, (*never)() == 0, (n ? never : never)() == 0, (n, never()) == 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:8: warning: comparison of nonnull function call '(&never)()' equal to a null pointer is 'false' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-26]]:18: note: declared 'returns_nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:25: warning: comparison of nonnull function call '(*never)()' equal to a null pointer is 'false' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-28]]:18: note: declared 'returns_nonnull' here{{$}}
  sink(*never() == 0, never() == maybe(), !maybe(), ((void *)never()) == 0, never() + 1 == 0);
  _Bool b = never();
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:13: warning: nonnull function call 'never()' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-32]]:18: note: declared 'returns_nonnull' here{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-9]]:71: warning: left operand of comma operator has no effect{{$}}
  return 0;
}
int *never(void) RETURNS;
int callsAgain(void) { return !never(); }
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:32: warning: nonnull function call 'never()' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:18: note: declared 'returns_nonnull' here{{$}}

// A parameter assigned to before the body, in the bound of another one.
NONNULL void inBound(int *p, int a[(p = &n, 1)]) {
  if (p)
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:7: warning: nonnull parameter 'p' will evaluate to 'true' on first encounter{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:1: note: declared 'nonnull' here{{$}}
    return;
  p = 0;
  if (p)
    return;
}

// A null pointer returned.
int *returned(void) RETURNS {
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:21: warning: GCC does not allow 'returns_nonnull' attribute in this position on a function definition{{$}}
  if (n)
    return 0;
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:5: warning: null returned from function that requires a non-null return value{{$}}
  if (0)
    return (int *)0;
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:5: warning: null returned from function that requires a non-null return value{{$}}
  if (n == 2)
    return n ? 0 : (void *)0;
  if (n == 3)
    return (n, &*(int *)0);
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:5: warning: null returned from function that requires a non-null return value{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-2]]:13: warning: left operand of comma operator has no effect{{$}}
  if (n == 4)
    return n ? &n : 0;
  return &n;
}
int *never(void) { return 0; }
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:20: warning: null returned from function that requires a non-null return value{{$}}
int *afterwards(void) { return 0; }
int *afterwards(void) RETURNS;
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-1]]:23: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull-truth.check.c:[[@LINE-3]]:6: note: previous definition is here{{$}}
// CHECK-NEXT: END
