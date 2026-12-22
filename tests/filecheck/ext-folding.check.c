// RUN: { o() { echo "== $1"; shift; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(warning|error|note): '; }; echo BEGIN; o "default" -DX= %s; o "-pedantic" -DX= -pedantic %s; o "-pedantic-errors" -DX= -pedantic-errors %s; o "__extension__" -DX=__extension__ -pedantic %s; o "system header" -DX= -pedantic -isystem %S %S/Inputs/ext/folding-sys.c; echo END; } | %filecheck %s
// GNU folding: an expression that is not an integer constant expression but that Clang folds
// to a value, in each context.

struct T { int a; int m; };
X int a1[(unsigned long)&((struct T *)0)->m];
X enum { A1 = (unsigned long)&((struct T *)0)->m };
X unsigned long x = (unsigned long)&((struct T *)0)->m;
X struct S1 { int b : (unsigned long)&((struct T *)0)->m; };
_Static_assert((unsigned long)&((struct T *)0)->m == 4, "");
X struct S2 { int a[(unsigned long)&((struct T *)0)->m]; };
_Alignas((unsigned long)&((struct T *)0)->m) int y;
X typedef int A2[(unsigned long)&((struct T *)0)->m];
X int a3[(int)4.0];
X int a4[(int)(2.0 + 2.0)];
X enum { A5 = (int)(2.0 * 2) };
static const int n = 4;
X int a6[n];
X enum { A7 = n };
X struct S3 { int a[n]; };
X int a8[__builtin_strlen("abc")];

// CHECK: BEGIN
// CHECK-NEXT: == default
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-19]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-15]]:19: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-15]]:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-16]]:10: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-16]]:15: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-15]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-13]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-12]]:19: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: == -pedantic
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-28]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-28]]:15: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-29]]:15: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-28]]:23: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-29]]:23: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-29]]:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-30]]:16: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-30]]:19: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-30]]:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-31]]:10: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-31]]:15: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-30]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-30]]:15: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-29]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-29]]:15: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-29]]:19: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: == -pedantic-errors
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-45]]:7: error: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-45]]:15: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-46]]:15: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-45]]:23: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-46]]:23: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-46]]:16: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-47]]:16: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-47]]:19: error: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-47]]:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-48]]:10: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-48]]:15: error: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-47]]:7: error: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-47]]:15: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-46]]:7: error: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-46]]:15: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-46]]:19: error: variable length array folded to constant array as an extension
// CHECK-NEXT: == __extension__
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-62]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-59]]:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-60]]:16: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-60]]:19: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-60]]:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-61]]:10: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-61]]:15: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-60]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-58]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-57]]:19: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: == system header
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-67]]:10: error: 'aligned' attribute requires integer constant
// CHECK-NEXT: {{.*}}ext-folding.check.c:[[@LINE-68]]:10: note: this conversion is not allowed in a constant expression
// CHECK-NEXT: END
