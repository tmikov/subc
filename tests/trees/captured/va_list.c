struct Holder { __builtin_va_list held; };
int va_list_reference(int n, ...) {
  __builtin_va_list a;
  struct Holder h;
  __builtin_va_start(a, n);
  __builtin_va_copy(h.held, a);
  __builtin_va_end(a);
  (__builtin_va_end)((h.held));
  return n;
}
typedef __builtin_va_list List;
int vprintf(const char *restrict format, List arguments);
int builtin_list(const char *text, List arguments) { return vprintf(text, arguments); }
int va_list_selected(int n, ...) {
  __builtin_va_list a, b;
  (__extension__ __builtin_va_start)(a, n);
  (_Generic(0, long: va_list_reference, int: __builtin_va_copy))(b, a);
  (__builtin_choose_expr(1, __builtin_va_end, va_list_reference))(a);
  return n;
}
