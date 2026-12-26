// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A builtin whose type Clang checks apart cannot be declared again, with its own type or another,
// used before or not; the error's note is where it was first used or declared. It stays what it
// was. Only a `static` function that comes first hides it.
// clang-format off
extern int i; extern long l; extern void *vp;
int __builtin_constant_p();
int __builtin_constant_p(int);
enum { A1 = __builtin_constant_p(1) };
void *__builtin_launder(void *);
extern __typeof__(__builtin_launder(&i)) a2; extern int *a2;
void __atomic_load_n();
int __atomic_load_n(int *, int);
extern __typeof__(__atomic_load_n(&l, 0)) a3; extern long a3;
extern __typeof__(__sync_fetch_and_add(&i, 1)) a4;
int __sync_fetch_and_add(int *, int);
static int __sync_fetch_and_add(int *, int);
int __sync_fetch_and_add_4(volatile int *, int, ...);
int __atomic_xor_fetch(int *p, int v, int o) { return 1; }

static long __sync_fetch_and_sub(int *, int, long);
extern __typeof__(__sync_fetch_and_sub(&i, 1, 2)) b1; extern long b1;
void __sync_synchronize(void);
_Bool __c11_atomic_is_lock_free(unsigned long);

// CHECK: {{.*}}.c:8:5: error: cannot redeclare builtin function '__builtin_constant_p'
// CHECK-NEXT: {{.*}}.c:8:5: note: '__builtin_constant_p' is a builtin with type 'int ()'
// CHECK-NEXT: {{.*}}.c:9:5: error: cannot redeclare builtin function '__builtin_constant_p'
// CHECK-NEXT: {{.*}}.c:8:5: note: '__builtin_constant_p' is a builtin with type 'int ()'
// CHECK-NEXT: {{.*}}.c:11:7: error: cannot redeclare builtin function '__builtin_launder'
// CHECK-NEXT: {{.*}}.c:11:7: note: '__builtin_launder' is a builtin with type 'void *(void *)'
// CHECK-NEXT: {{.*}}.c:13:6: error: cannot redeclare builtin function '__atomic_load_n'
// CHECK-NEXT: {{.*}}.c:13:6: note: '__atomic_load_n' is a builtin with type 'void ()'
// CHECK-NEXT: {{.*}}.c:14:5: error: cannot redeclare builtin function '__atomic_load_n'
// CHECK-NEXT: {{.*}}.c:13:6: note: '__atomic_load_n' is a builtin with type 'void ()'
// CHECK-NEXT: {{.*}}.c:17:5: error: cannot redeclare builtin function '__sync_fetch_and_add'
// CHECK-NEXT: {{.*}}.c:16:19: note: '__sync_fetch_and_add' is a builtin with type 'void ()'
// CHECK-NEXT: {{.*}}.c:18:12: error: cannot redeclare builtin function '__sync_fetch_and_add'
// CHECK-NEXT: {{.*}}.c:16:19: note: '__sync_fetch_and_add' is a builtin with type 'void ()'
// CHECK-NEXT: {{.*}}.c:19:5: error: cannot redeclare builtin function '__sync_fetch_and_add_4'
// CHECK-NEXT: {{.*}}.c:16:19: note: '__sync_fetch_and_add_4' is a builtin with type 'int (volatile int *, int, ...)'
// CHECK-NEXT: {{.*}}.c:20:5: error: cannot redeclare builtin function '__atomic_xor_fetch'
// CHECK-NEXT: {{.*}}.c:20:5: note: '__atomic_xor_fetch' is a builtin with type 'void ()'
// CHECK-NEXT: END
