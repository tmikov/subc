// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// The arguments of the thread safety attributes are not evaluated: no function is used in them, and
// nothing is said of what they would do. The expectations are Clang 18's.

int arr[2]; static int once(void); static int twice(void); static int n; extern int ext;
int a1 __attribute__((guarded_by(arr[5])));
int a2 __attribute__((guarded_by(once() + 1)));
int a3 __attribute__((guarded_by(1 << 40)));
int a4 __attribute__((guarded_by(n++)));
int a5 __attribute__((guarded_by(*(int *)0)));
int a6 __attribute__((guarded_by(arr + 7)));
int a7 __attribute__((guarded_by(1 / 0)));
int a8 __attribute__((guarded_by(-1 >> 33)));
int a9 __attribute__((guarded_by(2147483647 + 1)));
int b1 __attribute__((guarded_by((char)300)));
int b2 __attribute__((guarded_by(&*(void *)0)));
inline int in(void) { return 1; }
static int b3 __attribute__((guarded_by(n == n)));
int b4 __attribute__((guarded_by((n = 5, n))));
void f(void) {
  int l __attribute__((guarded_by(arr[5] + twice())));
  int m __attribute__((guarded_by(1 / 0))); int o[2]; int q __attribute__((guarded_by(o[3])));
}
int c1(void *v, int n) __attribute__((exclusive_locks_required(*v, *(void *)0)));
int c2(int n) __attribute__((exclusive_locks_required(sizeof(int[n]), 1 / 0, (n, 2), n == 1)));
int c3(volatile int n) __attribute__((exclusive_locks_required(n = 3, _Generic(n++, int: 1))));

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:22:24: warning: 'guarded_by' attribute only applies to non-static data members and global variables
// CHECK-NEXT: {{.*}}.c:23:24: warning: 'guarded_by' attribute only applies to non-static data members and global variables
// CHECK-NEXT: {{.*}}.c:23:76: warning: 'guarded_by' attribute only applies to non-static data members and global variables
// CHECK-NEXT: {{.*}}.c:27:81: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{^}}END{{$}}
