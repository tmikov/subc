typedef unsigned long size_t;
typedef int Callback(int);
void *memcpy(void *restrict to, const void *restrict from, size_t size);
void *builtin_declaration(void *to, int *from) { return from ? memcpy(to, from, 4) : (memcpy)(to, from, 1); }
size_t strlen(const char *);
int printf(const char *restrict format, ...);
void builtin_result(int x, const char *text) { x += strlen(text) + 1; }
double builtin_fn_type(double x) { return __builtin_fabs(x) + (__builtin_fabs)(x); }
double builtin_selected(double x) { return (__extension__ __builtin_fabs)(x) + (_Generic(x, double: __builtin_fabs, default: 0))(x) + (__builtin_choose_expr(1, __builtin_fabs, 0))(x); }
int classify_type(int x) { return __builtin_classify_type(x); }
int classify_decayed(void) { int x[2]; return __builtin_classify_type(x) + __builtin_classify_type(classify_decayed); }
int classify_selected(int x) { return (__extension__ __builtin_classify_type)(x) + (_Generic(0, long: classify_type, int: __builtin_classify_type))(x) + (__builtin_choose_expr(1, __builtin_classify_type, classify_type))(x); }
int builtin_not_chosen(void) { return _Generic(1, int: __builtin_abs, default: (__builtin_labs))(-1) + __builtin_choose_expr(1, __builtin_abs, __extension__ __builtin_labs)(-1); }
