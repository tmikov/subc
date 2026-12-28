// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -DVALUES %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-dump-decls %s 2>/dev/null | sed -n '/^var atomic1/,$p' | sed 's/ external .*//'; echo END; } | %filecheck %s

// Items with elided braces that update what an expression gave a subobject (see
// init-elided-updates.check.c): the values of constant objects, of expressions that are not
// constant and of ones with an error, the diagnostics of each, the reads of the objects in
// constant expressions, and atomic and flexible array members. The diagnostics are Clang 18's but
// where a comment says so; the values are not (Clang's has zero for what an item does not
// initialize), nor are the texts of the assertions that fail for it.
// clang-format off
typedef struct S { char a, b, c, d; } S;
typedef struct Q { S s; char y; } Q;
typedef union U { S s; int i; } U;
struct X { U u; int k; };
#define IS_Q(o, A, B, C, D, Y) \
  _Static_assert(o.s.a == A && o.s.b == B && o.s.c == C && o.s.d == D && o.y == Y, "")
const S v = {1, 2, 3, 4}, w = {5, 6, 7, 8};
const Q cq = {{1, 2, 3, 4}, 5};
const Q aq[2] = {{{0}}, {{1, 2, 3, 4}, 5}};
S var, f(void), *pf(int);
U uvar, fu(void);
int i, g(void);

#ifdef VALUES
// A constant object's value is updated as that of any other expression: 0902030400. GCC keeps
// nothing of it, as Clang: 0900000000.
const Q object1 = {.s = v, .s = 9};
IS_Q(object1, 9, 2, 3, 4, 0);
const struct { char x; Q q; } object2 = {.q = cq, .q = 9};
IS_Q(object2.q, 9, 2, 3, 4, 5);
const Q object3[1] = {[0] = aq[1], [0].s.c = 7, [0] = 9};
IS_Q(object3[0], 9, 2, 7, 4, 5);
const Q object4 = {.s = cq.s, .s = 9};
IS_Q(object4, 9, 2, 3, 4, 0);
// An object updated is read through another update.
const Q object5 = {.s = object1.s, .s.b = 1, .s = 8, 7, .s = 6};
IS_Q(object5, 6, 7, 3, 4, 0);
const Q *pointer = &(const Q){.s = v, .s = 9};
_Static_assert(((const Q){.s = v, .s = 9}).s.b == 2, "");
_Static_assert(((const Q[2]){[0 ... 1] = cq, [1] = 9})[1].s.d == 4, "");

// What the item changes is read, not what was there.
_Static_assert(object1.s.a == 1, "");
_Static_assert(object1.s.b == 0, "");

// Once the braces were elided, the subobject has a list in Clang: a designator into it, or an item
// that initializes another part of it, overrides nothing; nor has it side effects any more.
const struct { Q q; } list1 = {.q = cq, .q = 9, .q.y = 6, .q.s.b = 7, .q.s.a = 8};
IS_Q(list1.q, 8, 7, 3, 4, 6);
Q list2 = {.s = f(), .s = 9, .s = {8}};
union Two { Q s, t; int i; };
struct { union Two u; } list3 = {.u.t = cq, .u.t = 5, .u = 9, .u.s = cq};
// An update of designators under the one of the elided braces is none in Clang any more, but it is
// where another element of the range has it still.
struct In { char k; U u; char q; };
const struct In in = {1, {{2}}, 3};
const struct { struct In in; } list4 = {.in = in, .in.u = (U){{4}}, .in.u.i = 5, .in = 9};
_Static_assert(list4.in.k == 9 && list4.in.u.i == 5 && list4.in.q == 3, "");
const Q list5[2] = {[0 ... 1] = {.s = v, .s.b = 7}, [1] = 9};
_Static_assert(list5[1].s.a == 9, "");
const Q list6[2] = {[0 ... 1].s = v, [0 ... 1] = 7, [1] = 9};
_Static_assert(list6[0].s.a == 7 && list6[1].s.a == 9 && list6[1].s.b == 2, "");

// The value depends on an expression that is not a constant: an error, at the place of GCC's.
// Clang has none, its value does not have the expression any more; where it has one, that one.
Q variable1 = {.s = var, .s = 9};
Q variable2 = {.s = f(), .s.b = 1, .s = 9};
Q variable3[3] = {[0 ... 2] = {f(), 2}, [1].s = 9};
Q variable4 = {.s = var, .s = 9, .y = g()};
Q variable5[2] = {[0].s = f(), [0] = 1, [1].s = var, [1] = 2};
const Q variable6 = {.s = var, .s = 9};
_Static_assert(variable6.s.a == 9, "");
// No error: nothing of the expression is left.
Q gone1 = {.s = var, .s = 9, .s = {8}};
struct X gone2 = {.u = fu(), .u.i = 1, .u = 9};
struct { struct X x; int n; } gone3 = {.x = {{.i = 1}}, .x.u = fu(), .x.u.i = 1, .x = 9};
struct { struct In in; } gone4 = {.in = in, .in.u = (g(), in.u), .in.u.i = 5, .in = 9};

// Errors: the value is not known, and nothing follows from it.
const Q error1 = {.s = (S){1, undeclared1}, .s = 9};
const Q error2 = {.s = v, .s = undeclared2};
const Q error3 = {.s = v, .s = 9, .s = &v};
const Q error4 = {.s = {1, undeclared3}, .s = 9};
const Q error5 = {.s = (S){1, _Generic(1, int: 2, default: undeclared4)}, .s = 9};
_Static_assert(error1.s.b == 7, "");
_Static_assert(error2.s.b == 7, "");
_Static_assert(error3.s.b == 7, "");
_Static_assert(error4.s.b == 7, "");
_Static_assert(error5.s.b == 2, "");

// Warnings about the expression whose value is updated: given once.
Q warnings1 = {.s = (S){300, 1.5, i = 2}, .s = 400, 2.5};
Q warnings2 = {.s = 1 ? (S){300} : (S){2147483647 + 1}, .s = 9};
int warnings3 = sizeof((Q){.s = *pf(1.5), .s = 9});
Q warnings4 = {.s = v, .s = 2147483647 + 1};

// Runs of elements that hold one value are compared at once, those the changes set and those
// they leave.
enum { N = 0x40000000 };
typedef struct Big { char t[N]; } Big;
struct H { Big b; };
const struct H big1 = {
    .b = (Big){{[5 ... N - 1] = 1}}, .b = 7, 8, .b.t[100 ... 0x100000] = 2, .b = 6};
const Big big2 = {{6, 8, [5 ... 99] = 1, [100 ... 0x100000] = 2, [0x100001 ... N - 1] = 1}};
const Big big3 = {{6, 8, [5 ... 99] = 1, [100 ... 0x100000] = 2, [0x100001 ... N - 2] = 1, 3}};
const Big big4 = {{6, 8, [5 ... 99] = 1, [100 ... 0x100001] = 2, [0x100002 ... N - 1] = 1}};
_Static_assert(__builtin_memcmp(big1.b.t, big2.t, N) == 0, "");
_Static_assert(__builtin_memcmp(big1.b.t, big3.t, N) < 0, "");
_Static_assert(__builtin_memcmp(big1.b.t, big4.t, N) < 0, "");
struct HS { struct { char t[N]; } b; };
const struct HS big5 = {.b = {"abc"}, .b.t = "abcdef", .b = 'x'};
const struct HS big6 = {.b.t = {'x', 'b', 'c', 'd', 'e', 'f'}};
_Static_assert(__builtin_memcmp(big5.b.t, big6.b.t, N) == 0, "");
// Of the runs of an updated object, its changes and all it is made of, the shortest counts.
const Big ones = {{[0 ... N - 1] = 1}}, zeros = {{0}};
#define IS_RUN(CHARS, FIRST, COUNT, SAME) \
  _Static_assert(__builtin_memcmp(&CHARS[FIRST], SAME.t, COUNT) == 0, ""); \
  _Static_assert(__builtin_memcmp(&CHARS[FIRST], SAME.t, COUNT + 1) > 0, "")
const struct H run1 = {.b = ones, .b = 7, .b.t[100] = 2};
IS_RUN(run1.b.t, 1, 99, ones);
_Static_assert(__builtin_memcmp(&run1.b.t[101], ones.t, N - 101) == 0, "");
const struct H run2 = {.b = ones, .b.t[1000] = 3, .b = 7, .b.t[100] = 2};
IS_RUN(run2.b.t, 1, 99, ones);
IS_RUN(run2.b.t, 101, 899, ones);
const struct H run3 = {.b = run1.b, .b = 8};
IS_RUN(run3.b.t, 1, 99, ones);
const struct HS run4 = {.b.t = "abc", .b = 'x', .b.t[100] = 2};
IS_RUN(run4.b.t, 3, 97, zeros);
union BU { Big s; int i; };
const struct { union BU u; } run5 = {
    .u = (union BU){.i = 1}, .u.s.t[2] = 1, .u = 7, .u.s.t[100] = 2};
IS_RUN(run5.u.s.t, 3, 97, zeros);
struct BB { Big b, c; };
const struct { union { struct BB s; int i; } u; } run6 = {
    .u.s.b.t[0] = 1, .u.i = 1, .u.s.c.t[0] = 1, .u = 7, .u.s.b.t[100] = 2};
IS_RUN(run6.u.s.b.t, 1, 99, zeros);
const union { struct BB s; int i; } known = {.i = 1};
const struct { __typeof__(known) u; } run7 = {
    .u = known, .u.s.c.t[0] = 1, .u = 7, .u.s.b.t[100] = 2};
IS_RUN(run7.u.s.b.t, 1, 99, zeros);
// (One element at a time this would take minutes.)
const struct H run8 = {.b = ones};
_Static_assert(__builtin_memcmp(run8.b.t, ones.t, N) == 0, "");
_Static_assert(run8.b.t[0] == 2, "it gets here");
#else
// Members of atomic types, which Clang does not initialize so; the bytes of GCC: 0902030405,
// 090203040600.
struct AQ { _Atomic S s; char y; };
struct AR { _Atomic Q q; char z; };
struct AQ atomic1 = {.s = (S){1, 2, 3, 4}, .y = 5, .s = 9};
struct AR atomic2 = {.q = (Q){{1, 2, 3, 4}, 5}, .q.s = v, .q = 9, .q.y = 6};
// Flexible array members: what is updated keeps its length, and a string literal is the whole of
// it: 01000000 78626300, 01000000 090203, 01000000 787900.
struct F { int n; char f[]; };
struct F flexible1 = {.f = "abc", .n = 1, 'x'};
struct F flexible2 = {.f = {1, 2, 3}, .n = 1, 9};
struct F flexible3 = {.f = "abc", .n = 1, "xy"};
// Values of expressions that select another, which are not read in constant expressions.
Q selected1 = {.s = 1 ? v : w, .s = 9};
Q selected2 = {.s = (0, v), .s = 9};
// The member a union has in an expression is not known: the first member is taken for it. Then
// one that has another member by a selected expression.
struct X unknown = {.u = uvar, .u = 9};
struct X known = {.u = (0, (U){.i = 1}), .u = 9};
#endif

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:26:33: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:26:25: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:28:56: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:28:47: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:30:39: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:30:29: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:30:55: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:30:29: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:32:36: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:32:25: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:35:38: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:35:25: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:35:51: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:35:25: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:35:62: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:35:51: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:37:44: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:37:36: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:38:40: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:38:32: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:39:52: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:39:42: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:42:16: error: static assertion failed due to requirement 'object1.s.a == 1': {{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:42:28: note: expression evaluates to ''\t' (0x09, 9) == 1'{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:43:16: error: static assertion failed due to requirement 'object1.s.b == 0': {{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:43:28: note: expression evaluates to ''<U+0002>' (0x02, 2) == 0'{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:47:46: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:47:37: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:47:80: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:47:46: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:49:27: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:49:17: note: previous initialization with side effects is here (side effects will not occur at run time){{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:49:35: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:49:27: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:51:52: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:51:41: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:51:60: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:51:52: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:51:70: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:51:52: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:56:54: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:56:47: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:56:72: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:56:47: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:56:74: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:56:59: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:56:88: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:56:47: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:58:44: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:58:39: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:58:44: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:58:39: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:58:59: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:58:39: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:59:16: error: static assertion expression is not an integral constant expression{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:59:16: note: initializer of 'list5' is not a constant expression{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:58:9: note: declared here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:60:50: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:60:35: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:60:50: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:60:35: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:60:59: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:60:50: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:65:31: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:65:21: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:65:21: error: initializer element is not a compile-time constant{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:66:28: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:66:21: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:66:41: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:66:21: note: previous initialization with side effects is here (side effects will not occur at run time){{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:66:21: error: initializer element is not a compile-time constant{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:67:49: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:67:32: note: previous initialization with side effects is here (side effects will not occur at run time){{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:67:32: error: initializer element is not a compile-time constant{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:68:31: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:68:21: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:68:39: error: initializer element is not a compile-time constant{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:69:38: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:69:27: note: previous initialization with side effects is here (side effects will not occur at run time){{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:69:60: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:69:49: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:69:27: error: initializer element is not a compile-time constant{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:70:37: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:70:27: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:70:27: error: initializer element is not a compile-time constant{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:71:16: error: static assertion expression is not an integral constant expression{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:71:16: note: initializer of 'variable6' is not a constant expression{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:70:9: note: declared here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:73:27: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:73:17: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:73:35: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:73:27: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:74:32: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:74:24: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:74:45: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:74:24: note: previous initialization with side effects is here (side effects will not occur at run time){{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:75:64: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:75:46: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:75:74: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:75:64: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:75:87: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:75:64: note: previous initialization with side effects is here (side effects will not occur at run time){{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:76:48: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:76:41: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:76:69: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:76:41: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:76:71: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:76:53: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:76:85: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:76:41: note: previous initialization with side effects is here (side effects will not occur at run time){{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:79:31: error: use of undeclared identifier 'undeclared1'{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:80:32: error: use of undeclared identifier 'undeclared2'{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:81:32: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:81:24: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:81:40: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'const S *' (aka 'const struct S *'){{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:81:40: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:81:32: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:81:40: error: initializer element is not a compile-time constant{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:82:28: error: use of undeclared identifier 'undeclared3'{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:83:60: error: use of undeclared identifier 'undeclared4'{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:84:16: error: static assertion expression is not an integral constant expression{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:84:16: note: initializer of 'error1' is unknown{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:79:9: note: declared here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:85:16: error: static assertion expression is not an integral constant expression{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:85:16: note: initializer of 'error2' is unknown{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:80:9: note: declared here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:86:16: error: static assertion expression is not an integral constant expression{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:86:16: note: initializer of 'error3' is not a constant expression{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:81:9: note: declared here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:87:16: error: static assertion expression is not an integral constant expression{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:87:16: note: initializer of 'error4' is unknown{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:82:9: note: declared here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:88:16: error: static assertion expression is not an integral constant expression{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:88:16: note: initializer of 'error5' is unknown{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:83:9: note: declared here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:91:35: error: initializer element is not a compile-time constant{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:92:62: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:92:21: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:93:48: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:93:33: note: previous initialization with side effects is here (side effects will not occur at run time){{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:93:33: error: initializer element is not a compile-time constant{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:94:29: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:94:21: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:94:40: warning: implicit conversion from 'int' to 'char' changes value from -2147483648 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:94:40: warning: overflow in expression; result is -2147483648 with type 'int'{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:102:43: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:102:10: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:102:82: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:102:43: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:110:46: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:110:31: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:110:61: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:110:46: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:118:40: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:118:29: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:121:37: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:121:29: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:121:56: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:121:29: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:124:42: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:124:29: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:126:44: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:126:32: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:130:32: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:130:10: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:130:50: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:130:10: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:134:24: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:134:9: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:134:34: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:134:29: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:138:19: warning: initializer partially overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:138:10: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:138:39: warning: initializer overrides prior initialization of this subobject{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:138:10: note: previous initialization is here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:143:16: error: static assertion failed due to requirement 'run8.b.t[0] == 2': it gets here{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:143:28: note: expression evaluates to ''<U+0001>' (0x01, 1) == 2'{{( .*)?$}}
// CHECK-NEXT: {{^}}var atomic1 'struct AQ'{{$}}
// CHECK-NEXT: {{^}}  init-list 'struct AQ'{{$}}
// CHECK-NEXT: {{^}}    .s atomic '_Atomic(S)'{{$}}
// CHECK-NEXT: {{^}}      update elided{{$}}
// CHECK-NEXT: {{^}}        init (S){1, 2, 3, 4}{{$}}
// CHECK-NEXT: {{^}}        init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}          .a init 9{{$}}
// CHECK-NEXT: {{^}}    .y init 5{{$}}
// CHECK-NEXT: {{^}}var atomic2 'struct AR'{{$}}
// CHECK-NEXT: {{^}}  init-list 'struct AR'{{$}}
// CHECK-NEXT: {{^}}    .q atomic '_Atomic(Q)'{{$}}
// CHECK-NEXT: {{^}}      update elided{{$}}
// CHECK-NEXT: {{^}}        update{{$}}
// CHECK-NEXT: {{^}}          init (Q){{[{][{]}}1, 2, 3, 4}, 5}{{$}}
// CHECK-NEXT: {{^}}          init-list 'Q' (aka 'struct Q'){{$}}
// CHECK-NEXT: {{^}}            .s init v{{$}}
// CHECK-NEXT: {{^}}        init-list 'Q' (aka 'struct Q'){{$}}
// CHECK-NEXT: {{^}}          .s init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}            .a init 9{{$}}
// CHECK-NEXT: {{^}}          .y init 6{{$}}
// CHECK-NEXT: {{^}}struct F 'struct F' none definition 153:8 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}  member n 'int' offset=0{{$}}
// CHECK-NEXT: {{^}}  member f 'char[]' offset=4{{$}}
// CHECK-NEXT: {{^}}var flexible1 'struct F'{{$}}
// CHECK-NEXT: {{^}}  init-list 'struct F'{{$}}
// CHECK-NEXT: {{^}}    .n init 1{{$}}
// CHECK-NEXT: {{^}}    .f update elided{{$}}
// CHECK-NEXT: {{^}}      string "abc" length=4{{$}}
// CHECK-NEXT: {{^}}      init-list 'char[4]'{{$}}
// CHECK-NEXT: {{^}}        [0] init 'x'{{$}}
// CHECK-NEXT: {{^}}var flexible2 'struct F'{{$}}
// CHECK-NEXT: {{^}}  init-list 'struct F'{{$}}
// CHECK-NEXT: {{^}}    .n init 1{{$}}
// CHECK-NEXT: {{^}}    .f init-list 'char[3]'{{$}}
// CHECK-NEXT: {{^}}      [0] init 9{{$}}
// CHECK-NEXT: {{^}}      [1] init 2{{$}}
// CHECK-NEXT: {{^}}      [2] init 3{{$}}
// CHECK-NEXT: {{^}}var flexible3 'struct F'{{$}}
// CHECK-NEXT: {{^}}  init-list 'struct F'{{$}}
// CHECK-NEXT: {{^}}    .n init 1{{$}}
// CHECK-NEXT: {{^}}    .f string "xy" length=3{{$}}
// CHECK-NEXT: {{^}}var selected1 'Q' (aka 'struct Q'){{$}}
// CHECK-NEXT: {{^}}  init-list 'Q' (aka 'struct Q'){{$}}
// CHECK-NEXT: {{^}}    .s update elided{{$}}
// CHECK-NEXT: {{^}}      init 1 ? v : w{{$}}
// CHECK-NEXT: {{^}}      init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}        .a init 9{{$}}
// CHECK-NEXT: {{^}}var selected2 'Q' (aka 'struct Q'){{$}}
// CHECK-NEXT: {{^}}  init-list 'Q' (aka 'struct Q'){{$}}
// CHECK-NEXT: {{^}}    .s update elided{{$}}
// CHECK-NEXT: {{^}}      init (0 , v){{$}}
// CHECK-NEXT: {{^}}      init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}        .a init 9{{$}}
// CHECK-NEXT: {{^}}var unknown 'struct X'{{$}}
// CHECK-NEXT: {{^}}  init-list 'struct X'{{$}}
// CHECK-NEXT: {{^}}    .u update elided{{$}}
// CHECK-NEXT: {{^}}      init uvar{{$}}
// CHECK-NEXT: {{^}}      init-list 'U' (aka 'union U'){{$}}
// CHECK-NEXT: {{^}}        .s init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}          .a init 9{{$}}
// CHECK-NEXT: {{^}}var known 'struct X'{{$}}
// CHECK-NEXT: {{^}}  init-list 'struct X'{{$}}
// CHECK-NEXT: {{^}}    .u init-list 'U' (aka 'union U'){{$}}
// CHECK-NEXT: {{^}}      .s init-list 'S' (aka 'struct S'){{$}}
// CHECK-NEXT: {{^}}        .a init 9{{$}}
// CHECK-NEXT: {{^}}END{{$}}
