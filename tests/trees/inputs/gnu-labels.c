// Labels as values, the `goto` to one, and `__label__`. subc
// does not support them yet: no list has this file.

void computed_goto(int n) {
  static void *t[] = {&&a, &&b};
  void *q = &&a;
  goto *t[n];
  goto *q;
  goto *(n ? &&a : &&b);
a:;
b:;
  &&a - &&b;
  goto a;
  const void *cq = &&b;
  goto *cq;
}
void local_labels(void) {
  __label__ a, b;
a:;
  {
    __label__ a;
  a:
    goto a;
  }
  goto a;
b:
  goto b;
}
