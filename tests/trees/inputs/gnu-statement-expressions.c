// GNU statement expressions: a compound statement as an operand, with the value of its last
// statement. subc does not support them yet: no list has this file.

int c, d;
int *p;
int g(int);
struct S {
  int a;
} s;
// The value is that of the last expression statement; none if there is none.
void values(void) {
  ({ 1; });
  ({
    int x = 1;
    x;
  });
  ({ ; });
  ({});
  ({ c; });
  ({ s; }).a;
  c = ({
    int y = c;
    y + 1;
  });
  ({
    if (c)
      g(1);
  });
  ({
    l:
      g(1);
  });
  ({ (void)0; });
  ({ p; })[0];
  ({
    int arr[2];
    arr;
  });
  ({ g; })(1);
  ({ ({ 1; }); });
  ({
    1;
    __attribute__((unused)) int z;
    2;
  });
}
// As conditions, bounds and what `switch` selects by; `return` in one.
void places(void) {
  int a[({ 3; })];
  while (({ c; }))
    break;
  if (({
        int t = c;
        t;
      }))
    ;
  switch (({
    enum { Z = 3 };
    Z;
  })) {
  case 3:;
  }
  ({
    return;
    1;
  });
}
// After `__extension__`, and in a `typeof`.
void others(void) {
  ({
    __extension__ int e = 1;
    e;
  });
  __extension__({ 1; });
  __typeof__(({
    int zz = 1;
    zz;
  })) se;
}
