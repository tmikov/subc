// RUN: { ! %subc -fsyntax-only -Xsubc-dump-decls --target=x86_64-linux-gnu %s 2>&1; } | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(var|function) |^ +(.* )?init ' | %filecheck %s

// What is read after the external declaration it was written in, the memory of whose expressions
// has been given back and used again by then: the bounds of arrays with the conversions made of
// them, as later messages and the dump after the parse print the types; the values of constant
// objects, through copies of structures, addresses and strings; the initializers in the dump; a
// structure defined in the operand of a `sizeof` in a bound. The diagnostics are Clang's.
// clang-format off

// Expressions of a declaration of their own.
#define FILL(N) \
  enum { F##N = (((1 + 2) * 3 - (int)sizeof(int[4])) ^ (N << 2)) + 'a', G##N = F##N ? -F##N : 1, \
    H##N = sizeof((const struct { int a, b[2]; }){.b[1] = N, .a = 2}) + sizeof("a string") };

FILL(1)
_Atomic int n;
extern int (*q)[n];
void f(int (*p)[n]);
void g(int m, int (*p)[m * (2 + 1) - sizeof(m)], int a[n + 1]);
extern int (*fp)(int (*)[n], int m, int (*)[m]);
FILL(2)
int fromF = f;
FILL(3)
int fromG = g;
int fromFp = fp;
void f(int);
FILL(4)

struct S { int a[sizeof(struct T { int x; })]; enum E { E1 = sizeof(struct U { int a, b; }) } e; };
FILL(5)
struct T t = {5};
struct U u[E1] = {{1, 2}};
_Static_assert(sizeof(struct S) == 20 && sizeof(struct T) == 4 && sizeof(u) == 64, "");

struct V { int a[3]; const char *s; const int *p; struct { int x, y; } in; };
const int table[4] = {10, 20, 10 * 3, 40};
FILL(6)
const struct V v = {{1, 2, 3}, "abc", &table[2], {.y = 7}};
FILL(7)
const struct V copy = v;
FILL(8)
_Static_assert(v.a[1] == 2 && v.in.x == 0 && v.in.y == 7, "");
_Static_assert(copy.a[2] == 3 && copy.in.y == 7 && copy.s[1] == 'b' && *copy.p == 30, "");
_Static_assert(copy.a[2] == 4, "");
_Static_assert(__builtin_strcmp(copy.s, "abc") == 0, "");

const char *const text = &"text"[1];
FILL(9)
const char *const same = text + 1;
const int *const lit = (const int[]){1, 2, 3};
FILL(10)
const int *const lit1 = lit + 1;
FILL(11)
_Static_assert(same[0] == 'x' && lit1[1] == 3, "");
int sized[same[0] == 'x' ? 2 : -1] = {lit1 == &lit[1]};

const int runs[100000] = {[10 ... 90000] = 5, [90002 ... 90007] = 2 + 5};
FILL(12)
_Static_assert(runs[9] == 0 && runs[80000] == 5 && runs[90001] == 0 && runs[90005] == 7, "");
const double half = 0.5;
const int braced = {3};
FILL(13)
_Static_assert(half + half == 1 && braced == 3, "");

// What an enumerator, whose expression nothing reads later, reports for each element of a range.
enum { R = sizeof((short[4]){[0 ... 3] = 70000}) };
short ranges[2] = {[0 ... 1] = 70000};

_Alignas(16 * 2) int aligned __attribute__((aligned(4 + 4)));
extern __typeof__(aligned + 1) sum, sum;
extern __typeof__((struct T){1}) st;
struct W { _Static_assert(sizeof(int) == 4, ""); int b : 1 + 2; } __attribute__((aligned(8 * 2)));
FILL(14)
extern _Alignas(32) int aligned;
extern int sum;
extern float st;
_Static_assert(_Alignof(struct W) == 16, "");

// A function an expression declares.
enum { I = sizeof(undeclared(1)) };
FILL(15)
int fromI = undeclared;
void undeclared(int);

// An error of an expression that is reported at the end of the file.
enum { L = __builtin_offsetof(struct T, none[lateName]) };
FILL(16)

// What a declaration takes from an attribute of the one before: here the message of the warning.
extern int old __attribute__((deprecated("use " "new")));
FILL(17)
extern int old;
FILL(18)
int *useOld = &old;

// CHECK: {{.*}}.c:17:14: error: variably modified type declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:22:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int (*)[n])'
// CHECK-NEXT: {{.*}}.c:22:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:24:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'void (int, int (*)[m * (2 + 1) - sizeof (m)], int *)'
// CHECK-NEXT: {{.*}}.c:24:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:25:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int (*)(int (*)[n], int, int (*)[m])'
// CHECK-NEXT: {{.*}}.c:25:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:26:6: error: conflicting types for 'f'
// CHECK-NEXT: {{.*}}.c:18:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:44:16: error: static assertion failed due to requirement 'copy.a[2] == 4':
// CHECK-NEXT: {{.*}}.c:44:26: note: expression evaluates to '3 == 4'
// CHECK-NEXT: {{.*}}.c:55:5: warning: variable length array folded to constant array as an extension
// CHECK-NEXT: {{.*}}.c:67:32: warning: implicit conversion from 'int' to 'short' changes value from 70000 to 4464
// CHECK-NEXT: {{.*}}.c:67:32: warning: implicit conversion from 'int' to 'short' changes value from 70000 to 4464
// CHECK-NEXT: {{.*}}.c:76:14: error: redeclaration of 'st' with a different type: 'float' vs 'typeof ((struct T){1})' (aka 'struct T')
// CHECK-NEXT: {{.*}}.c:71:34: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:80:19: error: call to undeclared function 'undeclared'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:82:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int ()'
// CHECK-NEXT: {{.*}}.c:82:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:83:6: error: conflicting types for 'undeclared'
// CHECK-NEXT: {{.*}}.c:80:19: note: previous implicit declaration is here
// CHECK-NEXT: {{.*}}.c:86:12: error: no member named 'none' in 'T'
// CHECK-NEXT: {{.*}}.c:94:16: warning: 'old' is deprecated: use new
// CHECK-NEXT: {{.*}}.c:90:31: note: 'old' has been explicitly marked deprecated here
// CHECK-NEXT: {{.*}}.c:86:46: error: use of undeclared identifier 'lateName'
// CHECK-NEXT: var n '_Atomic(int)' external tentative 16:13 size=4 align=4
// CHECK-NEXT: var q 'int (*)[n]' extern external invalid 17:14 size=8 align=8
// CHECK-NEXT: function f 'void (int (*)[n])' external 18:6
// CHECK-NEXT: function g 'void (int, int (*)[m * (2 + 1) - sizeof (m)], int *)' external 19:6
// CHECK-NEXT: var fp 'int (*)(int (*)[n], int, int (*)[m])' extern external 20:14 size=8 align=8
// CHECK-NEXT: var fromF 'int' external definition 22:5 size=4 align=4
// CHECK-NEXT:   init f
// CHECK-NEXT: var fromG 'int' external definition 24:5 size=4 align=4
// CHECK-NEXT:   init g
// CHECK-NEXT: var fromFp 'int' external definition 25:5 size=4 align=4
// CHECK-NEXT:   init fp
// CHECK-NEXT: function f 'void (int)' external invalid 26:6
// CHECK-NEXT: var t 'struct T' external definition 31:10 size=4 align=4
// CHECK-NEXT:     .x init 5
// CHECK-NEXT: var u 'struct U[8]' external definition 32:10 size=64 align=4
// CHECK-NEXT:       .a init 1
// CHECK-NEXT:       .b init 2
// CHECK-NEXT: var table 'const int[4]' external definition 36:11 size=16 align=4
// CHECK-NEXT:     [0] init 10
// CHECK-NEXT:     [1] init 20
// CHECK-NEXT:     [2] init 10 * 3
// CHECK-NEXT:     [3] init 40
// CHECK-NEXT: var v 'const struct V' external definition 38:16 size=40 align=8
// CHECK-NEXT:       [0] init 1
// CHECK-NEXT:       [1] init 2
// CHECK-NEXT:       [2] init 3
// CHECK-NEXT:     .s init "abc"
// CHECK-NEXT:     .p init &table[2]
// CHECK-NEXT:       .y init 7
// CHECK-NEXT: var copy 'const struct V' external definition 40:16 size=40 align=8
// CHECK-NEXT:   init v
// CHECK-NEXT: var text 'const char *const' external definition 47:19 size=8 align=8
// CHECK-NEXT:   init &"text"[1]
// CHECK-NEXT: var same 'const char *const' external definition 49:19 size=8 align=8
// CHECK-NEXT:   init text + 1
// CHECK-NEXT: var lit 'const int *const' external definition 50:18 size=8 align=8
// CHECK-NEXT:   init (const int[3]){1, 2, 3}
// CHECK-NEXT: var lit1 'const int *const' external definition 52:18 size=8 align=8
// CHECK-NEXT:   init lit + 1
// CHECK-NEXT: var sized 'int[2]' external definition 55:5 size=8 align=4
// CHECK-NEXT:     [0] init lit1 == &lit[1]
// CHECK-NEXT: var runs 'const int[100000]' external definition 57:11 size=400000 align=4
// CHECK-NEXT:     [10...90000] init 5 #1
// CHECK-NEXT:     [90002...90007] init 2 + 5 #2
// CHECK-NEXT: var half 'const double' external definition 60:14 size=8 align=8
// CHECK-NEXT:   init 0.5
// CHECK-NEXT: var braced 'const int' external definition 61:11 size=4 align=4
// CHECK-NEXT:     init 3
// CHECK-NEXT: var ranges 'short[2]' external definition 67:7 size=4 align=2
// CHECK-NEXT:     [0...1] init 70000 #3
// CHECK-NEXT: var aligned 'int' external tentative aligned=32 69:22 size=4 align=32
// CHECK-NEXT: var sum 'typeof (aligned + 1)' (aka 'int') extern external 70:32 size=4 align=4
// CHECK-NEXT: var sum 'typeof (aligned + 1)' (aka 'int') extern external 70:37 size=4 align=4
// CHECK-NEXT: var st 'typeof ((struct T){1})' (aka 'struct T') extern external 71:34 size=4 align=4
// CHECK-NEXT: var aligned 'int' extern external aligned=32 74:25 size=4 align=32
// CHECK-NEXT: var sum 'int' extern external 75:12 size=4 align=4
// CHECK-NEXT: var st 'float' extern external invalid 76:14 size=4 align=4
// CHECK-NEXT: var fromI 'int' external definition 82:5 size=4 align=4
// CHECK-NEXT:   init undeclared
// CHECK-NEXT: function undeclared 'void (int)' external invalid 83:6
// CHECK-NEXT: var old 'int' extern external 90:12 size=4 align=4
// CHECK-NEXT: var old 'int' extern external 92:12 size=4 align=4
// CHECK-NEXT: var useOld 'int *' external definition 94:6 size=8 align=8
// CHECK-NEXT:   init &old
