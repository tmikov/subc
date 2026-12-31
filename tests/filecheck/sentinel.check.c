// The null pointer that must be at the end of the arguments of a function with the attribute
// `sentinel`: Clang's warnings, given at once.
//
// RUN: { %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

#define NULL ((void *)0)
#define SENTINEL __attribute__((sentinel))
#define SENTINEL_AT(...) __attribute__((sentinel(__VA_ARGS__)))
#define ZERO 0
#define ID(x) x
#define CALL_WITH(x) last(1, x)
#define NAME two
#define two 2
int *G, n, array[2];
void sink(int, ...);
int last(int, ...) SENTINEL;
int before(int, ...) SENTINEL_AT(1);
int among(const char *, ...) SENTINEL_AT(0, 1);
int among1(const char *, const char *, ...) SENTINEL_AT(1, 1);

// What is one: a constant that is a null pointer.
void forms(void) {
  last(1);
// CHECK: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:7: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-9]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, 0);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:12: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-12]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, NULL);
  last(1, 2);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:12: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-16]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, G);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:12: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-19]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, (int *)0);
  last(1, (int *)0L);
  last(1, (int *)(void *)0);
  last(1, (void *)(int *)0);
  last(1, (long)NULL);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:21: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-26]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, 0L);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:13: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-29]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, (0));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:14: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-32]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, 1 ? NULL : NULL);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:26: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-35]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, 1, 2, 3, 4);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:21: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-38]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, NULL, 3);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:18: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-41]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, 2, NULL);
  last(1, (int *)n);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:11: warning: cast to 'int *' from smaller integer type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-2]]:19: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-46]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, (int *)(n * 0));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:11: warning: cast to 'int *' from smaller integer type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-2]]:25: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-50]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, sizeof(int));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:22: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-53]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, "abc"
          "def");
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:16: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-57]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, G[1]);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:15: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-60]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, last);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:15: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-63]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, array);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:16: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-66]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, 1.0);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:14: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-69]]:5: note: function has been explicitly marked sentinel here{{$}}
  last (1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:8: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-72]]:5: note: function has been explicitly marked sentinel here{{$}}
}

// Where it is.
void places(void) {
  before(1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:9: warning: not enough variable arguments in 'before' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-78]]:5: note: function has been explicitly marked sentinel here{{$}}
  before(1, NULL);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:9: warning: not enough variable arguments in 'before' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-81]]:5: note: function has been explicitly marked sentinel here{{$}}
  before(1, NULL, 0);
  before(1, 0, NULL);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:14: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-85]]:5: note: function has been explicitly marked sentinel here{{$}}
  before(1, NULL, NULL);
  before(1, 1, 2, NULL, 3);
  before(1, 1, 2, NULL, 3, 4);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:26: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-90]]:5: note: function has been explicitly marked sentinel here{{$}}
  among(0);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:10: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-92]]:5: note: function has been explicitly marked sentinel here{{$}}
  among(NULL);
  among((char *)0);
  among("x");
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:12: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-97]]:5: note: function has been explicitly marked sentinel here{{$}}
  among("x", 0);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:15: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-100]]:5: note: function has been explicitly marked sentinel here{{$}}
  among("x", NULL);
  among1("x", "y");
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:9: warning: not enough variable arguments in 'among1' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-103]]:5: note: function has been explicitly marked sentinel here{{$}}
  among1("x", NULL);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:9: warning: not enough variable arguments in 'among1' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-106]]:5: note: function has been explicitly marked sentinel here{{$}}
  among1(NULL, "x");
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:9: warning: not enough variable arguments in 'among1' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-109]]:5: note: function has been explicitly marked sentinel here{{$}}
  among1("x", "y", 0);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:18: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-112]]:5: note: function has been explicitly marked sentinel here{{$}}
  among1("x", NULL, 0);
}

// The declaration the call names.
void callees(void (*p)(int, ...) SENTINEL) {
  (last)(1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:9: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-123]]:5: note: function has been explicitly marked sentinel here{{$}}
  (&last)(1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:10: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-126]]:5: note: function has been explicitly marked sentinel here{{$}}
  (*last)(1);
  (1 ? last : last)(1);
  (n, last)(1);
  _Generic(1, int: last)(1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:25: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-132]]:5: note: function has been explicitly marked sentinel here{{$}}
  __extension__ last(1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:21: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-135]]:5: note: function has been explicitly marked sentinel here{{$}}
  (__extension__ last)(1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:23: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-138]]:5: note: function has been explicitly marked sentinel here{{$}}
  p(1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:4: warning: not enough variable arguments in 'p' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-21]]:21: note: function has been explicitly marked sentinel here{{$}}
  p(1, 2);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:9: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-24]]:21: note: function has been explicitly marked sentinel here{{$}}
  (*p)(1);
  void (*object)(int, ...) SENTINEL = p;
  object(1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:9: warning: not enough variable arguments in 'object' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-3]]:10: note: function has been explicitly marked sentinel here{{$}}
  (object)(1, 2);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:16: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-6]]:10: note: function has been explicitly marked sentinel here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-24]]:4: warning: left operand of comma operator has no effect{{$}}
}
void blocks(void) {
  extern void (*shared)(int, ...) SENTINEL;
  shared(1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:9: warning: not enough variable arguments in 'shared' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-3]]:17: note: function has been explicitly marked sentinel here{{$}}
  {
    extern void (*shared)(int, ...);
    shared(1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:11: warning: not enough variable arguments in 'shared' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-3]]:19: note: function has been explicitly marked sentinel here{{$}}
    int last(int, ...);
    last(1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:9: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-3]]:9: note: function has been explicitly marked sentinel here{{$}}
  }
}

// In macros.
void macros(void) {
  CALL_WITH(2);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:3: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-176]]:5: note: function has been explicitly marked sentinel here{{$}}
  CALL_WITH(NULL);
  CALL_WITH(ZERO);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:3: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-180]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, ZERO);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:15: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-183]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, ID(2));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:16: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-186]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, NAME);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:15: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-189]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, ID(NAME));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:19: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-192]]:5: note: function has been explicitly marked sentinel here{{$}}
  ID(last)(1, 2);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:16: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-195]]:5: note: function has been explicitly marked sentinel here{{$}}
  ID(last(1, 2));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:10: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-198]]:5: note: function has been explicitly marked sentinel here{{$}}
  ID(last(1));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:10: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-201]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, ID(2 + 3));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:20: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-204]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, 2 + ZERO);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:19: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-207]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, ID((2)));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:18: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-210]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, 2 + ID(3));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:20: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-213]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(1, ID(3) + 2);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:20: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-216]]:5: note: function has been explicitly marked sentinel here{{$}}
  CALL_WITH(ID(2));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:3: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-219]]:5: note: function has been explicitly marked sentinel here{{$}}
  ID(last) (1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:12: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-222]]:5: note: function has been explicitly marked sentinel here{{$}}
}

// Reached or not, evaluated or not; twice where the operand is built twice.
void again(int v) {
  if (0)
    last(1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:9: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-230]]:5: note: function has been explicitly marked sentinel here{{$}}
  sink(sizeof(last(1)));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:19: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-233]]:5: note: function has been explicitly marked sentinel here{{$}}
  __typeof__(last(1)) x;
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:18: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-236]]:5: note: function has been explicitly marked sentinel here{{$}}
  sink(sizeof(int[last(1)]));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:23: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-239]]:5: note: function has been explicitly marked sentinel here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-3]]:19: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-241]]:5: note: function has been explicitly marked sentinel here{{$}}
  sink(sizeof(int[last(1) + v]));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:23: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-244]]:5: note: function has been explicitly marked sentinel here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-3]]:19: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-246]]:5: note: function has been explicitly marked sentinel here{{$}}
  sink(sizeof(int[(last(1, 2), v)]));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:29: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-249]]:5: note: function has been explicitly marked sentinel here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-3]]:29: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-251]]:5: note: function has been explicitly marked sentinel here{{$}}
  sink(sizeof(*(int(*)[last(1) + v])0));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:28: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-254]]:5: note: function has been explicitly marked sentinel here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-3]]:24: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-256]]:5: note: function has been explicitly marked sentinel here{{$}}
  sink(sizeof(int[sizeof(int[last(1) + v])]));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:34: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-259]]:5: note: function has been explicitly marked sentinel here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-3]]:30: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-261]]:5: note: function has been explicitly marked sentinel here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-5]]:30: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-263]]:5: note: function has been explicitly marked sentinel here{{$}}
  sink(sizeof(int[v][last(1)]));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:26: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-266]]:5: note: function has been explicitly marked sentinel here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-3]]:22: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-268]]:5: note: function has been explicitly marked sentinel here{{$}}
  __typeof__(int[last(1) + v]) y;
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:22: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-271]]:5: note: function has been explicitly marked sentinel here{{$}}
  int z[] = {[0 ... 3] = last(1)};
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:30: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-274]]:5: note: function has been explicitly marked sentinel here{{$}}
  sink(_Generic(1, int: 1, default: last(1)));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:41: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-277]]:5: note: function has been explicitly marked sentinel here{{$}}
  sink(__builtin_choose_expr(1, 1, last(1)));
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:40: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-280]]:5: note: function has been explicitly marked sentinel here{{$}}
  last(last(1), 2);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:12: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-283]]:5: note: function has been explicitly marked sentinel here{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-3]]:18: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-285]]:5: note: function has been explicitly marked sentinel here{{$}}
}
int bound(int v[last(1)]);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:21: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-289]]:5: note: function has been explicitly marked sentinel here{{$}}
int boundDefined(int v[last(1)]) { return 0; }
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:28: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-292]]:5: note: function has been explicitly marked sentinel here{{$}}
_Static_assert(sizeof(last(1)), "");
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:27: warning: not enough variable arguments in 'last' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-295]]:5: note: function has been explicitly marked sentinel here{{$}}

// The declarations of a function.
int redeclared(int, ...) SENTINEL;
int redeclared(int, ...);
void redeclaredCalled(void) {
  redeclared(1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:13: warning: not enough variable arguments in 'redeclared' declaration to fit a sentinel{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-4]]:5: note: function has been explicitly marked sentinel here{{$}}
  redeclared(1, 2);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:18: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-7]]:5: note: function has been explicitly marked sentinel here{{$}}
}
int other(int, ...) SENTINEL;
int other(int, ...) SENTINEL_AT(1);
void otherCalled(void) {
  other(1, 0, 1);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:13: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-4]]:5: note: function has been explicitly marked sentinel here{{$}}
  other(1, NULL, 1);
  other(1, 1, NULL);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:13: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-8]]:5: note: function has been explicitly marked sentinel here{{$}}
}
int first(int, ...) SENTINEL_AT(1) SENTINEL;
void firstCalled(void) {
  first(1, NULL, 1);
  first(1, 1, NULL);
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-1]]:13: warning: missing sentinel in function call{{$}}
// CHECK-NEXT: {{^}}{{.*}}sentinel.check.c:[[@LINE-5]]:5: note: function has been explicitly marked sentinel here{{$}}
}
// CHECK-NEXT: END
