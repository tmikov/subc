// The same mistakes in a system header, where they are silent.
// clang-format off
static int s_object;
static int s_undefined(void);
inline int s_inline(void);
inline int s_external(void) { return s_object + s_undefined() + s_inline(); }
