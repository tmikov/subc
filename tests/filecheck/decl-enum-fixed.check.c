// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; o --target=x86_64-linux-gnu -pedantic; o --target=aarch64-linux-gnu -pedantic-errors; echo END; } | %filecheck %s

// Enumerations with a fixed underlying type (Clang's extension in C, the macOS SDK's
// `enum E : uint64_t`): complete at the head, so that the enumeration has a size in its own body
// and a forward declaration declares a complete type; every constant has the underlying type
// (a typedef name kept); values the type cannot represent, an increment past it, redeclarations
// with another underlying type or without one, an underlying type that is not an integer type,
// and a fixed underlying type on a reference.
// clang-format off
typedef unsigned long long uint64_t;
typedef unsigned char uint8_t;
enum E : unsigned short;
_Static_assert(sizeof(enum E) == 2 && _Alignof(enum E) == 2, "a fixed forward declaration");
enum F : unsigned char { A = sizeof(enum F), B = sizeof(A) };
_Static_assert(A == 1 && B == 1 && sizeof(A) == 1, "complete in its own body");
typedef enum : uint64_t { M1 = 1, M2 = 1ULL << 40 } malloc_options_t;
_Static_assert(sizeof(malloc_options_t) == 8 && sizeof(M1) == 8 && M2 == 1ULL << 40, "uint64_t");
struct R { uint8_t a; enum : uint8_t { R1, R2 } b; enum : short { R3 } c; };
_Static_assert(sizeof(struct R) == 4, "a uint8_t enumeration in a record");
enum G : unsigned char { X = 256, Y = -1, Z };
_Static_assert(X == 0 && Y == 255 && Z == 0, "converted");
enum H : signed char { H1 = 127, H2 };
enum I : uint64_t { I1 = 0xffffffffffffffffULL, I2 };
enum E : int;
enum E : unsigned short { E1 };
enum J;
enum J : int { J1 };
enum K : int { K1 };
enum K;
enum K : long;
enum L : float { L1 };
_Static_assert(sizeof(enum L) == 4, "int after an error");
enum M : const int { M3 };
enum N : _Bool { N1, N2, N3 };
enum O : int x;
enum P : unsigned short p1;
typedef enum Q : long Q;
_Static_assert(sizeof(Q) == 8, "a typedef of a fixed enumeration");
enum S : int { S1 = sizeof(enum S) };
_Static_assert(sizeof(enum T1 : int) == 4, "in a type name");
enum U1 : __typeof__(enum U2 : int) { U3 };

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:20:26: error: enumerator value is not representable in the underlying type 'unsigned char'
// CHECK-NEXT: {{.*}}.c:20:43: error: enumerator value 256 is not representable in the underlying type 'unsigned char'
// CHECK-NEXT: {{.*}}.c:20:43: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:22:34: error: enumerator value 128 is not representable in the underlying type 'signed char'
// CHECK-NEXT: {{.*}}.c:22:34: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:23:49: error: enumerator value 18446744073709551616 is not representable in the underlying type 'uint64_t' (aka 'unsigned long long')
// CHECK-NEXT: {{.*}}.c:24:6: error: enumeration redeclared with different underlying type 'int' (was 'unsigned short')
// CHECK-NEXT: {{.*}}.c:12:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:27:6: error: enumeration previously declared with nonfixed underlying type
// CHECK-NEXT: {{.*}}.c:26:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:29:6: error: enumeration previously declared with fixed underlying type
// CHECK-NEXT: {{.*}}.c:28:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:30:6: error: enumeration redeclared with different underlying type 'long' (was 'int')
// CHECK-NEXT: {{.*}}.c:28:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:31:10: error: non-integral type 'float' is an invalid underlying type
// CHECK-NEXT: {{.*}}.c:34:26: error: enumerator value 2 is not representable in the underlying type '_Bool'
// CHECK-NEXT: {{.*}}.c:34:26: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:35:8: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:36:8: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:37:16: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:40:31: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:41:30: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:41:21: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:20:26: error: enumerator value is not representable in the underlying type 'unsigned char'
// CHECK-NEXT: {{.*}}.c:20:43: error: enumerator value 256 is not representable in the underlying type 'unsigned char'
// CHECK-NEXT: {{.*}}.c:20:43: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:22:34: error: enumerator value 128 is not representable in the underlying type 'signed char'
// CHECK-NEXT: {{.*}}.c:22:34: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:23:49: error: enumerator value 18446744073709551616 is not representable in the underlying type 'uint64_t' (aka 'unsigned long long')
// CHECK-NEXT: {{.*}}.c:24:6: error: enumeration redeclared with different underlying type 'int' (was 'unsigned short')
// CHECK-NEXT: {{.*}}.c:12:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:27:6: error: enumeration previously declared with nonfixed underlying type
// CHECK-NEXT: {{.*}}.c:26:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:29:6: error: enumeration previously declared with fixed underlying type
// CHECK-NEXT: {{.*}}.c:28:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:30:6: error: enumeration redeclared with different underlying type 'long' (was 'int')
// CHECK-NEXT: {{.*}}.c:28:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:31:10: error: non-integral type 'float' is an invalid underlying type
// CHECK-NEXT: {{.*}}.c:34:26: error: enumerator value 2 is not representable in the underlying type '_Bool'
// CHECK-NEXT: {{.*}}.c:34:26: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:35:8: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:36:8: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:37:16: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:40:31: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:41:30: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:41:21: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:12:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:14:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:16:14: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:18:28: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:18:57: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:20:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:20:26: error: enumerator value is not representable in the underlying type 'unsigned char'
// CHECK-NEXT: {{.*}}.c:20:43: error: enumerator value 256 is not representable in the underlying type 'unsigned char'
// CHECK-NEXT: {{.*}}.c:20:43: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:22:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:22:34: error: enumerator value 128 is not representable in the underlying type 'signed char'
// CHECK-NEXT: {{.*}}.c:22:34: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:23:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:23:49: error: enumerator value 18446744073709551616 is not representable in the underlying type 'uint64_t' (aka 'unsigned long long')
// CHECK-NEXT: {{.*}}.c:24:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:24:6: error: enumeration redeclared with different underlying type 'int' (was 'unsigned short')
// CHECK-NEXT: {{.*}}.c:12:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:25:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:26:6: warning: ISO C forbids forward references to 'enum' types
// CHECK-NEXT: {{.*}}.c:27:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:27:6: error: enumeration previously declared with nonfixed underlying type
// CHECK-NEXT: {{.*}}.c:26:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:28:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:29:6: error: enumeration previously declared with fixed underlying type
// CHECK-NEXT: {{.*}}.c:28:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:30:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:30:6: error: enumeration redeclared with different underlying type 'long' (was 'int')
// CHECK-NEXT: {{.*}}.c:28:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:31:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:31:10: error: non-integral type 'float' is an invalid underlying type
// CHECK-NEXT: {{.*}}.c:33:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:34:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:34:26: error: enumerator value 2 is not representable in the underlying type '_Bool'
// CHECK-NEXT: {{.*}}.c:34:26: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:35:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:35:8: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:36:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:36:8: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:37:16: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:37:16: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:39:8: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:40:31: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:40:31: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:41:30: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:41:30: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:41:21: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:41:9: warning: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:12:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:14:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:16:14: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:18:28: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:18:57: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:20:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:20:26: error: enumerator value is not representable in the underlying type 'unsigned char'
// CHECK-NEXT: {{.*}}.c:20:43: error: enumerator value 256 is not representable in the underlying type 'unsigned char'
// CHECK-NEXT: {{.*}}.c:20:43: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:22:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:22:34: error: enumerator value 128 is not representable in the underlying type 'signed char'
// CHECK-NEXT: {{.*}}.c:22:34: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:23:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:23:49: error: enumerator value 18446744073709551616 is not representable in the underlying type 'uint64_t' (aka 'unsigned long long')
// CHECK-NEXT: {{.*}}.c:24:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:24:6: error: enumeration redeclared with different underlying type 'int' (was 'unsigned short')
// CHECK-NEXT: {{.*}}.c:12:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:25:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:26:6: error: ISO C forbids forward references to 'enum' types
// CHECK-NEXT: {{.*}}.c:27:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:27:6: error: enumeration previously declared with nonfixed underlying type
// CHECK-NEXT: {{.*}}.c:26:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:28:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:29:6: error: enumeration previously declared with fixed underlying type
// CHECK-NEXT: {{.*}}.c:28:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:30:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:30:6: error: enumeration redeclared with different underlying type 'long' (was 'int')
// CHECK-NEXT: {{.*}}.c:28:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:31:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:31:10: error: non-integral type 'float' is an invalid underlying type
// CHECK-NEXT: {{.*}}.c:33:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:34:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:34:26: error: enumerator value 2 is not representable in the underlying type '_Bool'
// CHECK-NEXT: {{.*}}.c:34:26: warning: overflow in enumeration value
// CHECK-NEXT: {{.*}}.c:35:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:35:8: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:36:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:36:8: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:37:16: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:37:16: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:39:8: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:40:31: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:40:31: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:41:30: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{.*}}.c:41:30: error: non-defining declaration of enumeration with a fixed underlying type is only permitted as a standalone declaration; missing list of enumerators?
// CHECK-NEXT: {{.*}}.c:41:21: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:41:9: error: enumeration types with a fixed underlying type are a Clang extension
// CHECK-NEXT: {{^}}END{{$}}
