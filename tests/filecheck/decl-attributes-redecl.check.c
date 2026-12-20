// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; echo END; } | %filecheck %s

// Attributes on redeclarations, with Clang 18's diagnostics: `overloadable` overload sets
// (one function per list of parameter types, the qualifiers of a parameter and its adjustment
// not counting, the return type not either; at most one function without the attribute; a
// redeclaration with or without it as the first), `gnu_inline` bodies (GNU89 `extern inline`,
// which another definition may follow), and attributes added after the definition (dropped,
// with Clang's warning).
// clang-format off
int f1(int) __attribute__((overloadable));
float f1(int) __attribute__((overloadable));
int f2(int) __attribute__((overloadable));
int f2(int) __attribute__((overloadable));
int f2(float) __attribute__((overloadable));
int f2(int, ...) __attribute__((overloadable));
int f2(void) __attribute__((overloadable));
int f2(void) __attribute__((overloadable));
int f3(int) __attribute__((overloadable));
int f3(float);
int f3(double);
int f4(int);
int f4(float) __attribute__((overloadable));
int f5(int) __attribute__((overloadable));
int f5(int);
int f6(int);
int f6(int) __attribute__((overloadable));
int f7(const int) __attribute__((overloadable));
int f7(int) __attribute__((overloadable));
int f8(int *) __attribute__((overloadable));
int f8(int[]) __attribute__((overloadable));
int f8(int[3]) __attribute__((overloadable));
int f9(int) __attribute__((overloadable));
int f9(int) __attribute__((overloadable)) { return 0; }
int f9(int) __attribute__((overloadable)) { return 1; }
int f10(void) __attribute__((overloadable));
int f10() __attribute__((overloadable));
int f11(char) __attribute__((overloadable));
int f11(signed char) __attribute__((overloadable));
int f11(unsigned char) __attribute__((overloadable));
long f11(char) __attribute__((overloadable));
typedef int I;
int f12(I) __attribute__((overloadable));
int f12(int) __attribute__((overloadable));
int f12 = 1;
static int f13(int) __attribute__((overloadable));
int f13(int) __attribute__((overloadable));
extern inline __attribute__((gnu_inline)) int g1(void) { return 1; }
int g1(void) { return 2; }
int g2(void) { return 1; }
int g2(void) { return 2; }
extern inline __attribute__((gnu_inline)) int g3(void) { return 1; }
extern inline __attribute__((gnu_inline)) int g3(void) { return 2; }
extern inline __attribute__((gnu_inline)) int g3(void) { return 3; }
inline __attribute__((gnu_inline)) int g4(void) { return 1; }
int g4(void) { return 2; }
int g5(void) { return 2; }
extern inline __attribute__((gnu_inline)) int g5(void) { return 1; }
extern __inline __attribute__((__gnu_inline__)) __attribute__((__always_inline__))
int g6(int c) { return c; }
int g6(int c) { return c + 1; }
int g6(int c) { return c + 2; }
extern inline int g7(void) { return 1; }
int g7(void) { return 2; }
int g8(void) __attribute__((gnu_inline));
extern inline int g8(void) { return 1; }
int g8(void) { return 2; }
extern inline __attribute__((gnu_inline)) int g9(void);
extern inline int g9(void) { return 1; }
int g9(void) { return 2; }
void h1(void) {}
void h1(void) __attribute__((noreturn));
void h2(void) {}
void h2(void) __attribute__((deprecated)) __attribute__((unused)) __attribute__((aligned(8)));
void h3(void) __attribute__((unused));
void h3(void) {}
void h3(void) __attribute__((unused));
void h4(void) {}
void h4(void) __attribute__((may_alias)) __attribute__((overloadable));
int h5 = 1;
extern int h5 __attribute__((aligned(8)));
int h6;
extern int h6 __attribute__((aligned(8)));
int h7 = 1;
extern int h7 __attribute__((mode(SI)));
int h8 __attribute__((aligned(4))) = 1;
extern int h8 __attribute__((aligned(8)));
int h9 = 1;
extern _Alignas(8) int h9;
int h10 = 1;
extern int h10 __asm__("h10") __attribute__((deprecated("m")));
void k1(void) {}
void k1(void) __attribute__((visibility("hidden"))) __attribute__((cold, used, section("t")));
void k2(void) __attribute__((cold));
void k2(void) {}
void k2(void) __attribute__((cold)) __attribute__((used));
int k3 = 1;
extern int k3 __attribute__((visibility("hidden"), common, used, section("d")));

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:11:7: error: conflicting types for 'f1'
// CHECK-NEXT: {{.*}}.c:10:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:20:5: error: at most one overload for a given name may lack the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:19:5: note: previous unmarked overload of function is here
// CHECK-NEXT: {{.*}}.c:24:5: error: redeclaration of 'f5' must have the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:23:5: note: previous overload of function is here
// CHECK-NEXT: {{.*}}.c:26:5: error: redeclaration of 'f6' must not have the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:25:5: note: previous unmarked overload of function is here
// CHECK-NEXT: {{.*}}.c:33:11: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:34:5: error: redefinition of 'f9'
// CHECK-NEXT: {{.*}}.c:33:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:11: warning: omitting the parameter name in a function definition is a C23 extension
// CHECK-NEXT: {{.*}}.c:40:6: error: conflicting types for 'f11'
// CHECK-NEXT: {{.*}}.c:37:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:44:5: error: redefinition of 'f12' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:43:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:44:11: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:50:5: error: redefinition of 'g2'
// CHECK-NEXT: {{.*}}.c:49:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:5: error: redefinition of 'g4'
// CHECK-NEXT: {{.*}}.c:54:40: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:30: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:56:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:47: error: redefinition of 'g5'
// CHECK-NEXT: {{.*}}.c:56:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:61:5: error: redefinition of 'g6'
// CHECK-NEXT: {{.*}}.c:60:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:63:5: error: redefinition of 'g7'
// CHECK-NEXT: {{.*}}.c:62:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:64:29: warning: 'gnu_inline' attribute requires function to be marked 'inline', attribute ignored
// CHECK-NEXT: {{.*}}.c:66:5: error: redefinition of 'g8'
// CHECK-NEXT: {{.*}}.c:65:19: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:73:30: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:72:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:73:58: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:72:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:73:82: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:72:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:78:6: error: redeclaration of 'h4' must not have the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:77:6: note: previous unmarked overload of function is here
// CHECK-NEXT: {{.*}}.c:78:30: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:77:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:79:10: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:80:30: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:79:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:83:10: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:84:30: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:83:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:85:38: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:87:10: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:87:5: error: '_Alignas' must be specified on definition if it is specified on any declaration
// CHECK-NEXT: {{.*}}.c:88:8: note: declared with '_Alignas' attribute here
// CHECK-NEXT: {{.*}}.c:89:11: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:90:24: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:89:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:90:46: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:89:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:30: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:91:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:68: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:91:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:74: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:91:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:80: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:91:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:95:52: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:94:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:96:10: error: expressions of this kind are not supported yet
// CHECK-NEXT: {{.*}}.c:97:30: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:96:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:97:52: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:96:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:97:60: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:96:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:97:66: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:96:5: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
