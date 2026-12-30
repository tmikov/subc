// `__int128`, `_Float16` and `long double`, whose format the target tells.

__int128 q;
unsigned __int128 uq;
__int128_t qt;
__uint128_t uqt;
_Float16 h;
long double ld;
double d;
int i;
void variadic(int, ...);
_Complex _Float16 ch;

// Integers of 128 bits.
void ints(void) {
  q;
  q + 1;
  q *uq;
  q = i;
  i = q;
  uq = -1;
  d = q;
  q = d;
  (unsigned __int128)1 << 100;
  ((__int128)0x1234567890abcdef << 64) | 1;
  !q;
  q ? 1 : 2;
  q == 0;
  qt + uqt;
  variadic(1, q);
  switch (q) {
  case ((__int128)1 << 100):;
  case -1:;
  case 5:;
  }
  switch (uq) { case (unsigned __int128)-1:; }
  enum { K = (int)((unsigned __int128)1 >> 1) };
  q += 1;
  q <<= i;
}

// Half precision, whose operations are done in its own type.
void half(void) {
  h;
  h + h;
  h + 1;
  h *d;
  h = 1;
  h = d;
  d = h;
  i = h;
  h = i;
  h += 1;
  h++;
  -h;
  !h;
  h == h;
  variadic(1, h);
  (_Float16)1.0;
  1.5f16;
  h ? 1 : 0;
  i ? h : d;
  ch + ch;
  h = 0.1;
}

// Constants at the limits of the formats that `long double` may have.
void long_doubles(void) {
  ld + 1;
  1.1L;
  1e-4950L;
  1.18973149535723176502e4932L;
  3.3621031431120935063e-4932L;
  ld = 1;
  d = ld;
  (float)ld;
  ld *i;
  0x1.23456789abcdef01p+0L;
  ld += d;
}
