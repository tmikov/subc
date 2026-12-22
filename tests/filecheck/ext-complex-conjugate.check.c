// RUN: { o() { echo "== $1"; shift; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(warning|error|note): '; }; echo BEGIN; o "default" -DX= %s; o "-pedantic" -DX= -pedantic %s; o "-pedantic-errors" -DX= -pedantic-errors %s; o "__extension__" -DX=__extension__ -pedantic %s; o "system header" -DX= -pedantic -isystem %S %S/Inputs/ext/complex-conjugate-sys.c; echo END; } | %filecheck %s
// `~` on a complex value is its conjugate (GNU), a constant in a static initializer, also of a
// compound literal; Clang's warning under -pedantic, silent in __extension__.

X _Complex double z1 = ~(_Complex double){1};
X _Complex double z2 = ~(_Complex double)1.0;
X _Complex double z3 = ~(_Complex double){1, 2};
X _Complex double z4 = -(_Complex double){1};
X _Complex double z5 = +(_Complex double){1};
X _Complex double z6 = (_Complex double){1} + 1;
X _Complex double z7 = ~(_Complex double){1} + 1;
X _Complex double z8 = ~~(_Complex double){1};
X _Complex float z9 = (_Complex double){1};
X _Complex double z10[] = {~(_Complex double){1}};
X struct S { _Complex double m; } z11 = {~(_Complex double){1}};
X _Complex double z12 = ~(_Complex double){};
_Static_assert(~(_Complex double){1} == 1, "");
_Static_assert(~(_Complex double){1, 2} != 1, "");
X enum { E1 = (int)~(_Complex double){3} };
_Static_assert(E1 == 3, "");
X double d1 = (double)~(_Complex double){1};
X int i1 = ~(_Complex double){1};
X int a5[(int)(_Complex double){2}];
X _Complex double z13 = -(_Complex double){ (_Complex double){1, 2} };
X _Complex int z14 = ~(_Complex int){1};
struct W { _Complex double m; };
X _Complex double z15 = -((struct W){{1, 2}}).m;
X _Complex double z16 = -((_Complex double[]){{1, 2}})[0];

// CHECK: BEGIN
// CHECK-NEXT: == default
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-9]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-5]]:25: error: initializer element is not a compile-time constant
// CHECK-NEXT: == -pedantic
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-30]]:24: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-30]]:24: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-30]]:42: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-31]]:24: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-28]]:24: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-28]]:25: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-29]]:24: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-28]]:28: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-28]]:42: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-28]]:43: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-29]]:25: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-29]]:16: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-30]]:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-30]]:34: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-31]]:16: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-32]]:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-32]]:20: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-33]]:15: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-32]]:23: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-32]]:12: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-32]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-32]]:62: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-32]]:12: warning: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-33]]:33: warning: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-34]]:22: warning: ISO C does not support '~' for complex conjugation of '_Complex int'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-33]]:38: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-33]]:47: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-34]]:25: error: initializer element is not a compile-time constant
// CHECK-NEXT: == -pedantic-errors
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-59]]:24: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-59]]:24: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-59]]:42: error: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-60]]:24: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-57]]:24: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-57]]:25: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-58]]:24: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-57]]:28: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-57]]:42: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-57]]:43: error: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-58]]:25: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-58]]:16: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-59]]:16: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-59]]:34: error: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-60]]:16: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-61]]:16: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-61]]:20: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-62]]:15: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-61]]:23: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-61]]:12: error: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-61]]:7: error: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-61]]:62: error: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-61]]:12: error: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-62]]:33: error: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-63]]:22: error: ISO C does not support '~' for complex conjugation of '_Complex int'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-62]]:38: error: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-62]]:47: error: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-63]]:25: error: initializer element is not a compile-time constant
// CHECK-NEXT: == __extension__
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-76]]:16: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-77]]:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-77]]:34: warning: complex initialization specifying real and imaginary components is an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-78]]:16: warning: ISO C does not support '~' for complex conjugation of '_Complex double'
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-79]]:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-75]]:7: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-71]]:25: error: initializer element is not a compile-time constant
// CHECK-NEXT: == system header
// CHECK-NEXT: {{.*}}ext-complex-conjugate.check.c:[[@LINE-73]]:25: error: initializer element is not a compile-time constant
// CHECK-NEXT: END
