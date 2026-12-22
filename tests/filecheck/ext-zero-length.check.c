// RUN: { o() { echo "== $1"; shift; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(warning|error|note): '; }; echo BEGIN; o "default" -DX= %s; o "-pedantic" -DX= -pedantic %s; o "-pedantic-errors" -DX= -pedantic-errors %s; o "__extension__" -DX=__extension__ -pedantic %s; o "system header" -DX= -pedantic -isystem %S %S/Inputs/ext/zero-length-sys.c; echo END; } | %filecheck %s
// Zero-length arrays (GNU): Clang's warning under -pedantic.

X struct S1 { int n; int a[0]; };
X struct S2 { int a[0]; int n; };
X struct S3 { int a[0]; };
X int a1[0];
X extern int a2[0];
X typedef int T[0];
X int a3[0][3];
X int a4[3][0];
X void f(int a[0]);
X int x = sizeof(int[0]);
X int a5[0] = {1};
X int a6[0] = {};
X int a7[] = {};
X char s[0] = "";

// CHECK: BEGIN
// CHECK-NEXT: == default
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-7]]:16: warning: excess elements in array initializer
// CHECK-NEXT: == -pedantic
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-19]]:28: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-19]]:21: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-19]]:21: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-19]]:10: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-19]]:17: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-19]]:17: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-19]]:10: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-19]]:13: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-19]]:16: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-19]]:22: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-19]]:10: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-20]]:16: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-20]]:10: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-21]]:15: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-21]]:14: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-22]]:14: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-22]]:10: warning: zero size arrays are an extension
// CHECK-NEXT: == -pedantic-errors
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-37]]:28: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-37]]:21: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-37]]:21: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-37]]:10: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-37]]:17: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-37]]:17: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-37]]:10: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-37]]:13: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-37]]:16: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-37]]:22: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-37]]:10: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-38]]:16: error: excess elements in array initializer
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-38]]:10: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-39]]:15: error: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-39]]:14: error: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-40]]:14: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-40]]:10: error: zero size arrays are an extension
// CHECK-NEXT: == __extension__
// CHECK-NEXT: {{.*}}ext-zero-length.check.c:[[@LINE-45]]:16: warning: excess elements in array initializer
// CHECK-NEXT: == system header
// CHECK-NEXT: END
