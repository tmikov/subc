// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -pedantic -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// The `static` function after a GNU89 inline definition has internal linkage, as in GCC and by C11
// 6.2.2p3. Clang 18 gives it that of the inline definition: it exports the function, and rejects a
// second `static` declaration.

extern inline __attribute__((gnu_inline)) int a5(void){return 1;}
static int a5(void);
static int a5(void){return 2;}
int ua5(void){return a5();}
extern inline __attribute__((gnu_inline)) int a8(void){return 1;}
static int a8(void){return 2;}
static int a8(void){return 3;}
extern inline __attribute__((gnu_inline)) int c4(void){return 1;}
static int c4(void);
inline int uc4(void) { return c4(); }
extern inline __attribute__((gnu_inline, weak)) int c7(void){return 1;}
static int c7(void){return 2;}

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:13:12: error: redefinition of 'a8'
// CHECK-NEXT: {{.*}}.c:12:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:31: warning: static function 'c4' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:16:1: note: use 'static' to give inline function 'uc4' internal linkage
// CHECK-NEXT: {{.*}}.c:14:47: note: 'c4' declared here
// CHECK-NEXT: {{^}}END{{$}}
