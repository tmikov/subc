// `__func__` and its GNU spellings: an array of characters.

void take(const char *);

// The name of the function, in blocks and in initializers.
void f(void) {
  __func__;
  __FUNCTION__;
  __PRETTY_FUNCTION__;
  take(__func__);
  sizeof __func__;
  __func__[0];
  &__func__;
  const char *p = __func__;
  (__func__);
  static const char *q = __func__;
  { __func__; }
  struct {
    int a[sizeof __func__];
  } s;
  _Generic(__func__, const char *: 1, default: 2);
  *__func__;
}

// `__PRETTY_FUNCTION__` has the parameters too.
static int with_parameters(int a, char *b) {
  __PRETTY_FUNCTION__;
  __func__;
  return 0;
}
void very_long_name_of_a_function_so_that_the_array_is_longer(void) {
  __func__;
}
void user(void) {
  with_parameters(1, 0);
}
