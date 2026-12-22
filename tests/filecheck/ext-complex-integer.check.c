// RUN: { o() { echo "== $1"; shift; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(warning|error|note): '; }; echo BEGIN; o "default" -DX= %s; o "-pedantic" -DX= -pedantic %s; o "-pedantic-errors" -DX= -pedantic-errors %s; o "__extension__" -DX=__extension__ -pedantic %s; o "system header" -DX= -pedantic -isystem %S %S/Inputs/ext/complex-integer-sys.c; echo END; } | %filecheck %s
// Complex integer types (GNU): Clang's warning under -pedantic, at the `int` or `char` of the
// specifiers, and without a location when none is written (then in a system header too);
// silent in __extension__.

X _Complex unsigned long c1;
X _Complex long c2, c3;
X _Complex int c4;
X _Complex char c5;
X _Complex short c6;
X _Complex short int c7;
X _Complex unsigned c8;
X _Complex signed c9;
X _Complex long long c10;
X _Complex unsigned char c11;
X typedef _Complex long T;
T c12;
int c13 = sizeof(_Complex long) + X sizeof(_Complex long);
struct S { _Complex long m; } c14;
_Complex long f(_Complex long);

// CHECK: BEGIN
// CHECK-NEXT: == default
// CHECK-NEXT: == -pedantic
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-integer.check.c:[[@LINE-19]]:12: warning: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-integer.check.c:[[@LINE-19]]:12: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-integer.check.c:[[@LINE-19]]:18: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-integer.check.c:[[@LINE-19]]:21: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: == -pedantic-errors
// CHECK-NEXT: error: complex integer types are a GNU extension
// CHECK-NEXT: error: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-integer.check.c:[[@LINE-36]]:12: error: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-integer.check.c:[[@LINE-36]]:12: error: complex integer types are a GNU extension
// CHECK-NEXT: error: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-integer.check.c:[[@LINE-36]]:18: error: complex integer types are a GNU extension
// CHECK-NEXT: error: complex integer types are a GNU extension
// CHECK-NEXT: error: complex integer types are a GNU extension
// CHECK-NEXT: error: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-integer.check.c:[[@LINE-36]]:21: error: complex integer types are a GNU extension
// CHECK-NEXT: error: complex integer types are a GNU extension
// CHECK-NEXT: error: complex integer types are a GNU extension
// CHECK-NEXT: error: complex integer types are a GNU extension
// CHECK-NEXT: error: complex integer types are a GNU extension
// CHECK-NEXT: error: complex integer types are a GNU extension
// CHECK-NEXT: error: complex integer types are a GNU extension
// CHECK-NEXT: == __extension__
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: == system header
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: warning: complex integer types are a GNU extension
// CHECK-NEXT: END
