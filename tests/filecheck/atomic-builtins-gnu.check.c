// RUN: out=$(%subc --target=x86_64-linux-gnu -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: out=$(%subc --target=arm64-apple-macos -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The builtins `__atomic_*` and `__sync_*` with atomic operands, as in Clang: the address of an
// atomic object is refused as one of the wrong kind; another pointer to one is incompatible; a
// value is read. The builtins on flags and the lock-free ones take any pointer. The qualifier of a
// const object is reported before its kind by `__atomic_*`, after it by `__sync_*`.
// clang-format off
struct S { int a; }; struct M { _Atomic int m; };
extern _Atomic int i; extern const _Atomic int ci; extern int *_Atomic p; extern _Atomic float f;
extern _Atomic struct S s; extern _Atomic int arr[3]; extern _Atomic char c;
extern int ni; extern int *np; extern struct S ns; extern struct M m; extern const struct M cm;
extern const struct S ncs; extern const float ncf; extern const int nca[3]; extern int na[3];
extern const int nci; extern int fn(int);
#define TYPE(name, type, e) extern __typeof__(e) name; extern type name

#ifdef VALID
TYPE(i1, int, __atomic_load_n(np, i));
TYPE(i1, int, __atomic_fetch_add(np, i, 5));
TYPE(i1, int, __atomic_exchange_n(np, c, 5));
TYPE(i1, int, __atomic_load_n(p, 5));
TYPE(i1, int, __sync_fetch_and_add(np, i));
TYPE(i1, int, __sync_val_compare_and_swap(np, i, c));
TYPE(i1, int, __sync_fetch_and_add(p, f));
TYPE(b1, _Bool, __atomic_test_and_set(&i, 5));
TYPE(b1, _Bool, __atomic_always_lock_free(sizeof(i), &i));
TYPE(b1, _Bool, __atomic_is_lock_free(sizeof(i), &ci));
TYPE(b1, _Bool, __atomic_compare_exchange_n(np, p, i, i, i, i));
extern __typeof__(__atomic_store_n(np, i, 5)) *v1;
extern __typeof__(__atomic_clear(&s, 5)) *v1;
extern __typeof__(__atomic_load(&m, &m, 5)) *v1;
extern __typeof__(__atomic_store(&na, &na, 5)) *v1;

#else

int a1 = sizeof(__atomic_load_n(&i, 5));
int a2 = sizeof(__atomic_store_n(&i, 1, 5));
int a3 = sizeof(__atomic_exchange_n(&p, 1, 5));
int a4 = sizeof(__atomic_compare_exchange_n(&i, np, 1, 0, 5, 5));
int a5 = sizeof(__atomic_load(&i, np, 5));
int a6 = sizeof(__atomic_store(&s, &ns, 5));
int a7 = sizeof(__atomic_exchange(&i, np, np, 5));
int a8 = sizeof(__atomic_compare_exchange(&i, np, np, 0, 5, 5));
int a9 = sizeof(__atomic_fetch_add(&i, 1, 5));
int a10 = sizeof(__atomic_sub_fetch(&f, 1, 5));
int a11 = sizeof(__atomic_fetch_and(&i, 1, 5));
int a12 = sizeof(__atomic_nand_fetch(&i, 1, 5));
int a13 = sizeof(__atomic_fetch_max(&i, 1, 5));
int a14 = sizeof(__atomic_load(&arr, np, 5));
int a15 = sizeof(__atomic_load_n(i, ns));

int b1 = sizeof(__atomic_load(np, &i, 5));
int b2 = sizeof(__atomic_store(np, &i, 5));
int b3 = sizeof(__atomic_exchange(np, &i, &c, 5));
int b4 = sizeof(__atomic_compare_exchange_n(np, &i, 1, 0, 5, 5));
int b5 = sizeof(__atomic_compare_exchange(np, np, &i, 0, 5, 5));
int b6 = sizeof(__atomic_store_n(np, p, 5));
int b7 = sizeof(__atomic_store_n(np, s, 5));
int b8 = sizeof(__atomic_test_and_set(&ci, 5));
int b9 = sizeof(__atomic_clear(i, 5));

// const first, then the kind.
int c1 = sizeof(__atomic_fetch_add(&ci, 1, 5));
int c2 = sizeof(__atomic_store(&ci, np, 5));
int c3 = sizeof(__atomic_load_n(&ci, 5));
int c4 = sizeof(__atomic_fetch_add(&ncs, 1, 5));
int c5 = sizeof(__atomic_fetch_and(&ncf, 1, 5));
int c6 = sizeof(__atomic_store_n(&ncs, ns, 5));
int c7 = sizeof(__atomic_exchange_n(&nci, 1, 5));
int c8 = sizeof(__atomic_store(&cm, &m, 5));
int c9 = sizeof(__atomic_store(&nca, &na, 5));
int c10 = sizeof(__atomic_load(&nca, &na, 5));
int c11 = sizeof(__atomic_load_n(&ncs, 5));

int d1 = sizeof(__sync_fetch_and_add(&i, 1));
int d2 = sizeof(__sync_add_and_fetch(&p, 1));
int d3 = sizeof(__sync_val_compare_and_swap(&s, 1, 2));
int d4 = sizeof(__sync_bool_compare_and_swap(&i, 1, 2));
int d5 = sizeof(__sync_lock_test_and_set(&ci, 1));
int d6 = sizeof(__sync_lock_release(&i));
int d7 = sizeof(__sync_swap(&f, 1));
int d8 = sizeof(__sync_fetch_and_add_4(&i, 1));
int d9 = sizeof(__sync_lock_release_4(&i));
int d10 = sizeof(__sync_fetch_and_add(&ncs, 1));
int d11 = sizeof(__sync_fetch_and_add(&nci, 1));
int d12 = sizeof(__sync_fetch_and_add(np, s));
int d13 = sizeof(__sync_fetch_and_add(np, p));
int d14 = sizeof(__sync_fetch_and_add(&i));
#endif

// CHECK: {{.*}}.c:38:17: error: address argument to atomic operation must be a pointer to integer or pointer ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:39:17: error: address argument to atomic operation must be a pointer to integer or pointer ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:40:17: error: address argument to atomic operation must be a pointer to integer or pointer ('_Atomic(int *) *' invalid)
// CHECK-NEXT: {{.*}}.c:41:17: error: address argument to atomic operation must be a pointer to integer or pointer ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:42:17: error: address argument to atomic operation must be a pointer to a trivially-copyable type ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:43:17: error: address argument to atomic operation must be a pointer to a trivially-copyable type ('_Atomic(struct S) *' invalid)
// CHECK-NEXT: {{.*}}.c:44:17: error: address argument to atomic operation must be a pointer to a trivially-copyable type ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:45:17: error: address argument to atomic operation must be a pointer to a trivially-copyable type ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:46:17: error: address argument to atomic operation must be a pointer to integer, pointer or supported floating point type ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:47:18: error: address argument to atomic operation must be a pointer to integer, pointer or supported floating point type ('_Atomic(float) *' invalid)
// CHECK-NEXT: {{.*}}.c:48:18: error: address argument to atomic operation must be a pointer to integer ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:49:18: error: address argument to atomic operation must be a pointer to integer ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:50:18: error: address argument to atomic operation must be a pointer to integer or supported floating point type ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:51:18: error: address argument to atomic operation must be a pointer to a trivially-copyable type ('_Atomic(int) (*)[3]' invalid)
// CHECK-NEXT: {{.*}}.c:52:18: error: address argument to atomic builtin must be a pointer ('int' invalid)
// CHECK-NEXT: {{.*}}.c:54:35: warning: incompatible pointer types passing '_Atomic(int) *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:54:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:55:36: warning: incompatible pointer types passing '_Atomic(int) *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:55:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:56:39: warning: incompatible pointer types passing '_Atomic(int) *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:56:43: warning: incompatible pointer types passing '_Atomic(char) *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:56:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:57:49: warning: incompatible pointer types passing '_Atomic(int) *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:57:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:58:51: warning: incompatible pointer types passing '_Atomic(int) *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:58:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:59:38: error: incompatible pointer to integer conversion passing '_Atomic(int *)' to parameter of type 'int'
// CHECK-NEXT: {{.*}}.c:59:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:60:38: error: passing '_Atomic(struct S)' to parameter of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:61:39: warning: passing 'const _Atomic(int) *' to parameter of type 'volatile void *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:62:32: error: incompatible integer to pointer conversion passing '_Atomic(int)' to parameter of type 'volatile void *'
// CHECK-NEXT: {{.*}}.c:65:17: error: address argument to atomic operation must be a pointer to non-const type ('const _Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:66:17: error: address argument to atomic operation must be a pointer to non-const type ('const _Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:67:17: error: address argument to atomic operation must be a pointer to integer or pointer ('const _Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:68:17: error: address argument to atomic operation must be a pointer to non-const type ('const struct S *' invalid)
// CHECK-NEXT: {{.*}}.c:69:17: error: address argument to atomic operation must be a pointer to non-const type ('const float *' invalid)
// CHECK-NEXT: {{.*}}.c:70:17: error: address argument to atomic operation must be a pointer to non-const type ('const struct S *' invalid)
// CHECK-NEXT: {{.*}}.c:71:17: error: address argument to atomic operation must be a pointer to non-const type ('const int *' invalid)
// CHECK-NEXT: {{.*}}.c:72:17: error: address argument to atomic operation must be a pointer to non-const type ('const struct M *' invalid)
// CHECK-NEXT: {{.*}}.c:73:17: error: address argument to atomic operation must be a pointer to non-const type ('const int (*)[3]' invalid)
// CHECK-NEXT: {{.*}}.c:74:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:75:18: error: address argument to atomic operation must be a pointer to integer or pointer ('const struct S *' invalid)
// CHECK-NEXT: {{.*}}.c:77:17: error: address argument to atomic builtin must be a pointer to integer or pointer ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:78:17: error: address argument to atomic builtin must be a pointer to integer or pointer ('_Atomic(int *) *' invalid)
// CHECK-NEXT: {{.*}}.c:79:17: error: address argument to atomic builtin must be a pointer to integer or pointer ('_Atomic(struct S) *' invalid)
// CHECK-NEXT: {{.*}}.c:80:17: error: address argument to atomic builtin must be a pointer to integer or pointer ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:81:17: error: address argument to atomic builtin must be a pointer to integer or pointer ('const _Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:82:17: error: address argument to atomic builtin must be a pointer to integer or pointer ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:83:17: error: address argument to atomic builtin must be a pointer to integer or pointer ('_Atomic(float) *' invalid)
// CHECK-NEXT: {{.*}}.c:84:17: error: address argument to atomic builtin must be a pointer to integer or pointer ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:85:17: error: address argument to atomic builtin must be a pointer to integer or pointer ('_Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:86:18: error: address argument to atomic builtin must be a pointer to integer or pointer ('const struct S *' invalid)
// CHECK-NEXT: {{.*}}.c:87:18: error: address argument to atomic builtin cannot be const-qualified ('const int *' invalid)
// CHECK-NEXT: {{.*}}.c:88:43: error: passing '_Atomic(struct S)' to parameter of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:89:43: error: incompatible pointer to integer conversion passing '_Atomic(int *)' to parameter of type 'int'
// CHECK-NEXT: {{.*}}.c:90:18: error: address argument to atomic builtin must be a pointer to integer or pointer ('_Atomic(int) *' invalid)
// CHECK-NEXT: END
