// `sizeof`, `_Alignof`, `_Generic`, `offsetof`, and the builtins that ask about types.

struct S {
  int a;
  struct {
    int b;
    union {
      char c;
      long d;
    };
  };
  int e[4];
  struct {
    int f[3];
  } g[2];
  int bf : 3;
} s, *sp;
int i;
char c;
long l;
int *p;
int arr[3];
int fn(void);
double d;
typedef int T;
const int ci = 1;
int st_array[2];
enum E { E1 } e;

// `sizeof` of types and of expressions, in parentheses or not.
void sizes(void) {
  sizeof(int);
  sizeof i;
  sizeof(i);
  sizeof(T);
  sizeof(struct S);
  sizeof arr;
  sizeof *p;
  sizeof s.e;
  sizeof sp->g[0].f;
  sizeof(int[3]);
  sizeof(int *);
  sizeof(void *);
  sizeof(i++);
  sizeof fn();
  sizeof(char) * 2;
  sizeof c + 1;
  sizeof 'a';
  sizeof "abc";
  sizeof(struct { int x; });
  sizeof(struct L { int x; });
  sizeof(enum {Q, R});
  sizeof(int (*)(int));
  sizeof(const int);
  sizeof(_Bool);
  sizeof -c;
  sizeof(void);
  sizeof(fn);
  sizeof(c + c);
  sizeof((c));
  sizeof(int){1};
  sizeof sizeof i;
}

// `_Alignof` and GNU's `__alignof__`, which takes an expression as well.
void aligns(void) {
  _Alignof(int);
  _Alignof(struct S);
  _Alignof(double[3]);
  __alignof__(int);
  __alignof(i);
  __alignof__ i;
  _Alignof(T);
  __alignof__(s.e);
  _Alignof(i);
}

// `_Generic`: the control is converted as a value is, the association chosen may be an lvalue.
void generics(const int q, volatile int v) {
  _Generic(i, int: 1, default: 2);
  _Generic(c, int: 1, char: 2.0, long: "s");
  _Generic(d, int: 1, default: i);
  _Generic(arr, int *: 1, default: 2);
  _Generic(fn, int (*)(void): 1);
  _Generic("s", char *: 1, const char *: 2);
  _Generic(q, int: 1, const int: 2);
  _Generic(&q, const int *: 1, default: 2);
  _Generic(1, default: 1, int: 2);
  _Generic((i), int: i) = 3;
  _Generic(i++, int: 1);
  _Generic(s, struct S: s).a;
  _Generic(i, int: fn)();
  _Generic(i, T: 1, default: 2);
  _Generic(i, int: _Generic(c, char: 1, default: 2), default: 3);
  _Generic(e, enum E: 1, default: 2);
  _Generic(E1, int: 1, default: 2);
  _Generic(i, int: arr);
  &_Generic(i, int: i);
  _Generic(i, struct { int x; }: 1, int: 2);
  _Generic(i, int: (i = 1, c), default: (d = 2));
}

// `offsetof` with members of members and with indexes that are no constants.
void offsets(int n) {
  __builtin_offsetof(struct S, a);
  __builtin_offsetof(struct S, b);
  __builtin_offsetof(struct S, d);
  __builtin_offsetof(struct S, e[2]);
  __builtin_offsetof(struct S, g[1].f[2]);
  __builtin_offsetof(struct S, e[n]);
  __builtin_offsetof(struct S, g[n + 1].f[c]);
  __builtin_offsetof(struct { int x, y; }, y);
}

// `__builtin_types_compatible_p` and `__builtin_choose_expr`.
void gnu_types(void) {
  __builtin_types_compatible_p(int, T);
  __builtin_types_compatible_p(int, long);
  __builtin_types_compatible_p(struct S, int *);
  __builtin_choose_expr(1, i, d);
  __builtin_choose_expr(0, i, d);
  __builtin_choose_expr(sizeof(int) == 4, arr, 1);
  __builtin_choose_expr(1, i, d) = 1;
  __builtin_choose_expr(1, fn, 0)();
}

// A generic selection and a choice as other operands: of a type name, of a string, in each other.
void selections(void) {
  sizeof(_Generic(i, int: arr, default: i));
  __builtin_choose_expr(0, i, _Generic(c, char: st_array, default: 0))[1];
  char text[] = _Generic(i, int: "abc", default: "d");
  char other[] = __builtin_choose_expr(1, "abc", "d");
}
