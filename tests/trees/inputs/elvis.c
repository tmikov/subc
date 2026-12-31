// GNU `a ?: b`: `a` is computed once.

int c, d;
int *p;
const char *text;
double x;
int g(int);
struct S {
  int a;
} s;

// The condition is `a` itself, the second operand its value, converted to the common type.
void elvis(void) {
  c ?: d;
  p ?: 0;
  c ?: 1.5;
  g(1) ?: 2;
  x ?: c;
  (c = 1) ?: d;
  c ?: d ?: 3;
  (c ?: d) ?: 1;
  text ?: "none";
  p ?: (void *)0;
  c++ ?: s.a;
  d = c ?: 'a';
}
