/* A check of subc's stdatomic.h by Clang, which has the builtins it is made of: the text that
   `subc -E` makes of this file, so that the types are those of subc's macros. Every type is the
   atomic version of the C library's, and everything of C11 7.17 is used, in functions too.
   check_probe_atomic.py compiles it. */

#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>

/* NAME is the atomic version of TYPE, and as large and as aligned. */
#define SAME(NAME, TYPE)                                                              \
  _Static_assert(_Generic((NAME *)0, _Atomic(TYPE) *: 1, default: 0), #NAME " type"); \
  _Static_assert(sizeof(NAME) == sizeof(TYPE), #NAME " size");                        \
  _Static_assert(_Alignof(NAME) == _Alignof(TYPE), #NAME " alignment")
/* E has type TYPE. */
#define HAS_TYPE(E, TYPE) \
  _Static_assert(_Generic((__typeof__(E) *)0, TYPE *: 1, default: 0), #E " type")

/* 7.17.6 */
SAME(atomic_bool, _Bool);
SAME(atomic_char, char);
SAME(atomic_schar, signed char);
SAME(atomic_uchar, unsigned char);
SAME(atomic_short, short);
SAME(atomic_ushort, unsigned short);
SAME(atomic_int, int);
SAME(atomic_uint, unsigned);
SAME(atomic_long, long);
SAME(atomic_ulong, unsigned long);
SAME(atomic_llong, long long);
SAME(atomic_ullong, unsigned long long);
/* The types of the literals: the C library may have no uchar.h. */
SAME(atomic_char16_t, __typeof__(u' '));
SAME(atomic_char32_t, __typeof__(U' '));
SAME(atomic_wchar_t, wchar_t);
SAME(atomic_int_least8_t, int_least8_t);
SAME(atomic_uint_least8_t, uint_least8_t);
SAME(atomic_int_least16_t, int_least16_t);
SAME(atomic_uint_least16_t, uint_least16_t);
SAME(atomic_int_least32_t, int_least32_t);
SAME(atomic_uint_least32_t, uint_least32_t);
SAME(atomic_int_least64_t, int_least64_t);
SAME(atomic_uint_least64_t, uint_least64_t);
SAME(atomic_int_fast8_t, int_fast8_t);
SAME(atomic_uint_fast8_t, uint_fast8_t);
SAME(atomic_int_fast16_t, int_fast16_t);
SAME(atomic_uint_fast16_t, uint_fast16_t);
SAME(atomic_int_fast32_t, int_fast32_t);
SAME(atomic_uint_fast32_t, uint_fast32_t);
SAME(atomic_int_fast64_t, int_fast64_t);
SAME(atomic_uint_fast64_t, uint_fast64_t);
SAME(atomic_intptr_t, intptr_t);
SAME(atomic_uintptr_t, uintptr_t);
SAME(atomic_size_t, size_t);
SAME(atomic_ptrdiff_t, ptrdiff_t);
SAME(atomic_intmax_t, intmax_t);
SAME(atomic_uintmax_t, uintmax_t);

/* 7.17.1: for `#if`, with the values Clang has for its own code. */
#if !ATOMIC_BOOL_LOCK_FREE || !ATOMIC_CHAR_LOCK_FREE || !ATOMIC_CHAR16_T_LOCK_FREE || \
    !ATOMIC_CHAR32_T_LOCK_FREE || !ATOMIC_WCHAR_T_LOCK_FREE || !ATOMIC_SHORT_LOCK_FREE
#error "the lock-free macros"
#endif
_Static_assert(ATOMIC_BOOL_LOCK_FREE == 2 * __c11_atomic_is_lock_free(sizeof(_Bool)), "bool");
_Static_assert(ATOMIC_CHAR_LOCK_FREE == 2 * __c11_atomic_is_lock_free(sizeof(char)), "char");
_Static_assert(ATOMIC_SHORT_LOCK_FREE == 2 * __c11_atomic_is_lock_free(sizeof(short)), "short");
_Static_assert(ATOMIC_INT_LOCK_FREE == 2 * __c11_atomic_is_lock_free(sizeof(int)), "int");
_Static_assert(ATOMIC_LONG_LOCK_FREE == 2 * __c11_atomic_is_lock_free(sizeof(long)), "long");
_Static_assert(ATOMIC_LLONG_LOCK_FREE == 2 * __c11_atomic_is_lock_free(sizeof(0LL)), "long long");
_Static_assert(ATOMIC_POINTER_LOCK_FREE == 2 * __c11_atomic_is_lock_free(sizeof(void *)), "void *");

/* 7.17.2 and 7.17.8: initializers */
struct pair {
  int a;
  int b;
};
static atomic_int count = ATOMIC_VAR_INIT(3);
static volatile atomic_uint bits = ATOMIC_VAR_INIT(0xf0);
static const atomic_long fixed = ATOMIC_VAR_INIT(-1);
static _Atomic(double) real = ATOMIC_VAR_INIT(1.5);
static int cells[4];
static int *_Atomic cell = ATOMIC_VAR_INIT(cells);
static _Atomic(struct pair) both;
static atomic_flag flag = ATOMIC_FLAG_INIT;
static struct {
  int a;
  volatile atomic_flag flags[2];
} locks = {1, {ATOMIC_FLAG_INIT, ATOMIC_FLAG_INIT}};

/* 7.17.2.2, 7.17.3.1, 7.17.5 */
int start(int n, struct pair p) {
  atomic_int local;
  atomic_init(&local, n);
  atomic_init(&bits, 1u);
  atomic_init(&real, 2);
  atomic_init(&cell, cells + 1);
  atomic_init(&both, p);
  HAS_TYPE(kill_dependency(p.a), int);
  HAS_TYPE(atomic_is_lock_free(&fixed), _Bool);
  extern atomic_int *shared;
  enum { FREE = atomic_is_lock_free(shared) };
  _Static_assert(FREE == 1 && atomic_is_lock_free(&local) == 1, "atomic_is_lock_free");
  return kill_dependency(p.a) + atomic_is_lock_free(&local) + atomic_is_lock_free(&bits) +
      atomic_is_lock_free(&both);
}

/* 7.17.3, 7.17.4: the orders and the fences, as macros and as functions */
void fences(memory_order order) {
  void (*const functions[])(memory_order) = {atomic_thread_fence, atomic_signal_fence};
  atomic_thread_fence(memory_order_acquire);
  atomic_signal_fence(memory_order_release);
  atomic_thread_fence(order);
  (atomic_thread_fence)(memory_order_acq_rel);
  (atomic_signal_fence)(order == memory_order_relaxed ? memory_order_consume : order);
  functions[0](memory_order_seq_cst);
}

/* 7.17.7: load, store, exchange */
int accesses(struct pair p) {
  HAS_TYPE(atomic_load(&fixed), long);
  HAS_TYPE(atomic_load(&cell), int *);
  HAS_TYPE(atomic_exchange(&bits, 1), unsigned);
  atomic_store(&count, 5);
  atomic_store_explicit(&bits, 6u, memory_order_release);
  atomic_store(&real, 3);
  atomic_store_explicit(&cell, NULL, memory_order_relaxed);
  atomic_store(&both, p);
  p = atomic_load(&both);
  p = atomic_exchange_explicit(&both, p, memory_order_acq_rel);
  return atomic_load(&count) + (int)atomic_load_explicit(&fixed, memory_order_consume) +
      *atomic_exchange(&cell, cells) + p.a + (atomic_exchange(&real, 1) > 1);
}

/* 7.17.7.4 */
_Bool exchanges(struct pair *old, struct pair p) {
  int seen = 0, *where = cells;
  HAS_TYPE(atomic_compare_exchange_strong(&count, &seen, 1), _Bool);
  while (!atomic_compare_exchange_weak(&count, &seen, seen + 1))
    ;
  while (!atomic_compare_exchange_weak_explicit(
      &cell, &where, where + 1, memory_order_release, memory_order_relaxed))
    ;
  return atomic_compare_exchange_strong(&both, old, p) &&
      atomic_compare_exchange_strong_explicit(
             &both, old, p, memory_order_acq_rel, memory_order_acquire);
}

/* 7.17.7.5 */
long fetches(void) {
  long sum = 0;
  HAS_TYPE(atomic_fetch_add(&cell, 1), int *);
  HAS_TYPE(atomic_fetch_or(&bits, 1), unsigned);
  sum += atomic_fetch_add(&count, 1);
  sum += atomic_fetch_add_explicit(&count, 1, memory_order_relaxed);
  sum += atomic_fetch_sub(&count, 1);
  sum += atomic_fetch_sub_explicit(&count, 1, memory_order_relaxed);
  sum += atomic_fetch_or(&bits, 1);
  sum += atomic_fetch_or_explicit(&bits, 1, memory_order_relaxed);
  sum += atomic_fetch_xor(&bits, 1);
  sum += atomic_fetch_xor_explicit(&bits, 1, memory_order_relaxed);
  sum += atomic_fetch_and(&bits, 1);
  sum += atomic_fetch_and_explicit(&bits, 1, memory_order_relaxed);
  sum += *atomic_fetch_add(&cell, 2) + *atomic_fetch_sub_explicit(&cell, 1, memory_order_seq_cst);
  return sum;
}

/* 7.17.8: the flag, by the macros and by the functions */
_Bool flags(volatile atomic_flag *f) {
  _Bool was = atomic_flag_test_and_set(&flag);
  HAS_TYPE(atomic_flag_test_and_set(f), _Bool);
  was |= atomic_flag_test_and_set_explicit(&locks.flags[1], memory_order_acquire);
  atomic_flag_clear(f);
  atomic_flag_clear_explicit(locks.flags, memory_order_release);
  was |= (atomic_flag_test_and_set)(f);
  was |= (atomic_flag_test_and_set_explicit)(&flag, memory_order_relaxed);
  (atomic_flag_clear)(&flag);
  (atomic_flag_clear_explicit)(f, memory_order_seq_cst);
  return was;
}

/* The last declaration: check_probe_atomic.py looks for it in the text. */
extern int probe_atomic_end;
