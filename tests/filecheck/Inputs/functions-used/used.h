// Uses of names with internal linkage in inline functions, outside the main file: warnings without
// `-pedantic`.
// clang-format off
static int h_object;
static const int h_constant = 1;
static int h_function(int);
static inline int h_inline(int);
static int h_const(int) __attribute__((const));
inline int h_external(int a) {
  h_object = h_constant + sizeof(h_object);
  enum { K = sizeof(h_function(1)) };
  struct s { int m[sizeof(h_object)]; };
  return h_function(a) + h_inline(a) + h_const(a);
}
extern inline int h_extern(int a) { return h_function(a); }
static inline int h_static(int a) { return h_function(a); }
extern inline __attribute__((gnu_inline)) int h_gnu(int a) { return h_function(a); }
int h_not_inline(int a) { return h_function(a); }
static int h_undefined(void);
static inline int h_user(void) { return h_undefined(); }
