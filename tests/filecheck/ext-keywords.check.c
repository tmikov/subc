// RUN: { o() { echo "== $1"; shift; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(warning|error|note): '; }; echo BEGIN; o "default" -DX= %s; o "-pedantic" -DX= -pedantic %s; o "-pedantic-errors" -DX= -pedantic-errors %s; o "__extension__" -DX=__extension__ -pedantic %s; o "system header" -DX= -pedantic -isystem %S %S/Inputs/ext/keywords-sys.c; echo END; } | %filecheck %s
// The alternative keywords, which are silent, and `__alignof__` of an expression.

X static __inline int f1(void) { return 0; }
X static __inline__ int f2(void) { return 0; }
X extern int * __restrict p1;
X extern int * __restrict__ p2;
__extension__ typedef int T;
X struct S1 { __extension__ union { int a; long b; }; };
X int a1 = __extension__ 1;
__extension__ __extension__ int a2;
X __const int a3 = 1;
X __signed char a4;
X __signed__ char a5;
X __volatile int a6;
X __volatile__ int a7;
X __typeof__(int) a8;
int y;
X __typeof__(y) a9;
X __typeof(int) a10;
X int a11 = __alignof__(int);
X int a12 = __alignof(int);
X int a13 = __alignof__(y);
X int a14 = __alignof__ y;
X int a15 = _Alignof(y);
X int a16 = _Alignof y;
X int a17 = _Alignof(1);
X int a18 = _Alignof(int);
X _Noreturn void f3(void);

// CHECK: BEGIN
// CHECK-NEXT: == default
// CHECK-NEXT: {{.*}}ext-keywords.check.c:[[@LINE-8]]:13: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}ext-keywords.check.c:[[@LINE-8]]:13: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}ext-keywords.check.c:[[@LINE-8]]:13: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: == -pedantic
// CHECK-NEXT: {{.*}}ext-keywords.check.c:[[@LINE-12]]:13: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}ext-keywords.check.c:[[@LINE-12]]:13: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}ext-keywords.check.c:[[@LINE-12]]:13: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: == -pedantic-errors
// CHECK-NEXT: {{.*}}ext-keywords.check.c:[[@LINE-16]]:13: error: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}ext-keywords.check.c:[[@LINE-16]]:13: error: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}ext-keywords.check.c:[[@LINE-16]]:13: error: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: == __extension__
// CHECK-NEXT: {{.*}}ext-keywords.check.c:[[@LINE-20]]:13: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}ext-keywords.check.c:[[@LINE-20]]:13: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}ext-keywords.check.c:[[@LINE-20]]:13: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: == system header
// CHECK-NEXT: END
