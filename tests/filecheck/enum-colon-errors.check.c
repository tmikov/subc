// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What Clang 18 makes of a `:` after `enum E` in invalid code. In the type name of a `_Generic`
// association, the middle operand of a conditional operator and the declarator of a member it is
// never that of a fixed underlying type, but in parentheses that hold an expression or the type
// name of a cast, `sizeof`, `_Alignof` or `__typeof__` it is again. In a member it is one when a
// type specifier follows, or an undeclared identifier before a `{` or the `;` of a declaration of
// the enumeration alone.
// clang-format off
typedef int T; enum E { A } x; extern int v; extern __builtin_va_list list;

// The associations of _Generic.
int a1 = _Generic(x, enum U: 1, enum E: 3);
int a2 = _Generic(x, enum E: T, default: 3);
int a3 = _Generic(x, enum E: int, default: 3);
int a4 = _Generic(x, enum E: int { D }, default: 3);
int a5 = _Generic(x, enum: 1, default: 3);
int a6 = _Generic(x, enum G : int { G1 }: 1, default: 3);
int a7 = _Generic(x, enum : int { G2 }: 1, default: 3);
int a8 = _Generic(x, enum F2 { C2 } : T, default: 3);
int a9 = _Generic(x, enum E T: 1, default: 3);
int a10 = _Generic(x, enum { B1 } int: 1, default: 3);
int a11 = _Generic(x, enum E: , default: 3);
int a12 = _Generic(x, enum E
int: 1, default: 2);
int a13 = _Generic(x, enum { Z1 } 1: 2, default: 3);
int a14 = _Generic(x, enum E (*)(enum E : int): 3, default: 3);
int a15 = _Generic(x, struct { enum E2 : int { Z2 } f; }: 1, default: 3);
int a16 = _Generic(x, __typeof__(enum E : int): 1, enum E[sizeof(enum E : int)]: 4, default: 3);
int a17 = _Generic(enum E : int, enum E: 4, default: 3);
int a18 = _Generic(x, enum E: (enum E : int)1, default: 3);

// The middle operand of a conditional operator.
int b1 = 1 ? __builtin_types_compatible_p(enum E : int, int) : 2;
int b2 = 1 ? 2 : __builtin_types_compatible_p(enum E : int, int);
int b3 = 1 ? (__builtin_types_compatible_p(enum E : int, int)) : 2;
int b4 = 1 ? 0 ? 1 : __builtin_types_compatible_p(enum E : int, int) : 2;
int b5 = 1 ? sizeof(enum E : int) : 2;
int b6 = 1 ? (int){__builtin_types_compatible_p(enum E : int, int)} : 2;

// Members.
struct M1 { enum E : T; };
struct M2 { enum E : int m; };
struct M3 { enum E : const int; };
struct M4 { enum N1 : 3; };
struct M5 { enum : 3; };
struct M6 { enum E : int : 3; };
struct M7 { enum E : v; };
struct M8 { enum E : undeclared; };
struct M9 { const enum E : undeclared; };
struct M10 { enum N2 : undeclared { K1 } a; };
struct M11 { enum E : undeclared, a; };
struct M12 { enum E : undeclared int; };
struct M13 { enum E : undeclared v; };
struct M14 { enum E : int(3); };
struct M15 { enum E : T + 1; };
struct M16 { const enum N3 : int; };
struct M17 { enum E : struct M1; };
struct M18 { enum E : __typeof__(int); };
struct M19 { void (*f)(enum E : int); };
struct M20 { void (*f)(enum N4 : int { K2 } a); };
struct M21 { int a[sizeof(enum E : int)]; };
struct M22 { enum N5 : _Bool { K3 } a; };
struct M23 { enum E : { K4 } a; };
struct M24 { int a[sizeof(enum E : 3)]; };
struct M25 { int a : sizeof(enum { K5 } : 3); };
struct M26 { enum { K6 = sizeof(enum E : 3) } a; };
struct M27 { int a[sizeof(int (*)(enum N6 : 3))]; };

// The fixed underlying type where it is not allowed or not a type.
enum X1 : float c1; enum X2 : undeclared c2; enum X3 : 3 c3; enum X4 : int long char c4;
enum X5 : struct S c5; enum X6 : 3; enum X7 : ; enum X8 : int c8; const enum X9 : int;
int d1 = sizeof(enum X10 : float); int d2 = sizeof(enum X11 : undeclared);
int d3 = sizeof(enum X12 : );
int d4 = _Alignof(enum X13 : int); int d5 = (enum X14 : int)1; int d6 = (enum X15 : int){0};
int d7 = __builtin_types_compatible_p(int, enum X16 : int); __typeof__(enum X17 : int) d8;
int d9 = sizeof(__builtin_va_arg(list, enum X18 : int)); _Alignas(enum X19 : int) int d10;
int d11 = __builtin_offsetof(enum X20 : int, a);
int d12 = sizeof(enum X21 : __typeof__(enum X22 : int));
void p1(enum E : int); void p2(enum X23 : int a); void p3(enum E : 3);

// The type names that are operands of their own must have a type specifier.
_Alignas(const) int e1; int e2 = __builtin_types_compatible_p(const, int);
int e3 = _Generic(x, const: 1, default: 3);
int e4 = _Generic(const, int: 1); int e5 = __builtin_offsetof(const, a); int e6 = sizeof(const);

// CHECK: {{.*}}.c:13:22: error: type 'enum U' in generic association incomplete
// CHECK-NEXT: {{.*}}.c:14:30: error: unexpected type name 'T': expected expression
// CHECK-NEXT: {{.*}}.c:15:30: error: expected expression
// CHECK-NEXT: {{.*}}.c:16:30: error: expected expression
// CHECK-NEXT: {{.*}}.c:17:26: error: unnamed enumeration must be a definition
// CHECK-NEXT: {{.*}}.c:18:31: error: expected expression
// CHECK-NEXT: {{.*}}.c:19:27: error: unnamed enumeration must be a definition
// CHECK-NEXT: {{.*}}.c:20:39: error: unexpected type name 'T': expected expression
// CHECK-NEXT: {{.*}}.c:21:28: error: expected ':'
// CHECK-NEXT: {{.*}}.c:22:34: error: expected ';' after enum
// CHECK-NEXT: {{.*}}.c:22:34: error: expected ':'
// CHECK-NEXT: {{.*}}.c:22:38: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:23:31: error: expected expression
// CHECK-NEXT: {{.*}}.c:25:1: error: cannot combine with previous 'enum' declaration specifier
// CHECK-NEXT: {{.*}}.c:26:34: error: expected ';' after enum
// CHECK-NEXT: {{.*}}.c:26:34: error: expected ':'
// CHECK-NEXT: {{.*}}.c:26:35: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:27:41: error: expected ')'
// CHECK-NEXT: {{.*}}.c:27:33: note: to match this '('
// CHECK-NEXT: {{.*}}.c:28:42: error: expected expression
// CHECK-NEXT: {{.*}}.c:28:32: error: field has incomplete type 'enum E2'
// CHECK-NEXT: {{.*}}.c:28:37: note: forward declaration of 'enum E2'
// CHECK-NEXT: {{.*}}.c:29:41: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:29:73: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:29:52: warning: due to lvalue conversion of the controlling expression, association of type 'enum E[4]' will never be selected because it is of array type
// CHECK-NEXT: {{.*}}.c:30:27: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration{{$}}
// CHECK-NEXT: {{.*}}.c:31:39: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:34:50: error: expected ')'
// CHECK-NEXT: {{.*}}.c:34:42: note: to match this '('
// CHECK-NEXT: {{.*}}.c:35:54: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration{{$}}
// CHECK-NEXT: {{.*}}.c:36:51: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration{{$}}
// CHECK-NEXT: {{.*}}.c:37:58: error: expected ')'
// CHECK-NEXT: {{.*}}.c:37:50: note: to match this '('
// CHECK-NEXT: {{.*}}.c:38:28: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:39:56: error: expected ')'
// CHECK-NEXT: {{.*}}.c:39:48: note: to match this '('
// CHECK-NEXT: {{.*}}.c:42:18: error: enumeration previously declared with nonfixed underlying type
// CHECK-NEXT: {{.*}}.c:10:21: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:42:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:43:20: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:44:18: error: enumeration previously declared with nonfixed underlying type
// CHECK-NEXT: {{.*}}.c:10:21: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:44:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:45:13: error: field has incomplete type 'enum N1'
// CHECK-NEXT: {{.*}}.c:45:18: note: forward declaration of 'enum N1'
// CHECK-NEXT: {{.*}}.c:46:20: error: expected a type
// CHECK-NEXT: {{.*}}.c:46:20: error: unnamed enumeration must be a definition
// CHECK-NEXT: {{.*}}.c:47:20: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:48:22: error: expression is not an integer constant expression
// CHECK-NEXT: {{.*}}.c:49:22: error: unknown type name 'undeclared'
// CHECK-NEXT: {{.*}}.c:49:18: error: enumeration previously declared with nonfixed underlying type
// CHECK-NEXT: {{.*}}.c:10:21: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:49:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:50:28: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:51:24: error: unknown type name 'undeclared'
// CHECK-NEXT: {{.*}}.c:52:23: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:53:23: error: unknown type name 'undeclared'
// CHECK-NEXT: {{.*}}.c:53:19: error: enumeration previously declared with nonfixed underlying type
// CHECK-NEXT: {{.*}}.c:10:21: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:53:14: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:54:23: error: unknown type name 'undeclared'
// CHECK-NEXT: {{.*}}.c:55:23: error: expected expression
// CHECK-NEXT: {{.*}}.c:56:21: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:56:25: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:56:24: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:57:14: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:58:23: error: non-integral type 'struct M1' is an invalid underlying type
// CHECK-NEXT: {{.*}}.c:58:19: error: enumeration previously declared with nonfixed underlying type
// CHECK-NEXT: {{.*}}.c:10:21: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:58:14: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:59:19: error: enumeration previously declared with nonfixed underlying type
// CHECK-NEXT: {{.*}}.c:10:21: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:59:14: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:60:31: error: expected ')'
// CHECK-NEXT: {{.*}}.c:60:23: note: to match this '('
// CHECK-NEXT: {{.*}}.c:61:29: warning: declaration of 'enum N4' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:61:32: error: expected ')'
// CHECK-NEXT: {{.*}}.c:61:23: note: to match this '('
// CHECK-NEXT: {{.*}}.c:62:34: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:63:24: error: expected expression
// CHECK-NEXT: {{.*}}.c:63:14: error: field has incomplete type 'enum N5'
// CHECK-NEXT: {{.*}}.c:63:19: note: forward declaration of 'enum N5'
// CHECK-NEXT: {{.*}}.c:64:23: error: expected expression
// CHECK-NEXT: {{.*}}.c:65:34: error: expected ')'
// CHECK-NEXT: {{.*}}.c:65:26: note: to match this '('
// CHECK-NEXT: {{.*}}.c:66:41: error: expected ')'
// CHECK-NEXT: {{.*}}.c:66:28: note: to match this '('
// CHECK-NEXT: {{.*}}.c:67:42: error: expected a type
// CHECK-NEXT: {{.*}}.c:67:42: error: expected ')'
// CHECK-NEXT: {{.*}}.c:67:32: note: to match this '('
// CHECK-NEXT: {{.*}}.c:68:45: error: expected a type
// CHECK-NEXT: {{.*}}.c:68:40: warning: declaration of 'enum N6' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:68:45: error: expected ')'
// CHECK-NEXT: {{.*}}.c:68:34: note: to match this '('
// CHECK-NEXT: {{.*}}.c:71:9: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:71:11: error: non-integral type 'float' is an invalid underlying type
// CHECK-NEXT: {{.*}}.c:71:31: error: unknown type name 'undeclared'
// CHECK-NEXT: {{.*}}.c:71:56: error: expected a type
// CHECK-NEXT: {{.*}}.c:71:56: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:71:81: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:71:70: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:72:9: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:72:11: error: non-integral type 'struct S' is an invalid underlying type
// CHECK-NEXT: {{.*}}.c:72:34: error: expected a type
// CHECK-NEXT: {{.*}}.c:72:34: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:72:47: error: expected a type
// CHECK-NEXT: {{.*}}.c:72:57: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:72:67: warning: 'const' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:73:26: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:73:28: error: non-integral type 'float' is an invalid underlying type
// CHECK-NEXT: {{.*}}.c:73:63: error: unknown type name 'undeclared'
// CHECK-NEXT: {{.*}}.c:74:28: error: expected a type
// CHECK-NEXT: {{.*}}.c:75:28: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:75:55: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:75:83: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:76:53: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration{{$}}
// CHECK-NEXT: {{.*}}.c:76:81: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:77:49: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration{{$}}
// CHECK-NEXT: {{.*}}.c:77:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:77:76: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration{{$}}
// CHECK-NEXT: {{.*}}.c:78:39: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration{{$}}
// CHECK-NEXT: {{.*}}.c:78:11: error: offsetof requires struct, union, or class type, 'enum X20' invalid
// CHECK-NEXT: {{.*}}.c:79:49: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:79:27: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:79:29: error: non-integral type 'typeof(enum X22)' (aka 'enum X22') is an invalid underlying type
// CHECK-NEXT: {{.*}}.c:80:16: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:80:41: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:80:37: warning: declaration of 'enum X23' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:80:68: error: expected a type
// CHECK-NEXT: {{.*}}.c:80:68: error: expected ')'
// CHECK-NEXT: {{.*}}.c:80:58: note: to match this '('
// CHECK-NEXT: {{.*}}.c:83:15: error: expected a type
// CHECK-NEXT: {{.*}}.c:83:68: error: expected a type
// CHECK-NEXT: {{.*}}.c:84:27: error: expected a type
// CHECK-NEXT: {{.*}}.c:85:24: error: expected a type
// CHECK-NEXT: {{.*}}.c:85:68: error: expected a type
// CHECK-NEXT: {{.*}}.c:85:95: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: END
