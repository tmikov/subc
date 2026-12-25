// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What the warnings about the arguments of the atomic builtins evaluate, as Clang 18 does. The
// warning of a null address ignores the side effects before the value: the left operand of a comma
// need not be a constant, nor that of `&&` and `||` if the right one decides. The warning of an
// overflow does not enter the operations of `__c11_atomic_*` and `__atomic_*`, but it does enter
// the other calls, `__sync_*`, the builtins of flags and the lock-free ones included.
// clang-format off
extern int i, g(int), *p, v; extern double d; void vf(void); struct S { _Atomic int m; };
extern _Atomic int ai, *ap;

// A null address after side effects.
int a1 = __c11_atomic_load((i++, (_Atomic int *)0), 5);
int a2 = __c11_atomic_load((g(1), (_Atomic int *)0), 5);
int a3 = __c11_atomic_load((p, (_Atomic int *)0), 5);
int a4 = __c11_atomic_load((vf(), i = 3, (_Atomic int *)0), 5);
int a5 = __c11_atomic_load((i++, (_Atomic int *)0) + 0, 5);
int a6 = __c11_atomic_load(&(i++, (struct S *)0)->m, 5);
int a7 = __c11_atomic_load((i++, 1) ? (_Atomic int *)0 : ap, 5);
int a8 = __c11_atomic_load((_Atomic int *)(long)((i++, 0.0) != 0), 5);
int a9 = __c11_atomic_load((_Atomic int *)(long)(__builtin_choose_expr(1, (i++, 0), 3)), 5);
int a10 = __atomic_load_n((i++, (int *)0), 5);
int a11 = __sync_fetch_and_add((i++, (int *)0), 1);
int a12 = __c11_atomic_load((_Atomic int *)(long)(i && 0), 5);
int a13 = __c11_atomic_load((_Atomic int *)(long)(!(i++ || 1)), 5);
int a14 = __c11_atomic_load((_Atomic int *)(long)((i++, p) && 0), 5);
int a15 = __c11_atomic_load((_Atomic int *)(long)((i + (v || 1)) && 0), 5);
int a16 = __c11_atomic_load((_Atomic int *)(long)(((i++, 1) && (g(1) || 1)) - 1), 5);
int a17 = __c11_atomic_load((_Atomic int *)(long)(i && (i++, 0)), 5);
int a18 = __c11_atomic_load((_Atomic int *)(long)(d && 0), 5);

// Not known to be null.
int b1 = __c11_atomic_load((i++, ap), 5);
int b2 = __c11_atomic_load((i++, &ai), 5);
int b3 = __c11_atomic_load((i++, (_Atomic int *)0) + 1, 5);
int b4 = __c11_atomic_load((_Atomic int *)(long)(i || 0), 5);
int b5 = __c11_atomic_load((_Atomic int *)(long)(i && 1), 5);
int b6 = __c11_atomic_load((_Atomic int *)(long)(i * 0), 5);
int b7 = __c11_atomic_load(i ? (_Atomic int *)0 : (_Atomic int *)0, 5);
int b8 = __c11_atomic_load((_Atomic int *)(long)((i, v)), 5);

// __builtin_constant_p has no value of an operand that is not a constant, and none after side
// effects, but 0 if the operand has some itself.
int c1 = __c11_atomic_load(__builtin_constant_p(1) ? (_Atomic int *)0 : ap, 5);
int c2 = __c11_atomic_load(__builtin_constant_p(i) ? ap : (_Atomic int *)0, 5);
int c3 = __c11_atomic_load(__builtin_constant_p(i++) ? ap : (_Atomic int *)0, 5);
int c4 = __c11_atomic_load(__builtin_constant_p((i++, 1)) ? ap : (_Atomic int *)0, 5);
int c5 = __c11_atomic_load((i++, __builtin_constant_p(1)) ? ap : (_Atomic int *)0, 5);
int c6 = __c11_atomic_load((i++, __builtin_constant_p(1)) ? (_Atomic int *)0 : ap, 5);
int c7 = __c11_atomic_load((1, __builtin_constant_p(1)) ? (_Atomic int *)0 : ap, 5);
int c8 = __c11_atomic_load((_Atomic int *)(long)(i || !__builtin_constant_p(1)), 5);
int c10 = __c11_atomic_load((_Atomic int *)(long)__builtin_constant_p(i), 5);
int c9 = __c11_atomic_load((i++, __builtin_constant_p(g(1))) ? ap : (_Atomic int *)0, 5);

// An overflow among the arguments.
int d1 = __c11_atomic_load(&ai, 2147483647 + 1);
int d2 = __atomic_load_n(p, 2147483647 + 1);
int d3 = __c11_atomic_fetch_add(&ai, 2147483647 + 1, 5);
int d4 = __atomic_fetch_add(p, 2147483647 + 1, 5);
int d5 = __c11_atomic_compare_exchange_strong(&ai, p, 2147483647 + 1, 5, 5);
int d6 = g(__c11_atomic_load(&ai, 2147483647 + 1));
int d7 = p[__c11_atomic_load(&ai, 2147483647 + 1)];
int d8 = __c11_atomic_load(&ai, g(2147483647 + 1));
int d9[] = {(int)(__c11_atomic_load(&ai, 2147483647 + 1)), g(2147483647 + 1)};
int d10 = __sync_fetch_and_add(p, 2147483647 + 1);
int d11 = __sync_fetch_and_add_4(p, 2147483647 + 1);
int d12 = __atomic_test_and_set(p, 2147483647 + 1);
int d13 = __c11_atomic_is_lock_free(2147483647 + 1);
int d14 = __atomic_is_lock_free(2147483647 + 1, p);
int d15 = __atomic_always_lock_free(2147483647 + 1, p);
int d16 = g(2147483647 + 1);
int d17 = __sync_bool_compare_and_swap(p, 2147483647 + 1, 2147483647 + 1 + 1);
int d18 = __extension__ g(__builtin_choose_expr(1, _Generic(1, int: 2147483647 + 1), 0));
int d19 = _Generic(1, int: __c11_atomic_load(&ai, 2147483647 + 1));

// CHECK: {{.*}}.c:13:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:13:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:14:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:14:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:15:29: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:15:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:15:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:16:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:16:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:17:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:17:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:18:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:18:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:19:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:19:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:20:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:20:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:21:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:21:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:22:11: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:22:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:23:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:24:11: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:24:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:11: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:25:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:26:11: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:26:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:27:11: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:27:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:28:11: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:28:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:29:11: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:29:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:30:11: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:30:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:33:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:34:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:35:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:36:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:37:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:38:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:39:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:40:51: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:40:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:44:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:44:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:45:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:46:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:46:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:47:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:47:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:48:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:49:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:50:29: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:50:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:50:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:51:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:52:11: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:52:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:53:10: warning: null passed to a callee that requires a non-null argument
// CHECK-NEXT: {{.*}}.c:53:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:56:33: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:56:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:57:29: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:57:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:58:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:59:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:60:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:61:35: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:61:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:62:35: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:62:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:63:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:64:42: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:64:73: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:64:19: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:65:46: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:65:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:66:48: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:66:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:67:47: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:67:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:68:48: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:68:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:69:44: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:69:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:70:48: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:71:24: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:71:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:72:70: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:72:54: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:72:11: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:73:80: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:73:25: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:74:51: warning: memory order argument to atomic operation is invalid
// CHECK-NEXT: {{.*}}.c:74:28: error: initializer element is not a compile-time constant
// CHECK-NEXT: END
