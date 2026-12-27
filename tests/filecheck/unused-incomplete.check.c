// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -w -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A value that nothing uses, cast to `void` or on the left of a comma, must be of a complete type,
// as in an expression statement; so must the right operand of a comma. An assignment to a cast to
// `void` is one to no lvalue, not to the lvalue it casts.
// clang-format off
struct S { int a; } s;
int i, arr[3], *p;
int f1(int);
void fv(void);
struct I; extern struct I inc;
enum N; extern enum N *pn;
extern int unknown[];
void *vp;
void a01(void) { (void)inc; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:24: error: incomplete type 'struct I' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:8: note: forward declaration of 'struct I'{{$}}
void a02(void) { (void)(inc); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: incomplete type 'struct I' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:8: note: forward declaration of 'struct I'{{$}}
void a03(void) { (void)*pn; }
void a04(void) { (void)unknown; }
void a05(void) { (void)*vp; }
void a06(void) { (void)fv; }
void a07(void) { (void)s; }
void a08(void) { (const void)inc; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: incomplete type 'struct I' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:8: note: forward declaration of 'struct I'{{$}}
void a09(void) { (void)p = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
void a10(void) { (const void)p = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expression is not assignable{{$}}
void a11(void) { ((void)p) = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expression is not assignable{{$}}
void a12(void) { (int)i = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: assignment to cast is illegal, lvalue casts are not supported{{$}}
void a13(void) { (void)1 = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
void a14(void) { (void)__builtin_fabs; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: builtin functions must be directly called{{$}}
void a15(void) { (void)inc, (void)i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: incomplete type 'struct I' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-32]]:8: note: forward declaration of 'struct I'{{$}}
int x01 = ((void)inc, 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: incomplete type 'struct I' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:8: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:21: error: initializer element is not a compile-time constant{{$}}
int x02 = (inc, 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: incomplete type 'struct I' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-39]]:8: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: error: initializer element is not a compile-time constant{{$}}
int x03 = (*pn, 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: initializer element is not a compile-time constant{{$}}
int x04 = (unknown, 1);
int x05 = (1, inc);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: incomplete type 'struct I' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-46]]:8: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: error: initializing 'int' with an expression of incompatible type 'struct I'{{$}}
int x06 = (1, *pn);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: incomplete type 'enum N' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-49]]:6: note: forward declaration of 'enum N'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: error: initializing 'int' with an expression of incompatible type 'enum N'{{$}}
int x07 = ((void)1, fv());
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: initializing 'int' with an expression of incompatible type 'void'{{$}}
void x08(void) { inc, (void)i; inc, 1; for (inc, (void)i; ; ) i; (void)i, inc; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: incomplete type 'struct I' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-56]]:8: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: error: incomplete type 'struct I' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-58]]:8: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:45: error: incomplete type 'struct I' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-60]]:8: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:73: error: incomplete type 'struct I' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-62]]:8: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
