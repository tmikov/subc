// Atomic objects (C11 6.7.2.4), and the atomic builtins of Clang and of GNU C.

_Atomic int ai;
_Atomic(int *) ap;
_Atomic double ad;
_Atomic _Bool ab;
_Atomic char ac;
struct S {
  int a, b;
};
_Atomic struct S as;
const _Atomic int cai = 1;
_Atomic(_Complex double) acd;
_Atomic(float) af;
_Atomic enum E { E1 } ae;
_Atomic(int) *pa;
int i;
double d;
char c;
int *p;
struct S s;
long l;
void take(int);
void variadic(int, ...);
void take_pa(_Atomic int *);

// What is read has the type without `_Atomic`, what is stored the one with it.
void uses(void) {
  ai;
  ai = 1;
  ai = ai;
  i = ai;
  ai = d;
  ad = i;
  ad = ai;
  ab = i;
  ab = p;
  ac = i;
  ap = p;
  ap = 0;
  ap = (void *)0;
  p = ap;
  as = s;
  s = as;
  acd = acd;
  acd = 1;
  ae = E1;
  ae = i;
  i = ae;
  d = ai;
  ai += 1;
  ai -= d;
  ai *= i;
  ai <<= l;
  ac += 1;
  ad += 1;
  ad *= ai;
  ab |= 1;
  ai &= ac;
  ai++;
  ++ai;
  --ad;
  ap++;
  ac--;
  ai + 1;
  -ai;
  !ai;
  ~ac;
  !ap;
  *ap;
  ap[1];
  ap + 1;
  ai == ai;
  ap == p;
  ai &&ap;
  ai, ai;
  ai ? ai : 1;
  i ? ai : ai;
  i ? ap : p;
  take(ai);
  take(cai);
  variadic(1, ai, ac, af, ap);
  take_pa(&ai);
  &ai;
  *&ai;
  *pa;
  pa[0];
  (ai);
  (int)ai;
  (_Atomic int)i;
  (void)ai;
  (double)ai;
  (_Bool) ai;
  (int *)ap;
  sizeof ai;
  sizeof(_Atomic int);
  _Alignof(_Atomic long);
  if (ai)
    ;
  if (ap)
    ;
  while (ad)
    break;
  switch (ai) { case 1:; }
  switch (ac) { case 1:; }
}

// Results of functions; an atomic one is an ordinary one.
int returned(void) {
  return ai;
}
_Atomic int returned_atomic(void) {
  return i;
}

// Initializers of atomic objects, and arrays of them.
void initializers(int n) {
  _Atomic int a = 1, b = i, e = ai, f = d;
  int g = ai;
  _Atomic(int *) q = 0, r = p;
  _Atomic struct S t = s;
  _Atomic int h[2] = {1, i};
  static _Atomic int st = 3;
  struct {
    _Atomic int x;
    _Atomic double y;
  } w = {1, 2}, w2 = {i, d};
  _Atomic double fr = 1;
  _Atomic(int) vla[n];
}

// Clang's builtins under <stdatomic.h>.
void c11_builtins(void) {
  __c11_atomic_init(&ai, 1);
  __c11_atomic_init(&ap, p);
  __c11_atomic_load(&ai, 5);
  __c11_atomic_store(&ai, 1, __ATOMIC_SEQ_CST);
  __c11_atomic_exchange(&ai, d, 5);
  __c11_atomic_compare_exchange_strong(&ai, &i, 1, 5, 5);
  __c11_atomic_compare_exchange_weak(&ai, &i, 1, 5, 0);
  __c11_atomic_fetch_add(&ai, 1, 5);
  __c11_atomic_fetch_sub(&ap, 1, 5);
  __c11_atomic_fetch_and(&ai, 1, 5);
  __c11_atomic_fetch_or(&ai, 1, 5);
  __c11_atomic_fetch_xor(&ai, 1, 5);
  __c11_atomic_fetch_max(&ai, 1, 5);
  __c11_atomic_thread_fence(5);
  __c11_atomic_signal_fence(5);
  __c11_atomic_is_lock_free(4);
  __c11_atomic_load(&as, 5);
  __c11_atomic_fetch_add(&ad, 1.0, 5);
  __c11_atomic_fetch_nand(&ai, 1, 5);
}

// The `__atomic` builtins, whose operands are ordinary objects.
void gnu_builtins(void) {
  __atomic_load_n(&i, 5);
  __atomic_load(&i, &i, 5);
  __atomic_store_n(&i, c, 5);
  __atomic_store(&i, &i, 5);
  __atomic_exchange_n(&i, 1, 5);
  __atomic_exchange(&i, &i, &i, 5);
  __atomic_compare_exchange_n(&i, &i, 1, 0, 5, 5);
  __atomic_compare_exchange(&i, &i, &i, 0, 5, 5);
  __atomic_fetch_add(&i, 1, 5);
  __atomic_add_fetch(&p, 4, 5);
  __atomic_sub_fetch(&l, 1, 5);
  __atomic_fetch_nand(&i, 1, 5);
  __atomic_nand_fetch(&i, 1, 5);
  __atomic_fetch_min(&i, 1, 5);
  __atomic_min_fetch(&i, 1, 5);
  __atomic_test_and_set(&c, 5);
  __atomic_clear(&c, 5);
  __atomic_thread_fence(5);
  __atomic_always_lock_free(4, 0);
  __atomic_is_lock_free(4, 0);
}

// The `__sync` builtins, which are calls in Clang too.
void sync_builtins(void) {
  __sync_fetch_and_add(&i, 1);
  __sync_add_and_fetch(&l, c);
  __sync_fetch_and_sub(&p, (int *)1);
  __sync_bool_compare_and_swap(&i, 1, 2);
  __sync_val_compare_and_swap(&c, 1, 2);
  __sync_synchronize();
  __sync_lock_test_and_set(&i, 1);
  __sync_lock_release(&i);
  __sync_swap(&i, 1);
  __sync_fetch_and_nand(&i, 1);
}

// Builtins that are given by what selects them.
void selected_builtins(char *flag) {
  (__extension__ __c11_atomic_store)(&ai, 1, 0);
  (_Generic(0, int: __c11_atomic_fetch_add, default: 0))(&ai, 1, 0);
  (__builtin_choose_expr(1, __atomic_fetch_add, 0))(&i, 1, 0);
  (__builtin_choose_expr(1, (__extension__ __atomic_load_n), 0))(&i, 0);
  (_Generic(0, int: __c11_atomic_compare_exchange_weak))(&ai, &i, 1, 2, 0);
  (__extension__ __atomic_test_and_set)(flag, 5);
  (_Generic(0, int: __atomic_clear))(flag, 5);
}
