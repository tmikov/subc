// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/condition-warnings %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -fsyntax-only -isystem %S/Inputs/condition-warnings %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

// Assignments and comparisons as conditions, and a `switch` on a truth value. The diagnostics are
// Clang 18's.
// clang-format off
#include <system-conditions.h>
struct S { int a, arr[3], bit : 3; const int c; } s, *ps; struct R { int a; } r; union { int a; } u;
enum E { E0, E1 } e; const struct R cr; struct R fr(void);
int i, j, k, *p, *q, arr[4], f(void); double d; _Bool b; const int ci; _Atomic int ai;
_Complex double cd; const int *pc; int *const cp; volatile int vi; int id(int);

// An assignment as the whole condition.
void a01(void) { if (i = 1) { } while (i = j) { } do ; while (i = j); for (; i = j; ) { } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:24: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:42: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:42: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:42: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:65: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:65: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:65: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:80: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:80: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:80: note: use '==' to turn this assignment into an equality comparison{{$}}
void a02(void) { if (b = 1) { } if (d = 1) { } if (p = 0) { } if (ai = 1) { } if (cd = 1) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:39: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:39: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:39: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:54: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:54: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:54: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:70: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:70: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:70: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:86: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:86: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:86: note: use '==' to turn this assignment into an equality comparison{{$}}
void a03(void) { if (i = j && k) { } if (i = j = k) { } if (i = (j = k)) { } if (arr[i] = 1) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:44: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:44: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:63: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:63: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:63: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:89: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:89: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:89: note: use '==' to turn this assignment into an equality comparison{{$}}
void a04(void) { if (ps->a = 1) { } if (s.bit = 1) { } if (*p = 1) { } if ((i) = 1) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:47: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:47: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:63: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:63: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:63: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:80: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:80: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:80: note: use '==' to turn this assignment into an equality comparison{{$}}
void a05(void) { if (i |= 1) { } while (i |= j) { } for (; i |= 1; ) { } do ; while (i |= 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: use '!=' to turn this compound assignment into an inequality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:43: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:43: note: use '!=' to turn this compound assignment into an inequality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:62: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:62: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:62: note: use '!=' to turn this compound assignment into an inequality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:88: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:88: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:88: note: use '!=' to turn this compound assignment into an inequality comparison{{$}}
void a06(void) { if (i += 1) { } if (i -= 1) { } if (i *= 2) { } if (i /= 2) { } if (i %= 2) { } }
void a07(void) { if (i &= 1) { } if (i ^= 1) { } if (i <<= 1) { } if (i >>= 1) { } }
void a08(void) { if ((i = 1)) { } while ((i = j)) { } do ; while ((i = j)); for (; (i = j); ) { } }
void a09(void) { if (!(i = j)) { } if ((i = j) && k) { } if ((i = j) != 0) { } if ((i |= j)) { } }
void a10(void) { switch (i = j) { } i = j = k; i = (j = k); k = (i = j) ? 1 : 2;
  for (i = 1;; i = 2) { } }
void a11(void) { if (i = 1, j) { } if (id(j), i = 1) { } if (+(i = 1)) { } if ((int)(i = 1)) { } }
void a12(void) { if (__extension__ (i = j)) { } if (__extension__ i = j) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:69: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: note: use '==' to turn this assignment into an equality comparison{{$}}
void a13(void) { if (_Generic(i, int: i = 1)) { } if (__builtin_choose_expr(1, i = 1, 0)) { } }
void a14(void) { if (__builtin_expect(i = 1, 0)) { } if (_Generic(i = 1, int: j)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:69: warning: expression with side effects has no effect in an unevaluated context{{$}}

// `==` in parentheses around the whole condition, of what can be assigned to.
void b01(void) { if ((i == j)) { } while ((i == j)) { } do ; while ((i == j));
  for (; (i == j); ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:25: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:46: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:46: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:46: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:72: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:72: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:72: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:13: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:13: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:13: note: use '=' to turn this equality comparison into an assignment{{$}}
void b02(void) { if (((i == j))) { } if ((((i == j)))) { } if (((i) == j)) { }
  if ((((i)) == 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:26: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:47: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:47: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:47: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:69: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:69: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:69: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:14: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:14: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:14: note: use '=' to turn this equality comparison into an assignment{{$}}
void b03(void) { if ((ps->a == 1)) { } if ((s.arr[1] == 1)) { } if ((s.bit == 1)) { }
  if ((*p == 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:54: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:54: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:54: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:76: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:76: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:76: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:11: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:11: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:11: note: use '=' to turn this equality comparison into an assignment{{$}}
void b04(void) { if ((b == 1)) { } if ((d == 1)) { } if ((p == q)) { } if ((ai == 1)) { }
  if ((cd == 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:25: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:43: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:43: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:43: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:61: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:61: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:61: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:80: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:80: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:80: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:11: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:11: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:11: note: use '=' to turn this equality comparison into an assignment{{$}}
void b05(void) { if ((*pc == 1)) { } if ((pc == p)) { } if ((cp == p)) { } if ((vi == 1)) { }
  if ((e == E1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:84: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:84: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:84: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:10: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:10: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:10: note: use '=' to turn this equality comparison into an assignment{{$}}
void b06(void) { if (((int){1} == i)) { } if ((i == i + 1)) { } if ((u.a == 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:50: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:50: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:74: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:74: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:74: note: use '=' to turn this equality comparison into an assignment{{$}}
void b07(void) { if ((arr == p)) { } if ((p == arr)) { } if ((s.arr == p)) { } if ((cr.a == 1)) { }
  if ((s.c == 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: note: use '=' to turn this equality comparison into an assignment{{$}}
void b08(void) { if ((__extension__ (i == 1))) { } if ((__extension__ i == 1)) { }
  if (__extension__ (i == 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:40: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:73: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:73: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:73: note: use '=' to turn this equality comparison into an assignment{{$}}
void b09(void) { if ((_Generic(i, int: i == 1))) { }
  if ((__builtin_choose_expr(1, i == 1, 0))) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:42: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:35: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:35: note: use '=' to turn this equality comparison into an assignment{{$}}
void b10(void) { if (_Generic(i, int: (i == 1))) { }
  if (__builtin_choose_expr(1, (i == 1), 0)) { } }
void b11(void) { if (i == j) { } if ((i != j)) { } if ((i < j)) { } if ((i >= j)) { } if ((i)) { } }
void b12(void) { if ((1 == i)) { } if ((f() == 1)) { } if ((ci == 1)) { } if ((E1 == e)) { }
  if ((fr().a == 1)) { } }
void b13(void) { if ((i == 1) && j) { } if (!(i == 1)) { } if ((i == 1) == 1) { }
  if ((i + 1 == 2)) { } }
void b14(void) { if (((char)i == 1)) { } if ((-i == 1)) { } if ((&i == p)) { }
  if ((i == 1 && j)) { } }
void b15(void) { switch (1 + (i == j)) { } i = (i == j); id((i == j)); if (id(i), (i == j)) { } }
void b16(void) { if (((void)0, i == j)) { } if (((i, i) == j)) { } if (((i ? j : k) == 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: left operand of comma operator has no effect{{$}}

// In macros, their arguments and those of system headers.
#define ASSIGN(x, y) x = y
#define ASSIGN_IN_PARENS(x, y) (x = y)
#define EQUAL(x, y) x == y
#define EQUAL_IN_PARENS(x, y) (x == y)
#define PAREN(x) (x)
#define ID(x) x
#define IF_ASSIGNED(x) if (x = 1) { }
#define IF_EQUAL(x) if ((x == 1)) { }
#define OPEN (
#define CLOSE )
#define BE =
#define IS ==
void c01(void) { if (ASSIGN(i, 1)) { } if (ASSIGN_IN_PARENS(i, 1)) { } if (ID(i = 1)) { }
  if (PAREN(i = 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:22: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:81: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:81: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:81: note: use '==' to turn this assignment into an equality comparison{{$}}
void c02(void) { IF_ASSIGNED(i) IF_EQUAL(i) if (i BE 1) { } if ((i IS 1)) { }
  if (ID(i) = ID(1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:18: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:51: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:51: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:51: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:68: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:68: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:68: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:13: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:13: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:13: note: use '==' to turn this assignment into an equality comparison{{$}}
void c03(void) { if (EQUAL_IN_PARENS(i, 1)) { } if ((EQUAL_IN_PARENS(i, 1))) { }
  if ((EQUAL(i, 1))) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:54: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:8: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:8: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:8: note: use '=' to turn this equality comparison into an assignment{{$}}
void c04(void) { if (PAREN(i == 1)) { } if (ID((i == 1))) { } if ((ID(i == 1))) { }
  if ((ID(i) == ID(1))) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:73: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:73: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:73: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:14: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:14: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:14: note: use '=' to turn this equality comparison into an assignment{{$}}
void c05(void) { if (OPEN i == 1)) { } if ((i == 1 CLOSE) { }
  ID(if ((i == 1)) { }) ID(if (i = 1) { }) }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:34: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:34: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:34: note: use '==' to turn this assignment into an equality comparison{{$}}
void c06(void) { if (SYS_ASSIGN(i, 1)) { } if (SYS_ASSIGNED(i, 1)) { } if (SYS_PAREN(i) = 1) { }
  SYS_IF_ASSIGNED(i, 1) }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:89: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:89: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:89: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:3: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:3: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:3: note: use '==' to turn this assignment into an equality comparison{{$}}
void c07(void) { if (SYS_PAREN(i == 1)) { } if ((SYS_PAREN(i) == 1)) { }
  if ((SYS_PAREN(i == 1))) { } SYS_IF(i = 1) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:63: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:63: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:20: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:20: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:20: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:41: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:41: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:41: note: use '==' to turn this assignment into an equality comparison{{$}}

// A `switch` on a truth value.
void d01(void) { switch (i == j) { } switch ((i == j)) { } switch (!i) { } switch (i && j) { }
  switch (b) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:60: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:76: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:3: warning: switch condition has boolean value{{$}}
void d02(void) { switch (i < 1) { case 1: ; } switch (b & (i || j)) { default: ; }
  switch (i ? b : !j) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:3: warning: switch condition has boolean value{{$}}
void d03(void) { switch (id(i), i == j) { } switch (b = 1) { } switch ((_Bool)i) { }
  switch (+b) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:64: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:3: warning: switch condition has boolean value{{$}}
void d04(void) { switch ((int)b) { } switch (b + 0) { } switch (i & 1) { } switch (~b) { }
  switch (-b) { } }
void d05(void) { switch (__extension__(i == j)) { } switch (_Generic(i, int: i == j)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: warning: switch condition has boolean value{{$}}
#define SWITCH(x) switch (x) { }
void d06(void) { SWITCH(i == 1) ID(switch (i == 1) { }) switch (EQUAL(i, 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:57: warning: switch condition has boolean value{{$}}

// With the other warnings about the expression.
void e01(void) { if (i & 1 == 0) { } if (i = i & 1 == 0) { } while ((i == 1) == j) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: & has lower precedence than ==; == will be evaluated first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: place parentheses around the '==' expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: place parentheses around the & expression to evaluate it first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: warning: & has lower precedence than ==; == will be evaluated first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:48: note: place parentheses around the '==' expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:48: note: place parentheses around the & expression to evaluate it first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:44: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:44: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:44: note: use '==' to turn this assignment into an equality comparison{{$}}
void e02(void) { if (i = 1L << 32) { } if ((i == 1 << 32)) { } switch (i == 1 << 32) { }
  if (p = &i) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:47: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:47: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:47: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:64: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:9: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:9: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:9: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:29: warning: implicit conversion from 'long' to 'int' changes value from 4294967296 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:52: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:79: warning: shift count >= width of type{{$}}
void e03(void) { sizeof((i == 1)); if (sizeof(i = 1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: expression result unused{{$}}
void e04(void) { if ((i == 1)) if (j = 1) while ((k == 1)) switch (i == 2) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:38: warning: using the result of an assignment as a condition without parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:38: note: place parentheses around the assignment to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:38: note: use '==' to turn this assignment into an equality comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:53: warning: equality comparison with extraneous parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:53: note: remove extraneous parentheses around the comparison to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:53: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:60: warning: switch condition has boolean value{{$}}
// CHECK-NEXT: {{^}}END{{$}}
