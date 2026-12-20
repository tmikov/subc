// RUN: { ! %subc -Xsubc-token-stream %s 2>&1 ;} | %filecheck %s

// Check error line numbers in line concatenation.
// clang-format off

const char *a = "12\
\xTT";
// CHECK: lineconcat.check.c:[[@LINE-1]]:1: error: \x used with no following hex digits
// CHECK-NEXT: \xTT";

const char *b = "12\
34\
\xTT\
";
// CHECK: {{.*}}lineconcat.check.c:[[@LINE-2]]:1: error: \x used with no following hex digits
// CHECK-NEXT: \xTT

const char *c = "\x\
T";
// CHECK: {{.*}}lineconcat.check.c:[[@LINE-2]]:18: error: \x used with no following hex digits
// CHECK-NEXT: const char *c = "\x

const char *d = "a\\
xT";
// CHECK: {{.*}}lineconcat.check.c:[[@LINE-2]]:19: error: \x used with no following hex digits
// CHECK-NEXT: const char *d = "a\
