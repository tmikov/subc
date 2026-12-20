// RUN: %subc -fsyntax-only -pedantic %s 2>&1 | %filecheck %s

// Clang's warnings on by default for the operators, and GNU `?:` under -pedantic.
// clang-format off
int a1[1 << 1 + 1];
// CHECK: {{.*}}.c:[[@LINE-1]]:15: warning: operator '<<' has lower precedence than '+'; '+' will be evaluated first
// CHECK: {{.*}}.c:[[@LINE-2]]:15: note: place parentheses around the '+' expression to silence this warning
int a2[1 & 1 == 1];
// CHECK: {{.*}}.c:[[@LINE-1]]:10: warning: & has lower precedence than ==; == will be evaluated first
// CHECK: {{.*}}.c:[[@LINE-2]]:10: note: place parentheses around the '==' expression to silence this warning
// CHECK: {{.*}}.c:[[@LINE-3]]:10: note: place parentheses around the & expression to evaluate it first
int a3[!1 == 0];
// CHECK: {{.*}}.c:[[@LINE-1]]:8: warning: logical not is only applied to the left hand side of this comparison
// CHECK: {{.*}}.c:[[@LINE-2]]:8: note: add parentheses after the '!' to evaluate the comparison first
// CHECK: {{.*}}.c:[[@LINE-3]]:8: note: add parentheses around left hand side expression to silence this warning
int a4[1 && 2];
// CHECK: {{.*}}.c:[[@LINE-1]]:10: warning: use of logical '&&' with constant operand
// CHECK: {{.*}}.c:[[@LINE-2]]:10: note: use '&' for a bitwise operation
// CHECK: {{.*}}.c:[[@LINE-3]]:10: note: remove constant to silence this warning
int a5[(1 < 2, 3) + (4, 5)];
// CHECK: {{.*}}.c:[[@LINE-1]]:11: warning: relational comparison result unused
// CHECK: {{.*}}.c:[[@LINE-2]]:22: warning: left operand of comma operator has no effect
int a6[2 ^ 3];
// CHECK: {{.*}}.c:[[@LINE-1]]:10: warning: result of '2 ^ 3' is 1; did you mean '1 << 3' (8)?
// CHECK: {{.*}}.c:[[@LINE-2]]:10: note: replace expression with '0x2 ^ 3' to silence this warning
int a7[(1 ? 2 : 3) ? 4 : 5];
// CHECK: {{.*}}.c:[[@LINE-1]]:9: warning: converting the result of '?:' with integer constants to a boolean always evaluates to 'true'
int a8[2.0 ? 1 : 2];
// CHECK: {{.*}}.c:[[@LINE-1]]:8: warning: implicit conversion from 'double' to '_Bool' changes value from 2 to true
int a9[1 ?: 2];
// CHECK: {{.*}}.c:[[@LINE-1]]:11: warning: use of GNU ?: conditional expression extension, omitting middle operand
int b1[__extension__ (1 ?: 2)];
// CHECK-NOT: {{^[^ ]+\.c:[0-9]+:[0-9]+: (warning|error)}}
