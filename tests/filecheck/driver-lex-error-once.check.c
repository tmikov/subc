// RUN: { ! %subc -Xsubc-token-stream %s 2>&1; } | %filecheck %s

// The driver does not parse a literal the lexer has already reported, so its error is printed
// only once.
// clang-format off

"abc
// CHECK: {{.*}}.c:[[@LINE-1]]:5: error: unterminated string literal
// CHECK-NOT: unterminated string literal
"\x
// CHECK: {{.*}}.c:[[@LINE-1]]:4: error: unterminated string literal
// CHECK-NOT: unterminated string literal
// CHECK-NOT: \x used with no following hex digits
@
// CHECK: {{.*}}.c:[[@LINE-1]]:1: error: stray '@' in program
