// Pragmas that leave something in the tree, and those that do not.

double a, b, c;
float f;
int i;

// `#pragma STDC FP_CONTRACT`, from where it is to the end of its block, or of the file.
void contract_off(void) {
#pragma STDC FP_CONTRACT OFF
  a *b + c;
  a += b * c;
  -a;
  f = a;
  a < b;
}
void contract_on(void) {
#pragma STDC FP_CONTRACT ON
  a *b + c;
  {
#pragma STDC FP_CONTRACT OFF
    a *b + c;
  }
}
void inner(void) {
  { a *b; }
  a + b;
}
#pragma STDC FP_CONTRACT OFF
void file_off(void) {
  a *b + c;
}
#pragma STDC FP_CONTRACT DEFAULT

// `#pragma STDC FENV_ACCESS`.
void access_on(void) {
#pragma STDC FENV_ACCESS ON
  a *b;
  (float)a;
  a = i;
  a == b;
  a++;
  i ? a : f;
  if (a)
    ;
  a *= 2;
  __builtin_isnan(a);
}

// Hints for loops.
void loops(void) {
#pragma unroll 4
  for (int k = 0; k < 4; k++)
    ;
#pragma clang loop vectorize(enable)
  while (i--)
    ;
}

// `#pragma pack`, in a block.
void packs(void) {
#pragma pack(push, 1)
  struct P {
    char c;
    int i;
  } p;
  p.i;
#pragma pack(pop)
  struct Q {
    char c;
    int i;
  } q;
  q.i;
}

// Pragmas of Clang's.
void reassociate(void) {
#pragma clang fp contract(fast)
  a *b + c;
}
#pragma weak weak_later
void weak_later(void) {}
