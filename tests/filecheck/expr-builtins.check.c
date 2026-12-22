// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// The builtins that are keywords or that sema declares when their name is first used:
// `__builtin_offsetof` (its values on each target, shown by redeclaring arrays sized by them,
// and its errors), `__builtin_types_compatible_p`, `__builtin_choose_expr`,
// `__builtin_constant_p`, `__builtin_expect`, `__builtin_classify_type`, the floating constants,
// `__builtin_strlen`, `__builtin_va_arg`; their syntax errors with Clang's recovery; the GNU
// statement expression, not allowed at file scope.
// clang-format off
struct S { int a; int b[4]; struct { int x; } in; struct { int y; }; char c; int fam[]; };
union U { char c; double d; };
int o1[__builtin_offsetof(struct S, b)];
int o2[__builtin_offsetof(struct S, b[2])];
int o3[__builtin_offsetof(struct S, in.x)];
int o4[__builtin_offsetof(struct S, y)];
int o5[__builtin_offsetof(struct S, fam[3])];
int o6[__builtin_offsetof(union U, d) + 1];
int o7[__builtin_offsetof(struct S, b[-1]) + 1];
int o8[__builtin_offsetof(struct S, b[10])];
enum { E = __builtin_offsetof(struct S, c) };
_Static_assert(__builtin_offsetof(struct S, c) == 32, "");
int o1[1]; int o2[1]; int o3[1]; int o4[1]; int o5[1]; int o6[2]; int o7[2]; int o8[1];
int oe[E]; int oe[1];
struct R { int a; int b[4]; int bf : 3; struct { int x; } in; }; int i;
int e1 = __builtin_offsetof(struct R, bf);
int e2 = __builtin_offsetof(struct R, nope);
int e3 = __builtin_offsetof(int, a);
int e4 = __builtin_offsetof(struct I, a);
int e6 = __builtin_offsetof(struct R, a.x);
int e7 = __builtin_offsetof(struct R, a[0]);
int e8 = __builtin_offsetof(struct R, in.x[0]);
int e9 = __builtin_offsetof(struct R, b[1.0]);
int e10 = __builtin_offsetof(struct R, );
int e11 = __builtin_offsetof(struct R, ->a);
int e12 = __builtin_offsetof(struct T { int q; int r; }, r);
int e13 = __builtin_offsetof(struct R *, a);
int e15[__builtin_offsetof(struct R, b[i])];
int e16 = __builtin_offsetof;
int e17 = __builtin_offsetof(struct R);
int e18 = __builtin_offsetof(struct R, a;
int e19 = __builtin_offsetof(1, a);
int e20 = __builtin_offsetof(struct R, b[1);
int e21 = __builtin_offsetof(struct R, b[1].c);
enum F { A } f; enum G { B = -1 } g;
int t1[__builtin_types_compatible_p(int, signed)];
int t2[__builtin_types_compatible_p(int, const int) + 1];
int t3[__builtin_types_compatible_p(int[], int[3]) + 1];
int t4[__builtin_types_compatible_p(char, signed char) + 1];
int t5[__builtin_types_compatible_p(long, long long) + 1];
int t6[__builtin_types_compatible_p(enum F, unsigned) + 1];
int t7[__builtin_types_compatible_p(enum G, int) + 1];
int t8[__builtin_types_compatible_p(int *, const int *) + 1];
int t9[__builtin_types_compatible_p(__typeof__(f), enum F) + 1];
int t11[__builtin_types_compatible_p(void, void) + 1];
int t1[2]; int t2[1]; int t3[1]; int t4[2]; int t5[2]; int t6[1]; int t7[1]; int t8[2]; int t9[1];
int t11[1];
int t12 = __builtin_types_compatible_p(int, 1);
int t13 = __builtin_types_compatible_p(int);
int t14 = __builtin_types_compatible_p(int, int, int);
int j, k; struct V { int m; };
int c1[__builtin_choose_expr(1, 2, 3.0)];
int c1[1];
int c2 = __builtin_choose_expr(j, 1, 2);
int c3 = __builtin_choose_expr(1, 1, (struct V *)0 + 1.0);
int c5 = __builtin_choose_expr(2.0, 1, 2);
int c6 = __builtin_choose_expr(1, 2);
int c7 = __builtin_choose_expr(1, 2, 3;
int *p; struct W { int m; } w; double d; _Complex double cd; enum H { X } h; int arr[2];
void fn(void); union Y { int x; } y; _Bool bo; char ch;
int k1[__builtin_constant_p(1) + 1];
int k2[__builtin_constant_p(i) + 1];
int k4[__builtin_constant_p("abc") + 1];
int x1[__builtin_expect(4, 0)];
int k1[1]; int k2[2]; int k4[1]; int x1[1];
enum {
  CT0 = __builtin_classify_type(0),
  CT1 = __builtin_classify_type(ch),
  CT2 = __builtin_classify_type(h),
  CT3 = __builtin_classify_type(bo),
  CT4 = __builtin_classify_type(p),
  CT5 = __builtin_classify_type(d),
  CT6 = __builtin_classify_type(cd),
  CT7 = __builtin_classify_type(w),
  CT8 = __builtin_classify_type(y),
  CT9 = __builtin_classify_type(arr),
  CT10 = __builtin_classify_type(fn),
  CT11 = __builtin_classify_type("x"),
  CT12 = __builtin_classify_type((void)0)
};
_Static_assert(CT0 == 1 && CT1 == 1 && CT2 == 1 && CT3 == 4 && CT4 == 5 && CT5 == 8 && CT6 == 9 &&
               CT7 == 12 && CT8 == 13 && CT9 == 5 && CT10 == 5 && CT11 == 5 && CT12 == 0, "");
int k5 = __builtin_constant_p();
int k6 = __builtin_constant_p(1, 2);
int k7 = __builtin_classify_type();
double h1 = __builtin_huge_val();
float h2 = __builtin_inff();
double h3 = __builtin_nan("");
double h8 = __builtin_inf();
int h5[__builtin_strlen("abc")];
int h5[1];
int h6 = __builtin_strlen("abc");
int h10[__builtin_strlen("a\0bc") + 1];
int h10[1];
typedef __builtin_va_list VL;
int h7 = sizeof(__builtin_va_list);
typedef __typeof__(__builtin_va_arg(*(VL *)0, int)) V1; typedef struct Z V1;
int v2 = sizeof(__builtin_va_arg(1, int));
typedef __typeof__(__builtin_va_arg(*(VL *)0, int) V3;
int v4 = sizeof(__builtin_va_arg(1));
int x = ({ 1; });
int y2 = sizeof(({ 1; }));
int z[({ 2; })];
typedef __typeof__(({ 1; })) TS;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:21:16: error: static assertion failed due to requirement '__builtin_offsetof(struct S, c) == 32': 
// CHECK-NEXT: {{.*}}.c:21:48: note: expression evaluates to '28 == 32'
// CHECK-NEXT: {{.*}}.c:22:5: error: redefinition of 'o1' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:16: error: redefinition of 'o2' with a different type: 'int[1]' vs 'int[12]'
// CHECK-NEXT: {{.*}}.c:13:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:27: error: redefinition of 'o3' with a different type: 'int[1]' vs 'int[20]'
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:38: error: redefinition of 'o4' with a different type: 'int[1]' vs 'int[24]'
// CHECK-NEXT: {{.*}}.c:15:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:49: error: redefinition of 'o5' with a different type: 'int[1]' vs 'int[44]'
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:60: error: redefinition of 'o6' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:17:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:71: error: redefinition of 'o7' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:18:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:82: error: redefinition of 'o8' with a different type: 'int[1]' vs 'int[44]'
// CHECK-NEXT: {{.*}}.c:19:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:16: error: redefinition of 'oe' with a different type: 'int[1]' vs 'int[28]'
// CHECK-NEXT: {{.*}}.c:23:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:39: error: cannot compute offset of bit-field 'bf'
// CHECK-NEXT: {{.*}}.c:24:33: note: bit-field is declared here
// CHECK-NEXT: {{.*}}.c:26:10: error: no member named 'nope' in 'R'
// CHECK-NEXT: {{.*}}.c:27:10: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:28:10: error: offsetof of incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:28:36: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:29:41: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:30:42: error: offsetof requires array type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:31:45: error: offsetof requires array type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:32:41: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:33:40: error: expected identifier
// CHECK-NEXT: {{.*}}.c:34:40: error: expected identifier
// CHECK-NEXT: {{.*}}.c:36:11: error: offsetof requires struct, union, or class type, 'struct R *' invalid
// CHECK-NEXT: {{.*}}.c:37:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:38:29: error: expected '(' after '__builtin_offsetof'
// CHECK-NEXT: {{.*}}.c:39:38: error: expected ','
// CHECK-NEXT: {{.*}}.c:40:41: error: expected ')'
// CHECK-NEXT: {{.*}}.c:40:29: note: to match this '('
// CHECK-NEXT: {{.*}}.c:41:30: error: expected a type
// CHECK-NEXT: {{.*}}.c:42:43: error: expected ']'
// CHECK-NEXT: {{.*}}.c:42:41: note: to match this '['
// CHECK-NEXT: {{.*}}.c:43:45: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:55:5: error: redefinition of 't1' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:45:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:16: error: redefinition of 't2' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:46:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:27: error: redefinition of 't3' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:47:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:38: error: redefinition of 't4' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:48:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:49: error: redefinition of 't5' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:49:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:60: error: redefinition of 't6' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:50:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:71: error: redefinition of 't7' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:51:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:82: error: redefinition of 't8' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:52:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:93: error: redefinition of 't9' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:53:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:56:5: error: redefinition of 't11' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:54:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:45: error: expected a type
// CHECK-NEXT: {{.*}}.c:58:11: error: type trait requires 2 arguments; have 1 argument
// CHECK-NEXT: {{.*}}.c:59:11: error: type trait requires 2 arguments; have 3 arguments
// CHECK-NEXT: {{.*}}.c:62:5: error: redefinition of 'c1' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:61:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:63:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{.*}}.c:64:52: error: invalid operands to binary expression ('struct V *' and 'double')
// CHECK-NEXT: {{.*}}.c:65:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{.*}}.c:66:36: error: expected ','
// CHECK-NEXT: {{.*}}.c:67:39: error: expected ')'
// CHECK-NEXT: {{.*}}.c:74:5: error: redefinition of 'k1' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:70:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:16: error: redefinition of 'k2' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:71:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:27: error: redefinition of 'k4' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:72:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:38: error: redefinition of 'x1' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:73:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:31: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:93:34: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:94:34: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:100:5: error: redefinition of 'h5' with a different type: 'int[1]' vs 'int[3]'
// CHECK-NEXT: {{.*}}.c:99:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:103:5: error: redefinition of 'h10' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:102:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:106:74: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_va_arg(*(VL *)0, int))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:106:53: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:107:34: error: first argument to 'va_arg' is of type 'int' and not 'va_list'
// CHECK-NEXT: {{.*}}.c:108:52: error: expected ')'
// CHECK-NEXT: {{.*}}.c:108:19: note: to match this '('
// CHECK-NEXT: {{.*}}.c:108:1: warning: typedef requires a name
// CHECK-NEXT: {{.*}}.c:109:35: error: expected ','
// CHECK-NEXT: {{.*}}.c:109:36: error: expected a type
// CHECK-NEXT: {{.*}}.c:110:9: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:111:17: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:112:7: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:113:20: error: statement expression not allowed at file scope
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:21:16: error: static assertion failed due to requirement '__builtin_offsetof(struct S, c) == 32': 
// CHECK-NEXT: {{.*}}.c:21:48: note: expression evaluates to '28 == 32'
// CHECK-NEXT: {{.*}}.c:22:5: error: redefinition of 'o1' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:16: error: redefinition of 'o2' with a different type: 'int[1]' vs 'int[12]'
// CHECK-NEXT: {{.*}}.c:13:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:27: error: redefinition of 'o3' with a different type: 'int[1]' vs 'int[20]'
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:38: error: redefinition of 'o4' with a different type: 'int[1]' vs 'int[24]'
// CHECK-NEXT: {{.*}}.c:15:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:49: error: redefinition of 'o5' with a different type: 'int[1]' vs 'int[44]'
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:60: error: redefinition of 'o6' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:17:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:71: error: redefinition of 'o7' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:18:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:82: error: redefinition of 'o8' with a different type: 'int[1]' vs 'int[44]'
// CHECK-NEXT: {{.*}}.c:19:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:16: error: redefinition of 'oe' with a different type: 'int[1]' vs 'int[28]'
// CHECK-NEXT: {{.*}}.c:23:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:39: error: cannot compute offset of bit-field 'bf'
// CHECK-NEXT: {{.*}}.c:24:33: note: bit-field is declared here
// CHECK-NEXT: {{.*}}.c:26:10: error: no member named 'nope' in 'R'
// CHECK-NEXT: {{.*}}.c:27:10: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:28:10: error: offsetof of incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:28:36: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:29:41: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:30:42: error: offsetof requires array type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:31:45: error: offsetof requires array type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:32:41: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:33:40: error: expected identifier
// CHECK-NEXT: {{.*}}.c:34:40: error: expected identifier
// CHECK-NEXT: {{.*}}.c:35:37: warning: defining a type within '__builtin_offsetof' is a Clang extension
// CHECK-NEXT: {{.*}}.c:36:11: error: offsetof requires struct, union, or class type, 'struct R *' invalid
// CHECK-NEXT: {{.*}}.c:37:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:38:29: error: expected '(' after '__builtin_offsetof'
// CHECK-NEXT: {{.*}}.c:39:38: error: expected ','
// CHECK-NEXT: {{.*}}.c:40:41: error: expected ')'
// CHECK-NEXT: {{.*}}.c:40:29: note: to match this '('
// CHECK-NEXT: {{.*}}.c:41:30: error: expected a type
// CHECK-NEXT: {{.*}}.c:42:43: error: expected ']'
// CHECK-NEXT: {{.*}}.c:42:41: note: to match this '['
// CHECK-NEXT: {{.*}}.c:43:45: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:55:5: error: redefinition of 't1' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:45:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:16: error: redefinition of 't2' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:46:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:27: error: redefinition of 't3' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:47:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:38: error: redefinition of 't4' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:48:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:49: error: redefinition of 't5' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:49:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:60: error: redefinition of 't6' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:50:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:71: error: redefinition of 't7' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:51:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:82: error: redefinition of 't8' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:52:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:93: error: redefinition of 't9' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:53:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:56:5: error: redefinition of 't11' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:54:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:45: error: expected a type
// CHECK-NEXT: {{.*}}.c:58:11: error: type trait requires 2 arguments; have 1 argument
// CHECK-NEXT: {{.*}}.c:59:11: error: type trait requires 2 arguments; have 3 arguments
// CHECK-NEXT: {{.*}}.c:62:5: error: redefinition of 'c1' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:61:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:63:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{.*}}.c:64:52: error: invalid operands to binary expression ('struct V *' and 'double')
// CHECK-NEXT: {{.*}}.c:65:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{.*}}.c:66:36: error: expected ','
// CHECK-NEXT: {{.*}}.c:67:39: error: expected ')'
// CHECK-NEXT: {{.*}}.c:74:5: error: redefinition of 'k1' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:70:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:16: error: redefinition of 'k2' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:71:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:27: error: redefinition of 'k4' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:72:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:38: error: redefinition of 'x1' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:73:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:31: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:93:34: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:94:34: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:100:5: error: redefinition of 'h5' with a different type: 'int[1]' vs 'int[3]'
// CHECK-NEXT: {{.*}}.c:99:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:103:5: error: redefinition of 'h10' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:102:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:106:74: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_va_arg(*(VL *)0, int))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:106:53: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:107:34: error: first argument to 'va_arg' is of type 'int' and not 'va_list'
// CHECK-NEXT: {{.*}}.c:108:52: error: expected ')'
// CHECK-NEXT: {{.*}}.c:108:19: note: to match this '('
// CHECK-NEXT: {{.*}}.c:108:1: warning: typedef requires a name
// CHECK-NEXT: {{.*}}.c:109:35: error: expected ','
// CHECK-NEXT: {{.*}}.c:109:36: error: expected a type
// CHECK-NEXT: {{.*}}.c:110:10: warning: use of GNU statement expression extension
// CHECK-NEXT: {{.*}}.c:110:9: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:111:18: warning: use of GNU statement expression extension
// CHECK-NEXT: {{.*}}.c:111:17: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:112:8: warning: use of GNU statement expression extension
// CHECK-NEXT: {{.*}}.c:112:7: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:113:21: warning: use of GNU statement expression extension
// CHECK-NEXT: {{.*}}.c:113:20: error: statement expression not allowed at file scope
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:21:16: error: static assertion failed due to requirement '__builtin_offsetof(struct S, c) == 32': 
// CHECK-NEXT: {{.*}}.c:21:48: note: expression evaluates to '28 == 32'
// CHECK-NEXT: {{.*}}.c:22:5: error: redefinition of 'o1' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:16: error: redefinition of 'o2' with a different type: 'int[1]' vs 'int[12]'
// CHECK-NEXT: {{.*}}.c:13:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:27: error: redefinition of 'o3' with a different type: 'int[1]' vs 'int[20]'
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:38: error: redefinition of 'o4' with a different type: 'int[1]' vs 'int[24]'
// CHECK-NEXT: {{.*}}.c:15:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:49: error: redefinition of 'o5' with a different type: 'int[1]' vs 'int[44]'
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:60: error: redefinition of 'o6' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:17:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:71: error: redefinition of 'o7' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:18:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:82: error: redefinition of 'o8' with a different type: 'int[1]' vs 'int[44]'
// CHECK-NEXT: {{.*}}.c:19:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:16: error: redefinition of 'oe' with a different type: 'int[1]' vs 'int[28]'
// CHECK-NEXT: {{.*}}.c:23:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:39: error: cannot compute offset of bit-field 'bf'
// CHECK-NEXT: {{.*}}.c:24:33: note: bit-field is declared here
// CHECK-NEXT: {{.*}}.c:26:10: error: no member named 'nope' in 'R'
// CHECK-NEXT: {{.*}}.c:27:10: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:28:10: error: offsetof of incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:28:36: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:29:41: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:30:42: error: offsetof requires array type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:31:45: error: offsetof requires array type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:32:41: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:33:40: error: expected identifier
// CHECK-NEXT: {{.*}}.c:34:40: error: expected identifier
// CHECK-NEXT: {{.*}}.c:36:11: error: offsetof requires struct, union, or class type, 'struct R *' invalid
// CHECK-NEXT: {{.*}}.c:37:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:38:29: error: expected '(' after '__builtin_offsetof'
// CHECK-NEXT: {{.*}}.c:39:38: error: expected ','
// CHECK-NEXT: {{.*}}.c:40:41: error: expected ')'
// CHECK-NEXT: {{.*}}.c:40:29: note: to match this '('
// CHECK-NEXT: {{.*}}.c:41:30: error: expected a type
// CHECK-NEXT: {{.*}}.c:42:43: error: expected ']'
// CHECK-NEXT: {{.*}}.c:42:41: note: to match this '['
// CHECK-NEXT: {{.*}}.c:43:45: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:55:5: error: redefinition of 't1' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:45:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:16: error: redefinition of 't2' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:46:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:27: error: redefinition of 't3' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:47:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:38: error: redefinition of 't4' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:48:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:49: error: redefinition of 't5' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:49:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:60: error: redefinition of 't6' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:50:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:71: error: redefinition of 't7' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:51:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:82: error: redefinition of 't8' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:52:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:93: error: redefinition of 't9' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:53:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:56:5: error: redefinition of 't11' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:54:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:45: error: expected a type
// CHECK-NEXT: {{.*}}.c:58:11: error: type trait requires 2 arguments; have 1 argument
// CHECK-NEXT: {{.*}}.c:59:11: error: type trait requires 2 arguments; have 3 arguments
// CHECK-NEXT: {{.*}}.c:62:5: error: redefinition of 'c1' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:61:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:63:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{.*}}.c:64:52: error: invalid operands to binary expression ('struct V *' and 'double')
// CHECK-NEXT: {{.*}}.c:65:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{.*}}.c:66:36: error: expected ','
// CHECK-NEXT: {{.*}}.c:67:39: error: expected ')'
// CHECK-NEXT: {{.*}}.c:74:5: error: redefinition of 'k1' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:70:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:16: error: redefinition of 'k2' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:71:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:27: error: redefinition of 'k4' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:72:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:38: error: redefinition of 'x1' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:73:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:31: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:93:34: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:94:34: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:100:5: error: redefinition of 'h5' with a different type: 'int[1]' vs 'int[3]'
// CHECK-NEXT: {{.*}}.c:99:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:103:5: error: redefinition of 'h10' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:102:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:106:74: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_va_arg(*(VL *)0, int))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:106:53: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:107:17: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:108:52: error: expected ')'
// CHECK-NEXT: {{.*}}.c:108:19: note: to match this '('
// CHECK-NEXT: {{.*}}.c:108:1: warning: typedef requires a name
// CHECK-NEXT: {{.*}}.c:109:35: error: expected ','
// CHECK-NEXT: {{.*}}.c:109:36: error: expected a type
// CHECK-NEXT: {{.*}}.c:110:9: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:111:17: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:112:7: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:113:20: error: statement expression not allowed at file scope
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:21:16: error: static assertion failed due to requirement '__builtin_offsetof(struct S, c) == 32': 
// CHECK-NEXT: {{.*}}.c:21:48: note: expression evaluates to '28 == 32'
// CHECK-NEXT: {{.*}}.c:22:5: error: redefinition of 'o1' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:16: error: redefinition of 'o2' with a different type: 'int[1]' vs 'int[12]'
// CHECK-NEXT: {{.*}}.c:13:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:27: error: redefinition of 'o3' with a different type: 'int[1]' vs 'int[20]'
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:38: error: redefinition of 'o4' with a different type: 'int[1]' vs 'int[24]'
// CHECK-NEXT: {{.*}}.c:15:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:49: error: redefinition of 'o5' with a different type: 'int[1]' vs 'int[44]'
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:60: error: redefinition of 'o6' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:17:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:71: error: redefinition of 'o7' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:18:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:82: error: redefinition of 'o8' with a different type: 'int[1]' vs 'int[44]'
// CHECK-NEXT: {{.*}}.c:19:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:16: error: redefinition of 'oe' with a different type: 'int[1]' vs 'int[28]'
// CHECK-NEXT: {{.*}}.c:23:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:39: error: cannot compute offset of bit-field 'bf'
// CHECK-NEXT: {{.*}}.c:24:33: note: bit-field is declared here
// CHECK-NEXT: {{.*}}.c:26:10: error: no member named 'nope' in 'R'
// CHECK-NEXT: {{.*}}.c:27:10: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:28:10: error: offsetof of incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:28:36: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:29:41: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:30:42: error: offsetof requires array type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:31:45: error: offsetof requires array type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:32:41: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:33:40: error: expected identifier
// CHECK-NEXT: {{.*}}.c:34:40: error: expected identifier
// CHECK-NEXT: {{.*}}.c:36:11: error: offsetof requires struct, union, or class type, 'struct R *' invalid
// CHECK-NEXT: {{.*}}.c:37:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:38:29: error: expected '(' after '__builtin_offsetof'
// CHECK-NEXT: {{.*}}.c:39:38: error: expected ','
// CHECK-NEXT: {{.*}}.c:40:41: error: expected ')'
// CHECK-NEXT: {{.*}}.c:40:29: note: to match this '('
// CHECK-NEXT: {{.*}}.c:41:30: error: expected a type
// CHECK-NEXT: {{.*}}.c:42:43: error: expected ']'
// CHECK-NEXT: {{.*}}.c:42:41: note: to match this '['
// CHECK-NEXT: {{.*}}.c:43:45: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:55:5: error: redefinition of 't1' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:45:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:16: error: redefinition of 't2' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:46:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:27: error: redefinition of 't3' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:47:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:38: error: redefinition of 't4' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:48:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:49: error: redefinition of 't5' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:49:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:60: error: redefinition of 't6' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:50:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:71: error: redefinition of 't7' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:51:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:82: error: redefinition of 't8' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:52:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:93: error: redefinition of 't9' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:53:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:56:5: error: redefinition of 't11' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:54:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:45: error: expected a type
// CHECK-NEXT: {{.*}}.c:58:11: error: type trait requires 2 arguments; have 1 argument
// CHECK-NEXT: {{.*}}.c:59:11: error: type trait requires 2 arguments; have 3 arguments
// CHECK-NEXT: {{.*}}.c:62:5: error: redefinition of 'c1' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:61:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:63:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{.*}}.c:64:52: error: invalid operands to binary expression ('struct V *' and 'double')
// CHECK-NEXT: {{.*}}.c:65:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{.*}}.c:66:36: error: expected ','
// CHECK-NEXT: {{.*}}.c:67:39: error: expected ')'
// CHECK-NEXT: {{.*}}.c:74:5: error: redefinition of 'k1' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:70:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:16: error: redefinition of 'k2' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:71:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:27: error: redefinition of 'k4' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:72:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:38: error: redefinition of 'x1' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:73:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:31: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:93:34: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:94:34: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:100:5: error: redefinition of 'h5' with a different type: 'int[1]' vs 'int[3]'
// CHECK-NEXT: {{.*}}.c:99:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:103:5: error: redefinition of 'h10' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:102:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:106:74: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_va_arg(*(VL *)0, int))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:106:53: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:107:17: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:108:52: error: expected ')'
// CHECK-NEXT: {{.*}}.c:108:19: note: to match this '('
// CHECK-NEXT: {{.*}}.c:108:1: warning: typedef requires a name
// CHECK-NEXT: {{.*}}.c:109:35: error: expected ','
// CHECK-NEXT: {{.*}}.c:109:36: error: expected a type
// CHECK-NEXT: {{.*}}.c:110:9: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:111:17: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:112:7: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:113:20: error: statement expression not allowed at file scope
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:21:16: error: static assertion failed due to requirement '__builtin_offsetof(struct S, c) == 32': 
// CHECK-NEXT: {{.*}}.c:21:48: note: expression evaluates to '28 == 32'
// CHECK-NEXT: {{.*}}.c:22:5: error: redefinition of 'o1' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:16: error: redefinition of 'o2' with a different type: 'int[1]' vs 'int[12]'
// CHECK-NEXT: {{.*}}.c:13:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:27: error: redefinition of 'o3' with a different type: 'int[1]' vs 'int[20]'
// CHECK-NEXT: {{.*}}.c:14:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:38: error: redefinition of 'o4' with a different type: 'int[1]' vs 'int[24]'
// CHECK-NEXT: {{.*}}.c:15:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:49: error: redefinition of 'o5' with a different type: 'int[1]' vs 'int[44]'
// CHECK-NEXT: {{.*}}.c:16:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:60: error: redefinition of 'o6' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:17:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:71: error: redefinition of 'o7' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:18:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:82: error: redefinition of 'o8' with a different type: 'int[1]' vs 'int[44]'
// CHECK-NEXT: {{.*}}.c:19:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:16: error: redefinition of 'oe' with a different type: 'int[1]' vs 'int[28]'
// CHECK-NEXT: {{.*}}.c:23:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:39: error: cannot compute offset of bit-field 'bf'
// CHECK-NEXT: {{.*}}.c:24:33: note: bit-field is declared here
// CHECK-NEXT: {{.*}}.c:26:10: error: no member named 'nope' in 'R'
// CHECK-NEXT: {{.*}}.c:27:10: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:28:10: error: offsetof of incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:28:36: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:29:41: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:30:42: error: offsetof requires array type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:31:45: error: offsetof requires array type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:32:41: error: array subscript is not an integer
// CHECK-NEXT: {{.*}}.c:33:40: error: expected identifier
// CHECK-NEXT: {{.*}}.c:34:40: error: expected identifier
// CHECK-NEXT: {{.*}}.c:36:11: error: offsetof requires struct, union, or class type, 'struct R *' invalid
// CHECK-NEXT: {{.*}}.c:37:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{.*}}.c:38:29: error: expected '(' after '__builtin_offsetof'
// CHECK-NEXT: {{.*}}.c:39:38: error: expected ','
// CHECK-NEXT: {{.*}}.c:40:41: error: expected ')'
// CHECK-NEXT: {{.*}}.c:40:29: note: to match this '('
// CHECK-NEXT: {{.*}}.c:41:30: error: expected a type
// CHECK-NEXT: {{.*}}.c:42:43: error: expected ']'
// CHECK-NEXT: {{.*}}.c:42:41: note: to match this '['
// CHECK-NEXT: {{.*}}.c:43:45: error: offsetof requires struct, union, or class type, 'int' invalid
// CHECK-NEXT: {{.*}}.c:55:5: error: redefinition of 't1' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:45:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:16: error: redefinition of 't2' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:46:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:27: error: redefinition of 't3' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:47:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:38: error: redefinition of 't4' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:48:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:49: error: redefinition of 't5' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:49:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:60: error: redefinition of 't6' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:50:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:71: error: redefinition of 't7' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:51:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:82: error: redefinition of 't8' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:52:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:93: error: redefinition of 't9' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:53:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:56:5: error: redefinition of 't11' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:54:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:45: error: expected a type
// CHECK-NEXT: {{.*}}.c:58:11: error: type trait requires 2 arguments; have 1 argument
// CHECK-NEXT: {{.*}}.c:59:11: error: type trait requires 2 arguments; have 3 arguments
// CHECK-NEXT: {{.*}}.c:62:5: error: redefinition of 'c1' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:61:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:63:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{.*}}.c:64:52: error: invalid operands to binary expression ('struct V *' and 'double')
// CHECK-NEXT: {{.*}}.c:65:32: error: '__builtin_choose_expr' requires a constant expression
// CHECK-NEXT: {{.*}}.c:66:36: error: expected ','
// CHECK-NEXT: {{.*}}.c:67:39: error: expected ')'
// CHECK-NEXT: {{.*}}.c:74:5: error: redefinition of 'k1' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:70:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:16: error: redefinition of 'k2' with a different type: 'int[2]' vs 'int[1]'
// CHECK-NEXT: {{.*}}.c:71:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:27: error: redefinition of 'k4' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:72:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:74:38: error: redefinition of 'x1' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:73:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:92:31: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:93:34: error: too many arguments to function call, expected 1, have 2
// CHECK-NEXT: {{.*}}.c:94:34: error: too few arguments to function call, expected 1, have 0
// CHECK-NEXT: {{.*}}.c:100:5: error: redefinition of 'h5' with a different type: 'int[1]' vs 'int[3]'
// CHECK-NEXT: {{.*}}.c:99:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:103:5: error: redefinition of 'h10' with a different type: 'int[1]' vs 'int[2]'
// CHECK-NEXT: {{.*}}.c:102:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:106:74: error: typedef redefinition with different types ('struct Z' vs 'typeof (__builtin_va_arg(*(VL *)0, int))' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:106:53: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:107:34: error: first argument to 'va_arg' is of type 'int' and not 'va_list'
// CHECK-NEXT: {{.*}}.c:108:52: error: expected ')'
// CHECK-NEXT: {{.*}}.c:108:19: note: to match this '('
// CHECK-NEXT: {{.*}}.c:108:1: warning: typedef requires a name
// CHECK-NEXT: {{.*}}.c:109:35: error: expected ','
// CHECK-NEXT: {{.*}}.c:109:36: error: expected a type
// CHECK-NEXT: {{.*}}.c:110:9: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:111:17: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:112:7: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:113:20: error: statement expression not allowed at file scope
// CHECK-NEXT: {{^}}END{{$}}
