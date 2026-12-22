// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; echo END; } | %filecheck %s

// Unevaluated operands and the branches a selection leaves out: every constraint is checked
// there; side effects in `sizeof`, `_Alignof` and the controlling expression of `_Generic` (not
// `__typeof__`, not calls, not from a macro) are `expression with side effects has no effect in
// an unevaluated context`; in an initializer the run-time warnings (division by zero, shift
// counts, indexes out of bounds) are given, also in the unselected association of `_Generic` and
// the operand `__builtin_choose_expr` does not choose, but not in `sizeof` nor in the constant
// expressions of declarations; the conversion warnings follow the selected operand alone.
// clang-format off
int i; volatile int vi; int f(void); int a[3]; int arr[4]; char c; int *p;
typedef __typeof__(i++) T1;
int x1 = _Alignof(i++);
int x2 = __alignof__(i = 2);
int x3 = _Generic(i++, int: 1);
int x4 = sizeof(vi);
int x5 = sizeof(f());
int x6 = sizeof i++;
int x7 = sizeof(_Generic(1, int: i++, default: 1));
int x8 = sizeof(__builtin_choose_expr(0, i++, 1));
int x9 = sizeof(1 ? 1 : i++);
#define INC i++
int x10 = sizeof(INC);
int x11 = sizeof((INC));
int x12 = sizeof(a[i++]);
int x13 = sizeof(i += 1, 2);
int x14 = sizeof(__builtin_va_arg(*(__builtin_va_list *)p, int));
int y1 = 1 ? 1 : 1 / 0;
int y2 = sizeof(1 / 0);
int y3 = _Generic(1, int: 1, default: 1 / 0);
int y4 = _Generic(1, int: 1, default: (char)300);
char y5 = _Generic(1, int: 1, default: i << 40);
int y6 = __builtin_choose_expr(1, 1, 1 / 0);
int y7 = sizeof(_Generic(1, int: 1, default: 1 / 0));
int y8[_Generic(1, int: 1, default: 1 / 0)];
int y9 = 1 ? 1 : arr[5];
int y10 = sizeof(arr[5]);
int y11 = _Generic(1, int: 1, default: arr[5]);
int y12 = 0 && (1 / 0);
int y13 = 0 && (1 << 40);
char y14 = 0 ? 300 : 1;
int y15 = _Generic(1, int: 1, default: (c = 300));
int y16 = __builtin_choose_expr(1, 1, (c = 300));
char y17 = 1 ? 300 : 1;
int y18 = 1 << -1;
int y19 = -1 << 2;
int y20 = 1 ? 1 : 1 % 0;
int y21 = sizeof(sizeof(a + 1));
int y22 = sizeof((i, a));
int y23 = sizeof(((void)0, a));
int *y24 = &arr[4];
int *y25 = &arr[5];
int *y26 = &arr[-1];
int y27 = sizeof((arr[4], 1));
enum { E1 = 1 ? 1 : 1 / 0 };
_Static_assert(1 ? 1 : 1 << 40, "");
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:13:10: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}.c:13:18: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:14:21: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:15:20: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:18:18: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:19:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:21:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:25:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:26:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:27:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:28:20: warning: division by zero is undefined
// CHECK-NEXT: {{.*}}.c:30:41: warning: division by zero is undefined
// CHECK-NEXT: {{.*}}.c:32:42: warning: shift count >= width of type
// CHECK-NEXT: {{.*}}.c:33:40: warning: division by zero is undefined
// CHECK-NEXT: {{.*}}.c:36:18: warning: array index 5 is past the end of the array (that has type 'int[4]')
// CHECK-NEXT: {{.*}}.c:11:48: note: array 'arr' declared here
// CHECK-NEXT: {{.*}}.c:39:19: warning: division by zero is undefined
// CHECK-NEXT: {{.*}}.c:40:19: warning: shift count >= width of type
// CHECK-NEXT: {{.*}}.c:40:13: warning: use of logical '&&' with constant operand
// CHECK-NEXT: {{.*}}.c:40:13: note: use '&' for a bitwise operation
// CHECK-NEXT: {{.*}}.c:40:13: note: remove constant to silence this warning
// CHECK-NEXT: {{.*}}.c:40:19: warning: converting the result of '<<' to a boolean always evaluates to true
// CHECK-NEXT: {{.*}}.c:41:16: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:44:16: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:45:13: warning: shift count is negative
// CHECK-NEXT: {{.*}}.c:46:14: warning: shifting a negative signed value is undefined
// CHECK-NEXT: {{.*}}.c:47:21: warning: remainder by zero is undefined
// CHECK-NEXT: {{.*}}.c:48:27: warning: sizeof on pointer operation will return size of 'int *' instead of 'int[3]'
// CHECK-NEXT: {{.*}}.c:49:20: warning: sizeof on pointer operation will return size of 'int *' instead of 'int[3]'
// CHECK-NEXT: {{.*}}.c:50:26: warning: sizeof on pointer operation will return size of 'int *' instead of 'int[3]'
// CHECK-NEXT: {{.*}}.c:52:13: warning: array index 5 is past the end of the array (that has type 'int[4]')
// CHECK-NEXT: {{.*}}.c:11:48: note: array 'arr' declared here
// CHECK-NEXT: {{.*}}.c:53:13: warning: array index -1 is before the beginning of the array
// CHECK-NEXT: {{.*}}.c:11:48: note: array 'arr' declared here
// CHECK-NEXT: {{.*}}.c:56:26: warning: converting the result of '<<' to a boolean always evaluates to true
// CHECK-NEXT: {{^}}END{{$}}
