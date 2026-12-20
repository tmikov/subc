// RUN: { ! %subc -Xsubc-token-stream -ferror-limit=0 %s 2>&1; } | %filecheck %s

// Line directives errors
// clang-format off

#0x
// CHECK: {{.*}}.c:[[@LINE-1]]:2: error: invalid line directive: the line number must be a simple digit sequence

#9999999999999999999999999999999999999999
// CHECK: {{.*}}.c:[[@LINE-1]]:2: error: invalid line directive: the line number must be between 1 and 2147483647

#0.1
// CHECK: {{.*}}.c:[[@LINE-1]]:2: error: invalid line directive: the line number must be a simple digit sequence

#line x
// CHECK: {{.*}}.c:[[@LINE-1]]:7: error: invalid line directive: expected integer

#line 0
// CHECK: {{.*}}.c:[[@LINE-1]]:7: error: invalid line directive: the line number must be between 1 and 2147483647

#line 0x10
// CHECK: {{.*}}.c:[[@LINE-1]]:7: error: invalid line directive: the line number must be a simple digit sequence

#line 10u
// CHECK: {{.*}}.c:[[@LINE-1]]:7: error: invalid line directive: the line number must be a simple digit sequence

#line 2147483648
// CHECK: {{.*}}.c:[[@LINE-1]]:7: error: invalid line directive: the line number must be between 1 and 2147483647

#line 10 L"wide.c"
// CHECK: {{.*}}.c:[[@LINE-1]]:10: error: invalid filename in line directive

// A directive that ends right after an error must not swallow the next line.
#line
"\xG";
// CHECK: {{.*}}.c:[[@LINE-2]]:6: error: invalid line directive: expected integer
// CHECK: {{.*}}.c:[[@LINE-2]]:2: error: \x used with no following hex digits
#define
"\xH";
// CHECK: {{.*}}.c:[[@LINE-2]]:8: error: macro name missing
// CHECK: {{.*}}.c:[[@LINE-2]]:2: error: \x used with no following hex digits

#100 100
// CHECK: {{.*}}.c:[[@LINE-1]]:6: error: invalid filename in line directive

#100 "abc
// CHECK: {{.*}}.c:[[@LINE-1]]:10: error: unterminated string literal

#100 "\xT"
// CHECK: {{.*}}.c:[[@LINE-1]]:7: error: \x used with no following hex digits

#100 "test.c" 100
// CHECK: {{.*}}.c:[[@LINE-1]]:15: error: invalid flag in line marker directive

#100 "test.c" 3 1
// CHECK: {{.*}}.c:[[@LINE-1]]:17: error: invalid flag in line marker directive

#\
    100\
    100
// CHECK: {{.*}}.c:[[@LINE-1]]:5: error: invalid filename in line directive

// The flags of a valid line marker are ignored.
# 500 "flags.c" 1 3 4
"\xQ";
// CHECK: flags.c:500:2: error: \x used with no following hex digits
