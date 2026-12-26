/* A compile check of subc's own headers with the compiler that builds subc: the types and values
   they define must be that compiler's own. */

#include <float.h>
#include <iso646.h>
#include <stdalign.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdnoreturn.h>
#ifdef __clang__
#include <stdatomic.h>
#endif

/* NAME has type TYPE. */
#define HAS_TYPE(NAME, TYPE) _Static_assert(_Generic(NAME, TYPE: 1, default: 0), #NAME " type")
/* NAME has type TYPE and equals the compiler's predefined macro BUILTIN. */
#define SAME(NAME, TYPE, BUILTIN) \
  HAS_TYPE(NAME, TYPE);           \
  _Static_assert(NAME == BUILTIN, #NAME " value")

/* stddef.h */
static char *p;
HAS_TYPE(sizeof(0), size_t);
HAS_TYPE(p - p, ptrdiff_t);
HAS_TYPE(L'a', wchar_t);
#ifdef __APPLE__
/* The size and the alignment are the compiler's own on both architectures. */
HAS_TYPE((max_align_t)0, long double);
#else
_Static_assert(sizeof(max_align_t) == 32, "max_align_t size");
_Static_assert(_Alignof(max_align_t) == 16, "max_align_t alignment");
#endif
struct two_ints {
  int a;
  int b;
};
_Static_assert(offsetof(struct two_ints, b) == sizeof(int), "offsetof");
HAS_TYPE(NULL, void *);

/* stdarg.h */
int sum(int n, ...) {
  va_list ap, aq;
  int s = 0;
  va_start(ap, n);
  va_copy(aq, ap);
  for (int i = 0; i < n; ++i)
    s += va_arg(aq, int);
  va_end(aq);
  va_end(ap);
  return s;
}

/* float.h */
HAS_TYPE(FLT_ROUNDS, int);
_Static_assert(FLT_ROUNDS == 1, "FLT_ROUNDS value");
SAME(FLT_EVAL_METHOD, int, __FLT_EVAL_METHOD__);
SAME(FLT_RADIX, int, __FLT_RADIX__);
SAME(DECIMAL_DIG, int, __DECIMAL_DIG__);

SAME(FLT_MANT_DIG, int, __FLT_MANT_DIG__);
SAME(FLT_DIG, int, __FLT_DIG__);
SAME(FLT_DECIMAL_DIG, int, __FLT_DECIMAL_DIG__);
SAME(FLT_MIN_EXP, int, __FLT_MIN_EXP__);
SAME(FLT_MIN_10_EXP, int, __FLT_MIN_10_EXP__);
SAME(FLT_MAX_EXP, int, __FLT_MAX_EXP__);
SAME(FLT_MAX_10_EXP, int, __FLT_MAX_10_EXP__);
SAME(FLT_MAX, float, __FLT_MAX__);
SAME(FLT_EPSILON, float, __FLT_EPSILON__);
SAME(FLT_MIN, float, __FLT_MIN__);
SAME(FLT_TRUE_MIN, float, __FLT_DENORM_MIN__);
SAME(FLT_HAS_SUBNORM, int, __FLT_HAS_DENORM__);

SAME(DBL_MANT_DIG, int, __DBL_MANT_DIG__);
SAME(DBL_DIG, int, __DBL_DIG__);
SAME(DBL_DECIMAL_DIG, int, __DBL_DECIMAL_DIG__);
SAME(DBL_MIN_EXP, int, __DBL_MIN_EXP__);
SAME(DBL_MIN_10_EXP, int, __DBL_MIN_10_EXP__);
SAME(DBL_MAX_EXP, int, __DBL_MAX_EXP__);
SAME(DBL_MAX_10_EXP, int, __DBL_MAX_10_EXP__);
SAME(DBL_MAX, double, __DBL_MAX__);
SAME(DBL_EPSILON, double, __DBL_EPSILON__);
SAME(DBL_MIN, double, __DBL_MIN__);
SAME(DBL_TRUE_MIN, double, __DBL_DENORM_MIN__);
SAME(DBL_HAS_SUBNORM, int, __DBL_HAS_DENORM__);

SAME(LDBL_MANT_DIG, int, __LDBL_MANT_DIG__);
SAME(LDBL_DIG, int, __LDBL_DIG__);
SAME(LDBL_DECIMAL_DIG, int, __LDBL_DECIMAL_DIG__);
SAME(LDBL_MIN_EXP, int, __LDBL_MIN_EXP__);
SAME(LDBL_MIN_10_EXP, int, __LDBL_MIN_10_EXP__);
SAME(LDBL_MAX_EXP, int, __LDBL_MAX_EXP__);
SAME(LDBL_MAX_10_EXP, int, __LDBL_MAX_10_EXP__);
SAME(LDBL_MAX, long double, __LDBL_MAX__);
SAME(LDBL_EPSILON, long double, __LDBL_EPSILON__);
SAME(LDBL_MIN, long double, __LDBL_MIN__);
SAME(LDBL_TRUE_MIN, long double, __LDBL_DENORM_MIN__);
SAME(LDBL_HAS_SUBNORM, int, __LDBL_HAS_DENORM__);

/* stdbool.h */
static bool flag = true;
_Static_assert(true == 1 && false == 0 && __bool_true_false_are_defined == 1, "stdbool.h");
HAS_TYPE(flag, _Bool);

/* stdalign.h */
static alignas(16) char aligned[16];
_Static_assert(alignof(double) == _Alignof(double), "alignof");
_Static_assert(__alignas_is_defined == 1 && __alignof_is_defined == 1, "stdalign.h");

/* stdnoreturn.h */
noreturn void stop(void);

/* iso646.h */
int spellings(int a, int b) {
  int c = a;
  c and_eq b;
  c or_eq b;
  c xor_eq b;
  return (a and b) or (not a) or (a not_eq b) or (a bitand b) or (a bitor b) or (a xor b) or
      compl a or c;
}

/* stdatomic.h: GCC does not have its builtins. probe_atomic.c checks the rest of it. */
#ifdef __clang__
static atomic_uint_fast16_t counter = ATOMIC_VAR_INIT(0);
int next(void) {
  _Static_assert(_Generic(&counter, _Atomic(__UINT_FAST16_TYPE__) *: 1, default: 0), "the type");
  return atomic_fetch_add_explicit(&counter, 1, memory_order_relaxed) > 0;
}
#endif

/* Uses the static objects. */
int use(void) {
  return flag + aligned[0] + (p != NULL);
}
