// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// Attributes on a declaration after the definition: which are kept,
  so that they are too late there,
// and which are gone for a reason of their own; and what is left of those dropped from an earlier
// declaration. The expectations are Clang 18's.
// clang-format off
int base(int); extern int object; struct unknown_s;
int a1(void) { return 0; } int a1(void) __attribute__((zero_call_used_regs("skip")));
int a2 = 1; extern int a2 __attribute__((flatten));
int a3 = 1; extern int a3 __attribute__((returns_twice)); extern int a3 __attribute__((common));
int a4(void) { return 0; } int a4(void) __attribute__((flatten, cold));
int a5(void) { return 0; } int a5(void) __attribute__((unknown_x, device));
int b1 = 1; extern int b1 __attribute__((tls_model("nope")));
_Thread_local int b2 = 1; extern _Thread_local int b2 __attribute__((tls_model("nope")));
int b3(void) { return 0; } int b3(void) __attribute__((nomerge)); int (*b4)(void) = 0;
  extern int (*b4)(void) __attribute__((nomerge));
int b5 = 1; extern int b5 __attribute__((nomerge));
int b6(void) { return 0; } int b6(void) __attribute__((weakref));
static int b7 = 1; static int b7 __attribute__((weakref));
int b8(void) { return 0; } int b8(void) __attribute__((weak_import, tls_model("x")));
void b9(void) { } void b9(void) __attribute__((warn_unused_result)); void c1(void) { }
  void c1(void) __attribute__((pure, const));
int c2 = 1; extern int c2 __attribute__((weak_import)); int c3 = 1;
  extern int c3 __attribute__((cleanup(base)));
int c4(int) __attribute__((pure, const)); int c4(int a) { return a; } int c4(int)
  __attribute__((pure)); int c4(int) __attribute__((const));
void c5(int) __attribute__((pure, const)); void c5(int a) { } void c5(int) __attribute__((pure));
  void c5(int) __attribute__((const));
static int c6 __attribute__((weak)); static int c6 = 1; static int c6 __attribute__((weak));
extern int c7 __attribute__((weakref)); int c7 = 1; extern int c7 __attribute__((weakref));
static int c8(int) __attribute__((weak)); static int c8(int a) { return a; } static int c8(int)
  __attribute__((weak));
static int d1 __attribute__((alias("object"))) = 1; extern int d1 __attribute__((alias("object")));
static int d2(int) __attribute__((noreturn, weakref, cold)); static int d2(int a) { for (;;) ; }
  static int d2(int) __attribute__((cold, weakref));
int d3 __attribute__((noreturn(1))); int d4 __attribute__((noreturn));
  int d5 __attribute__((cdecl(1)));
inline int e1(void); int e2(void) { return e1(); } extern inline __attribute__((gnu_inline))
  int e1(void);
int e3(void); int e4(void) { return e3(); } extern inline __attribute__((gnu_inline)) int e3(void);
extern inline __attribute__((gnu_inline)) int e5(void); int e6(void) { return e5(); }
  inline int e5(void);
static int o(int) __attribute__((overloadable)); static int o(double)
  __attribute__((overloadable)); static int o(char *) __attribute__((overloadable));
int o1(void) { int (*p)(double) = o; return o(1) + p(1); }
int *f1(int a) { return 0; } int *f1(int) __attribute__((alloc_size(1), alloc_align(1)));
int f2(int a) { return 0; } int f2(int) __attribute__((alloc_size(1), assume_aligned(8)));
int f3(void) { return 0; } int f3(void) __attribute__((function_return("keep"), returns_nonnull));
int f4(int) __attribute__((alloc_align(1))); int (*f5)(int)
  __attribute__((alloc_align(1), alloc_size(1)));
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:4:3: error: unknown type name 'so'
// CHECK-NEXT: {{.*}}.c:4:10: error: expected ';' after top level declarator
// CHECK-NEXT: {{.*}}.c:9:56: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:9:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:10:42: error: 'flatten' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:11:42: warning: 'returns_twice' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:11:88: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:11:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:12:56: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:12:65: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:56: warning: unknown attribute 'unknown_x' ignored
// CHECK-NEXT: {{.*}}.c:13:67: warning: 'device' attribute ignored
// CHECK-NEXT: {{.*}}.c:14:42: error: 'tls_model' attribute only applies to thread-local variables
// CHECK-NEXT: {{.*}}.c:15:80: error: tls_model must be "global-dynamic", "local-dynamic", "initial-exec" or "local-exec"
// CHECK-NEXT: {{.*}}.c:16:56: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:41: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:16:73: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:42: warning: 'nomerge' attribute is ignored because 'b5' is not a function pointer
// CHECK-NEXT: {{.*}}.c:19:56: error: weakref declaration of 'b6' must also have an alias attribute
// CHECK-NEXT: {{.*}}.c:20:49: error: weakref declaration of 'b7' must also have an alias attribute
// CHECK-NEXT: {{.*}}.c:21:69: error: 'tls_model' attribute only applies to thread-local variables
// CHECK-NEXT: {{.*}}.c:21:56: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:21:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:48: warning: attribute 'warn_unused_result' cannot be applied to functions without return value
// CHECK-NEXT: {{.*}}.c:23:8: warning: 'const' attribute imposes more restrictions; 'pure' attribute ignored
// CHECK-NEXT: {{.*}}.c:23:8: warning: 'const' attribute on function returning 'void'; attribute ignored
// CHECK-NEXT: {{.*}}.c:24:42: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:24:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:40: error: use of undeclared identifier 'base'
// CHECK-NEXT: {{.*}}.c:26:5: warning: 'const' attribute imposes more restrictions; 'pure' attribute ignored
// CHECK-NEXT: {{.*}}.c:27:18: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:26:47: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:6: warning: 'const' attribute imposes more restrictions; 'pure' attribute ignored
// CHECK-NEXT: {{.*}}.c:28:6: warning: 'const' attribute on function returning 'void'; attribute ignored
// CHECK-NEXT: {{.*}}.c:28:68: warning: 'pure' attribute on function returning 'void'; attribute ignored
// CHECK-NEXT: {{.*}}.c:29:8: warning: 'const' attribute on function returning 'void'; attribute ignored
// CHECK-NEXT: {{.*}}.c:30:30: error: weak declaration cannot have internal linkage
// CHECK-NEXT: {{.*}}.c:30:86: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:30:49: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:31:30: error: weakref declaration of 'c7' must also have an alias attribute
// CHECK-NEXT: {{.*}}.c:31:82: error: weakref declaration of 'c7' must also have an alias attribute
// CHECK-NEXT: {{.*}}.c:32:35: error: weak declaration cannot have internal linkage
// CHECK-NEXT: {{.*}}.c:33:18: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:32:54: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:30: error: definition 'd1' cannot also be an alias
// CHECK-NEXT: {{.*}}.c:34:64: error: redefinition of 'd1'
// CHECK-NEXT: {{.*}}.c:34:12: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:45: error: weakref declaration of 'd2' must also have an alias attribute
// CHECK-NEXT: {{.*}}.c:36:37: error: weakref declaration of 'd2' must also have an alias attribute
// CHECK-NEXT: {{.*}}.c:37:23: error: 'noreturn' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:37:60: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:38:25: warning: 'cdecl' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:47:58: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:47:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:73: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:47:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:48:56: warning: 'alloc_size' attribute only applies to return values that are pointers
// CHECK-NEXT: {{.*}}.c:48:71: warning: 'assume_aligned' attribute only applies to return values that are pointers or references
// CHECK-NEXT: {{.*}}.c:49:81: warning: 'returns_nonnull' attribute only applies to return values that are pointers
// CHECK-NEXT: {{.*}}.c:49:56: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:49:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:50:28: warning: 'alloc_align' attribute only applies to return values that are pointers or references
// CHECK-NEXT: {{.*}}.c:51:18: warning: 'alloc_align' attribute only applies to return values that are pointers or references
// CHECK-NEXT: {{.*}}.c:51:34: warning: 'alloc_size' attribute only applies to return values that are pointers
// CHECK-NEXT: {{^}}END{{$}}
