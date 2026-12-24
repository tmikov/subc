// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; o --target=x86_64-linux-gnu -pedantic-errors; echo END; } | %filecheck %s

// Enumerations as Clang 18 reports them, their constants typed as C23 and GCC 13 do (all `int`, or
// all of the enumeration's type if one does not fit): redefined constants (the one after a dropped
// constant starts again from 0), an empty enumeration, a trailing comma, values beyond `int` and
// the implicit `+1` past a type, forward references, `sizeof` of the enumeration in its own body,
// provisional types in the body (an expression that named a constant keeps them) and final ones,
// `packed`, `aligned`, `mode`, constants declared in parameters, and `overloadable` functions that
// an enumeration and its compatible type tell apart. Values and types on x86-64 Linux (LP64).
// clang-format off
enum E1 { A, B };
enum E2 { B, C };
enum E3 { D, D };
int C;
enum E4 { C4 = 5, B, D4 };
_Static_assert(C4 == 5 && D4 == 0, "after a dropped constant");
enum E5 {};
_Static_assert(sizeof(enum E5) == 4, "an empty enumeration");
enum F { F1, };
enum E6 { A6 = 0x80000000 };
enum F7 { B7 = 0x7fffffff, C7 };
enum G8 { D8 = -2147483649LL };
enum H9 { E9 = 0xffffffffffffffffULL };
enum I10 { F10 = 0x7fffffffffffffffLL, F11 };
enum I12 { G12 = 0xffffffffffffffffULL, G13 };
enum I14 { G14 = -1, G15 = 0xffffffffffffffffULL };
_Static_assert(sizeof(A6) == 4 && A6 - A6 - 1 > 0, "unsigned int");
_Static_assert(sizeof(C7) == 4 && C7 - C7 - 1 > 0 && B7 - B7 - 1 > 0, "unsigned int, both");
_Static_assert(sizeof(D8) == 8 && sizeof(enum G8) == 8, "long");
_Static_assert(sizeof(E9) == 8 && E9 - E9 - 1 > 0, "unsigned long");
_Static_assert(sizeof(F11) == 8 && F11 < 0, "wrapped");
_Static_assert(G13 == 0, "wrapped");
enum E15 { A15 = 1, B15 = A15 + 1, C15 = sizeof(enum E15) };
enum E16 { A16 = 0xffffffffU, B16 = sizeof(A16), C16 = 0x100000000UL };
_Static_assert(B16 == 4 && sizeof(A16) == 8 && sizeof(C16) == 8, "provisional, then final");
enum E17 { A17 = -1, B17 = 0xffffffffU, C17 = sizeof(B17) };
_Static_assert(C17 == 4 && sizeof(B17) == 8 && B17 > 0, "unsigned int, then long");
enum E18 { A18 = 1 } __attribute__((packed));
enum __attribute__((packed)) E19 { A19 = 300 };
enum __attribute__((__packed__)) E20 { A20 = -129 };
_Static_assert(sizeof(enum E18) == 1 && sizeof(enum E19) == 2 && sizeof(enum E20) == 2, "packed");
_Static_assert(sizeof(A18) == 4, "the constants of a packed enumeration are int");
struct P21 { char c; enum E18 e; };
_Static_assert(sizeof(struct P21) == 2, "a packed enumeration in a record");
enum E22 { A22, B22 = 200 } __attribute__((mode(QI)));
_Static_assert(sizeof(enum E22) == 1 && sizeof(A22) == 4, "mode");
enum E23 { A23 = 2 + 3 * 4, B23 = (A23 << 2) | 1, C23 = ~0, D23 = 'a', E23 = (char)300 };
_Static_assert(A23 == 14 && B23 == 57 && C23 == -1 && D23 == 97 && E23 == 44, "expressions");
void f24(enum { A24, B24 } e);
enum E25 { A25 = (int)2.5, B25 = 1 ? 2 : 3 };
enum E26 { A26 } __attribute__((unused, deprecated, foo));
enum E27 { A27 __attribute__((deprecated)), B27 __attribute__((bar)) = 3 };
enum E28 { A28 };
void f29(enum E28) __attribute__((overloadable));
void f29(unsigned int) __attribute__((overloadable));
void f29(enum E28) __attribute__((overloadable));
void f30(enum E28);
void f30(unsigned int);
enum E31 { A31 = 0x100000000UL, B31 = sizeof(A31), C31 = -1 };
_Static_assert(B31 == 8 && sizeof(A31) == 8, "a provisional unsigned long");
enum E32 { A32 = 1.5, B32 };
_Static_assert(A32 == 0 && B32 == 1, "after an error, the value is implicit");
enum __attribute__((mode(QI))) E33 { A33 = 300, B33 = sizeof(enum E33), C33 };
_Static_assert(A33 == 44 && B33 == 1 && C33 == 2 && sizeof(A33) == 4, "mode after enum");
enum __attribute__((mode(HI))) E34 { A34 = 0x7fff, B34 };
_Static_assert(sizeof(B34) == 4 && sizeof(enum E34) == 2, "an implicit value past the mode");
enum { A35 } e35; float e35;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:12:11: error: redefinition of enumerator 'B'
// CHECK-NEXT: {{.*}}.c:11:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:14: error: redefinition of enumerator 'D'
// CHECK-NEXT: {{.*}}.c:13:11: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:5: error: redefinition of 'C' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:12:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:19: error: redefinition of enumerator 'B'
// CHECK-NEXT: {{.*}}.c:11:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:10: error: use of empty enum
// CHECK-NEXT: {{.*}}.c:21:28: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:24:40: warning: incremented enumerator value 9223372036854775808 is not representable in the largest integer type
// CHECK-NEXT: {{.*}}.c:25:41: warning: incremented enumerator value 18446744073709551616 is not representable in the largest integer type
// CHECK-NEXT: {{.*}}.c:26:6: warning: enumeration values exceed range of largest integer
// CHECK-NEXT: {{.*}}.c:33:42: error: invalid application of 'sizeof' to an incomplete type 'enum E15'
// CHECK-NEXT: {{.*}}.c:33:6: note: definition of 'enum E15' is not complete until the closing '}'
// CHECK-NEXT: {{.*}}.c:49:10: warning: declaration of 'enum (unnamed at {{.*}}:49:10)' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:51:53: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:52:64: warning: unknown attribute 'bar' ignored
// CHECK-NEXT: {{.*}}.c:61:18: error: integer constant expression must have integer type, not 'double'
// CHECK-NEXT: {{.*}}.c:63:38: error: enumerator value is not representable in the underlying type 'signed char'
// CHECK-NEXT: {{.*}}.c:65:52: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:67:25: error: redefinition of 'e35' with a different type: 'float' vs 'enum (unnamed enum at {{.*}}:67:1)'
// CHECK-NEXT: {{.*}}.c:67:14: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:12:11: error: redefinition of enumerator 'B'
// CHECK-NEXT: {{.*}}.c:11:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:14: error: redefinition of enumerator 'D'
// CHECK-NEXT: {{.*}}.c:13:11: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:5: error: redefinition of 'C' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:12:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:19: error: redefinition of enumerator 'B'
// CHECK-NEXT: {{.*}}.c:11:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:10: error: use of empty enum
// CHECK-NEXT: {{.*}}.c:20:11: warning: ISO C restricts enumerator values to range of 'int' (2147483648 is too large)
// CHECK-NEXT: {{.*}}.c:21:28: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:22:11: warning: ISO C restricts enumerator values to range of 'int' (-2147483649 is too small)
// CHECK-NEXT: {{.*}}.c:23:11: warning: ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large)
// CHECK-NEXT: {{.*}}.c:24:12: warning: ISO C restricts enumerator values to range of 'int' (9223372036854775807 is too large)
// CHECK-NEXT: {{.*}}.c:24:40: warning: incremented enumerator value 9223372036854775808 is not representable in the largest integer type
// CHECK-NEXT: {{.*}}.c:25:12: warning: ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large)
// CHECK-NEXT: {{.*}}.c:25:41: warning: incremented enumerator value 18446744073709551616 is not representable in the largest integer type
// CHECK-NEXT: {{.*}}.c:26:22: warning: ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large)
// CHECK-NEXT: {{.*}}.c:26:6: warning: enumeration values exceed range of largest integer
// CHECK-NEXT: {{.*}}.c:33:42: error: invalid application of 'sizeof' to an incomplete type 'enum E15'
// CHECK-NEXT: {{.*}}.c:33:6: note: definition of 'enum E15' is not complete until the closing '}'
// CHECK-NEXT: {{.*}}.c:34:12: warning: ISO C restricts enumerator values to range of 'int' (4294967295 is too large)
// CHECK-NEXT: {{.*}}.c:34:50: warning: ISO C restricts enumerator values to range of 'int' (4294967296 is too large)
// CHECK-NEXT: {{.*}}.c:36:22: warning: ISO C restricts enumerator values to range of 'int' (4294967295 is too large)
// CHECK-NEXT: {{.*}}.c:49:10: warning: declaration of 'enum (unnamed at {{.*}}:49:10)' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:51:53: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:52:64: warning: unknown attribute 'bar' ignored
// CHECK-NEXT: {{.*}}.c:59:12: warning: ISO C restricts enumerator values to range of 'int' (4294967296 is too large)
// CHECK-NEXT: {{.*}}.c:61:18: error: integer constant expression must have integer type, not 'double'
// CHECK-NEXT: {{.*}}.c:63:38: error: enumerator value is not representable in the underlying type 'signed char'
// CHECK-NEXT: {{.*}}.c:65:52: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:67:25: error: redefinition of 'e35' with a different type: 'float' vs 'enum (unnamed enum at {{.*}}:67:1)'
// CHECK-NEXT: {{.*}}.c:67:14: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:12:11: error: redefinition of enumerator 'B'
// CHECK-NEXT: {{.*}}.c:11:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:14: error: redefinition of enumerator 'D'
// CHECK-NEXT: {{.*}}.c:13:11: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:5: error: redefinition of 'C' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:12:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:19: error: redefinition of enumerator 'B'
// CHECK-NEXT: {{.*}}.c:11:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:10: error: use of empty enum
// CHECK-NEXT: {{.*}}.c:20:11: error: ISO C restricts enumerator values to range of 'int' (2147483648 is too large)
// CHECK-NEXT: {{.*}}.c:21:28: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:22:11: error: ISO C restricts enumerator values to range of 'int' (-2147483649 is too small)
// CHECK-NEXT: {{.*}}.c:23:11: error: ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large)
// CHECK-NEXT: {{.*}}.c:24:12: error: ISO C restricts enumerator values to range of 'int' (9223372036854775807 is too large)
// CHECK-NEXT: {{.*}}.c:24:40: error: incremented enumerator value 9223372036854775808 is not representable in the largest integer type
// CHECK-NEXT: {{.*}}.c:25:12: error: ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large)
// CHECK-NEXT: {{.*}}.c:25:41: error: incremented enumerator value 18446744073709551616 is not representable in the largest integer type
// CHECK-NEXT: {{.*}}.c:26:22: error: ISO C restricts enumerator values to range of 'int' (18446744073709551615 is too large)
// CHECK-NEXT: {{.*}}.c:26:6: error: enumeration values exceed range of largest integer
// CHECK-NEXT: {{.*}}.c:33:42: error: invalid application of 'sizeof' to an incomplete type 'enum E15'
// CHECK-NEXT: {{.*}}.c:33:6: note: definition of 'enum E15' is not complete until the closing '}'
// CHECK-NEXT: {{.*}}.c:34:12: error: ISO C restricts enumerator values to range of 'int' (4294967295 is too large)
// CHECK-NEXT: {{.*}}.c:34:50: error: ISO C restricts enumerator values to range of 'int' (4294967296 is too large)
// CHECK-NEXT: {{.*}}.c:36:22: error: ISO C restricts enumerator values to range of 'int' (4294967295 is too large)
// CHECK-NEXT: {{.*}}.c:49:10: warning: declaration of 'enum (unnamed at {{.*}}:49:10)' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:51:53: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:52:64: warning: unknown attribute 'bar' ignored
// CHECK-NEXT: {{.*}}.c:59:12: error: ISO C restricts enumerator values to range of 'int' (4294967296 is too large)
// CHECK-NEXT: {{.*}}.c:61:18: error: integer constant expression must have integer type, not 'double'
// CHECK-NEXT: {{.*}}.c:63:38: error: enumerator value is not representable in the underlying type 'signed char'
// CHECK-NEXT: {{.*}}.c:65:52: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:67:25: error: redefinition of 'e35' with a different type: 'float' vs 'enum (unnamed enum at {{.*}}:67:1)'
// CHECK-NEXT: {{.*}}.c:67:14: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
