// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic; o -pedantic-errors; echo END; } | %filecheck %s

// The members of structures and unions as Clang 18 reports them: duplicates (through anonymous
// members too), flexible array members and records ending in one, zero-length arrays, empty
// records, anonymous members, unnamed members of a tag type, bit-fields (widths as expressions
// included), members of incomplete or function type, specifiers and `_Alignas` on members,
// stray `;`, `__extension__` before a member, variable length arrays in a member, and a record
// too large to have a size, which Clang accepts without a diagnostic.
// clang-format off
struct D1 { int a; int a; };
struct D2 { int a; struct { int a; }; };
union D3 { int a; float a; };
struct D4 { struct { int b; }; int b; };
struct D5 { struct { union { int c; }; }; long c; };
struct D6 { struct { int d; }; union { int d; }; };
struct F1 { int f[]; int n; };
union F2 { int n; int f[]; };
struct F3 { int f[]; };
struct F4 { int n; int f[]; };
struct F5 { int x; struct F4 last; };
struct F6 { struct F4 notlast; int x; };
struct F4 arr[2];
union F7 { struct F4 f; int i; };
struct F8 { int n; struct { int m; int f[]; }; };
struct F9 { int n; union { int a; int f[]; }; };
struct F10 { struct F4 arr[2]; };
struct F11 { int n; struct I11 f[]; };
struct F12 { struct { } __empty_x; int x[]; };
struct F13 { struct F12 f; };
struct Z1 { int n; int z[0]; };
struct Z2 { int z[0]; int n; };
struct E1 {};
union E2 {};
struct E3 { int : 0; };
struct E4 { int : 3; };
struct A1 { int a; struct { int b; }; union { int c; float d; }; };
struct T1 { int x; };
struct N1 { struct T1; int y; };
typedef struct { int z; } TD1;
struct N2 { TD1; int y; };
struct N3 { struct U3 { int w; }; int y; };
struct N4 { int; int y; };
struct N5 { const int; };
struct N6 { enum N6E { N6A }; int y; };
struct N7 { enum { N7A }; int y; };
struct B1 { int a : 33; int b : -1; int c : 0; float d : 3; int *e : 3; char f : 9;
  long long g : 65; };
enum BE { BX, BY };
struct B2 { _Bool a : 2; _Bool b : 1; enum BE d : 1; unsigned e : 32; long f : 40;
  short g : 17; int h : 2.0; };
struct B3 { char a : 3; long b : 4; unsigned long long c : 5; enum { BZ } d : 2; _Bool e : 1; };
struct B4 { int : 3; int x; unsigned : -1; int; char *; };
struct B5 { int a : sizeof(int) * 2 + 1; unsigned b : (1 << 3) - 1; int c : BY + 1; };
_Static_assert(sizeof(struct B5) == 4, "widths as expressions");
struct B6 { int a : 0x10000000000000000; int b : (1ULL << 61); unsigned : 40; enum Inc6 e : 1; };
struct B7 { _Alignas(8) int bf : 3; };
struct B8 { int a : (int)3.0; int b : 1 ? 2 : 3; };
struct I1;
struct M1 { struct I1 m; };
struct M2 { void f(void); };
struct M3 { void v; };
struct M4 { struct M4 self; };
struct M5 { int arr[]; int x[]; };
struct M6 { static int a; extern int b; typedef int T; register int c; inline int i;
  _Noreturn int j; };
struct M7 { _Alignas(16) char c; };
struct M8 { _Alignas(2) int i; };
struct M9 { int a;; };
struct M10 { ; };
struct M11 { __extension__ int z[0]; int a; };
struct M12 { int n; int a[(int)(2.0 * 3)]; };
struct M13 { const m; };
union M14 { ;; int x; };
struct M15 { int a[1 / 0]; };
struct M16 { int a[(int)(-2.0 * 3)]; };
struct M17 { int (*fp)(void); int *p, q[2], (*r)[3]; };
struct F14 { int n; struct F4 tags[]; };
struct H18 { char a[(1ULL << 61) - 1]; char b[(1ULL << 61) - 1]; char c[(1ULL << 61) - 1]; };
struct H19 { struct H18 h; int y; };
struct V20 { char c; int i; } __attribute__((packed(1)));
_Static_assert(sizeof(struct V20) == 8, "packed with an argument has no effect");
_Static_assert(sizeof(struct D1) == 1 && _Alignof(struct D1) == 1, "an invalid record is 1/1");
_Static_assert(sizeof(union D3) == 1 && sizeof(struct B1) == 1 && sizeof(struct M1) == 1, "1");
_Static_assert(sizeof(struct F1) == 1 && sizeof(struct M15) == 1, "invalid records");
struct V21 { char c; struct D1 d; double x; };
_Static_assert(sizeof(struct V21) == 1, "a member of an invalid record makes it invalid");
_Static_assert(sizeof(struct D1[3]) == 3, "an array of an invalid record");
struct V22 { double d; struct { int a; int a; }; };
_Static_assert(sizeof(struct V22) == 8, "an invalid anonymous member is left out");
struct V23 { int a; union { int b; struct { int a; }; }; };
struct V24 { const enum { V24A }; volatile enum { V24B } __attribute__((unused)); int x; };
struct { int a; } v25; float v25;
union { int a; } *v26; float v26;
struct V27 { int a; }; enum V27 v27; int v27;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:10:24: error: duplicate member 'a'
// CHECK-NEXT: {{.*}}.c:10:17: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:11:33: error: member of anonymous struct redeclares 'a'
// CHECK-NEXT: {{.*}}.c:11:17: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:12:25: error: duplicate member 'a'
// CHECK-NEXT: {{.*}}.c:12:16: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:13:36: error: duplicate member 'b'
// CHECK-NEXT: {{.*}}.c:13:26: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:14:48: error: duplicate member 'c'
// CHECK-NEXT: {{.*}}.c:14:34: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:15:44: error: member of anonymous union redeclares 'd'
// CHECK-NEXT: {{.*}}.c:15:26: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:16:17: error: flexible array member 'f' with type 'int[]' is not at the end of struct
// CHECK-NEXT: {{.*}}.c:16:26: note: next field declaration is here
// CHECK-NEXT: {{.*}}.c:17:23: error: flexible array member 'f' in a union is not allowed
// CHECK-NEXT: {{.*}}.c:18:17: error: flexible array member 'f' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}.c:21:23: warning: field 'notlast' with variable sized type 'struct F4' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}.c:25:39: error: flexible array member 'f' in a union is not allowed
// CHECK-NEXT: {{.*}}.c:27:33: error: array has incomplete element type 'struct I11'
// CHECK-NEXT: {{.*}}.c:27:28: note: forward declaration of 'struct I11'
// CHECK-NEXT: {{.*}}.c:38:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:40:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:41:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:42:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:43:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:44:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:46:17: error: width of bit-field 'a' (33 bits) exceeds the width of its type (32 bits)
// CHECK-NEXT: {{.*}}.c:46:29: error: bit-field 'b' has negative width (-1)
// CHECK-NEXT: {{.*}}.c:46:41: error: named bit-field 'c' has zero width
// CHECK-NEXT: {{.*}}.c:46:54: error: bit-field 'd' has non-integral type 'float'
// CHECK-NEXT: {{.*}}.c:46:66: error: bit-field 'e' has non-integral type 'int *'
// CHECK-NEXT: {{.*}}.c:46:78: error: width of bit-field 'f' (9 bits) exceeds the width of its type (8 bits)
// CHECK-NEXT: {{.*}}.c:47:13: error: width of bit-field 'g' (65 bits) exceeds the width of its type (64 bits)
// CHECK-NEXT: {{.*}}.c:49:19: error: width of bit-field 'a' (2 bits) exceeds the width of its type (1 bit)
// CHECK-NEXT: {{.*}}.c:50:9: error: width of bit-field 'g' (17 bits) exceeds the width of its type (16 bits)
// CHECK-NEXT: {{.*}}.c:50:25: error: integer constant expression must have integer type, not 'double'
// CHECK-NEXT: {{.*}}.c:52:29: error: anonymous bit-field has negative width (-1)
// CHECK-NEXT: {{.*}}.c:52:44: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:52:55: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:55:21: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{.*}}.c:55:17: error: named bit-field 'a' has zero width
// CHECK-NEXT: {{.*}}.c:55:46: error: bit-field 'b' is too wide (2305843009213693952 bits)
// CHECK-NEXT: {{.*}}.c:55:64: error: width of anonymous bit-field (40 bits) exceeds the width of its type (32 bits)
// CHECK-NEXT: {{.*}}.c:55:89: error: field has incomplete type 'enum Inc6'
// CHECK-NEXT: {{.*}}.c:55:84: note: forward declaration of 'enum Inc6'
// CHECK-NEXT: {{.*}}.c:56:13: error: '_Alignas' attribute cannot be applied to a bit-field
// CHECK-NEXT: {{.*}}.c:59:23: error: field has incomplete type 'struct I1'
// CHECK-NEXT: {{.*}}.c:58:8: note: forward declaration of 'struct I1'
// CHECK-NEXT: {{.*}}.c:60:18: error: field 'f' declared as a function
// CHECK-NEXT: {{.*}}.c:61:18: error: field has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:62:23: error: field has incomplete type 'struct M4'
// CHECK-NEXT: {{.*}}.c:62:8: note: definition of 'struct M4' is not complete until the closing '}'
// CHECK-NEXT: {{.*}}.c:63:17: error: flexible array member 'arr' with type 'int[]' is not at the end of struct
// CHECK-NEXT: {{.*}}.c:63:28: note: next field declaration is here
// CHECK-NEXT: {{.*}}.c:63:28: error: flexible array member 'x' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}.c:64:13: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:64:27: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:64:41: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:64:56: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:64:72: error: type name does not allow function specifier to be specified
// CHECK-NEXT: {{.*}}.c:65:3: error: type name does not allow function specifier to be specified
// CHECK-NEXT: {{.*}}.c:67:13: error: requested alignment is less than minimum alignment of 4 for type 'int'
// CHECK-NEXT: {{.*}}.c:71:25: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:72:20: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:74:18: error: fields must have a constant size: 'variable length array in structure' extension will never be supported
// CHECK-NEXT: {{.*}}.c:75:18: error: array size is negative
// CHECK-NEXT: {{.*}}.c:80:46: error: 'packed' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:88:44: error: duplicate member 'a'
// CHECK-NEXT: {{.*}}.c:88:37: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:90:49: error: member of anonymous union redeclares 'a'
// CHECK-NEXT: {{.*}}.c:90:18: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:91:14: warning: 'const' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:92:30: error: redefinition of 'v25' with a different type: 'float' vs 'struct (unnamed struct at {{.*}}:92:1)'
// CHECK-NEXT: {{.*}}.c:92:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:93:30: error: redefinition of 'v26' with a different type: 'float' vs 'union (unnamed union at {{.*}}:93:1) *'
// CHECK-NEXT: {{.*}}.c:93:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:94:24: error: use of 'V27' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:94:8: note: previous use is here
// CHECK-NEXT: {{.*}}.c:94:42: error: redefinition of 'v27' with a different type: 'int' vs 'enum (unnamed enum at {{.*}}:94:29)'
// CHECK-NEXT: {{.*}}.c:94:33: note: previous definition is here
// CHECK-NEXT: {{^}}== -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:10:24: error: duplicate member 'a'
// CHECK-NEXT: {{.*}}.c:10:17: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:11:33: error: member of anonymous struct redeclares 'a'
// CHECK-NEXT: {{.*}}.c:11:17: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:12:25: error: duplicate member 'a'
// CHECK-NEXT: {{.*}}.c:12:16: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:13:36: error: duplicate member 'b'
// CHECK-NEXT: {{.*}}.c:13:26: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:14:48: error: duplicate member 'c'
// CHECK-NEXT: {{.*}}.c:14:34: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:15:44: error: member of anonymous union redeclares 'd'
// CHECK-NEXT: {{.*}}.c:15:26: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:16:17: error: flexible array member 'f' with type 'int[]' is not at the end of struct
// CHECK-NEXT: {{.*}}.c:16:26: note: next field declaration is here
// CHECK-NEXT: {{.*}}.c:17:23: error: flexible array member 'f' in a union is not allowed
// CHECK-NEXT: {{.*}}.c:18:17: error: flexible array member 'f' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}.c:20:30: warning: 'last' may not be nested in a struct due to flexible array member
// CHECK-NEXT: {{.*}}.c:21:23: warning: field 'notlast' with variable sized type 'struct F4' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}.c:22:14: warning: 'struct F4' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}.c:24:20: warning: '' may not be nested in a struct due to flexible array member
// CHECK-NEXT: {{.*}}.c:25:39: error: flexible array member 'f' in a union is not allowed
// CHECK-NEXT: {{.*}}.c:25:20: warning: '' may not be nested in a struct due to flexible array member
// CHECK-NEXT: {{.*}}.c:26:27: warning: 'struct F4' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}.c:27:33: error: array has incomplete element type 'struct I11'
// CHECK-NEXT: {{.*}}.c:27:28: note: forward declaration of 'struct I11'
// CHECK-NEXT: {{.*}}.c:28:14: warning: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}.c:29:25: warning: 'f' may not be nested in a struct due to flexible array member
// CHECK-NEXT: {{.*}}.c:30:26: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:31:19: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:32:1: warning: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}.c:33:1: warning: empty union is a GNU extension
// CHECK-NEXT: {{.*}}.c:34:1: warning: struct without named members is a GNU extension
// CHECK-NEXT: {{.*}}.c:35:1: warning: struct without named members is a GNU extension
// CHECK-NEXT: {{.*}}.c:38:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:40:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:41:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:42:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:43:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:43:1: warning: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}.c:44:13: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:46:17: error: width of bit-field 'a' (33 bits) exceeds the width of its type (32 bits)
// CHECK-NEXT: {{.*}}.c:46:29: error: bit-field 'b' has negative width (-1)
// CHECK-NEXT: {{.*}}.c:46:41: error: named bit-field 'c' has zero width
// CHECK-NEXT: {{.*}}.c:46:54: error: bit-field 'd' has non-integral type 'float'
// CHECK-NEXT: {{.*}}.c:46:66: error: bit-field 'e' has non-integral type 'int *'
// CHECK-NEXT: {{.*}}.c:46:78: error: width of bit-field 'f' (9 bits) exceeds the width of its type (8 bits)
// CHECK-NEXT: {{.*}}.c:47:13: error: width of bit-field 'g' (65 bits) exceeds the width of its type (64 bits)
// CHECK-NEXT: {{.*}}.c:49:19: error: width of bit-field 'a' (2 bits) exceeds the width of its type (1 bit)
// CHECK-NEXT: {{.*}}.c:50:9: error: width of bit-field 'g' (17 bits) exceeds the width of its type (16 bits)
// CHECK-NEXT: {{.*}}.c:50:25: error: integer constant expression must have integer type, not 'double'
// CHECK-NEXT: {{.*}}.c:52:29: error: anonymous bit-field has negative width (-1)
// CHECK-NEXT: {{.*}}.c:52:44: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:52:55: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:55:21: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{.*}}.c:55:17: error: named bit-field 'a' has zero width
// CHECK-NEXT: {{.*}}.c:55:46: error: bit-field 'b' is too wide (2305843009213693952 bits)
// CHECK-NEXT: {{.*}}.c:55:64: error: width of anonymous bit-field (40 bits) exceeds the width of its type (32 bits)
// CHECK-NEXT: {{.*}}.c:55:84: warning: ISO C forbids forward references to 'enum' types
// CHECK-NEXT: {{.*}}.c:55:89: error: field has incomplete type 'enum Inc6'
// CHECK-NEXT: {{.*}}.c:55:84: note: forward declaration of 'enum Inc6'
// CHECK-NEXT: {{.*}}.c:56:13: error: '_Alignas' attribute cannot be applied to a bit-field
// CHECK-NEXT: {{.*}}.c:59:23: error: field has incomplete type 'struct I1'
// CHECK-NEXT: {{.*}}.c:58:8: note: forward declaration of 'struct I1'
// CHECK-NEXT: {{.*}}.c:60:18: error: field 'f' declared as a function
// CHECK-NEXT: {{.*}}.c:61:18: error: field has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:62:23: error: field has incomplete type 'struct M4'
// CHECK-NEXT: {{.*}}.c:62:8: note: definition of 'struct M4' is not complete until the closing '}'
// CHECK-NEXT: {{.*}}.c:63:17: error: flexible array member 'arr' with type 'int[]' is not at the end of struct
// CHECK-NEXT: {{.*}}.c:63:28: note: next field declaration is here
// CHECK-NEXT: {{.*}}.c:63:28: error: flexible array member 'x' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}.c:64:13: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:64:27: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:64:41: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:64:56: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:64:72: error: type name does not allow function specifier to be specified
// CHECK-NEXT: {{.*}}.c:65:3: error: type name does not allow function specifier to be specified
// CHECK-NEXT: {{.*}}.c:67:13: error: requested alignment is less than minimum alignment of 4 for type 'int'
// CHECK-NEXT: {{.*}}.c:68:19: warning: extra ';' inside a struct
// CHECK-NEXT: {{.*}}.c:69:14: warning: extra ';' inside a struct
// CHECK-NEXT: {{.*}}.c:69:1: warning: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}.c:71:25: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:72:20: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:73:13: warning: extra ';' inside a union
// CHECK-NEXT: {{.*}}.c:74:18: error: fields must have a constant size: 'variable length array in structure' extension will never be supported
// CHECK-NEXT: {{.*}}.c:75:18: error: array size is negative
// CHECK-NEXT: {{.*}}.c:77:35: warning: 'struct F4' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}.c:80:46: error: 'packed' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:88:44: error: duplicate member 'a'
// CHECK-NEXT: {{.*}}.c:88:37: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:90:49: error: member of anonymous union redeclares 'a'
// CHECK-NEXT: {{.*}}.c:90:18: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:91:14: warning: 'const' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:92:30: error: redefinition of 'v25' with a different type: 'float' vs 'struct (unnamed struct at {{.*}}:92:1)'
// CHECK-NEXT: {{.*}}.c:92:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:93:30: error: redefinition of 'v26' with a different type: 'float' vs 'union (unnamed union at {{.*}}:93:1) *'
// CHECK-NEXT: {{.*}}.c:93:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:94:24: error: use of 'V27' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:94:8: note: previous use is here
// CHECK-NEXT: {{.*}}.c:94:42: error: redefinition of 'v27' with a different type: 'int' vs 'enum (unnamed enum at {{.*}}:94:29)'
// CHECK-NEXT: {{.*}}.c:94:33: note: previous definition is here
// CHECK-NEXT: {{^}}== -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:10:24: error: duplicate member 'a'
// CHECK-NEXT: {{.*}}.c:10:17: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:11:33: error: member of anonymous struct redeclares 'a'
// CHECK-NEXT: {{.*}}.c:11:17: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:12:25: error: duplicate member 'a'
// CHECK-NEXT: {{.*}}.c:12:16: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:13:36: error: duplicate member 'b'
// CHECK-NEXT: {{.*}}.c:13:26: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:14:48: error: duplicate member 'c'
// CHECK-NEXT: {{.*}}.c:14:34: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:15:44: error: member of anonymous union redeclares 'd'
// CHECK-NEXT: {{.*}}.c:15:26: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:16:17: error: flexible array member 'f' with type 'int[]' is not at the end of struct
// CHECK-NEXT: {{.*}}.c:16:26: note: next field declaration is here
// CHECK-NEXT: {{.*}}.c:17:23: error: flexible array member 'f' in a union is not allowed
// CHECK-NEXT: {{.*}}.c:18:17: error: flexible array member 'f' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}.c:20:30: error: 'last' may not be nested in a struct due to flexible array member
// CHECK-NEXT: {{.*}}.c:21:23: error: field 'notlast' with variable sized type 'struct F4' not at the end of a struct or class is a GNU extension
// CHECK-NEXT: {{.*}}.c:22:14: error: 'struct F4' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}.c:24:20: error: '' may not be nested in a struct due to flexible array member
// CHECK-NEXT: {{.*}}.c:25:39: error: flexible array member 'f' in a union is not allowed
// CHECK-NEXT: {{.*}}.c:25:20: error: '' may not be nested in a struct due to flexible array member
// CHECK-NEXT: {{.*}}.c:26:27: error: 'struct F4' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}.c:27:33: error: array has incomplete element type 'struct I11'
// CHECK-NEXT: {{.*}}.c:27:28: note: forward declaration of 'struct I11'
// CHECK-NEXT: {{.*}}.c:28:14: error: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}.c:29:25: error: 'f' may not be nested in a struct due to flexible array member
// CHECK-NEXT: {{.*}}.c:30:26: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:31:19: error: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:32:1: error: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}.c:33:1: error: empty union is a GNU extension
// CHECK-NEXT: {{.*}}.c:34:1: error: struct without named members is a GNU extension
// CHECK-NEXT: {{.*}}.c:35:1: error: struct without named members is a GNU extension
// CHECK-NEXT: {{.*}}.c:38:13: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:40:13: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:41:13: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:42:13: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:43:13: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:43:1: error: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}.c:44:13: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:46:17: error: width of bit-field 'a' (33 bits) exceeds the width of its type (32 bits)
// CHECK-NEXT: {{.*}}.c:46:29: error: bit-field 'b' has negative width (-1)
// CHECK-NEXT: {{.*}}.c:46:41: error: named bit-field 'c' has zero width
// CHECK-NEXT: {{.*}}.c:46:54: error: bit-field 'd' has non-integral type 'float'
// CHECK-NEXT: {{.*}}.c:46:66: error: bit-field 'e' has non-integral type 'int *'
// CHECK-NEXT: {{.*}}.c:46:78: error: width of bit-field 'f' (9 bits) exceeds the width of its type (8 bits)
// CHECK-NEXT: {{.*}}.c:47:13: error: width of bit-field 'g' (65 bits) exceeds the width of its type (64 bits)
// CHECK-NEXT: {{.*}}.c:49:19: error: width of bit-field 'a' (2 bits) exceeds the width of its type (1 bit)
// CHECK-NEXT: {{.*}}.c:50:9: error: width of bit-field 'g' (17 bits) exceeds the width of its type (16 bits)
// CHECK-NEXT: {{.*}}.c:50:25: error: integer constant expression must have integer type, not 'double'
// CHECK-NEXT: {{.*}}.c:52:29: error: anonymous bit-field has negative width (-1)
// CHECK-NEXT: {{.*}}.c:52:44: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:52:55: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:55:21: error: integer literal is too large to be represented in any integer type
// CHECK-NEXT: {{.*}}.c:55:17: error: named bit-field 'a' has zero width
// CHECK-NEXT: {{.*}}.c:55:46: error: bit-field 'b' is too wide (2305843009213693952 bits)
// CHECK-NEXT: {{.*}}.c:55:64: error: width of anonymous bit-field (40 bits) exceeds the width of its type (32 bits)
// CHECK-NEXT: {{.*}}.c:55:84: error: ISO C forbids forward references to 'enum' types
// CHECK-NEXT: {{.*}}.c:55:89: error: field has incomplete type 'enum Inc6'
// CHECK-NEXT: {{.*}}.c:55:84: note: forward declaration of 'enum Inc6'
// CHECK-NEXT: {{.*}}.c:56:13: error: '_Alignas' attribute cannot be applied to a bit-field
// CHECK-NEXT: {{.*}}.c:59:23: error: field has incomplete type 'struct I1'
// CHECK-NEXT: {{.*}}.c:58:8: note: forward declaration of 'struct I1'
// CHECK-NEXT: {{.*}}.c:60:18: error: field 'f' declared as a function
// CHECK-NEXT: {{.*}}.c:61:18: error: field has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:62:23: error: field has incomplete type 'struct M4'
// CHECK-NEXT: {{.*}}.c:62:8: note: definition of 'struct M4' is not complete until the closing '}'
// CHECK-NEXT: {{.*}}.c:63:17: error: flexible array member 'arr' with type 'int[]' is not at the end of struct
// CHECK-NEXT: {{.*}}.c:63:28: note: next field declaration is here
// CHECK-NEXT: {{.*}}.c:63:28: error: flexible array member 'x' not allowed in otherwise empty struct
// CHECK-NEXT: {{.*}}.c:64:13: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:64:27: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:64:41: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:64:56: error: type name does not allow storage class to be specified
// CHECK-NEXT: {{.*}}.c:64:72: error: type name does not allow function specifier to be specified
// CHECK-NEXT: {{.*}}.c:65:3: error: type name does not allow function specifier to be specified
// CHECK-NEXT: {{.*}}.c:67:13: error: requested alignment is less than minimum alignment of 4 for type 'int'
// CHECK-NEXT: {{.*}}.c:68:19: error: extra ';' inside a struct
// CHECK-NEXT: {{.*}}.c:69:14: error: extra ';' inside a struct
// CHECK-NEXT: {{.*}}.c:69:1: error: empty struct is a GNU extension
// CHECK-NEXT: {{.*}}.c:71:25: error: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:72:20: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:73:13: error: extra ';' inside a union
// CHECK-NEXT: {{.*}}.c:74:18: error: fields must have a constant size: 'variable length array in structure' extension will never be supported
// CHECK-NEXT: {{.*}}.c:75:18: error: array size is negative
// CHECK-NEXT: {{.*}}.c:77:35: error: 'struct F4' may not be used as an array element due to flexible array member
// CHECK-NEXT: {{.*}}.c:80:46: error: 'packed' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:88:44: error: duplicate member 'a'
// CHECK-NEXT: {{.*}}.c:88:37: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:90:49: error: member of anonymous union redeclares 'a'
// CHECK-NEXT: {{.*}}.c:90:18: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:91:14: warning: 'const' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:92:30: error: redefinition of 'v25' with a different type: 'float' vs 'struct (unnamed struct at {{.*}}:92:1)'
// CHECK-NEXT: {{.*}}.c:92:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:93:30: error: redefinition of 'v26' with a different type: 'float' vs 'union (unnamed union at {{.*}}:93:1) *'
// CHECK-NEXT: {{.*}}.c:93:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:94:24: error: use of 'V27' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:94:8: note: previous use is here
// CHECK-NEXT: {{.*}}.c:94:42: error: redefinition of 'v27' with a different type: 'int' vs 'enum (unnamed enum at {{.*}}:94:29)'
// CHECK-NEXT: {{.*}}.c:94:33: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
