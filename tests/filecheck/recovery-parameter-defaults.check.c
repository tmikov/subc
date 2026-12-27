// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Default arguments, which C has not: the expression is parsed, the parameters after it are, and
// the function is invalid, so that its calls are not checked, as in Clang.
// clang-format off
struct S { int a; int b[3]; } s; int i; int cnt; double d; int f1(int);
int g01(int a = 1);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
int g02(int a = 1); int x02 = g02();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
int g03(int a = nope); int x03 = g03();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'nope'{{$}}
int g04(int b, int a = 1); int x04 = g04(1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: C does not support default arguments{{$}}
int g05(int b, int a = 1); int x05 = g05();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: C does not support default arguments{{$}}
int g06(int b, int a = 1); int x06 = g06(1, s);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: C does not support default arguments{{$}}
int g07(int a, int b = 1, int c); int x07 = g07(1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: C does not support default arguments{{$}}
int g08(int a, int b = 1, int c); int x08 = g08(1, 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: C does not support default arguments{{$}}
int g09(int a = 1, int b[a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
int g10(int a = 1, int b[a + s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
int g11(int *a = 1, __typeof__(a + s) b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: C does not support default arguments{{$}}
int g12(int a = 1, int b[a = s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
int g13(struct S a = 1, int b[a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: C does not support default arguments{{$}}
int g14(int a = a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
int g15(int a = a + s, int c);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: C does not support default arguments{{$}}
int g16(int = 1, int = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: C does not support default arguments{{$}}
int g17(int a = 1); int g17(int a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
int g18(int a); int g18(int a = 1); int x18 = g18();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: too few arguments to function call, single argument 'a' was not specified{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: 'g18' declared here{{$}}
int g19(int a = 1); int g19(double a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
int g20(int a = 1); int (*q20)(int) = g20; int (*r20)(double) = g20;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
int g21(int a = {1});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected expression{{$}}
int g22(int a = );
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected expression{{$}}
int g23(int a = 1, 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected parameter declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:8: note: to match this '('{{$}}
int g24(int a = 1 2, int b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: to match this '('{{$}}
int g25(int a = 1, ...); int x25 = g25();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
int g26(int a = 1 ...);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: C requires a comma prior to the ellipsis in a variadic function type{{$}}
int g27(int a = 1 ..., int b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: C requires a comma prior to the ellipsis in a variadic function type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:8: note: to match this '('{{$}}
int g28(int a = f1(1, 2), int b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-70]]:64: note: 'f1' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: error: C does not support default arguments{{$}}
int g29(int a = cid, int b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'cid'{{$}}
int g30(int a = cid + s, int b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'cid'{{$}}
int (*g31)(int a = 1); int x31 = g31();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: too few arguments to function call, expected 1, have 0{{$}}
typedef int G32(int a = 1); G32 *g32; int x32 = g32(); G32 h32; int y32 = h32();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:79: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:60: note: 'h32' declared here{{$}}
int g33(a = 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: C does not support default arguments{{$}}
int g34(void = 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: C does not support default arguments{{$}}
int g35(void a = 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: argument may not have 'void' type{{$}}
int g36(int a[] = {1});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
int g37(int a[] = 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: C does not support default arguments{{$}}
int g38(int a[nope] = 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: C does not support default arguments{{$}}
int g39(int a = 1; int b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:25: error: extraneous ')' before ';'{{$}}
int g40(int a = nope, int b[a]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'nope'{{$}}
int g41(int a = "abc");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
int g42(struct S a = 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: C does not support default arguments{{$}}
int g43(int a = 1, int a = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: redefinition of parameter 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:26: error: C does not support default arguments{{$}}
int g44(int a __attribute__((unused)) = 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: C does not support default arguments{{$}}
int g45(int a = 1 __attribute__((unused)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: to match this '('{{$}}
int g46(int a = i++, int b = f1());
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-124]]:64: note: 'f1' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:28: error: C does not support default arguments{{$}}
int g47(int a = (int){1}, int b = sizeof(struct NEW47 {int a;}));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: warning: declaration of 'struct NEW47' will not be visible outside of this function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: error: C does not support default arguments{{$}}
int g48(int a = 1, 2) { return a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected parameter declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:8: note: to match this '('{{$}}
int g49(int a = 1) { return a; } int x49 = g49();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
int g50(int a = 1) , h50; int x50 = h50 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int g51(int a = 1, b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
int g52(register int a = 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: C does not support default arguments{{$}}
int g53(static int a = 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: invalid storage class specifier in function declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: C does not support default arguments{{$}}
int g54(int *a = 1) __attribute__((nonnull(1))); int x54 = g54(0);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: C does not support default arguments{{$}}
int x55 = sizeof(int (*)(int a = 1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: C does not support default arguments{{$}}
int x56 = sizeof(int (*)(int = nope));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'nope'{{$}}
int g57(int a, int b = a = 2, int c = 1, int d[b]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: C does not support default arguments{{$}}
int g58(int a = __builtin_offsetof(struct S, b[nope]), int b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: use of undeclared identifier 'nope'{{$}}
int g59(int a = 1, struct S); int g59(int, int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
int g60(int a = ,, int b = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: expected parameter declarator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: error: C does not support default arguments{{$}}
int g61(int a = 1) int b;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected ';' after top level declarator{{$}}
int k01(int a = cntt, int b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'cntt'; did you mean 'cnt'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-170]]:45: note: 'cnt' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: error: C does not support default arguments{{$}}
int k03(int a = 1; int b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:25: error: extraneous ')' before ';'{{$}}
int k04(int a = (1; int b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:8: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:26: error: extraneous ')' before ';'{{$}}
int k05(int (*a)(int = 1) = 2, int b[(int[]){1, s + 1}]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
int k06(int a = sizeof(int (*)(int = 1, int = s + 1)), int b);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:15: error: C does not support default arguments{{$}}
struct K { int n[sizeof(int (*)(int = 1))]; } k07; int k08 = k07.n;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: C does not support default arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int[8]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: error: initializer element is not a compile-time constant{{$}}
// A name before an asm label is one, with an implicit `int`.
l01 __asm__("x");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
static l02 __asm__("y") = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
int l03(b __asm__("x"));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: to match this '('{{$}}
// The size of an array may be a compound literal whose bound is not known: its type is not.
int m01[(int[]){1, s + 1}];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
int m02[(int[]){s + 1}];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
int m03[(int[2]){1, s + 1}];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: size of array has non-integer type 'int[2]'{{$}}
int m04[(int[]){1, 1}];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: size of array has non-integer type 'int[2]'{{$}}
int m05(int a[(int[]){1, s + 1}], int b[(int[2]){1, s + 1}]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: size of array has non-integer type 'int[2]'{{$}}
struct M { int n[(int[]){1, s + 1}]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
// An array of a qualified type is not said to want a wide string.
const int n01[] = i; volatile unsigned n02[] = i; int n03[] = i; const char n04[] = i;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: array initializer must be an initializer list{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: array initializer must be an initializer list{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: array initializer must be an initializer list or wide string literal{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:77: error: array initializer must be an initializer list or string literal{{$}}
typedef const int CI; CI n05[] = i;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: array initializer must be an initializer list{{$}}
// CHECK-NEXT: {{^}}END{{$}}
