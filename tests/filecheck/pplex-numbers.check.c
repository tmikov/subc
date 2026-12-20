// RUN: { ! %subc -Xsubc-token-stream %s 2>&1; } | %filecheck %s

// pp-numbers (C11 6.4.8) and their classification as integer or floating constants.
// clang-format off

// In a hex constant 'e' is a digit, not an exponent. .5 is floating.
0xef; 0x1e5; 0xbeef; 0XE; .5; 1.5e+3; 0x1p-3;
// CHECK-NOT: {{.*}}.c:[[@LINE-1]]:

// The pp-number ends before the ';'.
1e;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: error: invalid floating-point constant
// CHECK-NEXT: 1e;
// CHECK-NEXT: ^~{{$}}

// '_' is part of a pp-number.
1_000;
// CHECK: {{.*}}.c:[[@LINE-1]]:1: error: invalid integer constant
// CHECK-NEXT: 1_000;
