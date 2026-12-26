// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The use of an invalid declaration, `bad`, whose error alone is reported: what the operators,
// calls, conversions, builtins, constant expressions and initializers over it report, as Clang.
// clang-format off
struct S { int a; int b[3]; } s; int i, arr[3]; double d; int f1(int); void fv(void);
__attribute__((overloadable)) int ov(int); __attribute__((overloadable)) int ov(double);
int bad[nope];
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:9: error: use of undeclared identifier 'nope'{{$}}
// The operators over a use of it are not checked, whatever their other operands are.
int g01 = bad; int g02 = (bad); int g03 = bad + s; int g04 = s - bad; int g05 = -bad;
int g06 = !bad; int g07 = ~bad; int *g08 = &bad; int g09 = *bad; int g10 = ++bad + bad--;
int g11 = bad && s; int g12 = s || bad; int g13 = bad < s; int g14 = s == bad;
int g15 = (i = bad); int g16 = (s = bad); int g17 = (i += bad); int g18 = (bad = s);
int g19 = (s, bad); int g20 = (bad, s); int g21 = bad ? s : 1; int g22 = s ? bad : fv();
int g23 = bad ?: s; int g24 = s ?: bad; int g25 = f1(bad); int g26 = f1(bad, s, fv());
int g27 = bad(s); int g28 = i(bad); int g29 = bad.zz; int g30 = bad->zz; int g31 = bad[1];
int g32 = d[bad]; int g33 = __extension__ bad; int g34 = ov(bad); int g35 = bad.zz->yy[s.a](1);
int g36 = (bad && 1) + s; int g37 = f1(i = bad, s); int g38 = __builtin_abs(bad, 1);
struct S g39 = bad; struct S g40 = bad && 1; int g41[] = bad; int g42 = __builtin_constant_p(bad);
int g43 = __atomic_load_n(&i, bad); int g44 = __sync_fetch_and_add(bad, s);
int g45 = _Alignof(bad); int g46 = __builtin_va_arg(bad, int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// The type a cast writes is known, and what is over it is checked as over any other, but it has no
// value: nothing is said of a constant.
int h01 = (int)bad; int h02 = (int)bad + 1; int h03 = ((struct S *)bad)->a; int h04 = sizeof(bad);
int h05 = arr[(int)bad]; int h06 = f1((int)bad); int h07 = 1 ? (int)bad : 2;
int h08 = 1 || (int)bad;
int h09 = (int)bad + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int h10 = ((int)bad = 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: assignment to cast is illegal, lvalue casts are not supported{{$}}
int h11 = f1((int)bad, 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:63: note: 'f1' declared here{{$}}
int h12 = ((struct S *)bad)->zz;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: no member named 'zz' in 'struct S'{{$}}
int h13 = sizeof(bad) / "a";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: invalid operands to binary expression ('unsigned long' and 'char[2]'){{$}}
int *h14 = (int)bad;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'{{$}}
int h15 = (struct S)bad;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
int h16 = (void)bad;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: initializing 'int' with an expression of incompatible type 'void'{{$}}
int h17 = *(int)bad;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: indirection requires pointer operand ('int' invalid){{$}}
int h18 = i ? (struct S)bad : 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: incompatible operand types ('struct S' and 'int'){{$}}
int h19 = (struct Unknown)bad;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: initializing 'int' with an expression of incompatible type 'struct Unknown'{{$}}
int h20 = &arr[1] == (int)bad;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: comparison between pointer and integer ('int *' and 'int'){{$}}
int h21 = (int)bad << 40;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: shift count >= width of type{{$}}
int h22 = (int)bad / 0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: division by zero is undefined{{$}}
int h23 = __builtin_va_arg((int)bad, int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: first argument to 'va_arg' is of type 'int' and not 'va_list'{{$}}
int h24 = (int)bad();
int h25 = ((struct S)bad).zz;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: no member named 'zz' in 'struct S'{{$}}
// What another operand says by itself is still reported.
int j01 = bad[s];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: array subscript is not an integer{{$}}
int j02 = bad[d];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: array subscript is not an integer{{$}}
int j03 = (1 << 100) + bad;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: warning: shift count >= width of type{{$}}
int j04 = bad + __builtin_abs;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: builtin functions must be directly called{{$}}
int j05 = f1(bad, __builtin_abs, __builtin_labs);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: builtin functions must be directly called{{$}}
int j06 = ov + bad;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-70]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-71]]:35: note: possible target for call{{$}}
int j07 = 1 & 2 == bad;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: & has lower precedence than ==; == will be evaluated first{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: note: place parentheses around the '==' expression to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: place parentheses around the & expression to evaluate it first{{$}}
int j08 = arr ? bad : 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: warning: address of array 'arr' will always evaluate to 'true'{{$}}
int j09 = f1(bad, ov);
// `_Generic` and `__builtin_choose_expr`: the associations are compared; what is not selected
// leaves an expression its type and its value.
int k01 = _Generic(bad, int: 1, int: 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: type 'int' in generic association compatible with previously specified type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: compatible type 'int' specified here{{$}}
int k02 = _Generic(bad, int: 1, void: 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: type 'void' in generic association incomplete{{$}}
int k03 = _Generic(bad, int: s) + s;
int k04 = _Generic(1, int: 7, default: bad) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int k05 = 1 / (_Generic(1, int: 7, default: bad) - 7);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: initializer element is not a compile-time constant{{$}}
int k06 = 1 / (__builtin_choose_expr(1, 7, bad) - 7);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: initializer element is not a compile-time constant{{$}}
int k07 = _Generic(1, int: bad, default: 7) + s;
int k08 = __builtin_choose_expr(bad, s, s) + s;
int k09 = __builtin_choose_expr((int)bad, s, s) + s;
_Static_assert(_Generic(1, int: 7, default: bad) == 0, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion failed due to requirement '_Generic(1, int: 7, default: <recovery-expr>()) == 0': {{$}}
_Static_assert(sizeof((int)bad) == 3, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion failed due to requirement 'sizeof ((int)<recovery-expr>()) == 3': {{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: note: expression evaluates to '4 == 3'{{$}}
_Static_assert(_Generic(1, int: 7, default: bad) == 7, "");
int k10 = _Generic(1, int: i, default: bad);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: initializer element is not a compile-time constant{{$}}
int k11 = _Generic(1, int: 1 << 40, default: bad);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: shift count >= width of type{{$}}
// Where a constant is needed, nothing.
enum { A = bad, B }; enum { C = (int)bad, D };
_Static_assert(bad, ""); _Static_assert((int)bad, ""); _Static_assert(sizeof(bad) == 1, "");
_Static_assert(1 || (int)bad, ""); struct W { int w : (int)bad; int x : bad; };
int l01[(int)bad]; int l02[sizeof(bad)]; int l03[2 + bad];
_Alignas((int)bad) int l04; int l05 __attribute__((aligned(bad))); __typeof__(bad) l06;
int l07[_Generic(1, int: 7, default: bad)]; int l07[8];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: redefinition of 'l07' with a different type: 'int[8]' vs 'int[7]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
int l08[_Generic(1, int: i, default: bad)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: variable length array declaration not allowed at file scope{{$}}
// A list with a part that is not checked is not checked; one with a part that has no value is
// checked, but is not said not to be a constant.
int m01[] = {bad, s, 1}; int m02[1] = {1, bad, 3}; struct S m03 = {.zz = 1, .a = bad};
struct S m04 = {1, {bad, s}, 3, 4}; int m05 = {bad, 2, 3}; int m06[2] = {[bad] = s};
int m07[2] = {[(int)bad] = s}; int m08[2] = {[3 ... bad] = 1}; int m09[2] = {[bad ... 1] = 1};
int m10[2] = {(int)bad, i}; struct S m11 = {i, {(int)bad}}; char m12[2] = {(int)bad, 300};
int m13[1] = {(int)bad, 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: excess elements in array initializer{{$}}
struct S m14 = {.zz = (int)bad};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: field designator 'zz' does not refer to any field in type 'struct S'{{$}}
int m15[2] = {(int)bad, s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
int m16[] = {(int)bad, 1}; int m16[3];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: redefinition of 'm16' with a different type: 'int[3]' vs 'int[2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
int m17 = ((struct S){bad, s}).a; int m18 = ((struct S){(int)bad, {i}}).a;
int m19 = ((struct S){(int)bad, s}).a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
int m20 = sizeof((int[]){bad, 1}) + sizeof((int[]){(int)bad, 1, 2});
extern int m21 = bad;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: 'extern' variable has an initializer{{$}}
int m22[2] = (int[2]){(int)bad};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: cannot initialize array of type 'int[2]' with non-constant array of type 'int[2]'{{$}}
int m23[2] = (int[2]){(int)bad, i++};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: cannot initialize array of type 'int[2]' with non-constant array of type 'int[2]'{{$}}
int m24[] = (int[]){bad};
// A cast of a value that is not known is not checked, and nothing is said of a value not used.
int n01 = ((struct S)(int)bad).a;
int n02 = ((int)(struct S)bad) + 1;
int n03 = (int)(char *)(double *)(int)bad;
int n04 = ((int)bad, 1);
int n05 = ((int)bad, s);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
int n06 = (int)("a" + (int)bad);
int n07 = __builtin_offsetof(struct S, b[(int)bad]);
int n08 = __builtin_offsetof(struct S, b[(double)bad]);
// Nor is the use of a member whose declaration is invalid.
struct T { int ok; int no[nope]; } t, *pt;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'nope'{{$}}
int o01 = t.no + s;
int o02 = pt->no[1].zz;
int o03 = t.no.ok = s;
int o04 = t.ok + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int o05 = sizeof((int)bad + i++);
// Nothing is said of the other operands' values either, as the whole has none.
char o06 = i ? 300 : (int)bad;
int o07 = i ? (1 << 30) * 4 : (int)bad;
unsigned char o08[2] = {i ? 300 : (int)bad};
_Static_assert((char)(i ? 300 : (int)bad), "");
_Static_assert((struct S)bad, "");
// An enumerator, a width and an alignment have no value if any part of them has an error; an array
// of a bound without one is not checked further.
enum { E = _Generic(1, int: 1 / 0, default: bad), F };
struct X { int x : _Generic(1, int: 40, default: bad); };
_Alignas(_Generic(1, int: 16, default: bad)) int q01;
_Static_assert(__alignof__(q01) == 16, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: static assertion failed due to requirement '__alignof (q01) == 16': {{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: note: expression evaluates to '4 == 16'{{$}}
int q02[(int)bad]; int q03 = q02 + s; int q02[4];
void q04[(int)bad];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: array has incomplete element type 'void'{{$}}
struct Y { void m[bad]; int n[bad]; } y; int q05 = y.n;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: array has incomplete element type 'void'{{$}}
int q06[(int)bad][1.5];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: size of array has non-integer type 'double'{{$}}
int r01 = 2147483647 + 1 + (int)bad;
int r02 = __atomic_load_n((int *)(0 && (int)bad), 5);
int r03 = ((int(void)){bad})() + ((int(void))bad)();
int (*r04)(void) = (int(void)){bad}; int (*r05)(void) = &(int(void))bad;
// But for an index out of the bounds of an array whose type is written, and a part of a value
// initialized again.
int r06 = ((int(*)[3])bad.x)[0][5] + 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: warning: array index 5 is past the end of the array (that has type 'int[3]'){{$}}
int r07 = ((int(*)[3])bad.x)[0][-1] == 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: warning: array index -1 is before the beginning of the array{{$}}
union V { struct { int a, b; } n; int c; }; struct Z { union V v; };
struct Z r08 = {.v = (union V)bad.x, .v.n.a = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: initializer partially overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
