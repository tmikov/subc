// Initializers of automatic and static objects.

struct P {
  int x, y;
};
struct N {
  int a;
  struct P p;
  int b[3];
  struct P q[2];
};
union U {
  int i;
  double d;
  struct P p;
};
struct B {
  int a : 3;
  int : 2;
  unsigned b : 4;
  int c;
};
struct F {
  int n;
  int data[];
};
struct A {
  struct {
    int a;
    union {
      int b;
      float c;
    };
  };
  int d;
};
struct EMPTY {};
int i;
double d;
struct P gp;
int *p;
int fn(void);
char carr[4];
struct P mk(void);

// Scalars, in braces too.
void scalars(void) {
  int a = 1;
  int b = {2};
  int c = {i};
  int e = {{3}};
  double f = {1};
  int *q = {0};
  int g = (1, 2);
}

// Arrays: elided braces, designators, elements that nothing is written for.
void arrays(void) {
  int a[3] = {1, 2, 3};
  int b[3] = {1};
  int c[] = {1, 2};
  int e[3] = {0};
  int f[5] = {[2] = 1, 2};
  int g[] = {[4] = 1};
  int h[4] = {1, [0] = 2, [3] = 3};
  int j[2][2] = {{1, 2}, {3, 4}};
  int k[2][2] = {1, 2, 3};
  int l[2][2] = {[1][0] = 5, 6};
  int m[2][3] = {{1}, 2};
  int n[100] = {1, 2};
  int o[2] = {i, d};
  int r[3] = {
      1,
      2,
      3,
  };
  int s[200] = {[199] = 1};
  int t[2][2] = {[0] = {1}, [1][1] = 2};
}

// GNU ranges of elements, and lists without an item.
void ranges(void) {
  int z[] = {[1 ... 3] = 7};
  int z2[6] = {[1 ... 3] = 7, 8, [2] = 9};
  int e0[3] = {};
  double y[2] = {1, 2.5f};
}

// Structures, from a list, from another one, from a call.
void structures(void) {
  struct P a = {1, 2};
  struct P b = {1};
  struct P c = {.y = 1};
  struct P e = {.y = 1, .x = 2};
  struct P f = gp;
  struct P g = {i, d};
  struct P h = mk();
  struct P e0 = {};
  struct EMPTY e1 = {};
}

// Structures in each other: elided braces, designators into them, a member that is initialized
// whole and then changed in part.
void nested(void) {
  struct N j = {1, 2, 3, 4, 5, 6, 7, 8};
  struct N k = {1, {2, 3}, {4, 5, 6}, {{7, 8}, {9}}};
  struct N l = {.p.y = 1, .b[1] = 2, 3, .q[0].x = 4};
  struct N m = {1, gp, {1}, gp, gp};
  struct N n = {.p = gp, .p.x = 1};
  struct N o = {.b = {[1] = 2}, .a = 1};
  struct N r = {.p = {1, 2}, .p.y = 3};
  struct N s = {.p = {1, 2}, .p = {3}};
  struct N t = {1, mk()};
}

// Anonymous members and bit-fields without a name.
void anonymous(void) {
  struct A u = {1, 2, 3};
  struct A v = {.a = 1, .c = 2, .d = 3};
  struct A w = {{1, {2}}, 3};
  struct B x = {1, 2, 3};
  struct B y = {.b = 1};
  struct B z = {.a = 1, 2, 3};
}

// Arrays of structures, with designators out of order.
void arrays_of_structures(void) {
  struct P z[2] = {1, 2, 3};
  struct P z1[] = {{1}, {.y = 2}, gp};
  struct P z2[2] = {[1].x = 1, [0].y = 2};
  struct P z3[3] = {[0 ... 1] = {1, 2}, {3}};
  struct P z4 = {x : 1, y : 2};
}

// Unions: the first member, the one a designator names, the last of several.
void unions(void) {
  union U a = {1};
  union U b = {.d = 1};
  union U c = {.p = {1, 2}};
  union U e = {.p.y = 1};
  union U f = {};
  union U g = {.i = 1, .d = 2};
  union U h = b;
  union U j[2] = {1, {.d = 2}};
  union {
    struct {
      int a, b;
    };
    long l;
  } k = {.b = 1}, k1 = {{1, 2}};
}

// Arrays of each type of character initialized by strings, longer and shorter than the array.
void strings(void) {
  char a[] = "abc";
  char b[3] = "abc";
  char c[10] = "abc";
  char e[] = {"abc"};
  char f[2][4] = {"a", "bc"};
  char *g = "abc";
  char h[] = ("abc");
  unsigned char j[] = "abc";
  __WCHAR_TYPE__ k[] = L"ab";
  __CHAR16_TYPE__ l[] = u"ab";
  __CHAR32_TYPE__ m[4] = U"ab";
  char n[] = u8"é";
  struct {
    char a[4];
    char *p;
  } s = {"ab", "cd"}, t = {{'a', 'b'}, 0};
  char o[] = {'a', 'b', 0};
  const char *q[] = {"a", "b", [3] = "d"};
  char r[2][2] = {{'a'}, "b"};
  char u[2] = "a\0";
  char v[] = "a\0b";
  signed char w[5] = {"x"};
  const char x[] = "c";
}

// The same with a name for the type of the characters, and strings that a selection gives.
typedef const char Letter;
void more_strings(void) {
  Letter a[] = "ab";
  char b[] = __extension__ "ab";
  char c[] = _Generic(1, int: "abc", default: 0);
  char d[4] = __builtin_choose_expr(1, "ab", 0);
}

// Objects with static storage duration.
void statics(void) {
  static int a;
  static int b = 1;
  static int *q = &i;
  static int c[3] = {1, [2] = 2};
  static struct N n = {.p = {1}, .q[1] = {2}};
  static union U u = {.d = 1};
  static char s[] = "abc";
  static const char *t = "abc" + 1;
  static int (*f)(void) = fn;
  static int *r = &((struct N *)0)->b[1];
  static struct P z[] = {{1, 2}, {3}};
  static double e = 1;
  static char ch = 300 - 299;
  static struct F fam = {1, {1, 2, 3}};
  static struct F fam2 = {1};
  static _Bool bb = 2;
  static long ad = (long)&i;
}

// Objects whose initializer uses them, or the ones before them.
void selves(void) {
  int a = sizeof a;
  int *q = (int *)&q;
  void *v = &v;
  int x = 1, y = x, z = x + y;
  int f[sizeof x], g = f[0];
}

// Objects of the file scope.
struct N global = {.p.y = 1, .b[1] = 2, 3, .q[0].x = 4};
int global_array[3] = {1};
char global_string[] = "abc";
struct P global_copy = (struct P){1, 2};

// A whole that later items change: with a designator, with elided braces, a member of a union that
// another one takes the place of, a list for several elements.
struct Q {
  struct P p, q;
} one_q;
struct UP {
  union {
    struct P p;
    int i;
  } u;
  int z;
};
void updates(void) {
  struct Q a = {.p = gp, .p.x = 1, .q = gp, .q.y = 2};
  struct Q b = {.p = gp, .p.y = i, 3};
  struct Q c[2] = {[0] = one_q, [0].q.x = 5};
  struct Q e = {.p = gp, 1, 2, .p = {7}};
  struct {
    struct P p[2];
  } g = {.p = {gp, gp}, .p[1].y = 4};
  struct {
    char s[4];
  } h = {.s = "abc", .s[1] = 'x'};
  struct Q f = {.p = (struct P){1, 2}, .p.x = 3};
  struct Q k = {gp, .p.x = 1, 2};
  struct UP m = {.u.p = gp, .u.p.x = 1, .z = 2};
  struct UP n = {.u.p = gp, .u.i = 1};
  struct UP o = {.u.p.x = 1, .u.p.y = 2, .u.i = 3};
  union U whole = {.p = gp, .i = 1};
  union U part = {.p = {1, 2}, .p.x = 3};
  int r[3][2] = {[0 ... 2] = {1, 2}, [1][0] = 5};
  struct P s[4] = {[0 ... 1] = {1}, [2 ... 3] = {.y = 2}};
}
// A whole for the elements of a range, alone, in a list, and changed by another range; a designator
// and a range in the one of a range.
struct P range_of_literals[3] = {[0 ... 2] = (struct P){1, 2}};
struct Q range_of_lists[3] = {[0 ... 2] = {(struct P){1, 2}, {4}}};
struct P empty_lists[4] = {[0 ... 1] = {}, {}, {}};
void ranges_of_wholes(struct P x, const struct P y, struct P *z) {
  struct P a[3] = {[0 ... 2] = (struct P){1, 2}}, b[3] = {[0 ... 1] = y, *z};
  struct Q c[4] = {[0 ... 3] = {x, y}, [1].q.x = 4}, d[3] = {[0 ... 2] = {{i}, *z}};
  struct P e[3] = {[0 ... 2] = x, [0 ... 2].x = 1}, f[3] = {[0 ... 2] = ((struct P){1, 2})};
  struct Q g[4] = {[0 ... 2].p.x = i}, h[2][3] = {[0 ... 1] = {[0 ... 2] = {x, {i}}}};
}
// A list without braces that starts over a member that has a value.
struct Outer {
  struct Q q;
  int z;
} outer_object;
void starts_over(void) {
  struct Outer a = {.q = one_q, .q.p.x = 1};
  struct Outer b = {.q.p = gp, .q.p = 3, 4};
  struct {
    struct P p;
    int z;
  } c = {.p = gp, .p = 1, 2, 3};
}
