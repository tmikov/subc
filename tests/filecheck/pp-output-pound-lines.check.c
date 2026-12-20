// RUN: %subc -E %s > %t && { ! %subc -Xsubc-token-stream %t 2>&1; } | %filecheck %s

// When -E keeps a '#' produced by a macro on the previous output line (see
// pp-output-pound.check.c), the line markers it prints keep the lines right: compiling the
// output reports errors at the lines of this file.
// clang-format off

#define H #
#define F(x) x
first
H
"\xZ";
// CHECK: pp-output-pound-lines.check.c:[[@LINE-1]]:2: error: \x used with no following hex digits
F(
H
)
"\xY";
// CHECK: pp-output-pound-lines.check.c:[[@LINE-1]]:2: error: \x used with no following hex digits
H "\xX";
// CHECK: pp-output-pound-lines.check.c:[[@LINE-1]]:{{[0-9]+}}: error: \x used with no following hex digits
