// RUN: { o() { echo "== $1"; shift; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(warning|error|note): '; }; echo BEGIN; o "default" -DX= %s; o "-pedantic" -DX= -pedantic %s; o "-pedantic-errors" -DX= -pedantic-errors %s; o "__extension__" -DX=__extension__ -pedantic %s; o "system header" -DX= -pedantic -isystem %S %S/Inputs/ext/enum-range-sys.c; echo END; } | %filecheck %s
// Enumeration constants beyond the range of int (GNU): Clang's warnings.

X enum E1 { A1 = 0x100000000 };
X enum E2 { A2 = 2147483648 };
X enum E3 { A3 = -2147483649 };
X enum E4 { A4 = 0x80000000 };
X enum E5 { A5 = 0xffffffffU };
X enum E6 { A6 = 0xffffffffffffffffULL };
X enum E7 { A7 = 2147483647, B7 };
X enum E8 { A8 = 0xffffffffU, B8 };
X enum E9 { A9 = 0x7fffffffffffffffL, B9 };
X enum E10 { A10 = 0xffffffffffffffffULL, B10 };
X enum E11 { A11 = -1, B11 = 0xffffffffffffffffULL };
X enum E12 { A12 = 0x100000000 };
X int s = sizeof(enum E12) + sizeof(A12);
X enum E13 { A13 = 1, B13 = 0x100000000 };

// CHECK: BEGIN
// CHECK-NEXT: == default
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-11]]:30: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-11]]:31: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-11]]:39: warning: incremented enumerator value 9223372036854775808 is not representable in the largest integer type
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-11]]:43: warning: incremented enumerator value 18446744073709551616 is not representable in the largest integer type
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-11]]:8: warning: enumeration values exceed range of largest integer
// CHECK-NEXT: == -pedantic
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-23]]:13: warning: ISO C restricts enumerator values to range of 'int' (4294967296 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-23]]:13: warning: ISO C restricts enumerator values to range of 'int' (2147483648 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-23]]:13: warning: ISO C restricts enumerator values to range of 'int' (-2147483649 is too small)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-23]]:13: warning: ISO C restricts enumerator values to range of 'int' (2147483648 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-23]]:13: warning: ISO C restricts enumerator values to range of 'int' (4294967295 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-23]]:13: warning: ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-23]]:30: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-23]]:13: warning: ISO C restricts enumerator values to range of 'int' (4294967295 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-24]]:31: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-24]]:13: warning: ISO C restricts enumerator values to range of 'int' (9223372036854775807 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-25]]:39: warning: incremented enumerator value 9223372036854775808 is not representable in the largest integer type
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-25]]:14: warning: ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-26]]:43: warning: incremented enumerator value 18446744073709551616 is not representable in the largest integer type
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-26]]:24: warning: ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-27]]:8: warning: enumeration values exceed range of largest integer
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-27]]:14: warning: ISO C restricts enumerator values to range of 'int' (4294967296 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-26]]:23: warning: ISO C restricts enumerator values to range of 'int' (4294967296 is too large)
// CHECK-NEXT: == -pedantic-errors
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-41]]:13: error: ISO C restricts enumerator values to range of 'int' (4294967296 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-41]]:13: error: ISO C restricts enumerator values to range of 'int' (2147483648 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-41]]:13: error: ISO C restricts enumerator values to range of 'int' (-2147483649 is too small)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-41]]:13: error: ISO C restricts enumerator values to range of 'int' (2147483648 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-41]]:13: error: ISO C restricts enumerator values to range of 'int' (4294967295 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-41]]:13: error: ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-41]]:30: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-41]]:13: error: ISO C restricts enumerator values to range of 'int' (4294967295 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-42]]:31: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-42]]:13: error: ISO C restricts enumerator values to range of 'int' (9223372036854775807 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-43]]:39: error: incremented enumerator value 9223372036854775808 is not representable in the largest integer type
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-43]]:14: error: ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-44]]:43: error: incremented enumerator value 18446744073709551616 is not representable in the largest integer type
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-44]]:24: error: ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-45]]:8: error: enumeration values exceed range of largest integer
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-45]]:14: error: ISO C restricts enumerator values to range of 'int' (4294967296 is too large)
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-44]]:23: error: ISO C restricts enumerator values to range of 'int' (4294967296 is too large)
// CHECK-NEXT: == __extension__
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-53]]:30: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-53]]:31: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-53]]:39: warning: incremented enumerator value 9223372036854775808 is not representable in the largest integer type
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-53]]:43: warning: incremented enumerator value 18446744073709551616 is not representable in the largest integer type
// CHECK-NEXT: {{.*}}ext-enum-range.check.c:[[@LINE-53]]:8: warning: enumeration values exceed range of largest integer
// CHECK-NEXT: == system header
// CHECK-NEXT: END
