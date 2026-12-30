int classify_type(int x) { return __builtin_classify_type(x); }
void atomic_flag(char *x, int *y) { __atomic_test_and_set(x, 5); __atomic_clear(y, 5); }
