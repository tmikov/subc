// `__thread`, and calls in the place of the caller's (`musttail`). subc
// does not support them yet: no list has this file.

extern __thread int outside;
int tail(int);
int uses(int i) {
  static __thread int t;
  extern __thread int t3;
  if (i) __attribute__
    ((musttail)) return tail(1);
  return t + t3 + outside;
}
