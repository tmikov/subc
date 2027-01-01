// Attributes on statements, on declarations of the file scope and in blocks, on parameters.

void clean(int *);
void cleanp(void *);
int g(int);
__attribute__((noreturn)) void die(void);
__attribute__((warn_unused_result)) int wur(void);

// Statements: `fallthrough` before a label, `nomerge` before a call.
void statements(int i) {
  switch (i) {
  case 1:
    g(1);
    __attribute__((fallthrough));
  case 2:
    g(2);
    __attribute__((__fallthrough__));
  default:;
  }
  __attribute__((nomerge)) g(1);
  if (i) {
    g(1);
  } else {
    g(2);
  }
}
int tail(int i) {
  __attribute__((nomerge)) return g(1);
}
void inlined(int i) {
  __attribute__((noinline)) g(1);
  __attribute__((always_inline)) i = g(2);
}

// Objects and types in a block, before the declarator, after it and on a member.
void declarations(int n) {
  __attribute__((cleanup(clean))) int a = 1;
  int b __attribute__((unused));
  int c __attribute__((aligned(16)));
  int d __attribute__((aligned));
  _Alignas(32) int e;
  _Alignas(double) char f;
  _Alignas(8) _Alignas(16) int f2;
  static int h __attribute__((used)) = 1;
  extern int w __attribute__((weak));
  int v[n] __attribute__((cleanup(cleanp)));
  int x __attribute__((deprecated("msg"))), y;
  __attribute__((unused)) int z1, z2;
  typedef int V4 __attribute__((aligned(8)));
  typedef int TU __attribute__((unused));
  V4 z3;
  struct P {
    char a;
    int b;
  } __attribute__((packed));
  struct P p;
  struct Q {
    int a __attribute__((packed, aligned(2)));
  } q;
  enum { EA __attribute__((deprecated)) = 1 } en;
  int un __attribute__((uninitialized));
  int ma __attribute__((mode(DI)));
  int (*fp)(void) __attribute__((noreturn));
  void nr(void) __attribute__((noreturn));
  int *__attribute__((aligned(8))) pa;
lab:
  __attribute__((unused));
  goto lab;
}

// Functions, their parameters, and asm labels.
__attribute__((always_inline)) static inline int inl(int x) {
  return x;
}
__attribute__((noinline, cold, const)) int fa(
    int x __attribute__((unused)),
    const char *s __attribute__((nonnull))) {
  return x;
}
__attribute__((format(printf, 1, 2))) void pf(const char *f, ...) {}
__attribute__((constructor, visibility("hidden"))) void ctor(void) {}
__attribute__((weak, used, malloc, returns_nonnull)) void *many(void) {
  return (void *)1;
}
__attribute__((nonnull(1, 1 + 2))) void someNonNull(int *p, int n, int *q);
__attribute__((nonnull)) void allNonNull(int (*p)(int *) __attribute__((nonnull(1))));
__attribute__((sentinel(1))) void ended(int n, ...);
void (*endedPointer)(int n, ...) __attribute__((sentinel));
int asmname(void) __asm__("other_name");
int asmname(void) {
  return 1;
}
int ao __asm__("other_object");
__attribute__((noreturn)) void die(void) {
  for (;;)
    ;
}

// `noreturn` as an attribute and as a function specifier.
_Noreturn void die2(void) {
  die();
}

// Overloaded functions: which one a call and an initializer take.
__attribute__((overloadable)) int ov(int a) {
  return a;
}
__attribute__((overloadable)) int ov(double a) {
  return ov(1);
}
void callers(void) {
  ov(1);
  ov(1.0);
  int (*p)(double) = ov;
  __builtin_choose_expr(1, 1, ov);
  inl(1);
  wur();
  asmname();
  ao;
}

// Functions with `inline`, `extern` and `static`.
__attribute__((pure)) int pu(int);
void after(void) {
  pu(1);
}
inline int ext_inl(int a) {
  return a;
}
extern inline int ext_inl2(int a) {
  return a;
}
extern int ext_inl(int);
static int stat(void) {
  return 1;
}
void uses(void) {
  stat();
}
extern inline __attribute__((gnu_inline)) int gi(int a) {
  return a;
}

// On labels, on what follows a hint for loops, in a list of several.
void more_statements(int n) {
none:
marked:
  __attribute__((unused));
  if (n)
    goto none;
  goto marked;
#pragma clang loop unroll_count(4)
  while (n--)
    ;
  __attribute__((nomerge, noinline)) g(n);
}

// On a structure, a union and an enumeration, and on their members.
struct __attribute__((packed)) Packed {
  char c;
  int i;
} packed_object;
struct Late {
  char c;
  int i __attribute__((packed));
  int j __attribute__((aligned(16)));
} __attribute__((aligned(32)));
enum __attribute__((packed)) Small { SMALL_ONE, SMALL_TWO __attribute__((deprecated("no"))) } small;
typedef union {
  int *ip;
  const char *cp;
} Argument __attribute__((transparent_union));
typedef int Aligned8 __attribute__((aligned(8)));
typedef int NotKept __attribute__((may_alias, unused));

// Those that subc does not keep on a member and on a parameter, and keeps on an object.
struct Annotated {
  int m __attribute__((annotate("text")));
};
int annotated_object __attribute__((annotate("text")));
void annotated(int p __attribute__((annotate("text")))) {
  p;
}

// What only a later declaration has, the earlier ones do not have.
int twice(void) __attribute__((cold));
int twice(void) __attribute__((unused));
int twice(void);

// `noreturn` in the types: where it is written, and what is made of two types.
typedef void Plain(void);
typedef void (*Returns)(void);
typedef void (*Never)(void) __attribute__((noreturn));
void ordinary(void);
void takes(Never f, Returns g, void (*h)(int) __attribute__((noreturn)));
void (*result(int))(void) __attribute__((noreturn));
void (*__attribute__((noreturn)) of_result(int))(void);
__attribute__((noreturn)) Returns specifiers_first, *second;
Plain by_name __attribute__((noreturn));
struct Handlers {
  void (*stop)(int) __attribute__((noreturn));
  Never stops[2];
} handlers = {0, {die, 0}};
void exit(int);
void merged(void) __attribute__((noreturn));
void merged(void);
void merged_later(void);
void merged_later(void) __attribute__((noreturn));
__attribute__((overloadable, noreturn)) void never_set(int);
__attribute__((overloadable)) void never_set(char *);
void noreturn_types(Never f, Returns g, int c) {
  g = die;
  g = f;
  f = &die;
  takes(f, f, handlers.stop);
  (Returns) die;
  (Never) g;
  (void (*__attribute__((noreturn)))(int))(&die);
  c ? die : ordinary;
  c ? f : g;
  c ? f : die;
  c ? die2 : die;
  c ? &f : &g;
  f == g;
  _Generic(f, Returns: 1, default: 2);
  exit(1);
  result(1);
  of_result(1);
  merged(), merged_later();
  __typeof__(die2) *not_in_type = die2;
  void (*from_set)(int) = never_set;
}
