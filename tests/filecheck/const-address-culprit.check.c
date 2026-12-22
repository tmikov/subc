// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; echo END; } | %filecheck %s

// A static initializer that is not a constant: Clang's error at the culprit, the first node of
// the initializer that must evaluate, through parentheses, `_Generic`, `__builtin_choose_expr`,
// `__extension__` and the conversions that do not change the value: the operator of a unary or
// binary operator, the member name of a member access, the pointer operand of a subscript, the
// start of a cast, a conditional, a call or an implicit conversion. Arithmetic constant
// expressions with floating values, signed overflow and floating division by zero are accepted;
// `1 / 0`, calls and reads of objects are not.
// clang-format off
int g; int arr[10]; struct S { int a; int b[3]; } s; _Thread_local int tg; const int k = 5;
struct S fs(void); int fi(int);
int a18 = g;
int a19 = 1 + g * 2;
long a14 = (long)&g * 2;
int a29 = k;
int a30 = *&g;
int a31 = arr[1];
int *a39 = &tg;
int a42 = s.a;
long a15 = &arr[3] - &arr[1];
long a53 = &g - &g;
double a24 = (double)(long)&g;
int a54 = (1, g);
int a55 = 0 && g;
int a56 = 1 || g;
int a57 = 0 ? g : 1;
int a58 = sizeof(g) + 1;
struct S s3 = s;
int *a59 = &arr[g];
int a60 = g ? 1 : 2;
long l1 = s.a;
double d1 = g;
int x1 = s.b[1];
int x2 = 1[arr];
int x3 = (g);
int x4 = (g + 1);
int x5 = fs().a;
int x6 = _Generic(1, int: g);
int x7 = __builtin_choose_expr(1, g, 2);
int x8 = -g;
int x9 = (int)g;
int x10 = arr[g];
int x11 = __extension__ g;
int x12 = fi(1);
int x13 = 1 + (g, 0);
int x14 = (g, 0);
int x15 = ((void)0, 1);
int x16 = ((void)g, 1);
double f1 = 1.0 / 3;
float f2 = 1.0f + 1;
int f3 = (int)2.5;
int f4 = 2.5 > 1;
double f5 = (double)(1 << 3);
_Complex double f6 = 1.0;
_Complex float f7 = 1.0 + 2.0;
double f8 = 1.0 / 0.0;
double f9 = 0.0 / 0.0;
int f10 = (int)(1.0 / 0.0);
int f11 = 1 / 0;
long double f12 = 1.0L / 3;
int f13 = 2147483647 + 1;
double h1 = __builtin_huge_val();
float h2 = __builtin_inff();
double h3 = __builtin_nan("");
int h4 = __builtin_strlen("abc");
int h5 = __builtin_constant_p(&g);
long h6 = __builtin_expect(g, 1);
int h7 = sizeof(fi(1));
int h8 = __builtin_types_compatible_p(int, int);
int o1 = fi(2147483647 + 1);
int o2 = g + (2147483647 + 1);
long o3 = (long)(2147483647 + 1);
int o4 = sizeof(2147483647 + 1);
int o5 = 0 && (2147483647 + 1);
int o6 = -(-2147483647 - 1);
int o7 = (2147483647 + 1) + (2147483647 + 1);
int o8 = 2147483647 * 2;
int o9 = (char)(2147483647 + 1);
int o10 = 1 ? 2 : 2147483647 + 1;
int o11 = 1 ? 2147483647 + 1 : 2;
int o12 = (g, 2147483647 + 1);

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:13:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:14:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:15:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:17:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:18:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:19:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:20:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:23:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:24:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:24:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:29:15: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:30:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:31:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:32:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:33:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:34:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:35:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:36:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:37:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:38:15: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:39:27: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:40:35: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:41:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:42:15: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:43:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:44:25: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:45:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:46:16: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:46:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:47:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:47:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:49:19: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:60:13: warning: division by zero is undefined
// CHECK-NEXT: {{.*}}.c:60:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:62:22: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:68:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:71:24: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:71:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:72:26: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:72:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:73:29: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:76:10: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:77:22: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:77:41: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:77:27: warning: overflow in expression; result is 0 with type 'int'
// CHECK-NEXT: {{.*}}.c:78:21: warning: overflow in expression; result is -2 with type 'int'
// CHECK-NEXT: {{.*}}.c:79:28: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:82:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:82:26: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:82:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:13:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:14:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:15:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:17:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:18:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:19:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:20:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:23:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:24:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:24:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:29:15: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:30:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:31:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:32:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:33:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:34:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:35:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:36:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:37:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:38:15: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:39:27: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:40:35: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:41:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:42:15: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:43:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:44:25: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:45:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:46:16: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:46:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:47:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:47:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:49:19: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:60:13: warning: division by zero is undefined
// CHECK-NEXT: {{.*}}.c:60:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:62:22: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:68:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:71:24: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:71:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:72:26: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:72:12: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:73:29: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:76:10: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:77:22: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:77:41: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:77:27: warning: overflow in expression; result is 0 with type 'int'
// CHECK-NEXT: {{.*}}.c:78:21: warning: overflow in expression; result is -2 with type 'int'
// CHECK-NEXT: {{.*}}.c:79:28: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:82:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:82:26: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:82:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}END{{$}}
