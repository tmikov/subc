// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What Clang's checks look at in an operand: neither operand of GNU `a ?: b` for an index out of
// bounds; the whole of a `__builtin_offsetof` or of a builtin that folds for an overflow, which is
// no integer constant expression; the floating literal that `_Generic` or `__builtin_choose_expr`
// selects; all of the initializer of a compound literal before an element of it.
// clang-format off
extern int arr[4], i;
extern char c;
struct S { signed char a; int d[3]; };

int a01 = i ?: arr[9];
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:11: error: initializer element is not a compile-time constant{{$}}
int a02 = arr[7] ?: arr[8];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: initializer element is not a compile-time constant{{$}}
int a03 = (i ?: arr[9]) + 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: initializer element is not a compile-time constant{{$}}
int a04 = i ?: (i ? arr[9] : 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: initializer element is not a compile-time constant{{$}}
int a05 = i ?: (arr[9] + arr[8]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: warning: array index 9 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: warning: array index 8 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:11: error: initializer element is not a compile-time constant{{$}}
int a06 = i ? arr[8] : arr[7];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: warning: array index 8 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: warning: array index 7 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:11: error: initializer element is not a compile-time constant{{$}}

double b01 = __builtin_offsetof(struct S, d[2147483647 + 9]);
float b02 = 1 + __builtin_offsetof(struct S, d[2147483647 + 9]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: overflow in expression; result is -2147483640 with type 'int'{{$}}
double b03 = __builtin_offsetof(struct S, d[1L << 60]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: warning: implicit conversion from 'unsigned long' to 'double' changes value from 4611686018427387908 to 4611686018427387904{{$}}
float b04 = (2147483647 + 9) + __builtin_offsetof(struct S, d[1]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: implicit conversion from 'unsigned long' to 'float' changes value from 18446744071562067984 to 18446744073709551616{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: overflow in expression; result is -2147483640 with type 'int'{{$}}
float b05 = __builtin_ffs(2147483647 + 9) * 100000001;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: overflow in expression; result is -2147483640 with type 'int'{{$}}
float b06 = 0 ? __builtin_offsetof(struct S, d[2147483647 + 9]) : 16777217UL;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: warning: implicit conversion from 'unsigned long' to 'float' changes value from 16777217 to 16777216{{$}}
extern int b07[__builtin_offsetof(struct S, d[2147483647 + 9]) & 7];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: variable length array declaration not allowed at file scope{{$}}
enum { B08 = __builtin_offsetof(struct S, d[2147483647 + 9]) & 7 };

extern int c01[(_Bool)(__extension__ (_Generic(0, int: 1.5, default: (-8))))];
extern int c02[(int)(__builtin_choose_expr(1, (1.5), 2))];
extern int c03[(int)(__builtin_choose_expr(0, 1, 2.5))];
extern int c04[(int)(_Generic(0, int: 1.5 + 1, default: 1.5))];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: variable length array folded to constant array as an extension{{$}}

void f(void) {
  i = __builtin_choose_expr((int[2]){i, 1}[1], 1, 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: '__builtin_choose_expr' requires a constant expression{{$}}
  i = __builtin_choose_expr((char[4]){[0 ... 2] = c}[1], 1, 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: '__builtin_choose_expr' requires a constant expression{{$}}
  i = __builtin_choose_expr((int[1][2]){{1 / 0, 1}}[0][1], 1, 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: note: division by zero{{$}}
  i = __builtin_choose_expr((int[2]){1 << 31, 1}[1], 1, 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: subexpression not valid in a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: note: declared here{{$}}
  i = __builtin_choose_expr((int[2]){1, 1}[1], 1, 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: subexpression not valid in a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: note: declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:44: warning: division by zero is undefined{{$}}
}
// CHECK-NEXT: {{^}}END{{$}}
