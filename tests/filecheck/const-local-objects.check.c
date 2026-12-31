// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; } | grep -E '(warning|error|note):' | grep -v -e 'no effect' -e 'constant switch cond' | %filecheck %s

// Where a constant is required: a `const` object of a block has a value only if Clang 18 finds one
// in its initializer as in any other expression, where `__builtin_constant_p` of what is not
// constant has none unless its operand has side effects. One with static storage duration, and a
// compound literal, are evaluated as constants.

extern int arr[4], g(void);
struct S {
  int a, b;
};
union U {
  int a;
  long b;
};
#define P(x) __builtin_constant_p(x)
#define DIFFERS(n) P(__builtin_object_size(arr + P(n), 0))

void scalars(int n) {
  const int w = P(n) ? 8 : 64;
  _Static_assert(w == 64, "");
// CHECK: :[[@LINE-1]]:18: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:18: note: initializer of 'w' is not a constant expression
// CHECK-NEXT: :[[@LINE-4]]:13: note: declared here
  static int z = w;
// CHECK-NEXT: :[[@LINE-1]]:18: error: initializer element is not a compile-time constant
  enum { E = w };
// CHECK-NEXT: :[[@LINE-1]]:14: error: expression is not an integer constant expression
// CHECK-NEXT: :[[@LINE-2]]:14: note: initializer of 'w' is not a constant expression
// CHECK-NEXT: :[[@LINE-10]]:13: note: declared here
  switch (n) {
  case w:;
// CHECK-NEXT: :[[@LINE-1]]:8: error: expression is not an integer constant expression
// CHECK-NEXT: :[[@LINE-2]]:8: note: initializer of 'w' is not a constant expression
// CHECK-NEXT: :[[@LINE-15]]:13: note: declared here
  }
  register const int r = {P(n) ? 8 : 64};
  _Static_assert(r == 64, "");
// CHECK-NEXT: :[[@LINE-1]]:18: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:18: note: initializer of 'r' is not a constant expression
// CHECK-NEXT: :[[@LINE-4]]:22: note: declared here
  const _Atomic int at = P(n);
  _Static_assert(at == 0, "");
// CHECK-NEXT: :[[@LINE-1]]:18: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:18: note: initializer of 'at' is not a constant expression
// CHECK-NEXT: :[[@LINE-4]]:21: note: declared here
  const double d = P(n) + 1.5;
  _Static_assert(d == 1.5, "");
// CHECK-NEXT: :[[@LINE-1]]:18: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:18: note: initializer of 'd' is not a constant expression
// CHECK-NEXT: :[[@LINE-4]]:16: note: declared here
  const int copy = w;
  _Static_assert(copy == 64, "");
// CHECK-NEXT: :[[@LINE-1]]:18: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:18: note: initializer of 'copy' is not a constant expression
// CHECK-NEXT: :[[@LINE-4]]:13: note: declared here
  static const int s = w;
// CHECK-NEXT: :[[@LINE-1]]:24: error: initializer element is not a compile-time constant
  const int literal = (int){P(n)};
  _Static_assert(literal == 0, "");
// CHECK-NEXT: :[[@LINE-1]]:18: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:18: note: initializer of 'literal' is not a constant expression
// CHECK-NEXT: :[[@LINE-4]]:13: note: declared here
  for (const int i = P(n); n; n--) {
    _Static_assert(i == 0, "");
// CHECK-NEXT: :[[@LINE-1]]:20: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:20: note: initializer of 'i' is not a constant expression
// CHECK-NEXT: :[[@LINE-4]]:18: note: declared here
  }
}

void aggregates(int n) {
  const int a[2] = {P(n), 1};
  _Static_assert(a[0] == 0, "");
// CHECK-NEXT: :[[@LINE-1]]:18: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:18: note: initializer of 'a' is not a constant expression
// CHECK-NEXT: :[[@LINE-4]]:13: note: declared here
  _Static_assert(a[1] == 1, "");
// CHECK-NEXT: :[[@LINE-1]]:18: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:18: note: initializer of 'a' is not a constant expression
// CHECK-NEXT: :[[@LINE-8]]:13: note: declared here
  const struct S s = {P(n), 1};
  _Static_assert(s.a == 0, "");
// CHECK-NEXT: :[[@LINE-1]]:18: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:18: note: initializer of 's' is not a constant expression
// CHECK-NEXT: :[[@LINE-4]]:18: note: declared here
  static int z = s.b;
// CHECK-NEXT: :[[@LINE-1]]:20: error: initializer element is not a compile-time constant
  const union U u = {P(n)};
  _Static_assert(u.a == 0, "");
// CHECK-NEXT: :[[@LINE-1]]:18: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:18: note: initializer of 'u' is not a constant expression
// CHECK-NEXT: :[[@LINE-4]]:17: note: declared here
  const struct S t = (struct S){P(n), 1};
  _Static_assert(t.b == 1, "");
// CHECK-NEXT: :[[@LINE-1]]:18: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:18: note: initializer of 't' is not a constant expression
// CHECK-NEXT: :[[@LINE-4]]:18: note: declared here
  const struct S copy = s;
  _Static_assert(copy.b == 1, "");
// CHECK-NEXT: :[[@LINE-1]]:18: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:18: note: initializer of 'copy' is not a constant expression
// CHECK-NEXT: :[[@LINE-4]]:18: note: declared here
  const struct S *const p = &s;
  _Static_assert(p->b == 1, "");
// CHECK-NEXT: :[[@LINE-1]]:18: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: :[[@LINE-2]]:18: note: initializer of 'p' is not a constant expression
// CHECK-NEXT: :[[@LINE-4]]:25: note: declared here
}

// What has the same value for both.
void accepted(int n) {
  const int one = P(1), effects = P(n++), nested = P(P(n)), plain = 64;
  _Static_assert(one == 1 && effects == 0 && plain == 64, "");
  const int unused = 0 ? P(n) : 5;
  _Static_assert(unused == 5, "");
  const struct S s = {P(1), P(n++)};
  _Static_assert(s.a == 1 && s.b == 0, "");
  static int z = effects;
  // It is the value for a warning.
  const int differs = DIFFERS(n), a[1] = {DIFFERS(n) + 1};
  const struct S t = (struct S){DIFFERS(n), 2};
  _Static_assert(DIFFERS(n) == 1 && differs == 0 && a[0] == 1 && t.a == 0, "");
}

// What is evaluated as a constant.
const int file = P(arr[0]) ? 8 : 64, fileArray[1] = {DIFFERS(arr[0])};
_Static_assert(file == 64 && fileArray[0] == 1, "");
void statics(int n) {
  static const int w = P(n) ? 8 : 64, differs = DIFFERS(n);
  static const struct S s = {P(n), DIFFERS(n)}, t = (struct S){P(n), DIFFERS(n)};
  static _Thread_local const int thread = P(n);
  _Static_assert(w == 64 && differs == 1 && s.a == 0 && s.b == 1 && t.b == 1 && !thread, "");
  _Static_assert((int){P(n) ? 8 : 64} == 64 && ((struct S){P(n), 3}).b == 3, "");
  _Static_assert((int){DIFFERS(n)} == 1 && ((const int[1]){P(n)})[0] == 0, "");
  const int copy = w;
  _Static_assert(copy == 64, "");
}

// A copy of a literal: what the literal reported was said where the object was made.
static const struct S over = (struct S){2147483647 + 1, P(1)};
// CHECK-NEXT: :[[@LINE-1]]:52: warning: overflow in expression; result is -2147483648 with type 'int'
_Static_assert(over.a < 0 && over.b == 1, "");
struct {
  int b : 4;
} bitField = {over.b};
// CHECK-NOT: {{.}}
