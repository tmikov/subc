// Bit-fields, enumerations and `_Bool` in operators and conversions.

struct B {
  int s3 : 3;
  unsigned u3 : 3;
  unsigned u32 : 32;
  int s32 : 32;
  _Bool b : 1;
  long long l40 : 40;
  unsigned long long ul40 : 40;
  unsigned char uc : 5;
  enum E { E0, E1, E2 } e : 2;
  int : 0;
  unsigned plain;
  const unsigned cu : 4;
  struct {
    unsigned in : 7;
  };
} b, *bp;
int i;
unsigned u;
_Bool t;
enum E e;
enum N { NEG = -1, POS } n;
enum LONG { BIG = 0x1ffffffff } lg;
double d;
int *p;
void variadic(int, ...);
void take(unsigned);

// Values: one is promoted by its width, not by its type.
void bitfields(void) {
  b.s3;
  b.u3;
  b.u3 + 1;
  b.u32 + 1;
  b.s32 + 1;
  b.b + 1;
  b.l40 + 1;
  b.ul40 + 1;
  b.uc + 1;
  b.e + 1;
  -b.u3;
  ~b.u3;
  !b.u3;
  +b.u32;
  b.u3 << 1;
  b.u3 < i;
  b.u3 < u;
  b.u3 == b.u3;
  b.u3 *b.s3;
  b.cu;
  bp->in;
  b.u3 & 1u;
  b.l40 + b.ul40;
  b.ul40 + b.ul40;
}

// Assignments, and bit-fields as conditions, arguments and initializers.
void changed_bit_fields(struct B parameter) {
  b.s3 = 1;
  b.u3 = i;
  b.b = d;
  b.b = i;
  b.e = E1;
  b.l40 = i;
  b.s3 = b.u3;
  b.u3 += 1;
  b.u3 <<= 1;
  b.s3++;
  --b.u3;
  b.b++;
  b.b |= 1;
  bp->uc -= 1;
  b.ul40 *= 2;
  i = b.u3;
  d = b.l40;
  (b.u3);
  (b.u3) = 1;
  (0, b.u3);
  (b.u3 = 1) + 1;
  i ? b.u3 : b.u3;
  i ? b.u3 : 1;
  (int)b.u3;
  (void)b.u3;
  if (b.u3)
    ;
  if (b.b)
    ;
  switch (b.u3) { case 1:; }
  switch (b.e) { case E0:; }
  switch (b.ul40) { case 1:; }
  variadic(1, b.u3, b.b, b.l40);
  take(b.u3);
  struct B c = {.u3 = i, .b = 2};
  b.u3 &&b.b;
  b.u3, b.s3;
  sizeof(b.u3 + 1);
  __extension__ b.u3;
  __extension__ b.u3 = 1;
  sizeof(+b.ul40);
}

// Objects of enumerations, whose type is an integer type.
void enumerations(void) {
  e;
  e = E1;
  e = 1;
  e + 1;
  -e;
  e++;
  e |= E2;
  e < E2;
  E1 | E2;
  n + 1;
  n < 0;
  NEG;
  lg;
  lg + 1;
  BIG;
  i = lg;
  e == n;
  e ? E1 : E2;
  i ? e : E1;
  i ? e : 1;
  switch (e) {
  case E1:;
  case 2:;
  }
  switch (n) { case NEG:; }
  switch (lg) { case BIG:; }
  if (e)
    ;
  !e;
  (enum E) i;
  e = n;
  p[e];
  e = i ? E1 : E2;
  enum E x = 1;
  enum E y = E1;
}

// `_Bool`: what is stored is 0 or 1.
void booleans(void) {
  t;
  t = 1;
  t = 2;
  t = i;
  t = 0.5;
  t = p;
  t = &i;
  t = E1;
  t = t;
  t + t;
  t == 1;
  -t;
  !t;
  ~t;
  t++;
  ++t;
  t--;
  --t;
  t += 1;
  t *= 2;
  t &= t;
  t ^= 1;
  t << 1;
  t ? 1 : 2;
  t &&t;
  t < t;
  i ? t : t;
  i ? t : 1;
  switch (t) { default:; }
  if (t)
    ;
  i = t;
  d = t;
  (_Bool) t;
  (_Bool)3;
  (int)t;
  variadic(1, t);
  t = i == 1;
  t = !i;
  t = i && u;
}
