// RUN: { ! %c99 %s 2>&1; } | %filecheck %s

// Line directives errors
// clang-format off

#0x
// CHECK: {{.*}}.c:[[@LINE-1]]:2: error: invalid hex constant

#9999999999999999999999999999999999999999
// CHECK: {{.*}}.c:[[@LINE-1]]:2: error: integer literal is too large to be represented in any integer type

#0.1
// CHECK: {{.*}}.c:[[@LINE-1]]:2: error: invalid line marker directive: expected integer

#100 100
// CHECK: {{.*}}.c:[[@LINE-1]]:6: error: invalid filename in line marker directive

#100 "abc
// CHECK: {{.*}}.c:[[@LINE-1]]:10: error: unterminated string constant

#100 "\xT"
// CHECK: {{.*}}.c:[[@LINE-1]]:7: error: \x used with no following hex digits

#100 "test.c" 100
// CHECK: {{.*}}.c:[[@LINE-1]]:15: error: extra tokens at end of line marker directive

#\
    100\
    100
// CHECK: {{.*}}.c:[[@LINE-1]]:5: error: invalid filename in line marker directive
