// RUN: { ! %subc %s 2>&1; } | %filecheck %s

// Floating constant diagnostics (C99 6.4.4.2, 6.4.4p2).
// clang-format off

1.5; 0x1.8p1; 1e-310; 1.7976931348623157e308;
// CHECK-NOT: {{.*}}.c:[[@LINE-1]]:

// The error range ends at the offending character, not at the end of the source line.
1.5x + 1;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: error: invalid floating-point constant
// CHECK-NEXT: 1.5x + 1;
// CHECK-NEXT: ^~~~{{$}}

// Hex floats need a binary exponent. (0xef, where e and f are hex digits, is an integer constant;
// classifying it is the lexer's job.)
0x1.8;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: error: hexadecimal floating constant requires an exponent

// Overflow is a warning, and so is a value rounded to zero.
1e999;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: warning: {{.*}} too large to be represented in type 'double'
// CHECK-NEXT: 1e999;
// CHECK-NEXT: ^~~~~{{$}}
1e39f;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: warning: {{.*}} too large to be represented in type 'float'
0x1p99999;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: warning: {{.*}} too large to be represented in type 'double'
1e-400;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: warning: {{.*}} too small to be represented in type 'double'
