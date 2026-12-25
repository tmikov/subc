// RUN: out=$(%subc --target=x86_64-linux-gnu -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: out=$(%subc --target=arm64-apple-macos -fsyntax-only -DVALID %s 2>&1) && test -z "$out"
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The builtins `__c11_atomic_*`: the objects each one takes, the type of its result, which is the
// type the object holds and never atomic, the conversion of its other arguments, as arguments to
// parameters of that type, and Clang's errors in Clang's order: the number of arguments, a
// pointer, to an atomic type, not `const` but for a load, to a type of the right kind.
// clang-format off
struct S { int a; }; struct Big { char c[17]; }; struct Empty {}; union U { int a; float b; };
enum E { A }; struct Inc; typedef int T; typedef int (*Fp)(int);
typedef union { int *a; long b; } Either __attribute__((transparent_union));
extern _Atomic int i; extern _Atomic char c; extern _Atomic _Bool b; extern _Atomic enum E e;
extern _Atomic __int128 q; extern _Atomic float f; extern _Atomic double d;
extern _Atomic _Complex double z; extern int *_Atomic p; extern void *_Atomic vp;
extern _Atomic Fp fp; extern struct Inc *_Atomic ip; extern _Atomic T t;
extern _Atomic struct S s; extern _Atomic struct Big big; extern _Atomic struct Empty empty;
extern _Atomic union U u; extern _Atomic Either either;
extern const _Atomic int ci; extern volatile _Atomic int vi;
extern const volatile _Atomic struct S cvs; extern int *volatile _Atomic vop;
extern _Atomic int arr[3]; extern _Atomic int *pi;
extern int ni; extern char nc; extern const int nci; extern float nf; extern double nd;
extern int *np; extern void *nvp; extern struct S ns; extern struct Big nbig;
int fn(int), other(char); int ov(int) __attribute__((overloadable)); int ov(int *) __attribute__((overloadable));

#ifdef VALID

// The type of the result, declared once more: no atomic type and no qualifier.
#define TYPE(name, type, e) extern __typeof__(e) name; extern type name
TYPE(t1, int, __c11_atomic_load(&i, 5));
TYPE(t2, char, __c11_atomic_load(&c, 5));
TYPE(t3, _Bool, __c11_atomic_load(&b, 5));
TYPE(t4, enum E, __c11_atomic_load(&e, 5));
TYPE(t5, __int128, __c11_atomic_load(&q, 5));
TYPE(t6, float, __c11_atomic_load(&f, 5));
TYPE(t7, _Complex double, __c11_atomic_load(&z, 5));
TYPE(t8, int *, __c11_atomic_load(&p, 5));
TYPE(t9, void *, __c11_atomic_load(&vp, 5));
TYPE(t10, Fp, __c11_atomic_load(&fp, 5));
TYPE(t11, struct Inc *, __c11_atomic_load(&ip, 5));
TYPE(t12, struct S, __c11_atomic_load(&s, 5));
TYPE(t13, struct Big, __c11_atomic_load(&big, 5));
TYPE(t14, struct Empty, __c11_atomic_load(&empty, 5));
TYPE(t15, union U, __c11_atomic_load(&u, 5));
TYPE(t16, int, __c11_atomic_load(&ci, 5));
TYPE(t17, int, __c11_atomic_load(&vi, 5));
TYPE(t18, struct S, __c11_atomic_load(&cvs, 5));
TYPE(t19, int *, __c11_atomic_load(&vop, 5));
TYPE(t20, int, __c11_atomic_load(arr, 5));
TYPE(t21, int, __c11_atomic_load(pi + 1, 5));
TYPE(t22, char, __c11_atomic_exchange(&c, 1, 5));
TYPE(t23, struct S, __c11_atomic_exchange(&s, ns, 5));
TYPE(t24, char, __c11_atomic_fetch_add(&c, 1, 5));
TYPE(t25, _Bool, __c11_atomic_fetch_add(&b, 1, 5));
TYPE(t26, float, __c11_atomic_fetch_add(&f, 1, 5));
TYPE(t27, _Complex double, __c11_atomic_fetch_sub(&z, 1, 5));
TYPE(t28, int *, __c11_atomic_fetch_add(&p, 1, 5));
TYPE(t29, Fp, __c11_atomic_fetch_sub(&fp, 1, 5));
TYPE(t30, enum E, __c11_atomic_fetch_or(&e, 1, 5));
TYPE(t31, _Bool, __c11_atomic_fetch_and(&b, 1, 5));
TYPE(t32, int, __c11_atomic_fetch_xor(&vi, 1, 5));
TYPE(t33, int, __c11_atomic_fetch_nand(&i, 1, 5));
TYPE(t34, double, __c11_atomic_fetch_max(&d, 1, 5));
TYPE(t35, int, __c11_atomic_fetch_min(&i, 1, 5));
TYPE(t36, _Bool, __c11_atomic_compare_exchange_strong(&i, &ni, 1, 5, 5));
TYPE(t37, _Bool, __c11_atomic_compare_exchange_weak(&s, &ns, ns, 5, 5));
TYPE(t38, _Bool, __c11_atomic_is_lock_free(sizeof(i)));
#define VOID(name, e) extern __typeof__(e) *name; extern void *name
VOID(v1, __c11_atomic_store(&i, 1, 5));
VOID(v2, __c11_atomic_init(&i, 1));
VOID(v3, __c11_atomic_thread_fence(5));
VOID(v4, __c11_atomic_signal_fence(5));

// Its value is one of that type.
TYPE(w1, int, __c11_atomic_load(&s, 5).a);
TYPE(w2, int, *__c11_atomic_load(&p, 5));
TYPE(w3, int, __c11_atomic_load(&fp, 5)(1));
TYPE(w4, int, -__c11_atomic_load(&c, 5));
TYPE(w5, _Complex double, __c11_atomic_load(&z, 5) + 1);

// The other arguments are converted as arguments are; the value of an atomic object is read.
VOID(a1, __c11_atomic_store(&i, nd, 5));
VOID(a2, __c11_atomic_store(&c, 300, 5));
VOID(a3, __c11_atomic_store(&b, 5, 5));
VOID(a4, __c11_atomic_store(&p, 0, 5));
VOID(a5, __c11_atomic_store(&p, nvp, 5));
VOID(a6, __c11_atomic_store(&p, p, 5));
VOID(a7, __c11_atomic_store(&s, s, 5));
VOID(a8, __c11_atomic_store(&i, i, i));
VOID(a9, __c11_atomic_store(&i, 1, 5.0));
VOID(a10, __c11_atomic_store(&fp, fn, 5));
VOID(a11, __c11_atomic_store(&fp, ov, 5));
VOID(a12, __c11_atomic_store(&either, np, 5));
VOID(a13, __c11_atomic_store(&either, 1, 5));
VOID(a14, __c11_atomic_init(&s, (struct S){1}));
TYPE(a15, int *, __c11_atomic_fetch_add(&p, 1.5, 5));
TYPE(a16, int, __c11_atomic_fetch_add(&i, 1.5, 5));
TYPE(a17, _Bool, __c11_atomic_compare_exchange_strong(&i, nvp, 1, 5, 5));
TYPE(a18, _Bool, __c11_atomic_compare_exchange_strong(&i, 0, 1, 5, 5));
TYPE(a19, _Bool, __c11_atomic_compare_exchange_strong(&p, &np, 0, 5, 5));

#else

// The number of arguments, before anything else.
int c1 = sizeof(__c11_atomic_load());
int c2 = sizeof(__c11_atomic_load(1));
int c3 = sizeof(__c11_atomic_load(&i, 5, np, 4));
int c4 = sizeof(__c11_atomic_store(&i, 1));
int c5 = sizeof(__c11_atomic_init(&i, 1, 5));
int c6 = sizeof(__c11_atomic_compare_exchange_weak(&i, &ni, 1, 5));
int c7 = sizeof(__c11_atomic_fetch_nand(&i, 1, 5, 5));

// The address.
int d1 = sizeof(__c11_atomic_load(i, 5));
int d2 = sizeof(__c11_atomic_load(ns, ns));
int d3 = sizeof(__c11_atomic_load(np, ns));
int d4 = sizeof(__c11_atomic_load(&arr, 5));
int d5 = sizeof(__c11_atomic_store(&nci, 1, 5));
int d6 = sizeof(__c11_atomic_load(fn, 5));
int d7 = sizeof(__c11_atomic_load(__c11_atomic_load, 5));
int d8 = sizeof(__c11_atomic_store(&ci, ns, 5));
int d9 = sizeof(__c11_atomic_init(&ci, 1));
int d10 = sizeof(__c11_atomic_fetch_add(&cvs, 1, 5));
int d11 = sizeof(__c11_atomic_compare_exchange_strong(&ci, &ni, 1, 5, 5));
int d12 = sizeof(__c11_atomic_fetch_add(&s, np, 5));
int d13 = sizeof(__c11_atomic_fetch_sub(&u, 1, 5));
int d14 = sizeof(__c11_atomic_fetch_max(&p, 1, 5));
int d15 = sizeof(__c11_atomic_fetch_min(&s, 1, 5));
int d16 = sizeof(__c11_atomic_fetch_and(&f, 1, 5));
int d17 = sizeof(__c11_atomic_fetch_or(&p, 1, 5));
int d18 = sizeof(__c11_atomic_fetch_xor(&z, 1, 5));
int d19 = sizeof(__c11_atomic_fetch_nand(&s, 1, 5));
int d20 = sizeof(__c11_atomic_fetch_add(&vp, 1, 5));
int d21 = sizeof(__c11_atomic_fetch_sub(&ip, ns, 5));

// The other arguments.
int e1 = sizeof(__c11_atomic_store(&i, np, 5));
int e2 = sizeof(__c11_atomic_store(&i, 1, np));
int e3 = sizeof(__c11_atomic_store(&i, ns, ns));
int e4 = sizeof(__c11_atomic_store(&p, 1, 5));
int e5 = sizeof(__c11_atomic_store(&p, &nci, 5));
int e6 = sizeof(__c11_atomic_store(&p, &nc, 5));
int e7 = sizeof(__c11_atomic_init(&s, 1));
int e8 = sizeof(__c11_atomic_exchange(&i, p, 5));
int e9 = sizeof(__c11_atomic_store(&i, s, 5));
int e10 = sizeof(__c11_atomic_store(&fp, other, 5));
int e11 = sizeof(__c11_atomic_store(&i, __c11_atomic_load, 5));
int e13 = sizeof(__c11_atomic_store(&either, nd, 5));
int e14 = sizeof(__c11_atomic_fetch_add(&p, np, 5));
int e15 = sizeof(__c11_atomic_fetch_add(&p, ns, 5));
int e16 = sizeof(__c11_atomic_compare_exchange_strong(&i, &i, 1, 5, 5));
int e17 = sizeof(__c11_atomic_compare_exchange_strong(&i, ni, 1, 5, 5));
int e18 = sizeof(__c11_atomic_compare_exchange_strong(&i, &nci, 1, 5, 5));
int e19 = sizeof(__c11_atomic_compare_exchange_strong(&i, &nc, np, 5, 5));
int e20 = sizeof(__c11_atomic_compare_exchange_weak(&i, &ni, 1, 5, np));
int e21 = sizeof(__c11_atomic_compare_exchange_weak(&big, &nbig, ns, 5, 5));

// The name and the value.
int f1 = sizeof(__c11_atomic_load);
int (*f2)() = __c11_atomic_load;
int f3 = sizeof(__c11_atomic_load(&i, 5) = 1);
int f4 = sizeof(&__c11_atomic_load(&i, 5));
int f5 = sizeof(__c11_atomic_store(&i, 1, 5) + 1);
int f6 = __c11_atomic_load(&i, 5);
int f7 = __c11_atomic_load(&ci, 5);
_Static_assert(__c11_atomic_fetch_add(&i, 0, 5), "");
int f8[__c11_atomic_load(&ci, 5)];
#endif

// CHECK: {{.*}}.c:106:35: error: too few arguments to function call, expected 2, have 0
// CHECK-NEXT: {{.*}}.c:107:36: error: too few arguments to function call, expected 2, have 1
// CHECK-NEXT: {{.*}}.c:108:42: error: too many arguments to function call, expected 2, have 4
// CHECK-NEXT: {{.*}}.c:109:41: error: too few arguments to function call, expected 3, have 2
// CHECK-NEXT: {{.*}}.c:110:42: error: too many arguments to function call, expected 2, have 3
// CHECK-NEXT: {{.*}}.c:111:65: error: too few arguments to function call, expected 5, have 4
// CHECK-NEXT: {{.*}}.c:112:51: error: too many arguments to function call, expected 3, have 4
// CHECK-NEXT: {{.*}}.c:115:17: error: address argument to atomic builtin must be a pointer ('int' invalid)
// CHECK-NEXT: {{.*}}.c:116:17: error: address argument to atomic builtin must be a pointer ('struct S' invalid)
// CHECK-NEXT: {{.*}}.c:117:17: error: address argument to atomic operation must be a pointer to _Atomic type ('int *' invalid)
// CHECK-NEXT: {{.*}}.c:118:17: error: address argument to atomic operation must be a pointer to _Atomic type ('_Atomic(int) (*)[3]' invalid)
// CHECK-NEXT: {{.*}}.c:119:17: error: address argument to atomic operation must be a pointer to _Atomic type ('const int *' invalid)
// CHECK-NEXT: {{.*}}.c:120:17: error: address argument to atomic operation must be a pointer to _Atomic type ('int (*)(int)' invalid)
// CHECK-NEXT: {{.*}}.c:121:35: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:122:17: error: address argument to atomic operation must be a pointer to non-const _Atomic type ('const _Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:123:17: error: address argument to atomic operation must be a pointer to non-const _Atomic type ('const _Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:124:18: error: address argument to atomic operation must be a pointer to non-const _Atomic type ('const volatile _Atomic(struct S) *' invalid)
// CHECK-NEXT: {{.*}}.c:125:18: error: address argument to atomic operation must be a pointer to non-const _Atomic type ('const _Atomic(int) *' invalid)
// CHECK-NEXT: {{.*}}.c:126:18: error: address argument to atomic operation must be a pointer to atomic integer, pointer or supported floating point type ('_Atomic(struct S) *' invalid)
// CHECK-NEXT: {{.*}}.c:127:18: error: address argument to atomic operation must be a pointer to atomic integer, pointer or supported floating point type ('_Atomic(union U) *' invalid)
// CHECK-NEXT: {{.*}}.c:128:18: error: address argument to atomic operation must be a pointer to atomic integer or supported floating point type ('_Atomic(int *) *' invalid)
// CHECK-NEXT: {{.*}}.c:129:18: error: address argument to atomic operation must be a pointer to atomic integer or supported floating point type ('_Atomic(struct S) *' invalid)
// CHECK-NEXT: {{.*}}.c:130:18: error: address argument to atomic operation must be a pointer to atomic integer ('_Atomic(float) *' invalid)
// CHECK-NEXT: {{.*}}.c:131:18: error: address argument to atomic operation must be a pointer to atomic integer ('_Atomic(int *) *' invalid)
// CHECK-NEXT: {{.*}}.c:132:18: error: address argument to atomic operation must be a pointer to atomic integer ('_Atomic(_Complex double) *' invalid)
// CHECK-NEXT: {{.*}}.c:133:18: error: address argument to atomic operation must be a pointer to atomic integer ('_Atomic(struct S) *' invalid)
// CHECK-NEXT: {{.*}}.c:134:41: error: incomplete type 'void' where a complete type is required
// CHECK-NEXT: {{.*}}.c:135:41: error: incomplete type 'struct Inc' where a complete type is required
// CHECK-NEXT: {{.*}}.c:12:22: note: forward declaration of 'struct Inc'
// CHECK-NEXT: {{.*}}.c:138:40: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:138:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:139:43: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:139:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:140:40: error: passing 'struct S' to parameter of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:141:40: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:141:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:142:40: warning: passing 'const int *' to parameter of type 'int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:142:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:143:40: warning: incompatible pointer types passing 'char *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:143:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:144:39: error: passing 'int' to parameter of incompatible type 'struct S'
// CHECK-NEXT: {{.*}}.c:145:43: error: incompatible pointer to integer conversion passing '_Atomic(int *)' to parameter of type 'int'
// CHECK-NEXT: {{.*}}.c:145:16: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:146:40: error: passing '_Atomic(struct S)' to parameter of incompatible type 'int'
// CHECK-NEXT: {{.*}}.c:147:42: error: incompatible function pointer types passing 'int (char)' to parameter of type 'Fp' (aka 'int (*)(int)')
// CHECK-NEXT: {{.*}}.c:147:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:148:41: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:149:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:150:45: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'long'
// CHECK-NEXT: {{.*}}.c:150:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:151:45: error: passing 'struct S' to parameter of incompatible type 'long'
// CHECK-NEXT: {{.*}}.c:152:59: warning: incompatible pointer types passing '_Atomic(int) *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:152:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:153:59: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'; take the address with &
// CHECK-NEXT: {{.*}}.c:153:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:154:59: warning: passing 'const int *' to parameter of type 'int *' discards qualifiers
// CHECK-NEXT: {{.*}}.c:154:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:155:59: warning: incompatible pointer types passing 'char *' to parameter of type 'int *'
// CHECK-NEXT: {{.*}}.c:155:64: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:155:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:156:68: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *
// CHECK-NEXT: {{.*}}.c:156:17: warning: expression with side effects has no effect in an unevaluated context
// CHECK-NEXT: {{.*}}.c:157:66: error: passing 'struct S' to parameter of incompatible type 'struct Big'
// CHECK-NEXT: {{.*}}.c:160:16: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:161:15: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:162:42: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:163:17: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:164:46: error: invalid operands to binary expression ('void' and 'int')
// CHECK-NEXT: {{.*}}.c:165:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:166:10: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:167:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:168:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: END
