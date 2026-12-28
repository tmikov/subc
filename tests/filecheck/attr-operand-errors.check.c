// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// Attributes with an error in their operand, or on a declaration with one. The expectations are
// Clang 18's.

int e1(int i) { __attribute__((opencl_unroll_hint(undeclared))) while (i) --i; return 0; }
int e2(int i) { __attribute__((opencl_unroll_hint(1.5))) while (i) --i; return 0; }
int e3(int i) { __attribute__((nomerge)) while (e2(undeclared)) --i; return 0; }
int e4(int i) { __attribute__((nomerge)) if (undeclared) e2(1); return i; }
void c1(void) { int x __attribute__((cleanup(undeclared))); int y __attribute__((cleanup(c1)));
  int z __attribute__((cleanup(1+))); }
undeclaredtype e5(void) __attribute__((pure, const));
undeclaredtype e6(void) __attribute__((const)) ;
int al; _Alignas(undeclared) int e7; _Alignas(undeclared) _Alignas(8) int e8; 
extern _Alignas(8) int e9; _Alignas(undeclared) extern int e9; extern _Alignas(16) int e9;
int sz = sizeof(int __attribute__((noreturn)));
  int s2 = sizeof(int __attribute__((noreturn(1))));int s3 = sizeof(int __attribute__((cdecl)));
int s4 = sizeof(int (*)(void) __attribute__((noreturn(1))));
  int s5 = sizeof(int(void) __attribute__((noreturn)));
enum E1 { A } __attribute__((alias("x")));
int p1(int p) { if (&p) return 1; if (&A) return 2; return p1 == 0; }

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:6:51: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:7:32: error: 'opencl_unroll_hint' attribute requires an integer constant
// CHECK-NEXT: {{.*}}.c:8:52: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:9:46: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:10:46: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:10:90: error: 'cleanup' function 'c1' must take 1 parameter
// CHECK-NEXT: {{.*}}.c:11:34: error: expected expression
// CHECK-NEXT: {{.*}}.c:12:1: error: unknown type name 'undeclaredtype'
// CHECK-NEXT: {{.*}}.c:13:1: error: unknown type name 'undeclaredtype'
// CHECK-NEXT: {{.*}}.c:14:18: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:14:47: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:15:37: error: use of undeclared identifier 'undeclared'
// CHECK-NEXT: {{.*}}.c:15:71: error: redeclaration has different alignment requirement (16 vs 8)
// CHECK-NEXT: {{.*}}.c:15:8: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:16:36: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:17:38: error: 'noreturn' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:17:88: warning: 'cdecl' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:18:31: error: expected ')'
// CHECK-NEXT: {{.*}}.c:18:16: note: to match this '('
// CHECK-NEXT: {{.*}}.c:19:29: error: expected ')'
// CHECK-NEXT: {{.*}}.c:19:18: note: to match this '('
// CHECK-NEXT: {{.*}}.c:20:30: error: 'alias' attribute only applies to functions and global variables
// CHECK-NEXT: {{.*}}.c:21:22: warning: address of 'p' will always evaluate to 'true'
// CHECK-NEXT: {{.*}}.c:21:39: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:21:60: warning: comparison of function 'p1' equal to a null pointer is always false
// CHECK-NEXT: {{.*}}.c:21:60: note: prefix with the address-of operator to silence this warning
// CHECK-NEXT: {{^}}END{{$}}
