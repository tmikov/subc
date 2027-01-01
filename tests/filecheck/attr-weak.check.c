// RUN: { s() { echo "== $1"; ! %subc --target=$1 -fsyntax-only -ferror-limit=0 %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; s x86_64-linux-gnu; s arm64-apple-macos14; echo END; } | %filecheck %s

// Weak objects and functions: their address may be null, so that no comparison of it with a null
// pointer is known, nor a constant; and where `weak_import` can be. The expectations are Clang 18's
// (but for the note `suffix with parentheses to turn this into a function call`).
// clang-format off
typedef int a1 __attribute__((weak_import)); int a2(int p __attribute__((weak_import)));
struct __attribute__((weak_import)) a3 { int m __attribute__((weak_import)); };
enum __attribute__((weak_import)) a4 { A __attribute__((weak_import)) };
__attribute__((weak_import)) int a5(void) { int a __attribute__((weak_import)); return 1; }
void a6(void) { static int a __attribute__((weak_import));
  extern int b __attribute__((weak_import)); }
extern int a7 __attribute__((weak_import)) = 1; _Thread_local int a8 __attribute__((weak_import));
int a9 __attribute__((weak_import)) = 1;
extern int b1 __attribute__((weak_import)); int b2 = &b1 != 0;
int b3(void) __attribute__((weak_import)); int b4 = b3 != 0; int b3(void) { return 1; }
  int b5 = b3 != 0;
extern int b6 __attribute__((weak_import)); int b6 = 1; int b7 = &b6 != 0; extern int b6;
int b8 = &b6 != 0;
extern int c1 __attribute__((weak)); extern int c2(void) __attribute__((weak));
static int c3(void) __attribute__((weakref("x"))); static int c4 __attribute__((weakref("y")));
extern int c5[3] __attribute__((weak)); struct s { int a, b; };
  extern struct s c6 __attribute__((weak));
int d1 = &c1 != 0; int d2 = c2 != 0; int d3 = c3 != 0; int d4 = &c4 != 0;
int d5 = !!c2; int d6 = c5 ? 1 : 2; int d7 = &c6.b ? 1 : 2; _Bool d8 = &c1;
int *d9 = &c1; int (*e1)(void) = c2; _Static_assert(&c1 != 0, "");
extern int e2; extern int e3(void); int e4 = &e2 != 0; int e5 = e3 != 0; _Bool e6 = &e2;
int e7 = e3 != 0; extern int e3(void) __attribute__((weak)); int e8 = e3 != 0;
void f1(void) {
  extern int l1(void) __attribute__((weak)); extern int l2 __attribute__((weak)); extern int l3;
  (void)(c2 && 1); (void)(c2 ? 1 : 2); (void)(c2 == 0); (void)(c5 == 0); (void)!c5;
    (void)(&c6.b == 0);
  (void)(l1 && 1); (void)(l1 == 0); (void)(&l2 && 1); (void)(&l2 == 0); (void)(&l3 == 0);
}
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:7:31: warning: 'weak_import' attribute only applies to variables and functions
// CHECK-NEXT: {{.*}}.c:7:74: warning: 'weak_import' attribute cannot be specified on a definition
// CHECK-NEXT: {{.*}}.c:8:23: warning: 'weak_import' attribute only applies to variables and functions
// CHECK-NEXT: {{.*}}.c:8:63: warning: 'weak_import' attribute only applies to variables and functions
// CHECK-NEXT: {{.*}}.c:9:21: warning: 'weak_import' attribute only applies to variables and functions
// CHECK-NEXT: {{.*}}.c:9:57: warning: 'weak_import' attribute only applies to variables and functions
// CHECK-NEXT: {{.*}}.c:10:66: warning: 'weak_import' attribute cannot be specified on a definition
// CHECK-NEXT: {{.*}}.c:11:45: warning: 'weak_import' attribute cannot be specified on a definition
// CHECK-NEXT: {{.*}}.c:13:12: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:13:85: warning: 'weak_import' attribute cannot be specified on a definition
// CHECK-NEXT: {{.*}}.c:14:23: warning: 'weak_import' attribute cannot be specified on a definition
// CHECK-NEXT: {{.*}}.c:15:58: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:16:56: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:17:12: warning: comparison of function 'b3' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:17:12: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:17:12: note: suffix with parentheses to turn this into a function call
// CHECK-NEXT: {{.*}}.c:18:67: warning: comparison of address of 'b6' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:18:70: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:19:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:24:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:24:32: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:24:50: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:24:69: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:25: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:50: warning: address of 'c6.b' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:25:46: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:72: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:26:53: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:26:57: note: comparison against address of weak declaration '&c1' can only be performed at runtime
// CHECK-NEXT: {{.*}}.c:27:47: warning: comparison of address of 'e2' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:27:65: warning: comparison of function 'e3' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:27:65: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:27:65: note: suffix with parentheses to turn this into a function call
// CHECK-NEXT: {{.*}}.c:27:86: warning: address of 'e2' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:28:10: warning: comparison of function 'e3' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:28:10: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:28:10: note: suffix with parentheses to turn this into a function call
// CHECK-NEXT: {{.*}}.c:28:74: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:32:16: warning: comparison of address of 'c6.b' equal to a null pointer is always false
// CHECK-NEXT: {{.*}}.c:33:81: warning: comparison of address of 'l3' equal to a null pointer is always false
// CHECK-NEXT: {{^}}== arm64-apple-macos14{{$}}
// CHECK-NEXT: {{.*}}.c:7:31: warning: 'weak_import' attribute only applies to variables and functions
// CHECK-NEXT: {{.*}}.c:7:74: warning: 'weak_import' attribute cannot be specified on a definition
// CHECK-NEXT: {{.*}}.c:8:23: warning: 'weak_import' attribute only applies to variables and functions
// CHECK-NEXT: {{.*}}.c:8:63: warning: 'weak_import' attribute only applies to variables and functions
// CHECK-NEXT: {{.*}}.c:9:57: warning: 'weak_import' attribute only applies to variables and functions
// CHECK-NEXT: {{.*}}.c:10:66: warning: 'weak_import' attribute cannot be specified on a definition
// CHECK-NEXT: {{.*}}.c:11:45: warning: 'weak_import' attribute cannot be specified on a definition
// CHECK-NEXT: {{.*}}.c:13:12: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:13:85: warning: 'weak_import' attribute cannot be specified on a definition
// CHECK-NEXT: {{.*}}.c:14:23: warning: 'weak_import' attribute cannot be specified on a definition
// CHECK-NEXT: {{.*}}.c:15:58: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:16:56: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:17:12: warning: comparison of function 'b3' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:17:12: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:17:12: note: suffix with parentheses to turn this into a function call
// CHECK-NEXT: {{.*}}.c:18:67: warning: comparison of address of 'b6' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:18:70: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:19:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:24:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:24:32: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:24:50: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:24:69: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:25: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:50: warning: address of 'c6.b' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:25:46: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:72: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:26:53: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:26:57: note: comparison against address of weak declaration '&c1' can only be performed at runtime
// CHECK-NEXT: {{.*}}.c:27:47: warning: comparison of address of 'e2' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:27:65: warning: comparison of function 'e3' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:27:65: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:27:65: note: suffix with parentheses to turn this into a function call
// CHECK-NEXT: {{.*}}.c:27:86: warning: address of 'e2' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:28:10: warning: comparison of function 'e3' not equal to a null pointer is always true
// CHECK-NEXT: {{.*}}.c:28:10: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{.*}}.c:28:10: note: suffix with parentheses to turn this into a function call
// CHECK-NEXT: {{.*}}.c:28:74: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:32:16: warning: comparison of address of 'c6.b' equal to a null pointer is always false
// CHECK-NEXT: {{.*}}.c:33:81: warning: comparison of address of 'l3' equal to a null pointer is always false
// CHECK-NEXT: {{^}}END{{$}}
