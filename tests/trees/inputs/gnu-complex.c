// `__real__` and `__imag__`, and imaginary constants. subc
// does not support them yet: no list has this file.

_Complex double cd;
_Complex float cf;
_Complex int ci;
double d;
int i;
void parts(void) {
  __real__ cd;
  __imag__ cd;
  __real cf;
  __imag ci;
  __real__ d;
  __imag__ d;
  __real__ i;
  __imag__ i;
  __real__ cd = 1;
  __imag__ cf = d;
  &__real__ cd;
}
void imaginary(void) {
  1.0i;
  1i;
  1.0iF;
  2.5fi;
  1.0Li;
  'a' + 1.0i;
  cd = 1.0 + 2.0i;
  __builtin_complex(1.0, 2.0);
  __builtin_complex(1.0f, 2.0f);
}
