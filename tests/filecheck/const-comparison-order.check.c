// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The right operand of a comparison of real floating values is evaluated first, as in Clang: what is
// noted of the two is its problem, and its warnings come first.
// clang-format off
int i;
_Static_assert((1.0 + 1 / 0) < (2.0 + 2 / 0), "m");
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: note: division by zero{{$}}
_Static_assert((1.0 + 1 / 0) == (2.0f + i), "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: static assertion expression is not an integral constant expression{{$}}
_Static_assert((1.0 + i) != (2.0 + 2 / 0), "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: note: division by zero{{$}}
_Static_assert((1.0 + 1 / 0) >= 1.0L, "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: division by zero{{$}}
int a = (1.0 + (2147483647 + 1)) > (1.0 + (2147483647 + 2));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: warning: overflow in expression; result is -2147483647 with type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
int b = (1.0 < 2.0) + 2 * (2.0 <= 1.0) + 4 * (1.0 > 2.0) + 8 * (2.0 >= 1.0); int c[b == 9 ? 1 : -1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:82: error: variable length array declaration not allowed at file scope{{$}}
_Static_assert((1.0 < 2.0) + 2 * (2.0 <= 1.0) + 4 * (1.0 > 2.0) + 8 * (2.0 >= 1.0) == 9, "m");
// The left one, of any other two operands and of any other operator.
_Static_assert((1 + 1 / 0) < (2 + 2 / 0), "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: division by zero{{$}}
_Static_assert((1.0 + 1 / 0) + (2.0 + 2 / 0) > 1, "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: division by zero{{$}}
struct W { double m; int n[nope]; } w;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'nope'{{$}}
_Static_assert(w.m < (1 / 0 + 1.0), "m");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: division by zero{{$}}
// CHECK-NEXT: {{^}}END{{$}}
