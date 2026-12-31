// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1; } | %filecheck %s
//
// A call of an overload set in parentheses starts at them, as in Clang.

__attribute__((overloadable)) int over(int);
__attribute__((overloadable)) float over(float);

_Static_assert((over)(1), "");
// CHECK: c:[[@LINE-1]]:16: error: static assertion expression is not an integral constant expression
enum { E = ((over))(1) };
// CHECK: c:[[@LINE-1]]:12: error: expression is not an integer constant expression
int object = (over)(1);
// CHECK: c:[[@LINE-1]]:14: error: initializer element is not a compile-time constant
