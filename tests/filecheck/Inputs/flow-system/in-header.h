#ifdef NAME_ALONE
static inline void name_alone(int n)
#undef NAME_ALONE
#elif !defined AFTER_ERROR
#define SHIFT(n) (n << 40)
#define FIXED void fixed(int n) { n = n << 40; return; n = n << 41; }
static inline void in_header(int n) {
  n = n << 40;
  return;
  n = n << 41;
}
#else
static inline void after_error(int n) {
  n = n << 40;
  return;
  n = n << 41;
}
#endif
