// `__float128`, a type of x86-64 on Linux, and its constants. subc
// does not support them yet: no list has this file.

__float128 f128;
double d;
int i;
void float128(void) {
  f128;
  f128 = 1.0q;
  1.1Q;
  f128 + d;
  f128 = i;
  d = f128;
  i = f128;
  f128 += 1;
}
