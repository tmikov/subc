// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A condition that is the expression `_Generic` or `__builtin_choose_expr` selects, or the operand
// of `__extension__`, has the warnings of that expression: a floating literal, a `<<` and a `?:` of
// constants whose truth value is known. The diagnostics are Clang 18's.
// clang-format off
// CHECK: BEGIN
int n;
void a01(void) { if (_Generic(1, int: 2.5, default: 2)) n++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: warning: implicit conversion from 'double' to '_Bool' changes value from 2.5 to true{{$}}
void a02(void) { if (_Generic(1, int: 1 << 3, default: 2)) n++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
void a03(void) { if (_Generic(1, int: n ? 1 : 2, default: 2)) n++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'{{$}}
void b01(void) { if (__builtin_choose_expr(1, 2.5, 2)) n++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: implicit conversion from 'double' to '_Bool' changes value from 2.5 to true{{$}}
void b02(void) { if (__builtin_choose_expr(1, 1 << 3, 2)) n++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
void b03(void) { if (__builtin_choose_expr(1, n ? 1 : 2, 2)) n++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'{{$}}
void c01(void) { if (__extension__ 2.5) n++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: implicit conversion from 'double' to '_Bool' changes value from 2.5 to true{{$}}
void c02(void) { if (__extension__ (1 << 3)) n++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
void c03(void) { if (__extension__ (n ? 1 : 2)) n++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'{{$}}

// One in another, other conditions, and outside of a function.
void d01(void) { if (__extension__ _Generic(1, int: (__builtin_choose_expr(1, (2.5), 2)))) n++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:80: warning: implicit conversion from 'double' to '_Bool' changes value from 2.5 to true{{$}}
void d02(void) { while (__extension__ (1 << 3)) n++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
int d03(void) { return !_Generic(1, int: 1 << 3); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
int d04(void) { return __builtin_choose_expr(1, 1 << 3, 2) && n; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
int d05 = _Generic(1, int: 1 << 3, default: 2) ? 1 : 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}
int d06 = __builtin_choose_expr(1, 1 << 3, 2) ? 1 : 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: converting the result of '<<' to a boolean always evaluates to true{{$}}

// What is not selected has none.
void e01(void) { if (_Generic(1, int: 2, default: 2.5)) n++; }
void e02(void) { if (_Generic(1, int: 2, default: 1 << 3)) n++; }
void e03(void) { if (__builtin_choose_expr(0, 1 << 3, 2)) n++; }
// CHECK-NEXT: END
