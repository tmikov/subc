// RUN: { o() { echo "== $1"; shift; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(warning|error|note): '; }; echo BEGIN; o "default" -DX= %s; o "-pedantic" -DX= -pedantic %s; o "-pedantic-errors" -DX= -pedantic-errors %s; o "__extension__" -DX=__extension__ -pedantic %s; o "system header" -DX= -pedantic -isystem %S %S/Inputs/ext/offsetof-sys.c; echo END; } | %filecheck %s
// __builtin_offsetof with an index that is not an integer constant expression by C11 but that
// Clang evaluates: an integer constant expression in every context, silently.

struct T { int n; int a[4]; };
static const int i = 1;
static const int arr[] = {1};

X int a1[__builtin_offsetof(struct T, a[i])];
X enum { E = __builtin_offsetof(struct T, a[i]) };
_Static_assert(__builtin_offsetof(struct T, a[i]) == 8, "");
_Static_assert(__builtin_offsetof(struct T, a[i + 0]) == 8, "");
_Static_assert(__builtin_offsetof(struct T, a[i * 1]) == 8, "");
_Static_assert(__builtin_offsetof(struct T, a[(int)(i)]) == 8, "");
_Static_assert(__builtin_offsetof(struct T, a[(int)1.5]) == 8, "");
_Static_assert(__builtin_offsetof(struct T, a[arr[0]]) == 8, "");
X struct B { int b : __builtin_offsetof(struct T, a[i]); };
X _Alignas(__builtin_offsetof(struct T, a[i])) int al;
X int d[] = {[__builtin_offsetof(struct T, a[i])] = 1};
X int y = __builtin_offsetof(struct T, a[i]);
X int c = sizeof(int[__builtin_offsetof(struct T, a[i])]);
X int q[sizeof(char[__builtin_offsetof(struct T, a[i])])];
X int *np = 0 * __builtin_offsetof(struct T, a[i]);
int k = 1;
X int bad[__builtin_offsetof(struct T, a[k])];
_Static_assert(__builtin_offsetof(struct T, a[sizeof(int[i]) / 4]) == 8, "");
int j = 1;
int g(void);
static const volatile int v = 1;
static const double dd = 1.0;
_Static_assert(__builtin_offsetof(struct T, a[j]) == 8, "");
_Static_assert(__builtin_offsetof(struct T, a[(j, 1)]) == 8, "");
_Static_assert(__builtin_offsetof(struct T, a[(j++, 1)]) == 8, "");
_Static_assert(__builtin_offsetof(struct T, a[(j = 1)]) == 8, "");
_Static_assert(__builtin_offsetof(struct T, a[(g(), 1)]) == 8, "");
_Static_assert(__builtin_offsetof(struct T, a[v]) == 8, "");
_Static_assert(__builtin_offsetof(struct T, a[(int)dd]) == 8, "");
_Static_assert(__builtin_offsetof(struct T, a[1 / 0]) != 8, "");
X enum { E4 = __builtin_offsetof(struct T, a[1 ? 1 : j]) };
X int a4[0 ? __builtin_offsetof(struct T, a[j]) : 1];

// CHECK: BEGIN
// CHECK-NEXT: == default
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-21]]:15: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-20]]:7: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-20]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-16]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-16]]:48: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-17]]:48: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-17]]:49: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-17]]:50: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-17]]:48: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-17]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-16]]:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-17]]:49: note: division by zero
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-16]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: == -pedantic
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-35]]:15: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-34]]:7: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-34]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-30]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-30]]:48: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-31]]:48: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-31]]:49: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-31]]:50: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-31]]:48: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-31]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-30]]:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-31]]:49: note: division by zero
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-30]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: == -pedantic-errors
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-49]]:15: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-48]]:7: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-48]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-44]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-44]]:48: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-45]]:48: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-45]]:49: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-45]]:50: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-45]]:48: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-45]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-44]]:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-45]]:49: note: division by zero
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-44]]:7: error: variable length array folded to constant array as an extension
// CHECK-NEXT: == __extension__
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-63]]:15: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-62]]:7: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-62]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-58]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-58]]:48: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-59]]:48: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-59]]:49: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-59]]:50: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-59]]:48: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-59]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-58]]:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-59]]:49: note: division by zero
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-58]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: == system header
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-75]]:7: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-75]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-71]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-71]]:48: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-71]]:49: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-71]]:50: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-71]]:48: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-71]]:47: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-70]]:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}ext-offsetof.check.c:[[@LINE-71]]:49: note: division by zero
// CHECK-NEXT: END
