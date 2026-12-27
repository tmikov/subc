// RUN: for t in x86_64-linux-gnu aarch64-linux-gnu arm64-apple-macos x86_64-apple-macos; do out=$(%subc --target=$t -nostdlibinc -Wsystem-headers -pedantic-errors -fsyntax-only -DVALID %s 2>&1) && test -z "$out" || { echo "$t: $out"; exit 1; }; done
// RUN: { %subc --target=x86_64-linux-gnu -nostdlibinc -E -DEXPANSIONS %s | sed -n '/^BEGIN/,/^END/p' | tr -s ' '; echo WRONG; %subc --target=x86_64-linux-gnu -nostdlibinc -fsyntax-only %s 2>&1 | grep -E '^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro'; echo "status=${PIPESTATUS[0]}"; echo UNDEF; %subc -undef -nostdlibinc -fsyntax-only -DVALID %s 2>&1 | grep error | sed -n 1p; echo DONE; } | %filecheck %s

// subc's stdatomic.h, everything that C11 7.17 lists: the types, those of the target's C library;
// the macros; the generic functions, which are macros; and the functions, which are declared and
// macros too. It includes no other header.
// clang-format off
#include <stdatomic.h>
#include <stdatomic.h>

#ifdef VALID

// It declares no name of another header.
typedef struct Mine size_t, ptrdiff_t, wchar_t, char16_t, int8_t, int_least8_t, int_fast16_t,
    intptr_t, intmax_t;
#if defined NULL || defined bool || defined INT8_MAX
#error "a macro of another header"
#endif

// 7.17.1 and 7.17.5: the macros for `#if`.
#if ATOMIC_BOOL_LOCK_FREE != 2 || ATOMIC_CHAR_LOCK_FREE != 2 || ATOMIC_CHAR16_T_LOCK_FREE != 2 || \
    ATOMIC_CHAR32_T_LOCK_FREE != 2 || ATOMIC_WCHAR_T_LOCK_FREE != 2 || \
    ATOMIC_SHORT_LOCK_FREE != 2 || ATOMIC_INT_LOCK_FREE != 2 || ATOMIC_LONG_LOCK_FREE != 2 || \
    ATOMIC_LLONG_LOCK_FREE != 2 || ATOMIC_POINTER_LOCK_FREE != 2
#error "the lock-free macros"
#endif

// 7.17.6: the types.
#ifdef __APPLE__
#define INT64 long long
#define FAST16 short
#define FAST32 int
#else
#define INT64 long
#define FAST16 long
#define FAST32 long
#endif
#if defined __linux__ && defined __aarch64__
#define WCHAR unsigned int
#else
#define WCHAR int
#endif
#define TYPE(name, type)                                                              \
  _Static_assert(_Generic((name *)0, _Atomic(type) *: 1, default: 0), #name " type"); \
  _Static_assert(sizeof(name) == sizeof(type), #name " size");                        \
  _Static_assert(_Alignof(name) == sizeof(type), #name " alignment")
TYPE(atomic_bool, _Bool);
TYPE(atomic_char, char);
TYPE(atomic_schar, signed char);
TYPE(atomic_uchar, unsigned char);
TYPE(atomic_short, short);
TYPE(atomic_ushort, unsigned short);
TYPE(atomic_int, int);
TYPE(atomic_uint, unsigned int);
TYPE(atomic_long, long);
TYPE(atomic_ulong, unsigned long);
TYPE(atomic_llong, long long);
TYPE(atomic_ullong, unsigned long long);
TYPE(atomic_char16_t, unsigned short);
TYPE(atomic_char32_t, unsigned int);
TYPE(atomic_wchar_t, WCHAR);
TYPE(atomic_int_least8_t, signed char);
TYPE(atomic_uint_least8_t, unsigned char);
TYPE(atomic_int_least16_t, short);
TYPE(atomic_uint_least16_t, unsigned short);
TYPE(atomic_int_least32_t, int);
TYPE(atomic_uint_least32_t, unsigned int);
TYPE(atomic_int_least64_t, INT64);
TYPE(atomic_uint_least64_t, unsigned INT64);
TYPE(atomic_int_fast8_t, signed char);
TYPE(atomic_uint_fast8_t, unsigned char);
TYPE(atomic_int_fast16_t, FAST16);
TYPE(atomic_uint_fast16_t, unsigned FAST16);
TYPE(atomic_int_fast32_t, FAST32);
TYPE(atomic_uint_fast32_t, unsigned FAST32);
TYPE(atomic_int_fast64_t, INT64);
TYPE(atomic_uint_fast64_t, unsigned INT64);
TYPE(atomic_intptr_t, long);
TYPE(atomic_uintptr_t, unsigned long);
TYPE(atomic_size_t, unsigned long);
TYPE(atomic_ptrdiff_t, long);
TYPE(atomic_intmax_t, long);
TYPE(atomic_uintmax_t, unsigned long);

// 7.17.3: the memory orders.
extern memory_order order;
extern __typeof__(kill_dependency(order)) order;
_Static_assert(memory_order_relaxed == 0 && memory_order_consume == 1 &&
               memory_order_acquire == 2 && memory_order_release == 3 &&
               memory_order_acq_rel == 4 && memory_order_seq_cst == 5, "the memory orders");
_Static_assert((memory_order)5 == memory_order_seq_cst && kill_dependency(7) == 7, "their type");

// 7.17.2: initializers.
struct S { int a, b; };
atomic_int i = ATOMIC_VAR_INIT(-1);
atomic_uchar uc = ATOMIC_VAR_INIT(255);
_Atomic(void *) vp = ATOMIC_VAR_INIT(&i);
int *_Atomic p = ATOMIC_VAR_INIT(0);
_Atomic(double) d = ATOMIC_VAR_INIT(1.5);
_Atomic(struct S) s = ATOMIC_VAR_INIT(((struct S){1, 2}));
atomic_long array[] = {ATOMIC_VAR_INIT(1), ATOMIC_VAR_INIT(2)};
extern volatile atomic_int vi;
extern const volatile atomic_int cvi;
extern int ni, *np;
extern struct S ns;

// 7.17.7: the type of each generic function's result, and of its `_explicit` form.
#define RESULT(name, type, e) extern __typeof__(e) name; extern type name
#define BOTH(name, type, function, ...)                                         \
  RESULT(name, type, atomic_##function(__VA_ARGS__));                           \
  RESULT(name##x, type, atomic_##function##_explicit(__VA_ARGS__, memory_order_relaxed))
#define EXCHANGE(name, ...)                                               \
  RESULT(name##s, _Bool, atomic_compare_exchange_strong(__VA_ARGS__));    \
  RESULT(name##w, _Bool, atomic_compare_exchange_weak(__VA_ARGS__));      \
  RESULT(name##sx, _Bool, atomic_compare_exchange_strong_explicit(        \
      __VA_ARGS__, memory_order_acq_rel, memory_order_acquire));          \
  RESULT(name##wx, _Bool, atomic_compare_exchange_weak_explicit(          \
      __VA_ARGS__, memory_order_release, memory_order_relaxed))
// An expression without a value, whose type is void.
#define VOID(e) _Static_assert(_Generic(&*(__typeof__(e) *)0, void *: 1, default: 0), #e)
#define VOID_BOTH(function, ...)       \
  VOID(atomic_##function(__VA_ARGS__)); \
  VOID(atomic_##function##_explicit(__VA_ARGS__, memory_order_relaxed))
VOID(atomic_init(&i, 1));
VOID(atomic_init(&vi, 1));
VOID(atomic_init(&p, 0));
VOID(atomic_init(&s, ns));
VOID_BOTH(store, &i, 1);
VOID_BOTH(store, &vi, 1);
VOID_BOTH(store, &d, 1);
VOID_BOTH(store, &p, &ni);
VOID_BOTH(store, &s, ns);
BOTH(load1, int, load, &i);
BOTH(load2, int, load, &cvi);
BOTH(load3, int *, load, &p);
BOTH(load4, struct S, load, &s);
BOTH(load5, unsigned char, load, &uc);
BOTH(exchange1, int, exchange, &vi, 1);
BOTH(exchange2, struct S, exchange, &s, ns);
BOTH(exchange3, int *, exchange, &p, np);
EXCHANGE(cas1, &i, &ni, 1);
EXCHANGE(cas2, &vi, &ni, 1);
EXCHANGE(cas3, &s, &ns, ns);
EXCHANGE(cas4, &p, &np, 0);
BOTH(add1, int, fetch_add, &i, 1);
BOTH(add2, int *, fetch_add, &p, 1);
BOTH(add3, unsigned char, fetch_add, &uc, 1);
BOTH(sub1, int, fetch_sub, &vi, 1);
BOTH(sub2, int *, fetch_sub, &p, 1);
BOTH(or1, int, fetch_or, &vi, 1);
BOTH(xor1, long, fetch_xor, array, 1);
BOTH(and1, unsigned char, fetch_and, &uc, 1);

// 7.17.5.
RESULT(free1, _Bool, atomic_is_lock_free(&i));
RESULT(free2, _Bool, atomic_is_lock_free(&cvi));
RESULT(free3, _Bool, atomic_is_lock_free(&s));
// It is a constant whatever its argument is, which is not evaluated.
extern atomic_int *ip;
extern struct Shared { char c; atomic_int m; } *sp;
_Static_assert(atomic_is_lock_free(ip) && atomic_is_lock_free(&sp->m), "lock-free");
_Static_assert(atomic_is_lock_free(&i) && atomic_is_lock_free(ip++), "lock-free");
_Static_assert(atomic_is_lock_free(array + 1) && atomic_is_lock_free((atomic_int *)0), "lock-free");
enum { FREE_POINTER = atomic_is_lock_free(ip), FREE_MEMBER = atomic_is_lock_free(&sp->m) };
_Static_assert(FREE_POINTER == 1 && FREE_MEMBER == 1, "enumerators");
char free_bound[atomic_is_lock_free(ip)];
_Bool free_object = atomic_is_lock_free(&sp->m);

// 7.17.4 and 7.17.8: the functions, behind their macros.
#if !defined atomic_thread_fence || !defined atomic_signal_fence || \
    !defined atomic_flag_test_and_set || !defined atomic_flag_test_and_set_explicit || \
    !defined atomic_flag_clear || !defined atomic_flag_clear_explicit
#error "a function that is no macro"
#endif
atomic_flag flag = ATOMIC_FLAG_INIT;
static volatile atomic_flag flags[2] = {ATOMIC_FLAG_INIT, ATOMIC_FLAG_INIT};
_Static_assert(sizeof flags == 2 && _Alignof(atomic_flag) == 1, "atomic_flag");
VOID(atomic_thread_fence(memory_order_acquire));
VOID(atomic_signal_fence(memory_order_release));
RESULT(flag1, _Bool, atomic_flag_test_and_set(&flag));
RESULT(flag2, _Bool, atomic_flag_test_and_set_explicit(flags, memory_order_acq_rel));
VOID(atomic_flag_clear(flags));
VOID(atomic_flag_clear_explicit(&flag, memory_order_release));
#define FUNCTION(name, type) _Static_assert(_Generic(name, type: 1, default: 0), #name)
FUNCTION(atomic_thread_fence, void (*)(memory_order));
FUNCTION(atomic_signal_fence, void (*)(memory_order));
FUNCTION(atomic_flag_test_and_set, _Bool (*)(volatile atomic_flag *));
FUNCTION(atomic_flag_test_and_set_explicit, _Bool (*)(volatile atomic_flag *, memory_order));
FUNCTION(atomic_flag_clear, void (*)(volatile atomic_flag *));
FUNCTION(atomic_flag_clear_explicit, void (*)(volatile atomic_flag *, memory_order));

#elif defined EXPANSIONS

// Each argument is evaluated once, but that of atomic_is_lock_free, which is not evaluated; and the
// short forms are sequentially consistent.
BEGIN
ATOMIC_VAR_INIT(V)
kill_dependency(V)
atomic_init(O, V)
atomic_thread_fence(M)
atomic_signal_fence(M)
atomic_is_lock_free(O)
atomic_store(O, V)
atomic_store_explicit(O, V, M)
atomic_load(O)
atomic_load_explicit(O, M)
atomic_exchange(O, V)
atomic_exchange_explicit(O, V, M)
atomic_compare_exchange_strong(O, E, V)
atomic_compare_exchange_strong_explicit(O, E, V, M, N)
atomic_compare_exchange_weak(O, E, V)
atomic_compare_exchange_weak_explicit(O, E, V, M, N)
atomic_fetch_add(O, V)
atomic_fetch_add_explicit(O, V, M)
atomic_fetch_sub(O, V)
atomic_fetch_sub_explicit(O, V, M)
atomic_fetch_or(O, V)
atomic_fetch_or_explicit(O, V, M)
atomic_fetch_xor(O, V)
atomic_fetch_xor_explicit(O, V, M)
atomic_fetch_and(O, V)
atomic_fetch_and_explicit(O, V, M)
atomic_flag_test_and_set(O)
atomic_flag_test_and_set_explicit(O, M)
atomic_flag_clear(O)
atomic_flag_clear_explicit(O, M)
END

#else

// Wrong uses.
struct S { int a; };
extern atomic_int i;
extern const atomic_int ci;
extern _Atomic(struct S) s;
extern int *_Atomic p;
extern atomic_flag flag;
extern int ni, *np;
extern double *dp;
char w1[sizeof(atomic_load(&ni))];
char w2[sizeof(atomic_load(ni))];
extern __typeof__(atomic_store(&ci, 1)) *w3;
char w4[sizeof(atomic_fetch_add(&s, 1))];
char w5[sizeof(atomic_fetch_or(&p, 1))];
char w6[sizeof(atomic_load_explicit(&i, memory_order_release))];
extern __typeof__(atomic_store_explicit(&i, 1, memory_order_acquire)) *w7;
extern __typeof__(atomic_flag_clear_explicit(&flag, memory_order_acq_rel)) *w8;
char w9[sizeof(atomic_compare_exchange_strong(&i, dp, 1))];
char w10[sizeof(atomic_exchange(&i, np))];
char w11[sizeof(atomic_flag_test_and_set(&i))];
char w12[sizeof(atomic_is_lock_free(ni))];
extern __typeof__(atomic_thread_fence()) *w13;
extern __typeof__((atomic_flag_clear)(&ni)) *w14;
atomic_int w15 = ATOMIC_VAR_INIT(&ni);

#endif

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}(V){{$}}
// CHECK-NEXT: {{^}}(V){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_init(O, V){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_thread_fence(M){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_signal_fence(M){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_is_lock_free(sizeof(*(O))){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_store(O, V, 5){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_store(O, V, M){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_load(O, 5){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_load(O, M){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_exchange(O, V, 5){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_exchange(O, V, M){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_compare_exchange_strong( O, E, V, 5, 5){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_compare_exchange_strong(O, E, V, M, N){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_compare_exchange_weak(O, E, V, 5, 5){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_compare_exchange_weak(O, E, V, M, N){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_fetch_add(O, V, 5){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_fetch_add(O, V, M){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_fetch_sub(O, V, 5){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_fetch_sub(O, V, M){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_fetch_or(O, V, 5){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_fetch_or(O, V, M){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_fetch_xor(O, V, 5){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_fetch_xor(O, V, M){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_fetch_and(O, V, 5){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_fetch_and(O, V, M){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_exchange(&(O)->__value, 1, 5){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_exchange(&(O)->__value, 1, M){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_store(&(O)->__value, 0, 5){{$}}
// CHECK-NEXT: {{^}}__c11_atomic_store(&(O)->__value, 0, M){{$}}
// CHECK-NEXT: {{^}}END{{$}}
// CHECK-NEXT: {{^}}WRONG{{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-51]]:16: error: address argument to atomic operation must be a pointer to _Atomic type ('int *' invalid){{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-51]]:16: error: address argument to atomic builtin must be a pointer ('int' invalid){{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-51]]:19: error: address argument to atomic operation must be a pointer to non-const _Atomic type ('const atomic_int *' (aka 'const _Atomic(int) *') invalid){{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-51]]:16: error: address argument to atomic operation must be a pointer to atomic integer, pointer or supported floating point type ('_Atomic(struct S) *' invalid){{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-51]]:16: error: address argument to atomic operation must be a pointer to atomic integer ('_Atomic(int *) *' invalid){{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-51]]:41: warning: memory order argument to atomic operation is invalid{{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-51]]:48: warning: memory order argument to atomic operation is invalid{{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-51]]:53: warning: memory order argument to atomic operation is invalid{{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-51]]:51: warning: incompatible pointer types passing 'double *' to parameter of type 'int *'{{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-51]]:37: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *{{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-51]]:17: error: member reference base type 'int' is not a structure or union{{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-51]]:17: error: indirection requires pointer operand ('int' invalid){{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-51]]:19: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-51]]:39: warning: incompatible pointer types passing 'int *' to parameter of type 'volatile atomic_flag *'{{$}}
// CHECK-NEXT: {{^.*}}/subc/include/stdatomic.h:{{[0-9]+:[0-9]+}}: note: passing argument to parameter here{{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-52]]:12: error: incompatible pointer to integer conversion initializing 'atomic_int' (aka '_Atomic(int)') with an expression of type 'int *'{{$}}
// CHECK-NEXT: own-stdatomic.check.c:[[@LINE-53]]:18: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}UNDEF{{$}}
// CHECK-NEXT: {{^.*}}/subc/include/stdatomic.h:{{[0-9]+}}:2: error: "stdatomic.h needs the predefined macros
// CHECK-NEXT: {{^}}DONE{{$}}
