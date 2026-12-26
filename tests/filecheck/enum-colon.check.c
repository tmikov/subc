// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A `:` after `enum E` that Clang 18 accepts: the end of a type name in `_Generic`, a bit-field, or
// the fixed underlying type that is Clang's extension, which `-pedantic` alone reports.
// clang-format off
typedef int T; typedef enum E { A, W = 3 } Ty; enum E x;

// The associations of _Generic.
_Static_assert(_Generic(x, enum E: 1, default: 2) == 1, "first");
_Static_assert(_Generic(x, default: 2, enum E: 1) == 1, "last");
_Static_assert(_Generic(x, const enum E: 1, enum E: 3) == 3, "qualified before");
_Static_assert(_Generic(x, enum E const: 1, enum E: 3) == 3, "qualified after");
_Static_assert(_Generic(&x, enum E *: 1, enum E: 3) == 1, "a pointer");
_Static_assert(_Generic(x, enum { B }: 1, default: 3) == 3, "an anonymous enumeration");
_Static_assert(_Generic(x, enum F { C }: 1, enum E: 3) == 3, "an enumeration");
_Static_assert(_Generic(x, enum E: (int)1, default: 3) == 1, "a cast");
_Static_assert(_Generic(x, enum E: (T)1, default: 3) == 1, "a cast to a typedef name");
_Static_assert(_Generic(x, enum E: sizeof(int), default: 3) == 4, "sizeof");
_Static_assert(_Generic(x, enum E: _Generic(x, enum E: 5), int: 2) == 5, "one in the other");
_Static_assert(_Generic(x, enum E __attribute__((unused)): 1, default: 3) == 1, "an attribute");
_Static_assert(_Generic(x, __typeof__(enum E): 1, default: 3) == 1, "__typeof__");
_Static_assert(_Generic(x, enum E
                        : 1, default: 3) == 1, "the colon on the next line");
_Static_assert(_Generic(x, enum F2 { C2 }
                        : 1, default: 3) == 3, "after a definition too");
_Static_assert(_Generic(x, enum E[2]: 1, enum E (*)(enum E): 3, default: 2) == 2, "derived types");
_Static_assert(_Generic(enum E, enum E: 1, default: 2) == 1, "a type as the first operand");
_Static_assert(_Generic(x, struct { enum E e : 3; enum E : 3; }: 1, default: 3) == 3, "widths");
_Static_assert(_Generic(x, __typeof__(enum F3 : char { C3 }): 1, default: 3) == 3, "in __typeof__");
_Static_assert(_Generic(x, enum E: (enum F4 : char { C4 })1, default: 3) == 1, "after the colon");
_Static_assert(1 ? _Generic(x, enum E: 1) : 2, "in a conditional operator");
_Static_assert(1 ? sizeof(enum F5 : char { C5 }) == 1 : 2, "in parentheses in it");
_Static_assert(0 ? 1 : __builtin_types_compatible_p(enum F6 : char { C6 }, int) + 1, "after it");

// Bit-fields.
struct S1 { enum E e : 3; enum E : 3; enum E : A + 1; enum E g : W; };
struct S2 { enum E : sizeof(int); enum E : _Alignof(int); enum E : __alignof__(int); };
struct S3 { enum E : (int)3; enum E : (T)3; enum E : (3); enum E : +3; enum E : __extension__ 3; };
struct S4 { const enum E : 3; enum E const : 3; enum E : _Generic(1, int: 3); enum E : W, a : 2; };
struct S5 { enum { Q1 } : 3; enum Q { Q2 } : 2; enum E __attribute__((unused)) : 3; Ty : 3; };

// The fixed underlying type.
enum E1 : int { A1 }; enum E2 : int; enum E3 : T { A3 } x3; enum : unsigned char { A4 } x4;
const enum E5 : int { A5 } x5; __extension__ enum E6 : int { A6 };
int s1 = sizeof(enum E7 : char { A7 }); int c1 = (enum E8 : int { A8 })1;
void p1(enum P1 : int { A2 } x);
struct S6 { enum E9 : int { A9 } a; enum E10 : T { A10 } b : 3; enum : int { A11 } c; int d; };
struct S7 { int a; enum E12 : unsigned short { A12 };
            enum E13 : char; enum E14 : int { A14 } : 3; };
struct S8 { const enum E15 : int { A15 } k; enum E16 : const int { A16 } l; enum E17 : T; };

// CHECK: {{.*}}.c:11:34: warning: due to lvalue conversion of the controlling expression, association of type 'const enum E' will never be selected because it is qualified
// CHECK-NEXT: {{.*}}.c:12:28: warning: due to lvalue conversion of the controlling expression, association of type 'const enum E' will never be selected because it is qualified
// CHECK-NEXT: {{.*}}.c:20:50: warning: 'unused' attribute ignored when parsing type
// CHECK-NEXT: {{.*}}.c:26:28: warning: due to lvalue conversion of the controlling expression, association of type 'enum E[2]' will never be selected because it is of array type
// CHECK-NEXT: {{.*}}.c:27:25: warning: passing a type argument as the first operand to '_Generic' is a Clang extension
// CHECK-NEXT: {{.*}}.c:29:47: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:30:45: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:32:35: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:33:61: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:37:1: warning: struct without named members is a GNU extension
// CHECK-NEXT: {{.*}}.c:38:1: warning: struct without named members is a GNU extension
// CHECK-NEXT: {{.*}}.c:40:1: warning: struct without named members is a GNU extension
// CHECK-NEXT: {{.*}}.c:43:9: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:43:31: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:43:46: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:43:66: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:44:15: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:45:25: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:45:59: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:46:17: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:46:14: warning: declaration of 'enum P1' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:47:21: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:47:46: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:47:70: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:48:29: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:48:20: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:49:22: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:49:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:49:39: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:50:28: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:50:54: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:50:86: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:50:77: warning: declaration does not declare anything
// CHECK-NEXT: END
