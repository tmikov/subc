// The implicit conversions of real types, in every place that converts.

_Bool b;
char c;
int i;
long l;
unsigned u;
float f;
double d;
long double ld;
int *p;
const int *cp;
void *v;
char arr[3];
int fn(int);
int (*fp)(int);
struct S {
  int a;
} s, *sp;
enum E { E1 } e;
volatile int vi;
const int ci = 1;
void take_int(int);
void take_char(char);
void take_bool(_Bool);
void take_float(float);
void take_ptr(const void *);
void take_fn(int (*)(int));
void take_struct(struct S);
void take_arr(int a[static 2]);
void take_enum(enum E);
void variadic(int, ...);
void old();

// Arguments: converted to the type of the parameter, promoted for `...` and without a prototype.
void arguments(void) {
  take_int(c);
  take_int(l);
  take_int(d);
  take_int(b);
  take_int(e);
  take_int(E1);
  take_char(i);
  take_char('a');
  take_bool(i);
  take_bool(d);
  take_bool(p);
  take_bool(fn);
  take_bool(arr);
  take_float(d);
  take_float(i);
  take_float(1.0);
  take_ptr(p);
  take_ptr(arr);
  take_ptr(0);
  take_ptr(cp);
  take_ptr("s");
  take_fn(fn);
  take_fn(&fn);
  take_fn(*fn);
  take_fn(fp);
  take_fn(0);
  take_struct(s);
  take_struct(*sp);
  take_arr(p);
  take_enum(i);
  take_enum(E1);
  take_enum(e);
  variadic(1, c, b, f, d, ld, i, l, p, arr, fn, s, e, 0, (short)1, "s", (void *)0, u);
  old(c, f, s, arr, fn, l);
}

// Initializers of scalars.
void initializers(void) {
  int a = c, a2 = d, a3 = E1;
  char x = i, x2 = 300;
  _Bool y = d, y2 = p, y3 = 2;
  float g = d, g2 = 1, g3 = 1.0;
  double h = f, h2 = l;
  const int *q = p;
  int *z = 0, *z2 = v, *z3 = (void *)0;
  void *w = p;
  int (*r)(int) = fn;
  struct S t = s;
  enum E n = i, n2 = 0;
  unsigned m = -1;
  const int k = c;
  volatile int vk = c;
  int *const qk = p;
  long sum = i + u;
  int rd = vi + ci;
}

// Results of functions.
_Bool returned_bool(void) {
  return d;
}
double returned_double(void) {
  return i;
}
void *returned_pointer(void) {
  return p;
}

// Values that nobody uses, and those cast to `void`.
void discarded(void) {
  i;
  vi;
  s;
  *sp;
  arr;
  fn;
  ci;
  *p;
  (void)i;
  (void)vi;
  (void)s;
  (void)fn(1);
  (void)arr;
  (void)fn;
  (void)0;
  *v;
  (void)*v;
}

// Conditions, which nothing converts to `_Bool`.
void conditions(void) {
  if (d)
    ;
  if (b)
    ;
  if (arr)
    ;
  if (fn)
    ;
  if (e)
    ;
  while (f)
    break;
  do
    ;
  while (ld != 0);
  for (; cp;)
    break;
  !e;
  e &&f;
  e ? 1 : 0;
  switch (c) { default:; }
  switch (e) { case E1:; }
}

// Conversions that only add qualifiers, and what is read from a qualified object.
void qualifiers(void) {
  const int *a = p;
  const volatile int *b1 = p;
  int *const *x = &p;
  const char *s1 = arr;
  const char *s2 = "a";
  a = i ? p : cp;
  int *restrict rp = p;
  rp = p;
  p = rp;
  void *const vc = p;
  const void *cv = cp;
  cv = vc;
}

// Enumerations and integers.
void enums(void) {
  e = 1;
  e = E1;
  i = e;
  e = e;
  e += 1;
  e++;
  e + 1;
  e == E1;
  -e;
  e = c;
  e | e;
}
