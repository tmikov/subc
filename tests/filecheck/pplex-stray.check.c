// RUN: { ! timeout 10 %subc -Xsubc-token-stream -c %s 2>&1; } | %filecheck %s

// Characters that cannot start another pp-token are pp-tokens by themselves (C11 6.4p3); they
// are only errors after preprocessing.
// clang-format off

a @ b $ c ` \ é;
// CHECK: {{.*}}.c:[[@LINE-1]]:3: error: stray '@' in program
// CHECK: {{.*}}.c:[[@LINE-2]]:7: error: stray '$' in program
// CHECK: {{.*}}.c:[[@LINE-3]]:11: error: stray '`' in program
// CHECK: {{.*}}.c:[[@LINE-4]]:13: error: stray '\' in program
// CHECK: {{.*}}.c:[[@LINE-5]]:15: error: stray 'é' in program
