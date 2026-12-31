// Builtin functions: those that are called as functions, those that take what they get as it is,
// and those whose value is known at once.

int i;
char c;
long l;
double d;
int arr[3];
void builtins(char *a, const char *b) {
  __builtin_expect(i, 1);
  __builtin_constant_p(i);
  __builtin_constant_p(1 + 2);
  __builtin_trap();
  __builtin_memcpy(a, b, 3);
  __builtin_strlen(b);
  __builtin_abs(c);
  __builtin_huge_val();
  __builtin_inff();
  __builtin_nan("");
  __builtin_isnan(d);
  __builtin_isinf(d);
  __builtin_signbit(d);
  __builtin_isgreater(d, 1);
  __builtin_fpclassify(0, 1, 2, 3, 4, d);
  __builtin_popcount(i);
  __builtin_clzl(l);
  __builtin_bswap32(i);
  __builtin_add_overflow(i, 1, &i);
  __builtin_mul_overflow(c, l, &c);
  __builtin_object_size(a, 0);
  __builtin_prefetch(a);
  __builtin_prefetch(a, 0, 1);
  __builtin_frame_address(0);
  __builtin_return_address(0);
  __builtin_alloca(i);
  __builtin_assume_aligned(a, 16);
  __builtin___memcpy_chk(a, b, 3, 4);
  __builtin_classify_type(i);
  __builtin_is_aligned(a, 8);
  __builtin_align_up(a, 8);
  __builtin_align_down(i, 8);
  __builtin_unpredictable(i);
  __builtin_assume(i);
  __builtin_printf("%d", c);
  __builtin_dynamic_object_size(a, 0);
  __builtin_launder(a);
  __builtin_readcyclecounter();
  (__extension__ __builtin_abs)(i);
  (_Generic(0, int: __builtin_popcount))(i);
  (__builtin_choose_expr(1, __builtin_assume_aligned, 0))(a, 8);
  (__extension__ __builtin_classify_type)(d);
  (_Generic(0, int: __builtin_classify_type))(arr);
  // In an arm that is not chosen nothing converts the function.
  _Generic(1, int: __builtin_abs, default: __builtin_labs)(-1);
  __builtin_choose_expr(1, __builtin_abs, __builtin_labs)(-1);
  __builtin_choose_expr(0, (__extension__ __builtin_labs), __builtin_abs)(-1);
  _Generic(1, int: __builtin_abs, long: (_Generic(1L, int: __builtin_abs, default: __builtin_labs)),
      default: __builtin_choose_expr(0, __builtin_fabs, (__builtin_labs)))(-1);
  __builtin_unreachable();
}
