// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// Declarations of a block that declare nothing start after the attributes before them, those of the
// file scope at them. The expectations are Clang 18's.

__attribute__((unused)) int;
int __attribute__((unused));
void f(void){ __attribute__((unused)) int; }
void g(void){ __attribute__((unused)) __attribute__((aligned(4))) const int; int x;
  __attribute__((unused)) static int; }
void h(void){ __attribute__((unused)) int __attribute__((unused));
  for (__attribute__((unused)) int;;) ; }
void i(void){ __attribute__((unused)) struct S; __attribute__((unused)) struct {int a;};
  __attribute__((unused)) enum {E1}; __attribute__((unused)) typedef int; __attribute__((unused))
  extern int; __attribute__((unused)) const; __attribute__((unused)) struct T {int a;} const; }
void j(void){ __attribute__((unused)) unknown_t x; __attribute__((unused)) int int x;
  __attribute__((unused)) x; __attribute__((unused)) *x; __attribute__((unused)) static x; }
struct K { __attribute__((unused)) int; int k; __attribute__((unused)) struct {int l;}; };
void k(void){ __attribute__((unused)) inline int; __attribute__((unused)) _Alignas(8) int;
  __attribute__((unused)) _Atomic int; }
void l(void){ __attribute__((unused)) int f(int a) { return 0;} }
void m(void){ __attribute__((unused)) int a b; }
void n(void){ __attribute__((unused)) signed; __attribute__((unused)) _Noreturn int;
  __attribute__((unused)) int typedef; }
void o(void){ __attribute__((unused)) _Static_assert(1, ""); __attribute__((unused))
  __extension__ int; __extension__ __attribute__((unused)) int; __extension__ int; }

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:6:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:7:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:8:39: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:9:67: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:10:27: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:11:39: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:12:8: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:13:30: warning: attribute 'unused' is ignored, place it after "struct" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}.c:13:73: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:14:18: warning: attribute 'unused' is ignored, place it after "enum" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}.c:14:62: warning: typedef requires a name
// CHECK-NEXT: {{.*}}.c:15:3: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:15:39: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:15:88: warning: 'const' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:15:61: warning: attribute 'unused' is ignored, place it after "struct" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}.c:16:39: error: unknown type name 'unknown_t'
// CHECK-NEXT: {{.*}}.c:16:80: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:16:84: error: redefinition of 'x'
// CHECK-NEXT: {{.*}}.c:16:49: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:27: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:17:55: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:17:55: error: redefinition of 'x'
// CHECK-NEXT: {{.*}}.c:16:49: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:89: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:17:89: error: redefinition of 'x'
// CHECK-NEXT: {{.*}}.c:16:49: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:12: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:19:39: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:19:39: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:19:75: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:20:27: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:21:52: error: function definition is not allowed here
// CHECK-NEXT: {{.*}}.c:22:44: error: expected ';' at end of declaration
// CHECK-NEXT: {{.*}}.c:23:39: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:23:71: error: '_Noreturn' can only appear on functions
// CHECK-NEXT: {{.*}}.c:23:71: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:24:27: warning: typedef requires a name
// CHECK-NEXT: {{.*}}.c:25:15: error: an attribute list cannot appear here
// CHECK-NEXT: {{.*}}.c:26:3: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:26:36: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:26:79: warning: declaration does not declare anything
// CHECK-NEXT: {{^}}END{{$}}
