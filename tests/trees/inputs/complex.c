// Complex types: every conversion, operator and place, but for GNU's `__real__`, `__imag__` and
// imaginary constants.

_Complex float cf;
_Complex double cd;
_Complex long double cld;
_Complex int ci;
_Complex char cc;
_Bool b;
int i;
float f;
double d;
long double ld;
char c;
void take(_Complex double);
void takeb(_Bool);
void variadic(int, ...);

// Implicit conversions: real to complex and back, to `_Bool`, of one format to another.
void implicit(void) {
  cf = cd;
  cd = cf;
  cld = cf;
  cf = f;
  cd = f;
  cd = d;
  cd = i;
  cf = i;
  f = cf;
  d = cf;
  i = cd;
  b = cd;
  b = cf;
  b = ci;
  ci = cf;
  cd = ci;
  ci = i;
  ci = c;
  ci = d;
  i = ci;
  c = ci;
  d = ci;
  cc = ci;
  ci = cc;
  cld = ld;
  take(cf);
  take(1);
  take(1.0f);
  takeb(cd);
  variadic(1, cf, cd, ci, cc);
  _Complex double x = 1, y = cf, z = {1, 2};
  _Complex float w = {1.0, 2};
  _Complex int v = {1, 2};
  _Complex double e = {1};
}

// The same as casts.
void explicit(void) {
  (_Complex double)cf;
  (_Complex float)f;
  (_Complex double)i;
  (double)cd;
  (int)cd;
  (_Bool) cd;
  (_Complex int)cd;
  (_Complex int)i;
  (_Complex double)ci;
  (int)ci;
  (_Bool) ci;
  (_Complex char)ci;
  (float)cd;
  (void)cd;
  (_Complex double)cd;
}

// The operators, with a real operand on either side.
void operators(void) {
  +cd;
  -cd;
  ~cd;
  ~ci;
  !cd;
  -ci;
  ++cd;
  cd--;
  ++ci;
  cd + cd;
  cd + cf;
  cd + d;
  d + cd;
  cf + d;
  cf + i;
  cd *i;
  cd / ld;
  cd - ci;
  ci + i;
  ci *ci;
  ci / ci;
  ci + d;
  cc + cc;
  cd == cd;
  cd != d;
  cd == 0;
  ci == ci;
  ci == 1;
  cd &&cd;
  cd || i;
  cd, cf;
  cf *f;
  ci + cc;
  cd += cd;
  cd += cf;
  cf += cd;
  cf += d;
  cd *= d;
  cd -= i;
  d += cd;
  i += cd;
  f *= cf;
  ci += ci;
  ci += i;
  ci /= ci;
  ci += cd;
  i += ci;
  cld += cd;
  cd /= 2;
  i ? cd : cf;
  i ? cd : d;
  i ? 1 : cd;
  i ? ci : i;
  cd ? 1 : 2;
  if (cd)
    ;
  while (ci)
    break;
  for (; cf;)
    break;
}

// Results of functions.
_Complex double returned(void) {
  return 1;
}
double returned_real(void) {
  return cd;
}
