// RUN: out=$(%subc --target=x86_64-linux-gnu -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Clang's warnings about the calls of the atomic builtins: a memory order that the operation cannot
// have, where the order is an integer constant expression; a null pointer whose object an evaluated
// call reads or writes; the side effects of the operations, which the fences, the flag builtins and
// the lock-free ones do not have in an unevaluated operand, but may have in an initializer that
// another one overrides.
// clang-format off
extern _Atomic int i; extern int ni; extern int *np; extern double nd; static const int three = 3;
enum { RELEASE = 3 }; int *const null = 0; _Atomic int *const atomicNull = 0; const _Atomic(int *) heldNull = 0;
#define TYPE(e) extern __typeof__(e)

#ifdef VALID
// The orders each operation has, and those that are not integer constant expressions.
TYPE(__c11_atomic_load(&i, 0)) i1; TYPE(__c11_atomic_load(&i, 1)) i1;
TYPE(__c11_atomic_load(&i, 2)) i1; TYPE(__c11_atomic_load(&i, 5)) i1;
TYPE(__atomic_load_n(np, 0)) i1; TYPE(__atomic_load_n(np, 1)) i1;
TYPE(__atomic_load(np, np, 2)) *v1; TYPE(__atomic_load(np, np, 5)) *v1;
TYPE(__c11_atomic_store(&i, 1, 0)) *v1; TYPE(__c11_atomic_store(&i, 1, 3)) *v1;
TYPE(__c11_atomic_store(&i, 1, 5)) *v1; TYPE(__atomic_store_n(np, 1, 3)) *v1;
TYPE(__c11_atomic_exchange(&i, 1, 0)) i1; TYPE(__c11_atomic_exchange(&i, 1, 1)) i1;
TYPE(__c11_atomic_fetch_add(&i, 1, 2)) i1; TYPE(__c11_atomic_fetch_or(&i, 1, 3)) i1;
TYPE(__atomic_fetch_add(np, 1, 4)) i1; TYPE(__atomic_nand_fetch(np, 1, 5)) i1;
TYPE(__c11_atomic_compare_exchange_strong(&i, &ni, 1, 4, 2)) b1;
TYPE(__c11_atomic_compare_exchange_weak(&i, &ni, 1, 0, 5)) b1;
TYPE(__c11_atomic_load(&i, three)) i1; TYPE(__c11_atomic_load(&i, three + 4)) i1;
TYPE(__c11_atomic_load(&i, ni)) i1; TYPE(__c11_atomic_load(&i, 3.0)) i1;
TYPE(__c11_atomic_load(&i, (0, 3))) i1; TYPE(__c11_atomic_load(&i, i)) i1;
TYPE(__c11_atomic_load(&i, 0x100000005)) i1;
TYPE(__atomic_test_and_set(np, 9)) b1; TYPE(__atomic_clear(np, 9)) *v1;
TYPE(__c11_atomic_thread_fence(9)) *v1; TYPE(__atomic_signal_fence(9)) *v1;

// No operation: not the side effects of the operations.
int j1 = sizeof(__c11_atomic_is_lock_free(4));
int j2 = sizeof(__atomic_is_lock_free(4, np)) + sizeof(__atomic_always_lock_free(4, &i));
int j3 = sizeof(__atomic_test_and_set(np, 5)) + sizeof(__atomic_test_and_set(&i, 5));
int j4 = _Generic(__atomic_test_and_set(np, 5), _Bool: 1);
int j5 = sizeof((__c11_atomic_thread_fence(5), 1)) + sizeof((__c11_atomic_signal_fence(5), 1));
int j6 = sizeof((__atomic_thread_fence(5), 1)) + sizeof((__atomic_clear(&i, 5), 1));
int j7 = sizeof(__sync_fetch_and_add(np, 1));

// A null pointer where nothing is evaluated.
TYPE(__c11_atomic_load((_Atomic int *)0, 5)) i1;
TYPE(__atomic_compare_exchange(null, 0, 0, 0, 5, 5)) b1;

#else

int a1 = sizeof(__c11_atomic_load(&i, 3));
int a2 = sizeof(__c11_atomic_load(&i, 4));
int a3 = sizeof(__c11_atomic_load(&i, 6));
int a4 = sizeof(__c11_atomic_load(&i, -1));
int a5 = sizeof(__atomic_load_n(np, 1 + 2));
int a6 = sizeof(__atomic_load(np, np, RELEASE));
int a7 = sizeof(__c11_atomic_store(&i, 1, 1));
int a8 = sizeof(__c11_atomic_store(&i, 1, 2));
int a9 = sizeof(__c11_atomic_store(&i, 1, (int)4.0));
int a10 = sizeof(__atomic_store_n(np, 1, 2u));
int a11 = sizeof(__atomic_store(np, np, 0x100000001));
int a12 = sizeof(__c11_atomic_exchange(&i, 1, 6));
int a13 = sizeof(__c11_atomic_fetch_add(&i, 1, 6));
int a14 = sizeof(__c11_atomic_fetch_nand(&i, 1, -1));
int a15 = sizeof(__atomic_exchange_n(np, 1, 6));
int a16 = sizeof(__atomic_exchange(np, np, np, 6));
int a17 = sizeof(__atomic_max_fetch(np, 1, 6));
int a18 = sizeof(__c11_atomic_compare_exchange_strong(&i, &ni, 1, 6, 5));
int a19 = sizeof(__c11_atomic_compare_exchange_weak(&i, &ni, 1, 5, 3));
int a20 = sizeof(__c11_atomic_compare_exchange_weak(&i, &ni, 1, 6, 4));
int a21 = sizeof(__atomic_compare_exchange_n(np, &ni, 1, 6, 6, 4));
int a22 = sizeof(__atomic_compare_exchange(np, &ni, &ni, 6, 5, 6));
int a23 = sizeof(__atomic_compare_exchange(np, &ni, &nd, 6, 7, 0));

// Null pointers.
int b1 = __c11_atomic_load((_Atomic int *)0, 5);
int b2 = __c11_atomic_load(atomicNull, 5);
int b3 = __atomic_load_n(null, 5);
int b4 = __c11_atomic_fetch_add((_Atomic int *)0, 1, 6);
int b5 = __c11_atomic_compare_exchange_strong(&i, 0, 1, 5, 5);
int b6 = __c11_atomic_compare_exchange_strong(&i, 1 - 1, ni, 5, 5);
int b7 = __atomic_compare_exchange_n(np, 0, 0, 0, 5, 5);
int b8 = __atomic_compare_exchange(null, 0, 0, 0, 5, 5);
int b9 = __atomic_compare_exchange(np, 0.0, 0, 0, 5, 5);
int b10 = (__atomic_exchange(np, np, 0, 5), 1);
int b11 = (__atomic_exchange(np, null, heldNull, 5), 1);
int b12 = (__atomic_store(np, 0, 5), 1);
int b13 = (__atomic_store_n(np, 0, 5), 1);
int b14 = (__c11_atomic_init(&i, 0), 1);
int b15 = 1 ? 1 : __atomic_load_n((int *)0, 5);
int b16 = __sync_fetch_and_add((int *)0, 1);
int b17 = __atomic_test_and_set(0, 5);
int b18[__c11_atomic_load((_Atomic int *)0, 5)];
_Static_assert(__c11_atomic_load((_Atomic int *)0, 5), "");

// Side effects.
int c1 = _Generic(__c11_atomic_load(&i, 5), int: 1);
int c2 = sizeof((__c11_atomic_init(&i, 1), 1));
int c3 = sizeof(1 + __atomic_fetch_add(np, 1, 5));
int d1[1] = {[0] = __c11_atomic_load(&i, 5), [0] = 1};
int d2[1] = {[0] = (__c11_atomic_store(&i, 1, 5), 1), [0] = 1};
int d3[1] = {[0] = __atomic_load_n(np, 5), [0] = 1};
int d4[1] = {[0] = __sync_fetch_and_add(np, 1), [0] = 1};
int d5[1] = {[0] = __atomic_test_and_set(np, 1), [0] = 1};
int d6[1] = {[0] = (__c11_atomic_thread_fence(5), 1), [0] = 1};
int d7[1] = {[0] = __c11_atomic_is_lock_free(4), [0] = 1};
int d8[1] = {[0] = __atomic_always_lock_free(4, 0), [0] = 1};
int d9[1] = {[0] = (__sync_synchronize(), 1), [0] = 1};
int d10[1] = {[0] = 2 + sizeof(i), [0] = 1};
_Atomic int d11[1] = {[0] = __c11_atomic_load(&i, 5), [0] = 1};

// The value of an operation is not a value computed for nothing.
int e1 = (__c11_atomic_load(&i, 5), __c11_atomic_fetch_add(&i, 1, 5), __atomic_load_n(np, 5), 1);
int e2 = (__c11_atomic_is_lock_free(4), __atomic_is_lock_free(4, 0), 1);
int e3 = (__c11_atomic_load(&i, 5) + 1, 1);

// The operation that GCC 4.4 changed.
int f1 = sizeof(__sync_fetch_and_nand(np, 1));
int f2 = sizeof(__sync_nand_and_fetch(np, 1, 2));
int f3 = sizeof(__sync_nand_and_fetch(np));
int f4 = sizeof(__sync_fetch_and_nand_4(np, nd));
#endif

// CHECK: {{.*}}.c:50:39: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:50:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:51:39: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:51:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:52:39: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:52:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:53:39: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:53:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:54:37: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:54:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:55:39: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:55:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:56:43: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:56:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:57:43: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:57:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:58:43: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:58:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:59:42: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:59:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:60:41: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:60:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:61:47: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:61:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:62:48: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:62:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:63:49: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:63:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:64:45: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:64:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:65:48: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:65:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:66:44: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:66:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:67:67: warning: success memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:67:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:68:68: warning: failure memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:68:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:69:65: warning: success memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:69:68: warning: failure memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:69:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:70:61: warning: success memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:70:64: warning: failure memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:70:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:71:64: warning: failure memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:71:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:72:53: warning: incompatible pointer types passing 'double *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:72:61: warning: success memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:72:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:75:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:75:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:76:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:76:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:77:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:77:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:78:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:78:54: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:78:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:79:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:79:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:80:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:80:53: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *'
// CHECK-NEXT: {{.*}}.c:80:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:81:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:81:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:82:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:82:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:82:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:82:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:83:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:83:40: error: passing 'double' to parameter of incompatible type 'int *'
// CHECK-NEXT: {{.*}}.c:84:12: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:84:43: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:85:12: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:85:12: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:85:52: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:86:12: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:86:36: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:87:38: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:88:36: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:89:19: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:90:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:91:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:92:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:93:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:96:19: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:97:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:98:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:99:52: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:99:20: note: previous initialization with side effects is here (side effects will not occur at run time)
// CHECK-NEXT: {{.*}}.c:100:61: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:100:20: note: previous initialization with side effects is here (side effects will not occur at run time)
// CHECK-NEXT: {{.*}}.c:101:50: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:101:20: note: previous initialization with side effects is here (side effects will not occur at run time)
// CHECK-NEXT: {{.*}}.c:102:55: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:102:20: note: previous initialization with side effects is here (side effects will not occur at run time)
// CHECK-NEXT: {{.*}}.c:103:56: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:103:20: note: previous initialization with side effects is here (side effects will not occur at run time)
// CHECK-NEXT: {{.*}}.c:104:61: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:104:20: note: previous initialization with side effects is here (side effects will not occur at run time)
// CHECK-NEXT: {{.*}}.c:105:56: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:105:20: note: previous initialization with side effects is here (side effects will not occur at run time)
// CHECK-NEXT: {{.*}}.c:106:59: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:106:20: note: previous initialization with side effects is here (side effects will not occur at run time)
// CHECK-NEXT: {{.*}}.c:107:53: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:107:20: note: previous initialization with side effects is here (side effects will not occur at run time)
// CHECK-NEXT: {{.*}}.c:108:42: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:108:21: note: previous initialization is here
// CHECK-NEXT: {{.*}}.c:109:61: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}.c:109:29: note: previous initialization with side effects is here (side effects will not occur at run time)
// CHECK-NEXT: {{.*}}.c:112:93: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:114:36: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:114:39: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:117:44: warning: the semantics of this intrinsic changed with GCC version 4.4 - the newer semantics are provided here
// CHECK-NEXT: {{.*}}.c:118:47: warning: the semantics of this intrinsic changed with GCC version 4.4 - the newer semantics are provided here
// CHECK-NEXT: {{.*}}.c:119:41: error: too few arguments to function call, expected at least 2, have 1
// CHECK-NEXT: {{.*}}.c:120:47: warning: the semantics of this intrinsic changed with GCC version 4.4 - the newer semantics are provided here
// CHECK-NEXT: END
