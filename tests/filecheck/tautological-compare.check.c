// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

// Clang's warnings when a comparison is built: an operand compared with itself, two arrays, a string
// literal, two enumerations, a floating constant that the other side cannot have. The diagnostics
// are Clang 18's.
// clang-format off
struct S { int a, b, m[3]; struct { int in; }; struct { int x; } n[2]; } s, s2, *ps;
enum E { EA, EB } e; enum F { FA } ef; typedef enum { NA } N; N n; enum { UA } un; _Atomic enum F aef; const enum E ce; typedef enum E TE; TE te;
int i, j, *p, *q, arr[4], arr2[4], a2[2][2], f0(void), f1(void), (*fp)(void), wf(void) __attribute__((weak)), wk __attribute__((weak));
void fv(void); extern int exa[], wa[3] __attribute__((weak)); static char st[4]; const char *cp; char *mp; char c; double d; float f; _Float16 h; _Atomic float af; const float cf;
volatile int vi; _Atomic int ai; _Complex int zi; _Complex double cd; _Bool b; unsigned u; long l; void *vp;
#define EQ(a, b) ((a) == (b))
#define ID(x) x
#define VAR i
#define NULL ((void *)0)
#define STR "a"
#define ARR arr

// The same object, the same member or element of it, with every operator.
void a01(void) { (void)(i == i), (void)(i <= i), (void)(i >= i), (void)(i != i), (void)(i < i), (void)(i > i); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:27: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:59: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:75: warning: self-comparison always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:91: warning: self-comparison always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:106: warning: self-comparison always evaluates to false{{$}}
void a02(void) { (void)(p == p), (void)(vi == vi), (void)(ai == ai), (void)(zi == zi), (void)(wk == wk), (void)(b == b); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:80: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:98: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:115: warning: self-comparison always evaluates to true{{$}}
void a03(void) { (void)(s.a == s.a), (void)(ps->a == ps->a), (void)(s.in == s.in), (void)((&s)->a == (&s)->a), (void)((*ps).a == (*ps).a); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:74: warning: self-comparison always evaluates to true{{$}}
void a04(void) { (void)(arr[0] == arr[0]), (void)(arr[i] == arr[i]), (void)(arr[i] == arr[(i)]), (void)(arr[1] == arr[1L]), (void)(arr[EA] == arr[EA]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:84: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:112: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:140: warning: self-comparison always evaluates to true{{$}}
void a05(void) { (void)(a2[i][j] == a2[i][j]), (void)(i[arr] == i[arr]), (void)(ps->m[i] == ps->m[i]), (void)(arr[arr[i]] == arr[arr[i]]), (void)(p[1] == p[1]), (void)(arr[VAR] == arr[VAR]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:90: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:123: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:152: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:178: warning: self-comparison always evaluates to true{{$}}
void a06(void) { (void)((i) == i), (void)(EA == EA), (void)(f0 == f0), (void)(wf == wf), (void)(arr == arr), (void)(s.m == s.m), (void)(wa == wa); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:64: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:82: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:101: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:121: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:140: warning: self-comparison always evaluates to true{{$}}
void a07(void) { (void)(_Generic(i, int: i) == i), (void)(__extension__ i == i), (void)(__builtin_choose_expr(1, i, j) == i); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:75: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:120: warning: self-comparison always evaluates to true{{$}}

// Not the same one, or more than Clang looks at.
void b01(void) { (void)(d == d), (void)(d < d), (void)(cd == cd), (void)(f != f), (void)((char)i == i), (void)((int)i == (int)i), (void)(c == i); }
void b02(void) { (void)(arr[i + 1] == arr[i + 1]), (void)(*p == *p), (void)(f0() == f0()), (void)(1 == 1), (void)(arr[(0)] == arr[(0)]), (void)(arr[0] == arr[1]); }
void b03(void) { (void)(s.n[0].x == s.n[0].x), (void)(s.a == s2.a), (void)(s.a == s.b), (void)(a2[0] == a2[1]), (void)(i[arr] == arr[j]), (void)(EA == EB), (void)(arr[EA] == arr[0]); }
void b04(void) { (void)(-i == -i), (void)(i + 0 == i + 0), (void)(&i == &i), (void)(&i == &j), (void)(&arr[0] == &arr[0]), (void)((i, i) == (i, i)), (void)(f0 == f1); }
void b05(void) { (void)EQ(i, i), (void)(VAR == i), (void)(i == VAR), (void)ID((i == i)), (void)(ARR == arr2), (void)(arr == ARR), (void)(ID(i) == i); }

// Two arrays.
void c01(void) { (void)(arr == arr2), (void)(arr != arr2), (void)(arr < arr2), (void)(arr >= arr2), (void)(exa == arr), (void)((arr) == (arr2)); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:132: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:142: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: array comparison always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: warning: array comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:71: warning: array comparison always evaluates to a constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:91: warning: array comparison always evaluates to a constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:112: warning: array comparison always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:134: warning: array comparison always evaluates to false{{$}}
void c02(int n) { int v[n], w[4]; static int t[4]; (void)(v == w), (void)(w == t), (void)(st == arr); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: warning: array comparison always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:77: warning: array comparison always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:94: warning: array comparison always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:94: warning: comparison of distinct pointer types ('char *' and 'int *'){{$}}
void c03(int a[4], int b[4]) { (void)(arr == p), (void)(wa == arr), (void)(&arr == &arr2), (void)(s.m == s2.m), (void)(a == b), (void)(arr == a), (void)((int *)arr == arr2); }

// A string literal.
void d01(void) { (void)("a" == "a"), (void)("a" == cp), (void)(cp == "a"), (void)(cp != "a"), (void)(cp < "a"), (void)((char *)"a" == cp), (void)(("a") == cp); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:67: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:86: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:105: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:132: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:153: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
void d02(void) { (void)EQ(cp, "a"), (void)(cp == STR), (void)(cp == (const char *)(void *)"a"), (void)(mp > "a" "b"), (void)(p == (int *)"a"), (void)(vp == "a"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:66: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:107: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:128: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:154: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
void d03(void) { (void)((long)"a" == l), (void)("a" == (char *)1), (void)(st == "a"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:78: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
void d04(void) { (void)("a" == NULL), (void)("a" == 0), (void)("a" == (void *)0), (void)(0 != "a"), (void)("a" == (char *)0), (void)("a" == (void *)(1 - 1)); }
void d05(void) { (void)(&"a"[0] == cp), (void)(*"a" == 'a'), (void)(__func__ == cp), (void)("a"[0] == c), (void)("a" + i == cp), (void)((i ? "a" : "b") == cp); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:118: warning: adding 'int' to a string does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:118: note: use array indexing to silence this warning{{$}}

// Two enumerations.
void e01(void) { (void)(e == ef), (void)(e != ef), (void)(e < ef), (void)(e == n), (void)(n == ef), (void)(e == aef), (void)(ce == ef), (void)((enum E)1 == ef), (void)(te == ef); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:61: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:77: warning: comparison of different enumeration types ('enum E' and 'N'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:93: warning: comparison of different enumeration types ('N' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:110: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:129: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:154: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:172: warning: comparison of different enumeration types ('TE' (aka 'enum E') and 'enum F'){{$}}
void e02(void) { (void)EQ(e, ef), (void)((e) == (ef)), (void)((e = EA) == ef), (void)((i ? e : EA) == ef); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:72: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}
void e03(void) { (void)(e == FA), (void)(EA == FA), (void)(e == un), (void)(e == te), (void)(e == i), (void)(e + ef), (void)(e == 1.5), (void)(e == (int)ef), (void)(+e == ef), (void)(e == ce); }

// A floating constant that the other side does not have.
void f01(void) { (void)(f == 0.1), (void)(f != 0.1), (void)(0.1 == f), (void)(0.1 != f), (void)(cf == (0.1)), (void)((double)f == 0.1), (void)(af == 0.1), (void)((f) == 0.1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: floating-point comparison is always false; constant cannot be represented exactly in type 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: warning: floating-point comparison is always true; constant cannot be represented exactly in type 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: warning: floating-point comparison is always false; constant cannot be represented exactly in type 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:83: warning: floating-point comparison is always true; constant cannot be represented exactly in type 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:100: warning: floating-point comparison is always false; constant cannot be represented exactly in type 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:128: warning: floating-point comparison is always false; constant cannot be represented exactly in type 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:147: warning: floating-point comparison is always false; constant cannot be represented exactly in type 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:167: warning: floating-point comparison is always false; constant cannot be represented exactly in type 'float'{{$}}
void f02(void) { (void)(h == 0.1), (void)(h == 0.1f), (void)(f == 1e39), (void)(f == 1e-50), (void)(f == 16777217.0), (void)(h == 65520.0), (void)((float)d == 0.1), (void)((float)i == 0.1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: floating-point comparison is always false; constant cannot be represented exactly in type '_Float16'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: warning: floating-point comparison is always false; constant cannot be represented exactly in type '_Float16'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:64: warning: floating-point comparison is always false; constant cannot be represented exactly in type 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:83: warning: floating-point comparison is always false; constant cannot be represented exactly in type 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:103: warning: floating-point comparison is always false; constant cannot be represented exactly in type 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:128: warning: floating-point comparison is always false; constant cannot be represented exactly in type '_Float16'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:157: warning: floating-point comparison is always false; constant cannot be represented exactly in type 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:182: warning: floating-point comparison is always false; constant cannot be represented exactly in type 'float'{{$}}
void f03(void) { (void)(f == 0.5), (void)(f == 0.1f), (void)(d == 0.1), (void)(f == -0.1), (void)(f < 0.1), (void)(f == 16777216.0), (void)((double)i == 0.5), (void)(h == 2048.0), (void)(f == 1e-45f), (void)(f + f == 0.5), (void)(d == 0.1f); }

// In an operand that is not evaluated, and in constant expressions.
void g01(void) { (void)sizeof(i == i), (void)sizeof(arr == arr2), (void)sizeof(cp == "a"), (void)_Alignof(int[sizeof(i == i)]); }
void g02(void) { (void)sizeof(e == ef), (void)sizeof(f == 0.1), (void)_Generic(e == ef, int: 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: warning: floating-point comparison is always false; constant cannot be represented exactly in type 'float'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:82: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}
void g03(int k) { (void)sizeof(int[k == k]), (void)sizeof(int[k + (cp == "a")]); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:71: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
void g04(void) { int x[EA == EA ? 1 : 2]; switch (i) { case EB == EB: ; } struct { int bf : EB == EB; } y; _Static_assert(EB == EB, ""); (void)x, (void)y; }
static int g05 = EA == EA, g06[2] = { [EB == EB] = EB == EB };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: warning: self-comparison always evaluates to true{{$}}
int g07[(enum E)1 == (enum F)1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}

// At once, before what the rest of the function gives; also where control never comes.
void h01(void) { (void)(i << 40), (void)(i == i); if (0) (void)(j == j); return; (void)(cp == "a"); (void)(e == ef); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:92: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:110: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:27: warning: shift count >= width of type{{$}}

// Among the other warnings of a comparison.
void k01(void) { (void)(!i == i), (void)(!b == !b), (void)(!"a" == i), (void)(!i == "a"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: logical not is only applied to the left hand side of this comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: add parentheses after the '!' to evaluate the comparison first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: note: add parentheses around left hand side expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:60: warning: logical not is only applied to the left hand side of this comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:60: note: add parentheses after the '!' to evaluate the comparison first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:60: note: add parentheses around left hand side expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:79: warning: logical not is only applied to the left hand side of this comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:79: note: add parentheses after the '!' to evaluate the comparison first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:79: note: add parentheses around left hand side expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:82: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:82: warning: comparison between pointer and integer ('int' and 'char *'){{$}}
void k02(void) { (void)(arr == "a"), (void)(arr == st), (void)("a" == '\0'), (void)(cp == '\0'), (void)("a" == 1), (void)(arr < "a"); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: warning: comparison of distinct pointer types ('int *' and 'char *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: warning: array comparison always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:49: warning: comparison of distinct pointer types ('int *' and 'char *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:71: warning: comparing a pointer to a null character constant; did you mean to compare to NULL?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:91: warning: comparing a pointer to a null character constant; did you mean to compare to NULL?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:109: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:109: warning: comparison between pointer and integer ('char *' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:127: warning: result of comparison against a string literal is unspecified (use an explicit string comparison function instead){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:127: warning: comparison of distinct pointer types ('int *' and 'char *'){{$}}
void k03(void) { (void)(arr == 0), (void)(fv == 0), (void)(f0 < f0), (void)(f0 == vp), (void)(i == p), (void)(p == c), (void)(p == mp), (void)(arr == arr2 == 5); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: comparison of array 'arr' equal to a null pointer is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: warning: comparison of function 'fv' equal to a null pointer is always false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: note: prefix with the address-of operator to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:63: warning: self-comparison always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:63: warning: ordered comparison of function pointers ('int (*)(void)' and 'int (*)(void)'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:97: warning: comparison between pointer and integer ('int' and 'int *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:113: warning: comparison between pointer and integer ('int *' and 'char'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:129: warning: comparison of distinct pointer types ('int *' and 'char *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:148: warning: array comparison always evaluates to false{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:156: warning: result of comparison of constant 5 with boolean expression is always false{{$}}
void k04(void) { (void)(!e == ef), (void)(i == i & 1), (void)(arr[7] == arr[7]), (void)(e == ef == (e == ef)); i == i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: logical not is only applied to the left hand side of this comparison{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: add parentheses after the '!' to evaluate the comparison first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: note: add parentheses around left hand side expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:50: warning: & has lower precedence than ==; == will be evaluated first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:50: note: place parentheses around the '==' expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:50: note: place parentheses around the & expression to evaluate it first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:70: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:91: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:103: warning: comparison of different enumeration types ('enum E' and 'enum F'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:114: warning: self-comparison always evaluates to true{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:114: warning: equality comparison result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:114: note: use '=' to turn this equality comparison into an assignment{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:63: warning: array index 7 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-217]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:73: warning: array index 7 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-219]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
