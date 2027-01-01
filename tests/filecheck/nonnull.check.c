// Null pointers that a call passes where the attribute `nonnull` of the function or of its
// parameter forbids them, a null pointer returned from a function with `returns_nonnull`, and the
// warnings about comparing what is never null because of these: Clang's.
//
// RUN: { %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

#define NULL ((void *)0)
#define NONNULL __attribute__((nonnull))
#define NONNULL_AT(...) __attribute__((nonnull(__VA_ARGS__)))
#define ZERO 0
#define ID(x) x
#define CALL_WITH(x) all(x, 0)
int *G, n;
void sink(int, ...);
int all(int *p, int i) NONNULL;
int some(int *p, int i, int *q) NONNULL_AT(1, 3);
int param(int *p NONNULL, int i, int *q);
int variadic(int *p, ...) NONNULL;
int third(int *p, ...) NONNULL_AT(3);
typedef union { int *p; long l; } Transparent __attribute__((transparent_union));
int transparent(Transparent t) NONNULL;

// What is null: anything with a value that is false. All pointers are checked: at the `)`.
void allForms(int v) {
  all(0, 0);
  all(NULL, 0);
  all((int *)0, 0);
  all(ZERO, 0);
  all((int *)0 + 0, 0);
  all(1 - 1, 0);
// CHECK: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:9: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'{{$}}
  all('\0', 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:7: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-9]]:11: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-9]]:14: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-9]]:18: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-9]]:14: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-9]]:22: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-9]]:15: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-8]]:14: warning: null passed to a callee that requires a non-null argument{{$}}
  all((0), 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:13: warning: null passed to a callee that requires a non-null argument{{$}}
  all(1 ? 0 : G, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:19: warning: null passed to a callee that requires a non-null argument{{$}}
  all(&*(int *)0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:20: warning: null passed to a callee that requires a non-null argument{{$}}
  all(&((int *)0)[0], 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:24: warning: null passed to a callee that requires a non-null argument{{$}}
  all(&n - &n + (int *)0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:28: warning: null passed to a callee that requires a non-null argument{{$}}
  all(G, 0);
  all((void *)1, 0);
  all(n ? 0 : G, 0);
  all((int *)(long)v, 0);
  all((void *)"", 0);
}

// Only the arguments named: at each one.
void someForms(void) {
  some(0, 0, 0);
  some((0), 0, (NULL));
  some(0, 0, G);
  some(G, 0, 0);
  some(1 ? 0 : G, 0, (n, (int *)0));
  some(1 - 1, 0, (int *)0 + 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:10: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'{{$}}
  some(&((int *)0)[0], 0, 1 ? (int *)0 : G);
  some((int *)ZERO, 0, +0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:24: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-10]]:8: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-11]]:14: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-11]]:8: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-12]]:16: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-12]]:8: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-12]]:14: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-12]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-13]]:8: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-14]]:22: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-14]]:8: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-15]]:27: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-14]]:8: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-15]]:27: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-15]]:8: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-16]]:24: warning: null passed to a callee that requires a non-null argument{{$}}
  param(0, 0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:9: warning: null passed to a callee that requires a non-null argument{{$}}
  param(G, 0, 0);
}

// The arguments after the parameters.
void variadicForms(void) {
  variadic(G, 0, NULL, 0L, G);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:29: warning: null passed to a callee that requires a non-null argument{{$}}
  third(G);
  third(G, 0);
  third(G, 0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:15: warning: null passed to a callee that requires a non-null argument{{$}}
  third(G, 0, NULL);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:15: warning: null passed to a callee that requires a non-null argument{{$}}
  third(G, 0, (0));
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:15: warning: null passed to a callee that requires a non-null argument{{$}}
}

// A transparent union has the value of its member.
void transparentForms(void) {
  transparent(0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:16: warning: null passed to a callee that requires a non-null argument{{$}}
  transparent(NULL);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:19: warning: null passed to a callee that requires a non-null argument{{$}}
  transparent(0L);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:17: warning: null passed to a callee that requires a non-null argument{{$}}
  transparent(1L);
}

// The function a call names.
void callees(void) {
  (all)(0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:13: warning: null passed to a callee that requires a non-null argument{{$}}
  (&all)(0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:14: warning: null passed to a callee that requires a non-null argument{{$}}
  (*all)(0, 0);
  (1 ? all : all)(0, 0);
  (n, all)(0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:4: warning: left operand of comma operator has no effect{{$}}
  (*&all)(0, 0);
  (&(all))(0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:16: warning: null passed to a callee that requires a non-null argument{{$}}
  _Generic(1, int: all)(0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:29: warning: null passed to a callee that requires a non-null argument{{$}}
  __extension__ all(0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:25: warning: null passed to a callee that requires a non-null argument{{$}}
  (__extension__ all)(0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:27: warning: null passed to a callee that requires a non-null argument{{$}}
  __builtin_choose_expr(1, all, some)(0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:43: warning: null passed to a callee that requires a non-null argument{{$}}
  ((int (*)(int *, int))all)(0, 0);
  (param)(0, 0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:11: warning: null passed to a callee that requires a non-null argument{{$}}
  (*param)(0, 0, 0);
}

// Parameters that are pointers to functions.
void pointers(void (*p)(int *, int) NONNULL_AT(1), void (*q)(int *) NONNULL, int (*r)(int *)) {
  p(0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:5: warning: null passed to a callee that requires a non-null argument{{$}}
  (*p)(0, 0);
  q(0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:6: warning: null passed to a callee that requires a non-null argument{{$}}
  r(0);
}

// In macros.
void macros(void) {
  CALL_WITH(0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
  CALL_WITH(ZERO);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:3: warning: null passed to a callee that requires a non-null argument{{$}}
  ID(all)(0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:15: warning: null passed to a callee that requires a non-null argument{{$}}
  ID(all(0, 0));
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:14: warning: null passed to a callee that requires a non-null argument{{$}}
  ID(some(ID(0), 0, ZERO));
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:14: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-2]]:21: warning: null passed to a callee that requires a non-null argument{{$}}
}

// Only where control comes.
void reached(int v) {
  if (0)
    all(0, 0);
  while (v) {
    some(0, 0, 0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:10: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-2]]:16: warning: null passed to a callee that requires a non-null argument{{$}}
    return;
    all(0, 0);
    param(0, 0, 0);
  }
  0 && all(0, 0);
  sink(sizeof(all(0, 0)));
  __typeof__(all(0, 0)) x;
  sink(1 || some(0, 0, 0));
  sink(v ? all(0, 1) : some(0, 0, G));
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:20: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-2]]:29: warning: null passed to a callee that requires a non-null argument{{$}}
}

// In what is built twice or many times.
void again(int v) {
  sink(sizeof(int[all(0, 0) + v]));
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:27: warning: null passed to a callee that requires a non-null argument{{$}}
  sink(sizeof(int[(transparent(0), v)]));
  sink(sizeof(*(int(*)[some(0, 0, 0) + v])0));
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:29: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-2]]:35: warning: null passed to a callee that requires a non-null argument{{$}}
  int x[] = {[0 ... 3] = all(0, 0)};
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:34: warning: null passed to a callee that requires a non-null argument{{$}}
  int y[] = {[0 ... 3] = some(0, 0, 0)};
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:31: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-2]]:37: warning: null passed to a callee that requires a non-null argument{{$}}
  sink(all(0, all(0, all(0, 0))));
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:30: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-2]]:31: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-3]]:32: warning: null passed to a callee that requires a non-null argument{{$}}
  sink(_Generic(1, int: all(0, 0)));
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:33: warning: null passed to a callee that requires a non-null argument{{$}}
  sink(_Generic(1, int: 1, default: all(0, 0)));
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:45: warning: null passed to a callee that requires a non-null argument{{$}}
  sink(_Generic(all(0, 0), int: 1));
  sink(__builtin_choose_expr(1, 1, all(0, 0)));
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:44: warning: null passed to a callee that requires a non-null argument{{$}}
  sink(__builtin_expect(all(0, 0), 1));
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:33: warning: null passed to a callee that requires a non-null argument{{$}}
}

// Not in a constant expression, but where the bound of a parameter runs.
_Static_assert(sizeof(all(0, 0)), "");
int bound(int v[all(0, 0)]);
int boundDefined(int v[all(0, 0)]) { return 0; }
int object[] = {[0 ... 3] = sizeof(some(0, 0, 0))};

// The declarations of a function.
int before(int *p);
void beforeAttribute(void) { before(0); }
int before(int *p) NONNULL;
void afterAttribute(void) { before(0); }
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:37: warning: null passed to a callee that requires a non-null argument{{$}}
int before(int *p);
void afterAnother(void) { before(0); }
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:35: warning: null passed to a callee that requires a non-null argument{{$}}
int both(int *p, int *q) NONNULL_AT(1);
int both(int *p, int *q) NONNULL_AT(2);
void bothCalled(void) { both(0, 0); }
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:30: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-2]]:33: warning: null passed to a callee that requires a non-null argument{{$}}
int both(int *p, int *q) NONNULL;
void bothCalledAgain(void) { both(0, 0); }
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:39: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-2]]:39: warning: null passed to a callee that requires a non-null argument{{$}}
int listed(int *p, int *q) NONNULL;
int listed(p, q) int *p, *q; { return 0; }
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
void listedCalled(void) { listed(0, 0); }
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:38: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-2]]:38: warning: null passed to a callee that requires a non-null argument{{$}}
int unprototyped(int *p NONNULL);
int unprototyped();
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:5: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-3]]:5: note: conflicting prototype is here{{$}}
void unprototypedCalled(void) { unprototyped(0); }
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:46: warning: null passed to a callee that requires a non-null argument{{$}}
int parameters(int *p NONNULL, int *q);
int parameters(int *p, int *q NONNULL);
void parametersCalled(void) { parameters(0, 0); }
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:42: warning: null passed to a callee that requires a non-null argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-2]]:45: warning: null passed to a callee that requires a non-null argument{{$}}
void inBlock(void) {
  int block(int *) NONNULL;
  block(0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:10: warning: null passed to a callee that requires a non-null argument{{$}}
  {
    int block(int *);
    block(0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:12: warning: null passed to a callee that requires a non-null argument{{$}}
  }
}
int block(int *);
void afterBlock(void) { block(0); }
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:32: warning: null passed to a callee that requires a non-null argument{{$}}
typedef int Function(int *p NONNULL);
Function byTypedef, *pointer, attributed NONNULL;
void byTypedefCalled(void) {
  byTypedef(0);
  pointer(0);
  attributed(0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:15: warning: null passed to a callee that requires a non-null argument{{$}}
}
int chosen(int *p) __attribute__((overloadable, nonnull));
int chosen(int *p, int) __attribute__((overloadable));
void chosenCalled(void) {
  chosen(0);
// CHECK-NEXT: {{^}}{{.*}}nonnull.check.c:[[@LINE-1]]:11: warning: null passed to a callee that requires a non-null argument{{$}}
  chosen(0, 0);
}
// CHECK-NEXT: END
