// Functions without a prototype, and definitions with an identifier list.

// No parameter, or nothing said about them.
int none();
int none() {
  return 1;
}

// Parameters of types that the caller promotes; the function converts them back.
int k(a)
int a;
{ return a; }
int k2(a, b, c, d)
char a;
float b;
short c;
double d;
{
  a = 1;
  b = 2;
  return a + b + c + d;
}
int k3(a, b)
int *a, b[3];
{ return a[0] + b[1]; }

// Tags, functions and other declarations in the declaration list.
int k4(f, s)
int f();
struct S {
  int x;
} s;
{ return f(1, 2.0f) + s.x; }
int k5(a, b)
register int a;
int b;
{ return a + b; }
void k6(p) const char *p;
{ p; }
float k7(f)
float f;
{ return f; }
int k8(x, y)
int y, x;
{ return x - y; }
_Bool k9(b, e)
_Bool b;
enum E { E1 } e;
{ return b + e; }
int k10(a)
unsigned char a;
{
  a++;
  return -a;
}

// Calls: arguments are promoted, not converted.
void calls(char c, float f) {
  none();
  none(1, c, f);
  k(1);
  k(c);
  k2(c, f, 1, 2);
  k2(1, 1, 1, 1);
  k7(1);
  k7(f);
  int (*fp)() = k;
  fp(c, f);
  (*fp)(1);
  none;
  &k7;
  sizeof(k7(1));
  extern int later();
  later(f);
  int block();
  block(1);
  k10(300);
  int (*pp)(int) = k;
}

// A prototype after calls, and one before a definition with a list.
int later(double d) {
  return d;
}
int proto(int, char);
int proto(a, b)
int a;
char b;
{ return a + b; }
int calls_proto(char c) {
  proto;
  return proto(c, 1) + (proto)(1, c);
}

// The tags of the declaration list are declared before the function.
int tags(a, b, c)
struct InList {
  int m;
  struct Within {
    int n;
  } w;
} a;
union {
  int u;
} b;
struct Later *c;
{
  return a.w.n + b.u + (c != 0);
}

// The result is a typedef of a function type.
typedef int Function(int);
Function *finder(a)
int a;
{ return 0; }
void finds(void) {
  finder(1)(2);
  finder;
}
