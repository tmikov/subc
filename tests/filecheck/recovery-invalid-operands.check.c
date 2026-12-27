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
// The unary operators, the member accesses, the subscripts, `_Generic` and `?:` without a middle
// go by the type that such an operand shows, if it shows one.
struct N { int a, b[3]; char c; int m : 3; struct { int in; }; } n, *pn, an[2]; struct I *pi;
int *p; char c; _Atomic int ai; _Atomic struct N as; _Atomic(int *) ap; union W2 { int a; } wu;
int t01 = -(s = bad);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: invalid argument type 'struct S' to unary expression{{$}}
int t02 = +(bad, arr);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: invalid argument type 'int *' to unary expression{{$}}
int t03 = ~(d = bad);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: invalid argument type 'double' to unary expression{{$}}
int t04 = !(bad, s);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: invalid argument type 'struct S' to unary expression{{$}}
int t05 = -(p = bad);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: invalid argument type 'int *' to unary expression{{$}}
int t06 = -(bad, f1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: invalid argument type 'int (*)(int)' to unary expression{{$}}
int t07 = !(bad, fv());
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: invalid argument type 'void' to unary expression{{$}}
int t08 = -(ai = bad);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: invalid argument type '_Atomic(int)' to unary expression{{$}}
int t09 = -(i = bad) + !(s.a = bad) + ~(c = bad) + !(p = bad) + !(bad, f1);
int t10 = -(bad && 1) + !!bad + -!bad + s;
int t11 = -(c = bad) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int t12 = !(bad, arr) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int t13 = -(int[2]){bad};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: invalid argument type 'int *' to unary expression{{$}}
int u01 = (i = bad).a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: member reference base type 'int' is not a structure or union{{$}}
int u02 = (i = bad)->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: member reference type 'int' is not a pointer{{$}}
int u03 = (pn = bad)->zz;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: no member named 'zz' in 'struct N'{{$}}
int u04 = (n = bad).zz;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: no member named 'zz' in 'struct N'{{$}}
int u05 = (pn = bad).a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: member reference type 'struct N *' is a pointer; did you mean to use '->'?{{$}}
int u06 = (pi = bad)->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: incomplete definition of type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-38]]:88: note: forward declaration of 'struct I'{{$}}
int u07 = (bad && 1).a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: member reference base type 'int' is not a structure or union{{$}}
int u08 = (bad, arr)->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: member reference base type 'int' is not a structure or union{{$}}
int u09 = (bad, an)->zz;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: no member named 'zz' in 'struct N'{{$}}
int u10 = (wu = bad).zz;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: no member named 'zz' in 'union W2'{{$}}
int u11 = (as = bad).a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: accessing a member of an atomic structure or union is undefined behavior{{$}}
int u12 = (pn = bad)->a.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: member reference base type 'int' is not a structure or union{{$}}
int u13 = (!bad).zz + bad.a.b + (int[]){bad}.zz + (int[]){bad}->zz;
int u14 = (pn = bad)->a + s; int u15 = (n = bad).a + s; int u16 = (pn = bad)->in + s;
int u17 = &(n = bad).a; int u18 = &(pn = bad)->m; int u19 = (pn = bad)->m++;
int u20 = ((pn = bad)->a = s); int u21 = f1((pn = bad)->b, 2); int u22 = (pn = bad)->a(1);
int u23 = sizeof (pn = bad)->m + _Alignof((pn = bad)->m);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
int u24 = -(pn = bad)->a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int u25 = (bad, an)->a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int u26 = ~(pn = bad)->b;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: invalid argument type 'int *' to unary expression{{$}}
struct Fl { int n; union Un { int a; } fl[]; } *pfl;
int u27 = (pfl = bad)->fl.a; int u28 = (pfl = bad)->fl->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: member reference base type 'union Un[]' is not a structure or union{{$}}
int v01 = (i = bad)[arr] + s; int v02 = (i = bad)[p] + s; int v03 = (bad < 1)["abc"] + s;
int v04 = (bad, i)[arr] + s; int v05 = (d = bad)[arr] + s; int v06 = (bad && 1)[p] + s;
int v07 = arr[(d = bad)] + s; int v08 = p[(s = bad)] + s; int v09 = p[(p = bad)] + s;
int v10 = (p = bad)[bad] + s; int v11 = bad[(s = bad)] + s; int v12 = s[bad] + s;
int v13 = (pn = bad)[1].a + s; int v14 = (p = bad)[1] + s; int v15 = &(p = bad)[1];
int v16 = bad[arr];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: array subscript is not an integer{{$}}
int v17 = (bad + 1)[arr];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: array subscript is not an integer{{$}}
int v18 = (!bad)[arr];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: array subscript is not an integer{{$}}
int v19 = arr[(bad, arr)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: array subscript is not an integer{{$}}
int v20 = (bad, s)[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: subscripted value is not an array, pointer, or vector{{$}}
int v21 = i[(d = bad)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: subscripted value is not an array, pointer, or vector{{$}}
int v22 = (bad, s)[s];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: subscripted value is not an array, pointer, or vector{{$}}
int v23 = (p = bad)[s];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: array subscript is not an integer{{$}}
int v24 = s[(p = bad)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: array subscript is not an integer{{$}}
int v25 = (pn = bad)[0].zz;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: no member named 'zz' in 'struct N'{{$}}
int v26 = (pi = bad)[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: subscript of pointer to incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-93]]:88: note: forward declaration of 'struct I'{{$}}
int v27 = (bad, f1)[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: subscript of pointer to function type 'int (int)'{{$}}
int v28 = (pn = bad)->b[d];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: array subscript is not an integer{{$}}
int v29 = (pn = bad)->b[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int v30 = (bad, arr)[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int v31 = &(bad, arr)[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int *'; remove &{{$}}
int v32 = (bad, arr)[7];
int v33 = -(pn = bad)->b[7];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: array index 7 is past the end of the array (that has type 'int[3]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-107]]:12: note: array 'b' declared here{{$}}
int v34 = ((bad, arr)[1], 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: left operand of comma operator has no effect{{$}}
int v35 = ((i = bad)[arr], 1);
int v36 = *(bad, arr) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int v37 = *(pn = bad)->a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: indirection requires pointer operand ('int' invalid){{$}}
int v38 = *(i = bad) + s; int v39 = *(p = bad) + s; int v40 = *(bad, s) + s;
int w01 = _Generic((bad, f1), int: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: controlling expression type 'int (*)(int)' not compatible with any generic association type{{$}}
int w02 = _Generic((bad, arr), double: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: controlling expression type 'int *' not compatible with any generic association type{{$}}
int w03 = _Generic((int[]){bad}, int *: s, default: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
int w04 = _Generic((bad, arr), int *: 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int w05 = _Generic((bad, arr)[1], double: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: controlling expression type 'int' not compatible with any generic association type{{$}}
int w06 = _Generic(((pn = bad)->a), double: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: controlling expression type 'int' not compatible with any generic association type{{$}}
int w07 = _Generic(((pn = bad)->b), int *: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: expression with side effects has no effect in an unevaluated context{{$}}
int w08 = _Generic((i = bad), double: 1) + s; int w09 = _Generic((bad, s), double: 1) + s;
int w10 = _Generic((bad, i++), double: 1) + s; int w11 = _Generic((ai = bad), double: 1);
int w12 = 1 / (_Generic((bad, arr), int *: 7) - 7);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: division by zero is undefined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:13: error: initializer element is not a compile-time constant{{$}}
int w14 = _Generic((f1 = bad), double: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: expression with side effects has no effect in an unevaluated context{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: controlling expression type 'int (*)(int)' not compatible with any generic association type{{$}}
int w13 = 1 / (!(bad, arr) - 1);
int y01 = (bad, arr) ?: 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: pointer/integer type mismatch in conditional expression ('int *' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int *'; dereference with *{{$}}
int y02 = (bad, arr) ?: s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: incompatible operand types ('int *' and 'struct S'){{$}}
int y03 = (pn = bad)->a ?: s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: incompatible operand types ('int' and 'struct S'){{$}}
int y04 = (c = bad) ?: s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: incompatible operand types ('int' and 'struct S'){{$}}
int y05 = (c = bad) ?: 1; int y06 = (bad, arr) ?: bad; int y07 = (bad, arr) ?: (i = bad);
int y08 = (bad, s) ?: 1; int y09 = (i = bad) ?: s; int y10 = s ?: (bad, arr);
int z01 = __builtin_va_arg((bad, arr), int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: first argument to 'va_arg' is of type 'int[3]' and not 'va_list'{{$}}
int z02 = __builtin_va_arg((bad, s), int); __builtin_va_list ap2;
int z03 = __builtin_va_arg((bad, ap2), int);
// The others are not checked.
int z04 = (i = bad)++ + (s = bad)++ + ++(s = bad) + (bad, s)--; int z05 = &(i = bad) + s;
int z06 = (i = bad)(1); int z07 = (bad, f1)(1, s); int z08 = ((i = bad) = 1);
int z09 = (s = bad) ? 1 : 2; int z10 = (bad, s) && 1; int z11 = (int)(s = bad);
int z12 = __builtin_choose_expr((d = bad), 1, 2); int z13 = ((i = bad) += s);
int z14 = sizeof(bad, fv()) + sizeof(bad, f1); int z15 = _Alignof(bad, i);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// The subscripts in an operand of a unary operator, whose arrays are looked at for their bounds:
// of one that shows no type, or whose index is not an integer, there is none.
int a01 = -bad[1]; int a02 = -bad[i]; int a03 = -i[bad]; int a04 = !bad[1].a; int a05 = -bad[1][2];
int a06 = !(bad + 1)[1]; int a07 = __extension__ bad[1]; int a08 = !bad[1] && 1;
int a09 = -(i ? bad[1] : 1); int a10 = ~&bad[1]; int a11 = +*bad[1]; int a12 = (-bad[1], 1);
int m2[2][2];
int a13 = -m2[7][bad]; int a14 = -m2[7][(d = bad)]; int a15 = -(bad, m2)[7][bad][1];
int a16 = -m2[7][(i = bad)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: array index 7 is past the end of the array (that has type 'int[2][2]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:1: note: array 'm2' declared here{{$}}
int a17 = -bad[1][m2[7][1]];
// The operand of the unary `*` is promoted only once it is checked.
_Bool bo; enum En { EA } en;
int b01 = *(c = bad); int b02 = *(bo = bad); int b03 = *(en = bad); int b04 = *(c += bad);
int b05 = *(bad, c); int b06 = *(c = bad) + s;
int b07 = *(bad, arr)[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: indirection requires pointer operand ('int' invalid){{$}}
// A value that needs no promotion but for its `const` has none, and stays unchecked.
const int ci = 1; const struct N cs; const char cc = 1;
int c01 = -(bad, ci) + s; int c02 = ~(bad, ci) + s; int c03 = (bad, ci) ?: s; int c04 = *(bad, ci);
int c05 = -(bad, cs).a + s; int c06 = -(bad, ci) << 100; int c07 = -(bad, ci) / 0;
int c08 = -(bad, cc) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// An array that its elements do not complete is of a type that is not known, but for its elements.
extern struct N ext[];
int d01 = (bad, (int[]){bad})->a; int d02 = (bad, (int[]){bad}).a; int d03 = (1, (int[]){bad})->a;
int d04 = ((int[]){bad} = 1)->a; int d05 = (bad, (bad, (struct N[]){bad}))->zz;
int d06 = _Generic(1, int: (int[]){bad})->a + __builtin_choose_expr(1, (int[]){bad}, 1)->a;
int d07 = (__extension__ (int[]){bad})->a;
int d08 = (bad, ext).a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: member reference base type 'struct N[]' is not a structure or union{{$}}
int d09 = (bad, ext)->zz;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: no member named 'zz' in 'struct N'{{$}}
int d10 = (bad, pfl->fl)->a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int d11 = (bad, (int[]){bad})[0].a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: member reference base type 'int' is not a structure or union{{$}}
// Nothing is said of a condition without a value; a comparison goes by the array alone.
int e01 = (struct S){bad}.b ? 1 : 2; int e02 = (struct S){bad}.b ? bad : 2;
int e03 = &(struct S){bad}.b ? 1 : 2; int e04 = (0 << (int)bad) ? 1 : 2;
int e05 = (0 << (int)bad) ? bad : 2; int e06 = ((int)bad ? 2 : 3) ? 1 : 2;
int e07 = s.b ? bad : 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: address of array 's.b' will always evaluate to 'true'{{$}}
int e08 = (0 << i) ? bad : 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: warning: converting the result of '<<' to a boolean always evaluates to false{{$}}
int e09 = (struct S){bad}.b == 0;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: comparison of array '(struct S){<recovery-expr>()}.b' equal to a null pointer is always false{{$}}
// The list of `va_arg` is promoted where it decays; `__typeof__` looks for a bit-field first.
int f01 = __builtin_va_arg((c = bad), int) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: first argument to 'va_arg' is of type 'char' and not 'va_list'{{$}}
int f02 = __builtin_va_arg((i = bad), int) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int f03 = __builtin_va_arg((bad, ci), int);
__typeof__((pn = bad)->m) f04;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: invalid application of 'typeof' to bit-field{{$}}
__typeof__(_Generic(1, int: n.m, default: bad)) f05;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: invalid application of 'typeof' to bit-field{{$}}
__typeof__((n = bad).m) f06;
// CHECK-NEXT: {{^}}END{{$}}
