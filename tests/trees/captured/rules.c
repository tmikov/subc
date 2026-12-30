typedef unsigned long size_t;
void *memcpy(void *restrict to, const void *restrict from, size_t size);
extern void stop(void) __attribute__((noreturn));
void noreturn_type(void) { stop(); }
struct { struct { int a; }; } unnamed_tag;
int *const pointer_bracket[2];
unsigned long size_names = sizeof(int);
char string_initializer[6] = ("abc");
void *builtin_declaration(void *to, int *from) { return from ? memcpy(to, from, 4) : (memcpy)(to, from, 1); }
enum Wide { W0, W1 = 0x80000000 };
long wide_enumeration(int x) { return x ? W0 : W1; }
void atomic_cast(int x) { (_Atomic(int))x; }
typedef int Callback(int);
Callback *old_style(a) int a; { return 0; }
void knr_typedef(void) { old_style(1); }
typedef struct { int member; } Tagged;
int typedef_tag(Tagged tagged) { return tagged.member; }
void constant_expr(int x) { switch (x) { case 1 + 2: return; } }
int opaque_value(int x) { return x ?: 2; }
_Bool atomic_call(_Atomic int *a, int *b) { return __c11_atomic_compare_exchange_weak(a, b, 1, 2, 0); }
int variadic(int, ...);
void atomic_float_argument(_Atomic float x, float y) { variadic(1, x, y); }
struct Inner { int a, b[2]; };
struct Outer { struct Inner inner; int z; };
void elided_update(struct Inner x) { struct Outer y[2] = {[0].inner = x, [0] = 1, 2}; }
enum Enumerator_tag { SIZE = sizeof(struct Hidden { int m; }), NEXT };
struct Outer make(void);
int struct_value_member(void) { return make().z + make().inner.b[1]; }
_Complex double complex_operand(_Complex double x, int y) { return x * y; }
int type_trait_types(void) { return __builtin_types_compatible_p(int, long); }
void label_attribute(void) { goto end; end: __attribute__((unused)); }
void ranges(void) { struct Inner x[3] = {[0 ... 1] = {1, {2}}, {3}}; }
size_t strlen(const char *);
void builtin_result(int x, const char *text) { x += strlen(text) + 1; }
