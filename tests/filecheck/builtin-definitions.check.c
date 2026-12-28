// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// Definitions of builtin functions: only those that are library functions have one; and the types
// of those that do not return, in diagnostics. The expectations are Clang 18's.
// clang-format off
void a1(void) { exit(1); abort(); _Exit(2); }
void _Exit(long);
void __builtin_abort(int);
void __builtin_trap(int);
int abs(int a) { return a; }
int __builtin_abs(int a) { return a; }
int __builtin_abs(int a) { return a; }
static int __builtin_labs(long a) { return a; }
extern inline int __builtin_ffs(int a) { return a; }
long __builtin_strlen(int a) { return a; }
struct s __builtin_clz(int a) { }
int __builtin_popcount(unsigned a);
int a2(void) { return __builtin_popcount(1) + __builtin_ctz(1); }
int __builtin_popcount(unsigned a) { return a; }
int __builtin_ctz(unsigned a) { return a; }
int __builtin_parity() { return 1; }
int __builtin_clzl(a) unsigned long a; { return a; }
long __builtin_ffsl(a) int a; { return a; }
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:6:17: error: call to undeclared library function 'exit' with type 'void (int) __attribute__((noreturn))'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:6:17: note: include the header <stdlib.h> or explicitly provide a declaration for 'exit'
// CHECK-NEXT: {{.*}}.c:6:26: error: call to undeclared library function 'abort' with type 'void (void) __attribute__((noreturn))'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:6:26: note: include the header <stdlib.h> or explicitly provide a declaration for 'abort'
// CHECK-NEXT: {{.*}}.c:6:35: error: call to undeclared library function '_Exit' with type 'void (int) __attribute__((noreturn))'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:6:35: note: include the header <stdlib.h> or explicitly provide a declaration for '_Exit'
// CHECK-NEXT: {{.*}}.c:7:6: warning: incompatible redeclaration of library function '_Exit'
// CHECK-NEXT: {{.*}}.c:6:35: note: '_Exit' is a builtin with type 'void (int) __attribute__((noreturn))'
// CHECK-NEXT: {{.*}}.c:8:6: error: conflicting types for '__builtin_abort'
// CHECK-NEXT: {{.*}}.c:8:6: note: '__builtin_abort' is a builtin with type 'void (void) __attribute__((noreturn))'
// CHECK-NEXT: {{.*}}.c:9:6: error: conflicting types for '__builtin_trap'
// CHECK-NEXT: {{.*}}.c:9:6: note: '__builtin_trap' is a builtin with type 'void (void) __attribute__((noreturn))'
// CHECK-NEXT: {{.*}}.c:11:5: error: definition of builtin function '__builtin_abs'
// CHECK-NEXT: {{.*}}.c:14:19: error: definition of builtin function '__builtin_ffs'
// CHECK-NEXT: {{.*}}.c:15:6: error: conflicting types for '__builtin_strlen'
// CHECK-NEXT: {{.*}}.c:15:6: note: '__builtin_strlen' is a builtin with type 'unsigned long (const char *)'
// CHECK-NEXT: {{.*}}.c:16:10: error: conflicting types for '__builtin_clz'
// CHECK-NEXT: {{.*}}.c:16:10: note: '__builtin_clz' is a builtin with type 'int (unsigned int)'
// CHECK-NEXT: {{.*}}.c:19:5: error: definition of builtin function '__builtin_popcount'
// CHECK-NEXT: {{.*}}.c:20:5: error: definition of builtin function '__builtin_ctz'
// CHECK-NEXT: {{.*}}.c:21:5: error: definition of builtin function '__builtin_parity'
// CHECK-NEXT: {{.*}}.c:22:5: error: definition of builtin function '__builtin_clzl'
// CHECK-NEXT: {{.*}}.c:23:6: error: conflicting types for '__builtin_ffsl'
// CHECK-NEXT: {{.*}}.c:23:6: note: '__builtin_ffsl' is a builtin with type 'int (long)'
// CHECK-NEXT: {{.*}}.c:23:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23
// CHECK-NEXT: {{^}}END{{$}}
