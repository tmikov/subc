// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=arm64-apple-macos -pedantic; echo END; } | %filecheck %s

// `transparent_union` as Clang 18 takes it: a parameter of a transparent union type is
// compatible with one of the type of any of its members, and the composite type takes the
// member's type; Clang's checks of the union, each of which drops the attribute; the attribute
// after the keyword of a definition, after its closing brace, on a typedef, on a declaration
// that is not a definition (where Clang reports it twice), on a structure and an enumeration.
// clang-format off
typedef union __attribute__((transparent_union)) U { int x; float f; } U;
void f1(U); void f1(int);
void f2(int); void f2(U);
void f3(U); void f3(float);
void f4(U); void f4(long);
void f5(U); void f5(int); void f5(float);
void f6(U); void f6(int); void f6(U);
void f7(const U); void f7(int);
void f8(U); void f8(const int);
void f9(U *); void f9(int *);
void f10(U); void f10();
typedef union { int *p; const int *q; } V __attribute__((transparent_union));
void g1(V); void g1(int *);
void g2(V); void g2(const int *);
union W { int x; long f; } __attribute__((transparent_union));
void g3(union W); void g3(int);
union X {} __attribute__((transparent_union));
union Y { float f; int x; } __attribute__((transparent_union));
union Z { int x; char c; } __attribute__((transparent_union));
union Q;
union __attribute__((transparent_union)) Q2;
typedef union Q Q3 __attribute__((transparent_union));
union R { char c[3]; short s; } __attribute__((transparent_union));
union S0 { int x; struct { int a; } s; } __attribute__((transparent_union));
union __attribute__((transparent_union)) T1 { double d; };
union T2 { long double d; int x; } __attribute__((transparent_union));
union __attribute__((transparent_union)) Q4;
union Q4 { int x;
float f;
};
void k1(union Q4);
void k1(int);
union A1 { int x; struct __attribute__((packed)) { int a; } s; } __attribute__((transparent_union));
typedef union { int x; } U5 __attribute__((transparent_union)); void k2(U5); void k2(int);
union B { int x;
} __attribute__((transparent_union));
typedef union B B1 __attribute__((transparent_union));
union __attribute__((transparent_union)) Q6 *p6;
union C { int x;
unsigned u;
} __attribute__((transparent_union));
void k3(union C);
void k3(unsigned);
void k4(union C);
void k4(long);
union D { int x;
} __attribute__((transparent_union));
union D2 { union D d;
int y;
} __attribute__((transparent_union));
union E { int x; } __attribute__((transparent_union, transparent_union));
union F { int x : 3; int y; } __attribute__((transparent_union));
union G { int x; } __attribute__((transparent_union(1)));
typedef int I __attribute__((transparent_union));
enum __attribute__((transparent_union)) E1;
union Q7; union __attribute__((transparent_union)) Q7 *p7;
union R2 { int x; }; union __attribute__((transparent_union)) R2 *r2;
union __attribute__((transparent_union)) R2;
struct __attribute__((transparent_union)) S1 { int x; };
union __attribute__((transparent_union, transparent_union)) U2;
union __attribute__((transparent_union(1))) U3;
struct __attribute__((transparent_union)) S2;
union __attribute__((transparent_union)) T3 { double d; int z:0; } __attribute__((foo));
struct __attribute__((transparent_union)) S3 { int x:0; } __attribute__((bar));
union __attribute__((transparent_union)) T4 { int a; } __attribute__((transparent_union));
union __attribute__((transparent_union)) T5 { int a; }; void k5(union T5); void k5(int);
union __attribute__((transparent_union)) T6 { double a; } __attribute__((transparent_union));
union __attribute__((transparent_union(2))) T7 { double a; };
union T8 { double a; } __attribute__((transparent_union, transparent_union));
union __attribute__((transparent_union)) T9 { } __attribute__((foo));
struct __attribute__((transparent_union)) S4 { };
union __attribute__((transparent_union)) T10 { int a[]; };
union __attribute__((transparent_union)) T11 { struct Inc *p; char c; };
struct Inc2; union __attribute__((transparent_union)) T12 { struct Inc2 i; int x; };
typedef int I8 __attribute__((aligned(8)));
union A3 { int x; I8 y; } __attribute__((transparent_union));
union A4 { int x; _Alignas(8) int y; } __attribute__((transparent_union));
union A5 { I8 x; int y; } __attribute__((transparent_union)); void k6(union A5); void k6(int);
union A6 { int x; int y __attribute__((aligned(16))); } __attribute__((transparent_union));
union A7 { _Complex double c; int x; } __attribute__((transparent_union));
union A8 { _Complex int c; long long x; } __attribute__((transparent_union));
union A9 { int x;
struct { int a;
};
} __attribute__((transparent_union));
void k7(union A9);
void k7(int);
union A10 { struct { int a;
};
int x;
} __attribute__((transparent_union));
void k8(union A10);
void k8(int);

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:13:18: error: conflicting types for 'f4'
// CHECK-NEXT: {{.*}}.c:13:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:14:32: error: conflicting types for 'f5'
// CHECK-NEXT: {{.*}}.c:14:18: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:18:20: error: conflicting types for 'f9'
// CHECK-NEXT: {{.*}}.c:18:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:19:19: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration
// CHECK-NEXT: {{.*}}.c:19:6: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:23:23: warning: size of field 'f' (64 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:23:15: note: size of first field is 32 bits
// CHECK-NEXT: {{.*}}.c:24:24: error: conflicting types for 'g3'
// CHECK-NEXT: {{.*}}.c:24:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:25:27: warning: transparent union definition must contain at least one field; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:26:17: warning: first field of a transparent union cannot have floating point type 'float'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:27:23: warning: size of field 'c' (8 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:27:15: note: size of first field is 32 bits
// CHECK-NEXT: {{.*}}.c:29:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:29:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:30:35: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:31:28: warning: size of field 's' (16 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:31:16: note: size of first field is 24 bits
// CHECK-NEXT: {{.*}}.c:33:54: warning: first field of a transparent union cannot have floating point type 'double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:34:24: warning: first field of a transparent union cannot have floating point type 'long double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:35:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:35:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:40:6: error: conflicting types for 'k1'
// CHECK-NEXT: {{.*}}.c:39:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:46:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:46:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:53:6: error: conflicting types for 'k4'
// CHECK-NEXT: {{.*}}.c:52:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:61:35: error: 'transparent_union' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:62:30: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:63:21: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:64:32: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:64:32: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:65:43: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:65:43: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:66:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:66:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:67:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:67:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:68:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:68:41: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:68:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:69:22: error: 'transparent_union' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:69:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:70:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:70:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:71:61: error: named bit-field 'z' has zero width
// CHECK-NEXT: {{.*}}.c:71:83: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:71:54: warning: first field of a transparent union cannot have floating point type 'double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:72:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:72:52: error: named bit-field 'x' has zero width
// CHECK-NEXT: {{.*}}.c:72:74: warning: unknown attribute 'bar' ignored
// CHECK-NEXT: {{.*}}.c:72:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:75:54: warning: first field of a transparent union cannot have floating point type 'double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:75:54: warning: first field of a transparent union cannot have floating point type 'double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:76:22: error: 'transparent_union' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:76:57: warning: first field of a transparent union cannot have floating point type 'double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:77:19: warning: first field of a transparent union cannot have floating point type 'double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:77:19: warning: first field of a transparent union cannot have floating point type 'double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:78:64: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:78:22: warning: transparent union definition must contain at least one field; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:79:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:79:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:80:52: error: flexible array member 'a' in a union is not allowed
// CHECK-NEXT: {{.*}}.c:81:68: warning: size of field 'c' (8 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:81:60: note: size of first field is 64 bits
// CHECK-NEXT: {{.*}}.c:82:73: error: field has incomplete type 'struct Inc2'
// CHECK-NEXT: {{.*}}.c:82:8: note: forward declaration of 'struct Inc2'
// CHECK-NEXT: {{.*}}.c:84:22: warning: alignment of field 'y' (64 bits) does not match the alignment of the first field in transparent union; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:84:16: note: alignment of first field is 32 bits
// CHECK-NEXT: {{.*}}.c:88:28: warning: first field of a transparent union cannot have floating point type '_Complex double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:89:38: warning: alignment of field 'x' (64 bits) does not match the alignment of the first field in transparent union; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:89:25: note: alignment of first field is 32 bits
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:13:18: error: conflicting types for 'f4'
// CHECK-NEXT: {{.*}}.c:13:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:14:32: error: conflicting types for 'f5'
// CHECK-NEXT: {{.*}}.c:14:18: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:18:20: error: conflicting types for 'f9'
// CHECK-NEXT: {{.*}}.c:18:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:19:22: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:19:19: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration
// CHECK-NEXT: {{.*}}.c:19:6: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:23:23: warning: size of field 'f' (64 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:23:15: note: size of first field is 32 bits
// CHECK-NEXT: {{.*}}.c:24:24: error: conflicting types for 'g3'
// CHECK-NEXT: {{.*}}.c:24:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:25:27: warning: transparent union definition must contain at least one field; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:25:1: warning: empty union is a GNU extension
// CHECK-NEXT: {{.*}}.c:26:17: warning: first field of a transparent union cannot have floating point type 'float'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:27:23: warning: size of field 'c' (8 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:27:15: note: size of first field is 32 bits
// CHECK-NEXT: {{.*}}.c:29:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:29:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:30:35: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:31:28: warning: size of field 's' (16 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:31:16: note: size of first field is 24 bits
// CHECK-NEXT: {{.*}}.c:33:54: warning: first field of a transparent union cannot have floating point type 'double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:34:24: warning: first field of a transparent union cannot have floating point type 'long double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:35:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:35:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:40:6: error: conflicting types for 'k1'
// CHECK-NEXT: {{.*}}.c:39:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:46:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:46:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:53:6: error: conflicting types for 'k4'
// CHECK-NEXT: {{.*}}.c:52:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:61:35: error: 'transparent_union' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:62:30: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:63:41: warning: ISO C forbids forward references to 'enum' types
// CHECK-NEXT: {{.*}}.c:63:21: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:64:32: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:64:32: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:65:43: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:65:43: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:66:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:66:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:67:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:67:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:68:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:68:41: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:68:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:69:22: error: 'transparent_union' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:69:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:70:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:70:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:71:61: error: named bit-field 'z' has zero width
// CHECK-NEXT: {{.*}}.c:71:83: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:71:54: warning: first field of a transparent union cannot have floating point type 'double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:72:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:72:52: error: named bit-field 'x' has zero width
// CHECK-NEXT: {{.*}}.c:72:74: warning: unknown attribute 'bar' ignored
// CHECK-NEXT: {{.*}}.c:72:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:75:54: warning: first field of a transparent union cannot have floating point type 'double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:75:54: warning: first field of a transparent union cannot have floating point type 'double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:76:22: error: 'transparent_union' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:76:57: warning: first field of a transparent union cannot have floating point type 'double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:77:19: warning: first field of a transparent union cannot have floating point type 'double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:77:19: warning: first field of a transparent union cannot have floating point type 'double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:78:64: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:78:1: warning: empty union is a GNU extension
// CHECK-NEXT: {{.*}}.c:78:22: warning: transparent union definition must contain at least one field; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:79:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:79:1: warning: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}.c:79:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:80:52: error: flexible array member 'a' in a union is not allowed
// CHECK-NEXT: {{.*}}.c:81:68: warning: size of field 'c' (8 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:81:60: note: size of first field is 64 bits
// CHECK-NEXT: {{.*}}.c:82:73: error: field has incomplete type 'struct Inc2'
// CHECK-NEXT: {{.*}}.c:82:8: note: forward declaration of 'struct Inc2'
// CHECK-NEXT: {{.*}}.c:84:22: warning: alignment of field 'y' (64 bits) does not match the alignment of the first field in transparent union; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:84:16: note: alignment of first field is 32 bits
// CHECK-NEXT: {{.*}}.c:88:28: warning: first field of a transparent union cannot have floating point type '_Complex double'; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:89:21: warning: complex integer types are a GNU extension
// CHECK-NEXT: {{.*}}.c:89:38: warning: alignment of field 'x' (64 bits) does not match the alignment of the first field in transparent union; transparent_union attribute ignored
// CHECK-NEXT: {{.*}}.c:89:25: note: alignment of first field is 32 bits
// CHECK-NEXT: {{^}}END{{$}}
