// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// The arguments of the thread safety attributes, `enable_if` and `diagnose_if`: expressions, with
// the parameters of a function in scope only where Clang has them. The expectations are Clang 18's.

struct M {int a; int *b;} m, *pm; int gi(void); struct M *getm(void);
int a6 __attribute__((guarded_by(gi())));
int a7 __attribute__((guarded_by((struct M*)pm)));
int a8 __attribute__((guarded_by(*(int*)pm)));
int a10 __attribute__((guarded_by(sizeof(int*))));
int a11 __attribute__((guarded_by((int[]){1})));
void l3(void) __attribute__((exclusive_locks_required(getm())));
void h(int a) __attribute__((enable_if(__builtin_object_size((void*)0, 0) != -1, "x")));
void l4(struct M *q) __attribute__((exclusive_lock_function(q)));
void l5(struct M *q) __attribute__((exclusive_lock_function(q->b, &q->a)));
void l6(struct M *q) __attribute__((exclusive_lock_function(nope)));
__attribute__((exclusive_lock_function(q))) void l7(struct M *q);
void (*l8)(struct M *q) __attribute__((exclusive_lock_function(q)));
void l9(struct M *q) __attribute__((exclusive_trylock_function(1, q)));
void lb(struct M *q) __attribute__((exclusive_trylock_function(1, q))) ;
__attribute__((exclusive_lock_function(q))) void lc(struct M *q) { }
struct S { int mu; int d __attribute__((guarded_by(mu))); int (*fp)(struct M *z)
  __attribute__((exclusive_lock_function(z))); };
void e1(int a) __attribute__((enable_if(a > 0, "no")));
void e2(int a) __attribute__((enable_if(b > 0, "no")));
void e3(int a) __attribute__((diagnose_if(a, "no", "warning")));
void e5(int a) __attribute__((unlock_function(a)));
void e6(int a) __attribute__((locks_excluded(a)));
void e7(int a) __attribute__((lock_returned(a)));
void e8(int a) __attribute__((assert_capability(a)));
void e9(int a) __attribute__((requires_capability(a, 1)));
void ea(int a) __attribute__((annotate("x", a)));
void eb(int a) __attribute__((acquired_after(a)));
void ec(int a) __attribute__((alloc_size(a)));
void ed(int a) __attribute__((unknown_x(a)));
void ee(int a) __attribute__((aligned(a)));
void ef(int a, int b[1] __attribute__((guarded_by(a))));
int *(eg)(int a) __attribute__((exclusive_lock_function(a))) __asm__("x");
int *eh(int a)  __asm__("x") __attribute__((exclusive_lock_function(a)));
int (*ei(int a))(int c) __attribute__((exclusive_lock_function(a, c)));
void b1(void) { void z(int k) __attribute__((exclusive_lock_function(k))); int loc;
  int y __attribute__((guarded_by(loc))); }
__attribute__((objc_bridge_related(NSString,,))) struct B1;
struct __attribute__((objc_bridge_related(NSString,,))) B2;
struct __attribute__((objc_bridge_related(NSString,a:,b))) B3;
int bb1 = 1, *g2 __attribute__((guarded_by(bb1 +)));
int g3 __attribute__((guarded_by()));
int g4 __attribute__((guarded_by(1,2)));
int g5 __attribute__((guarded_by(int)));
int g6 __attribute__((guarded_by(1 2)));
int g7 __attribute__((guarded_by(gi()()) ));
int g8 __attribute__((guarded_by(pm->zz)));
int g9 __attribute__((guarded_by((1)));

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:16:61: error: use of undeclared identifier 'nope'
// CHECK-NEXT: {{.*}}.c:17:40: error: use of undeclared identifier 'q'
// CHECK-NEXT: {{.*}}.c:18:64: error: use of undeclared identifier 'q'
// CHECK-NEXT: {{.*}}.c:21:40: error: use of undeclared identifier 'q'
// CHECK-NEXT: {{.*}}.c:22:52: error: use of undeclared identifier 'mu'
// CHECK-NEXT: {{.*}}.c:23:42: error: use of undeclared identifier 'z'
// CHECK-NEXT: {{.*}}.c:25:41: error: use of undeclared identifier 'b'
// CHECK-NEXT: {{.*}}.c:32:45: error: use of undeclared identifier 'a'
// CHECK-NEXT: {{.*}}.c:33:31: warning: 'acquired_after' attribute only applies to non-static data members and global variables
// CHECK-NEXT: {{.*}}.c:34:42: error: use of undeclared identifier 'a'
// CHECK-NEXT: {{.*}}.c:35:31: warning: unknown attribute 'unknown_x' ignored
// CHECK-NEXT: {{.*}}.c:36:39: error: use of undeclared identifier 'a'
// CHECK-NEXT: {{.*}}.c:37:40: warning: 'guarded_by' attribute only applies to non-static data members and global variables
// CHECK-NEXT: {{.*}}.c:39:69: error: use of undeclared identifier 'a'
// CHECK-NEXT: {{.*}}.c:40:67: error: use of undeclared identifier 'c'
// CHECK-NEXT: {{.*}}.c:42:24: warning: 'guarded_by' attribute only applies to non-static data members and global variables
// CHECK-NEXT: {{.*}}.c:43:16: warning: attribute 'objc_bridge_related' is ignored, place it after "struct" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}.c:46:49: error: expected expression
// CHECK-NEXT: {{.*}}.c:47:23: error: 'guarded_by' attribute takes one argument
// CHECK-NEXT: {{.*}}.c:48:23: error: 'guarded_by' attribute takes one argument
// CHECK-NEXT: {{.*}}.c:49:34: error: expected expression
// CHECK-NEXT: {{.*}}.c:50:35: error: expected ')'
// CHECK-NEXT: {{.*}}.c:50:35: error: expected ')'
// CHECK-NEXT: {{.*}}.c:50:39: error: extraneous ')' before ';'
// CHECK-NEXT: {{.*}}.c:51:38: error: called object type 'int' is not a function or function pointer
// CHECK-NEXT: {{.*}}.c:52:38: error: no member named 'zz' in 'struct M'
// CHECK-NEXT: {{.*}}.c:53:39: error: expected ')'
// CHECK-NEXT: {{^}}END{{$}}
