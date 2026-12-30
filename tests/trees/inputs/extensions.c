// Extensions of GNU C that need no syntax of their own.

int c, d;
int *p;
int g(int);
struct S {
  int a;
} s;
// Arithmetic on `void *` and on functions, `sizeof` of these, `__extension__` before a declaration.
void misc(void *v) {
  v + 1;
  v - v;
  v++;
  *(char *)v;
  sizeof(void);
  g + 1;
  __extension__ struct {
    int a;
  } e;
  __extension__ int q = 1;
  __alignof__(g);
  __extension__(c + 1);
  (void)*v;
  v += c;
  &*v;
}

// Structures without a member.
struct None {};
struct None none, nones[2];
void empty(void) {
  struct None n = {};
  none = n;
  sizeof(struct None);
  nones[1];
};
