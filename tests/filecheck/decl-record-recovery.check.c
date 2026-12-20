// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic-errors; echo END; } | %filecheck %s

// Clang's recovery around and inside the bodies of structures, unions and enumerations: a
// missing `;` after a definition (Clang synthesizes it, or takes the next line as the
// specifiers of a new declaration), a missing `;` in a body before `}` (a warning) and before
// anything else (an error and a skip), garbage in a body, members that start with no type, an
// extra `)` or `}`, `#pragma clang diagnostic` between members, and the declarations after each
// mistake, which parse as Clang's do (a redeclaration with another type shows what was declared).
// clang-format off
struct S1 { int a; }
int x1;
struct T1 { int b; }
void f1(void);
struct U1 { int c; }
struct V1 { int d; };
long x1;
struct S2 { int a; int b };
struct S3 { int a; 5; int b; };
struct S4 { int c; + d; int e; };
struct S5 { int f; int g h; int i; };
struct S6 { int j; int; int k; };
struct S7 { foo a; int b; };
struct S8 { int a int b; };
struct S9 { int a, ; int b; };
struct S10 { int a); int b; };
struct S11 { int c; } };
int after1;
long after1;
enum E1 { A1 } int x2;
enum E2 { B2 }
int y2;
union U2 { int a; }
int z2;
long x2, y2, z2;
struct S12 { int a; }
x3;
struct S12 x3;
struct S13 { int b; }
foo y3;
struct S14 { int : 3; int x; unsigned : -1; int; char *; };
struct S15 { int m; } int d4;
long d4;
struct S16 { const m; };
struct S17 { __extension__ int z[0]; int a; };
struct S18
int x5;
long x5;
struct S19 { int a; } : int x6;
long x6;
struct S20 { struct S21 { int a; } };
struct S22 { int a; struct S23 { int b; } } x7;
struct S24 {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
  int a;
#pragma clang diagnostic pop
  int b;
};
_Static_assert(sizeof(struct S24) == 8, "pragmas between members");
enum E3 { C3, D3 E3, F3 };
enum E4 { 1, G4 };
enum E5 { H5 = , I5 };
enum E6 { J6 K6 };
enum E7 { L7 = 1 2, M7 };
enum E8 { N8 3, O8 };
_Static_assert(D3 == 1 && E3 == 2 && G4 == 0 && I5 == 1 && K6 == 1 && M7 == 2, "values");
struct S25 { int a; } __attribute__((packed)) foo1 bar1;
struct S26 { int a; }
const int x8;
int x9 : 3;
void f9(int p : 3);

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:10:21: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:12:21: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:14:21: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:16:6: error: redefinition of 'x1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:11:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:25: warning: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:18:20: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:18:20: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:18:19: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:19:20: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:19:20: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:19:19: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:20:25: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:21:20: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:22:13: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:23:18: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:24:20: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:25:19: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:26:23: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:26:23: error: extraneous closing brace ('}')
// CHECK-NEXT: {{.*}}.c:28:6: error: redefinition of 'after1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:27:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:15: error: expected ';' after enum
// CHECK-NEXT: {{.*}}.c:30:15: error: expected ';' after enum
// CHECK-NEXT: {{.*}}.c:32:20: error: expected ';' after union
// CHECK-NEXT: {{.*}}.c:34:6: error: redefinition of 'x2' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:29:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:10: error: redefinition of 'y2' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:31:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:14: error: redefinition of 'z2' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:33:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:38:22: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:39:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:40:30: error: anonymous bit-field has negative width (-1)
// CHECK-NEXT: {{.*}}.c:40:45: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:40:56: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:41:22: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:42:6: error: redefinition of 'd4' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:41:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:20: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:45:11: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:47:6: error: redefinition of 'x5' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:46:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:23: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:49:6: error: redefinition of 'x6' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:48:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:50:36: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:50:35: warning: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:51:43: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:51:42: warning: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:60:17: error: missing ',' between enumerators
// CHECK-NEXT: {{.*}}.c:61:11: error: expected identifier
// CHECK-NEXT: {{.*}}.c:62:16: error: expected expression
// CHECK-NEXT: {{.*}}.c:63:13: error: missing ',' between enumerators
// CHECK-NEXT: {{.*}}.c:64:18: error: expected '}' or ','
// CHECK-NEXT: {{.*}}.c:65:14: error: expected '= constant-expression' or end of enumerator definition
// CHECK-NEXT: {{.*}}.c:67:22: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:67:47: error: unknown type name 'foo1'
// CHECK-NEXT: {{.*}}.c:68:22: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:70:8: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:70:10: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:71:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:71:8: note: to match this '('
// CHECK-NEXT: {{^}}== -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:10:21: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:12:21: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:14:21: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:16:6: error: redefinition of 'x1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:11:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:25: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:18:20: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:18:20: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:18:19: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:19:20: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:19:20: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:19:19: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:20:25: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:21:20: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:22:13: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:23:18: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:24:20: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:25:19: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:26:23: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:26:23: error: extraneous closing brace ('}')
// CHECK-NEXT: {{.*}}.c:26:24: error: extra ';' outside of a function
// CHECK-NEXT: {{.*}}.c:28:6: error: redefinition of 'after1' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:27:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:15: error: expected ';' after enum
// CHECK-NEXT: {{.*}}.c:30:15: error: expected ';' after enum
// CHECK-NEXT: {{.*}}.c:32:20: error: expected ';' after union
// CHECK-NEXT: {{.*}}.c:34:6: error: redefinition of 'x2' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:29:20: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:10: error: redefinition of 'y2' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:31:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:14: error: redefinition of 'z2' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:33:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:38:22: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:39:1: error: unknown type name 'foo'
// CHECK-NEXT: {{.*}}.c:40:30: error: anonymous bit-field has negative width (-1)
// CHECK-NEXT: {{.*}}.c:40:45: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:40:56: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:41:22: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:42:6: error: redefinition of 'd4' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:41:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:20: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:45:11: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:47:6: error: redefinition of 'x5' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:46:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:23: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:49:6: error: redefinition of 'x6' with a different type: 'long' vs 'int'
// CHECK-NEXT: {{.*}}.c:48:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:50:36: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:50:35: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:51:43: error: expected member name or ';' after declaration specifiers
// CHECK-NEXT: {{.*}}.c:51:42: error: expected ';' at end of declaration list
// CHECK-NEXT: {{.*}}.c:60:17: error: missing ',' between enumerators
// CHECK-NEXT: {{.*}}.c:61:11: error: expected identifier
// CHECK-NEXT: {{.*}}.c:62:16: error: expected expression
// CHECK-NEXT: {{.*}}.c:63:13: error: missing ',' between enumerators
// CHECK-NEXT: {{.*}}.c:64:18: error: expected '}' or ','
// CHECK-NEXT: {{.*}}.c:65:14: error: expected '= constant-expression' or end of enumerator definition
// CHECK-NEXT: {{.*}}.c:67:22: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:67:47: error: unknown type name 'foo1'
// CHECK-NEXT: {{.*}}.c:68:22: error: expected ';' after struct
// CHECK-NEXT: {{.*}}.c:70:8: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:70:10: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:71:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:71:8: note: to match this '('
// CHECK-NEXT: {{^}}END{{$}}
