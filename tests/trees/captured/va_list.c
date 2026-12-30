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
