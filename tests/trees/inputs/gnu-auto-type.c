// `__auto_type`: an object with the type of its initializer. subc
// does not support it yet: no list has this file.

int c;
int *p;
int g(int);
struct S {
  int a;
} s;
void auto_types(void) {
  __auto_type a = 1;
  __auto_type b = &c;
  __auto_type e = s;
  const __auto_type f = 1.5;
  __auto_type h = p;
  __auto_type k = g;
  __auto_type m = (char)1;
  a;
  e.a;
  for (__auto_type i = 0; i < 3; i++)
    ;
  static __auto_type st = 1;
}
