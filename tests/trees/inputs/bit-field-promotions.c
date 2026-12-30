// Bit-fields in every operator, by themselves and as the value of another expression: Clang and C
// promote one by its width, also where it is what a `,`, an assignment, `++` or parentheses give.

typedef unsigned U3;
struct B {
  unsigned u3 : 3;
  int s3 : 3;
  unsigned u31 : 31;
  unsigned u32 : 32;
  _Bool b : 1;
  unsigned long long ul3 : 3;
  unsigned long long ul32 : 32;
  unsigned long long ul33 : 33;
  long long sl40 : 40;
  unsigned char uc : 8;
  unsigned short us : 9;
  U3 named : 3;
  const unsigned cu : 3;
  volatile unsigned vu : 3;
  enum E { E0, E1 } e : 2;
} b, *bp;
const struct B cb;
int n;
unsigned u;
long l;
double d;
int *p;
void variadic(int, ...);
void unknown();

// By itself, of each width.
void widths(void) {
  b.u3 + 1;
  b.s3 + 1;
  b.u31 + 1;
  b.u32 + 1;
  b.ul3 + 1;
  b.ul32 + 1;
  b.ul33 + 1;
  b.sl40 + 1;
  b.uc + 1;
  b.us + 1;
  b.named + 1;
  b.cu + 1;
  b.vu + 1;
  b.e + 1;
  bp->u3 + 1;
  cb.u3 + 1;
  -b.ul3;
  ~b.ul32;
  +b.ul33;
  !b.ul33;
  -b.u31;
  -b.vu;
}

// On each side of each kind of operator.
void sides(void) {
  1 + b.u3;
  u + b.u3;
  l - b.ul3;
  d *b.u3;
  b.u3 / b.u32;
  b.ul3 % n;
  1 << b.ul33;
  b.ul3 << 1;
  b.ul33 >> b.u3;
  b.u3 < n;
  n >= b.ul3;
  b.ul3 == n;
  b.u32 != n;
  b.ul3 & 1;
  1 ^ b.ul33;
  b.u3 | b.ul33;
  b.u3 &&b.ul33;
  p + b.ul3;
  b.u3 + p;
  p[b.ul3];
  p - b.u3;
  n ? b.u3 : u;
  n ? 1 : b.ul3;
  n ? b.ul3 : b.u3;
  n ? b.ul33 : b.ul33;
  variadic(1, b.u3, b.ul3, b.ul33, b.uc, b.e);
  unknown(b.u3, b.ul3, b.ul33, b.uc, b.b);
  n += b.ul3;
  b.ul3 += n;
  b.ul33 -= 1;
  b.u3 *= b.ul3;
  b.ul3 <<= b.ul33;
  p += b.ul3;
  d /= b.u3;
  b.b += b.b;
}

// As the value of another expression.
void through(void) {
  (n, b.u3) + 1;
  (n, b.ul3) + 1;
  -(n, b.ul3);
  (n, (n, b.ul3)) + 1;
  (b.u3 = n) + 1;
  (b.ul3 = n) + 1;
  (b.ul33 = n) + 1;
  (b.ul3 += n) + 1;
  (b.u3 <<= 1) + 1;
  ++b.u3 + 1;
  --b.ul3 + 1;
  b.u3++ + 1;
  b.ul3-- + 1;
  -(++b.u3);
  ((b.ul3)) + 1;
  __extension__ b.ul3 + 1;
  (n ? b.ul3 : b.ul3) + 1;
  _Generic(0, int: b.ul3) + 1;
  __builtin_choose_expr(1, b.ul3, 0) + 1;
  (n, b.u3) << 1;
  1 < (n, b.u3);
  n ? (n, b.u3) : 1;
  variadic(1, (n, b.ul3), ++b.u3, (b.ul3 = 1));
  switch ((n, b.ul3)) { case 1:; }
  switch (++b.ul3) { case 1:; }
  switch (b.ul3) { case 1:; }
  switch (b.ul33) { case 1:; }
  sizeof(-b.ul3);
  sizeof(+(n, b.ul3));
  (int)b.ul3;
  (unsigned long long)b.ul3;
}

// Read with their own type where nothing promotes them.
void unpromoted(void) {
  n = b.ul3;
  b.u3 = b.ul3;
  b.ul3 = b.u3;
  b.b = b.u3;
  b.e = b.u3;
  d = b.ul3;
  unsigned x = b.u3, y = b.named;
  _Generic(+b.u3, int: 1, unsigned: 2);
  _Generic(+b.ul3, int: 1, default: 2);
  __typeof__(b.u3 + 0) z;
  !b.u3;
  if (b.ul3)
    ;
  b.vu = b.vu;
  b.vu++;
  b.named = b.named;
}
