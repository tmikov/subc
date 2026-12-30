// `const` and `pure` on what has a pointer to a function, and on what has none: Clang 18 keeps them
// on every declaration.

int (*constant)(int) __attribute__((const));
extern int (*both)(int) __attribute__((const, pure));
int (*both)(int);
struct S {
  int (*m)(int) __attribute__((const));
  int i __attribute__((pure));
};
typedef int (*Pointer)(int) __attribute__((const));
int called(struct S *s, int (*p)(int) __attribute__((pure))) {
  int (*local)(int) __attribute__((__const__)) = constant;
  int from_calls[] = (int[]){constant(1), both(2), s->m(3), p(4), local(5), (**constant)(6)};
  return from_calls[0];
}
