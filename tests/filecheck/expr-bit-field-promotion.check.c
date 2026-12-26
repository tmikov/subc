// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=arm64-apple-macos; echo END; } | %filecheck %s

// The integer promotion of the value of a bit-field, by its width: an unsigned one narrower than
// `int` becomes `int`, through parentheses, `__extension__`, `_Generic`, `__builtin_choose_expr`,
// `=`, compound assignments, prefix `++` and `--` and the right operand of `,`, nested in any way;
// not through postfix `++` and `--` nor `?:`, whose values have the type of the bit-field. And
// what designates a bit-field for `sizeof`, `_Alignof`, `&` and `typeof`, which is less: a value
// computed from one designates none, nor does the member of a structure that is a value.
// clang-format off
enum E { E1, E2 };
struct B {
  unsigned u : 3; unsigned v : 31; unsigned w : 32; int i : 5; signed s : 32; _Bool b : 1;
  enum E e : 4; unsigned long l3 : 3; unsigned long l31 : 31; unsigned long l32 : 32;
  unsigned long l33 : 33; long n31 : 31; long n33 : 33; unsigned char c : 7; unsigned f;
} b, *p;
_Atomic struct B ab;
struct B g(void);
int x;
#define IS(t, ...) _Static_assert(_Generic((__VA_ARGS__), t: 1, default: 0), #__VA_ARGS__)
// The bit-field itself, by width and type.
IS(int, b.u + 0); IS(int, b.v + 0); IS(unsigned, b.w + 0); IS(int, b.i + 0); IS(int, b.s + 0);
IS(int, b.b + 0); IS(int, b.e + 0); IS(int, b.l3 + 0); IS(int, b.l31 + 0); IS(unsigned, b.l32 + 0);
IS(unsigned long, b.l33 + 0); IS(int, b.n31 + 0); IS(long, b.n33 + 0); IS(int, b.c + 0);
IS(unsigned, b.f + 0); IS(unsigned, b.u);
// Simple assignment.
IS(int, (b.u = 1) + 0); IS(int, (b.v = 1) + 0); IS(unsigned, (b.w = 1) + 0);
IS(int, (b.i = 1) + 0); IS(int, (b.s = 1) + 0); IS(int, (b.b = 1) + 0); IS(int, (b.e = E1) + 0);
IS(int, (b.l3 = 1) + 0); IS(int, (b.l31 = 1) + 0); IS(unsigned, (b.l32 = 1) + 0);
IS(unsigned long, (b.l33 = 1) + 0); IS(int, (b.n31 = 1) + 0); IS(long, (b.n33 = 1) + 0);
IS(int, (b.c = 1) + 0); IS(unsigned, (b.f = 1) + 0); IS(unsigned, (b.f = b.u) + 0);
IS(unsigned, b.u = 1);
// Compound assignment, `++` and `--`.
IS(int, (b.u += 1) + 0); IS(int, (b.v *= 2) + 0); IS(unsigned, (b.w -= 1) + 0);
IS(int, (b.l3 <<= 1) + 0); IS(unsigned long, (b.l33 |= 1) + 0); IS(int, (b.e += 1) + 0);
IS(int, ++b.u + 0); IS(int, --b.v + 0); IS(unsigned, ++b.w + 0); IS(int, --b.l31 + 0);
IS(unsigned, b.u++ + 0); IS(unsigned, b.v-- + 0); IS(unsigned long, b.l3++ + 0);
IS(int, b.c++ + 0); IS(unsigned, b.e++ + 0);
// `,` and `?:`.
IS(int, (0, b.u) + 0); IS(unsigned, (0, b.w) + 0); IS(int, (0, b.l3) + 0);
IS(unsigned, (b.u, b.f) + 0); IS(unsigned, (x ? b.u : b.f) + 0); IS(int, (x ? b.u : b.u) + 0);
IS(unsigned, (x ? b.w : b.w) + 0); IS(int, x ? b.u : (char)1); IS(int, x ? (b.u = 1) : (char)1);
// Nesting.
IS(int, (0, (b.u = 1)) + 0); IS(int, (0, (1, ++b.u)) + 0); IS(int, (b.u = (b.f = 1)) + 0);
IS(unsigned, (b.f = (b.u = 1)) + 0); IS(int, ((((b.u)) = 1)) + 0);
IS(int, __extension__ b.u + 0); IS(int, (__extension__(b.u = 1)) + 0);
IS(int, (__extension__ b.u = 1) + 0); IS(int, _Generic(0, int: b.u) + 0);
IS(int, _Generic(0, int: (b.u = 1), default: b.f) + 0);
IS(unsigned, _Generic(0L, int: (b.u = 1), default: b.f) + 0);
IS(int, __builtin_choose_expr(1, b.u, b.f) + 0);
IS(unsigned, __builtin_choose_expr(0, (b.u = 1), b.f) + 0);
IS(int, __builtin_choose_expr(0, b.f, (0, b.u)) + 0); IS(unsigned, (0, b.u++) + 0);
IS(int, (p->u = 1) + 0); IS(int, (b = *p).u + 0); IS(int, g().u + 0); IS(int, (0, ab).u + 0);
IS(int, ((struct B){1}.u = 2) + 0); IS(unsigned, (unsigned)(b.u = 1) + 0);
// The other operators that promote, and the usual arithmetic conversions.
IS(int, -(b.u = 1)); IS(int, ~++b.u); IS(int, +(0, b.u)); IS(int, (b.u = 1) << 1L);
IS(int, 1 >> (b.u = 1)); IS(unsigned, 1u >> (b.u = 1)); IS(unsigned, (b.u = 1) + 1u);
IS(long, (b.u = 1) * 1L); IS(int, (b.u = 1) - (b.v = 1)); IS(unsigned, (b.u = 1) - (b.w = 1));
IS(int, (b.l3 = 1) & (b.c = 1)); IS(double, (b.u = 1) + 1.0); IS(unsigned, b.w += b.u);
// The promotion ranks a candidate of an overloaded call; an enumeration has its own.
__attribute__((overloadable)) char *ov(int);
__attribute__((overloadable)) short *ov(unsigned);
__attribute__((overloadable)) long *ov(long);
IS(char *, ov(b.l3)); IS(char *, ov(b.l3 = 1)); IS(char *, ov((0, b.l31))); IS(short *, ov(b.l32));
IS(short *, ov(b.e)); IS(short *, ov(b.e = E1)); IS(short *, ov(b.u)); IS(short *, ov(b.u = 1));
// What designates a bit-field.
int s1 = sizeof b.u, s2 = sizeof(b.u), s3 = sizeof(__extension__ b.u);
int s4 = sizeof(_Generic(0, int: b.u)), s5 = sizeof(__builtin_choose_expr(1, (b.u), 0));
int s6 = _Alignof(p->u), s7 = _Alignof(__extension__(b.u)), s8 = sizeof(((struct B){1}).u);
void *a1 = &b.u, *a2 = &(__extension__ b.u), *a3 = &_Generic(0, int: b.u);
__typeof__(b.u) t1; __typeof__(__extension__ b.u) t2; __typeof__((_Generic(0, int: b.u))) t3;
// Nothing, in these.
int n1 = sizeof(b.u = 1), n2 = sizeof((0, b.u)), n3 = sizeof(++b.u), n4 = sizeof(1 ? b.u : b.u);
int n5 = sizeof(g().u), n6 = sizeof((b = *p).u), n7 = _Alignof((0, b).u), n8 = sizeof(+b.u);
__typeof__(b.u = 1) t4; __typeof__((0, b.u)) t5; __typeof__(g().u) t6;
IS(unsigned *, &t4); IS(unsigned *, &t5); IS(unsigned *, &t6);
// The width of a bit-field assigned to, for the warning.
int w1 = 1 || (__extension__ b.u = 9), w2 = 1 || (_Generic(0, int: b.u) = 9);

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:66:19: error: invalid application of 'sizeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:66:33: error: invalid application of 'sizeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:66:51: error: invalid application of 'sizeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:67:16: error: invalid application of 'sizeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:67:52: error: invalid application of 'sizeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:68:10: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:68:18: error: invalid application of 'alignof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:68:31: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:68:39: error: invalid application of 'alignof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:68:72: error: invalid application of 'sizeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:69:12: error: address of bit-field requested{{$}}
// CHECK-NEXT: {{.*}}.c:69:24: error: address of bit-field requested{{$}}
// CHECK-NEXT: {{.*}}.c:69:52: error: address of bit-field requested{{$}}
// CHECK-NEXT: {{.*}}.c:70:11: error: invalid application of 'typeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:70:31: error: invalid application of 'typeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:70:65: error: invalid application of 'typeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:72:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{.*}}.c:72:61: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{.*}}.c:73:36: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{.*}}.c:73:55: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:77:34: warning: implicit truncation from 'int' to bit-field changes value from 9 to 1{{$}}
// CHECK-NEXT: {{.*}}.c:77:73: warning: implicit truncation from 'int' to bit-field changes value from 9 to 1{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:66:19: error: invalid application of 'sizeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:66:33: error: invalid application of 'sizeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:66:51: error: invalid application of 'sizeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:67:16: error: invalid application of 'sizeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:67:52: error: invalid application of 'sizeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:68:10: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:68:18: error: invalid application of 'alignof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:68:31: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:68:39: error: invalid application of 'alignof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:68:72: error: invalid application of 'sizeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:69:12: error: address of bit-field requested{{$}}
// CHECK-NEXT: {{.*}}.c:69:24: error: address of bit-field requested{{$}}
// CHECK-NEXT: {{.*}}.c:69:52: error: address of bit-field requested{{$}}
// CHECK-NEXT: {{.*}}.c:70:11: error: invalid application of 'typeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:70:31: error: invalid application of 'typeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:70:65: error: invalid application of 'typeof' to bit-field{{$}}
// CHECK-NEXT: {{.*}}.c:72:16: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{.*}}.c:72:61: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{.*}}.c:73:36: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{.*}}.c:73:55: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{.*}}.c:77:34: warning: implicit truncation from 'int' to bit-field changes value from 9 to 1{{$}}
// CHECK-NEXT: {{.*}}.c:77:73: warning: implicit truncation from 'int' to bit-field changes value from 9 to 1{{$}}
// CHECK-NEXT: {{^}}END{{$}}
