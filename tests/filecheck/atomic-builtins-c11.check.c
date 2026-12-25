// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The builtins `__c11_atomic_*` in valid C11 that Clang 18 rejects. An atomic type of an incomplete
// type: such an object cannot be read or written as a whole, with the error of an incomplete type,
// but it can once the type is complete. A call in a brace-enclosed list for an atomic structure
// that another list overrides: its side effects are lost.
// clang-format off
struct Inc; extern _Atomic(struct Inc) *ip; extern _Atomic(void) *vp; extern const _Atomic(void) *cvp;
int a1 = sizeof(__c11_atomic_load(ip, 5));
int a2 = sizeof(__c11_atomic_store(ip, 1, 5));
int a3 = sizeof(__c11_atomic_load(vp, 5));
int a4 = sizeof(__c11_atomic_exchange(vp, 1, 5));
int a5 = sizeof(__c11_atomic_store(cvp, 1, 5));
int a6 = sizeof(__c11_atomic_fetch_add(ip, 1, 5));
int a7 = sizeof(__atomic_load(ip, ip, 5));
struct Inc { int a; };
extern __typeof__(__c11_atomic_load(ip, 5)) b1; extern struct Inc b1;

extern _Atomic int i;
struct { _Atomic struct { int a, b; } s; } c1 = {.s = {1, __c11_atomic_load(&i, 5)}, .s = {2}};

// CHECK: {{.*}}.c:10:35: error: incomplete type 'struct Inc' where a complete type is required
// CHECK-NEXT: {{.*}}.c:9:8: note: forward declaration of 'struct Inc'
// CHECK-NEXT: {{.*}}.c:11:36: error: incomplete type 'struct Inc' where a complete type is required
// CHECK-NEXT: {{.*}}.c:9:8: note: forward declaration of 'struct Inc'
// CHECK-NEXT: {{.*}}.c:12:35: error: incomplete type 'void' where a complete type is required
// CHECK-NEXT: {{.*}}.c:13:39: error: incomplete type 'void' where a complete type is required
// CHECK-NEXT: {{.*}}.c:14:17: error: address argument to atomic operation must be a pointer to non-const _Atomic type ('const _Atomic(void) *' invalid)
// CHECK-NEXT: {{.*}}.c:15:17: error: address argument to atomic operation must be a pointer to atomic integer, pointer or supported floating point type ('_Atomic(struct Inc) *' invalid)
// CHECK-NEXT: {{.*}}.c:16:17: error: address argument to atomic operation must be a pointer to a trivially-copyable type ('_Atomic(struct Inc) *' invalid)
// CHECK-NEXT: {{.*}}.c:21:91: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:21:55: note: previous initialization with side effects is here (side effects will not occur at run time)
// CHECK-NEXT: END
