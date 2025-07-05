// RUN: ! %c99 -c %s 2>&1 | %filecheck %s

// Check error line numbers in line concatenation.
// clang-format off

const char *a = "12\
\xTT";
// CHECK: {{.*}}lines1.c:[[@LINENO-1]]:2: error: \x used with no following hex digits

const char *b = "12\
34\
\xTT\
";
// CHECK: {{.*}}lines1.c:[[@LINENO-1]]:2: error: \x used with no following hex digits
