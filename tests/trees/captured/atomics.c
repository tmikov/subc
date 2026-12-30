_Bool atomic_call(_Atomic int *a, int *b) { return __c11_atomic_compare_exchange_weak(a, b, 1, 2, 0); }
void atomic_flag(char *x, int *y) { __atomic_test_and_set(x, 5); __atomic_clear(y, 5); }
int variadic(int, ...);
void atomic_float_argument(_Atomic float x, float y) { variadic(1, x, y); }
