// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; } | %filecheck %s

// A call whose return type is incomplete is an error, before its arguments are checked, whether
// its result is used or not, evaluated or not: `calling 'f' with incomplete return type` with
// the note at the function the call names (through parentheses, `&`, `_Generic` and
// `__builtin_choose_expr`), `calling function with incomplete return type` through a pointer,
// then the note of the type. The function a call names gets the notes of its arguments too.
// clang-format off
struct S;
union U;
enum E;
typedef struct S TS;
struct S f(void);
struct S (*fp)(void);
union U g(int);
enum E h(void);
struct S k(int, int);
struct S ov(int) __attribute__((overloadable));
int ov(double) __attribute__((overloadable));
TS t(void);
struct S u();
int x1 = sizeof((f(), 1));
int x2 = sizeof((fp(), 1));
int x3 = sizeof((g(1), 1));
int x4 = sizeof((h(), 1));
int x5 = sizeof(((f)(), 1));
int x6 = sizeof((k(1), 1));
int x7 = sizeof((ov(1), 1));
int x8 = sizeof((ov(1.0), 1));
int x9 = sizeof(f().a);
int x10 = sizeof((*fp)());
int x11 = sizeof(((&f)(), 1));
int x12 = sizeof((t(), 1));
int x13 = sizeof((u(1), 1));
int x14 = _Generic(1, int: 0, default: f());
__typeof__(f()) *x15;
int x16 = sizeof((__builtin_choose_expr(1, f, 0)(), 1));
int m(int, int);
int x17 = sizeof((&m)(1));
int x18 = sizeof(_Generic(1, int: m)(1));
int x19 = sizeof((&m)("a", 1));
struct S { int a; };
int x20 = sizeof((f(), 1));

// CHECK: {{.*}}.c:22:18: error: calling 'f' with incomplete return type 'struct S'
// CHECK-NEXT: int x1
// CHECK-NEXT: {{ *}}^
// CHECK-NEXT: {{.*}}.c:13:10: note: 'f' declared here
// CHECK-NEXT: struct S f(void);
// CHECK-NEXT: {{ *}}^
// CHECK-NEXT: {{.*}}.c:9:8: note: forward declaration of 'struct S'
// CHECK: {{.*}}.c:23:18: error: calling function with incomplete return type 'struct S'
// CHECK-NOT: note: {{.*}}declared here
// CHECK: {{.*}}.c:9:8: note: forward declaration of 'struct S'
// CHECK: {{.*}}.c:24:18: error: calling 'g' with incomplete return type 'union U'
// CHECK: {{.*}}.c:15:9: note: 'g' declared here
// CHECK: {{.*}}.c:10:7: note: forward declaration of 'union U'
// CHECK: {{.*}}.c:25:18: error: calling 'h' with incomplete return type 'enum E'
// CHECK: {{.*}}.c:16:8: note: 'h' declared here
// CHECK: {{.*}}.c:11:6: note: forward declaration of 'enum E'
// CHECK: {{.*}}.c:26:18: error: calling 'f' with incomplete return type 'struct S'
// CHECK: {{.*}}.c:27:18: error: calling 'k' with incomplete return type 'struct S'
// CHECK-NOT: too few
// CHECK: {{.*}}.c:28:18: error: calling 'ov' with incomplete return type 'struct S'
// CHECK: {{.*}}.c:18:10: note: 'ov' declared here
// CHECK-NOT: error
// CHECK: {{.*}}.c:30:17: error: calling 'f' with incomplete return type 'struct S'
// CHECK-NOT: incomplete definition
// CHECK: {{.*}}.c:31:18: error: calling function with incomplete return type 'struct S'
// CHECK-NOT: invalid application
// CHECK: {{.*}}.c:32:19: error: calling 'f' with incomplete return type 'struct S'
// CHECK: {{.*}}.c:33:19: error: calling 't' with incomplete return type 'TS' (aka 'struct S')
// CHECK: {{.*}}.c:20:4: note: 't' declared here
// CHECK: {{.*}}.c:34:19: error: calling 'u' with incomplete return type 'struct S'
// CHECK: {{.*}}.c:35:40: error: calling 'f' with incomplete return type 'struct S'
// CHECK: {{.*}}.c:36:12: error: calling 'f' with incomplete return type 'struct S'
// CHECK: {{.*}}.c:37:19: error: calling 'f' with incomplete return type 'struct S'
// CHECK: {{.*}}.c:39:24: error: too few arguments to function call, expected 2, have 1
// CHECK: {{.*}}.c:38:5: note: 'm' declared here
// CHECK: {{.*}}.c:40:39: error: too few arguments to function call, expected 2, have 1
// CHECK: {{.*}}.c:38:5: note: 'm' declared here
// CHECK: {{.*}}.c:41:23: error: incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int'
// CHECK: {{.*}}.c:38:10: note: passing argument to parameter here
// CHECK-NOT: error
