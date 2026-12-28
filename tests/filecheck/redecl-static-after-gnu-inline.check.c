// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -pedantic -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// A `static` function after a GNU89 inline definition, in every order with other declarations and
// uses. The expectations are Clang 18's.

extern inline __attribute__((gnu_inline)) int a1(void){return 1;}
static int a1(void){return 2;}
extern inline __attribute__((gnu_inline)) int a2(void){return 1;}
static int a2(void);
extern inline __attribute__((gnu_inline)) int a3(void);
static int a3(void){return 2;}
extern inline __attribute__((gnu_inline)) int a4(void){return 1;}
int ua4(void){return a4();}
static int a4(void){return 2;}
extern inline __attribute__((gnu_inline)) int a6(void){return 1;}
int a6(void);
static int a6(void){return 2;}
extern inline __attribute__((gnu_inline)) int a7(void){return 1;}
static int a7(void){return 2;}
int a7(void);
extern inline __attribute__((gnu_inline)) int a9(void){return 1;}
static int a9(void);
int ua9(void){return a9();}
extern inline __attribute__((gnu_inline)) int b1(void){return 1;}
static inline int b1(void){return 2;}
extern inline __attribute__((gnu_inline)) int b2(void){return 1;}
static __attribute__((gnu_inline)) inline int b2(void){return 2;}
int b3(void);
extern inline __attribute__((gnu_inline)) int b3(void){return 1;}
static int b3(void){return 2;}
extern inline __attribute__((gnu_inline)) int b4(void){return 1;}
static int b4(int x){return 2;}
extern inline __attribute__((gnu_inline)) int b5(void){return 1;}
int b5(void){return 1;}
static int b5(void){return 2;}
inline __attribute__((gnu_inline)) int b6(void){return 1;}
static int b6(void){return 2;}
extern inline __attribute__((gnu_inline)) int b7(void){return 1;}
static long b7(void);
extern inline __attribute__((gnu_inline)) int b8(void){return 1;}
void ub8(void){ static int b8(void); }
extern inline __attribute__((gnu_inline)) int b9(void){return 1;}
void ub9(void){ int b9(void); }
static int b9(void) {return 2;}
extern inline __attribute__((gnu_inline)) int c1(void){return 1;}
static int c1(void) __attribute__((unused));
extern int c1(void);
extern inline __attribute__((gnu_inline)) int c2(void){return 1;}
static int c2; 
extern __attribute__((gnu_inline)) int c3(void){return 1;}
static int c3(void);
extern inline __attribute__((gnu_inline, overloadable)) int c5(void){return 1;}
static __attribute__((overloadable)) int c5(void){return 1;} 
static int c6(void);
extern inline __attribute__((gnu_inline)) int c6(void){return 1;}
static int c6(void){return 2;}
extern inline __attribute__((gnu_inline)) int abs(int x){return 1;}
static int abs(int x){return 2;}

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:17:12: error: static declaration of 'a6' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:16:5: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:32:12: error: conflicting types for 'b4'
// CHECK-NEXT: {{.*}}.c:31:47: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:12: error: static declaration of 'b5' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:34:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:12: error: static declaration of 'b6' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:36:40: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:39:13: error: conflicting types for 'b7'
// CHECK-NEXT: {{.*}}.c:38:47: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:41:17: error: function declared in block scope cannot have 'static' storage class
// CHECK-NEXT: {{.*}}.c:46:36: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:45:47: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:49:12: error: redefinition of 'c2' as different kind of symbol
// CHECK-NEXT: {{.*}}.c:48:47: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:50:23: warning: 'gnu_inline' attribute requires function to be marked 'inline', attribute ignored
// CHECK-NEXT: {{.*}}.c:51:12: error: static declaration of 'c3' follows non-static declaration
// CHECK-NEXT: {{.*}}.c:50:40: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
