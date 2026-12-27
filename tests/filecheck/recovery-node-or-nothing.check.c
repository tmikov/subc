// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-dump-decls %s 2>&1 && echo END; } | awk '/^END/ || /^[^ ]+: (error|warning|note): /; /^[a-z]/ { v = $2 } /^  init / && v ~ /^[ab][0-9]/ { sub(/^  init /, ""); print v ": " $0 }' | %filecheck %s

// What an error leaves of an expression: a recovery expression, the expression that was meant, or
// nothing. The initializer that keeps one makes a definition (`aNNN`, declared once more), of which
// nothing is left does not; `+ s`, a structure, is an error only over an operand whose type is
// known (`bNNN`). All as Clang.
// clang-format off
int i, j; const int ci; int *p; double *dp; double d; char *cp; int arr[3];
struct S { int a; int b[3]; } s, *ps; struct I *pi; extern struct I inc; struct BF { int m : 3; } bf;
int f0(void); int f1(int); int f2(int, int); void fv(void); int fn(); int fvar(int, ...); int (*fp)(int);
__builtin_va_list ap; typedef int T;
__attribute__((overloadable)) int ov(int); __attribute__((overloadable)) int ov(int *);
__attribute__((overloadable)) int ow(int); __attribute__((overloadable)) double ow(double *);
int undecl_arr[nope];
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
// A recovery expression over the operands as written: the unary operators,
int a001 = *s; int a001 = 3; int b001 = *s + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: indirection requires pointer operand ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: redefinition of 'a001'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: indirection requires pointer operand ('struct S' invalid){{$}}
int a002 = -s; int a002 = 3; int b002 = -s + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: redefinition of 'a002'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: invalid argument type 'struct S' to unary expression{{$}}
int a003 = !s; int a003 = 3; int b003 = !s + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: redefinition of 'a003'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: invalid argument type 'struct S' to unary expression{{$}}
int a004 = ~d; int a004 = 3; int b004 = ~d + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid argument type 'double' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: redefinition of 'a004'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: invalid argument type 'double' to unary expression{{$}}
int a005 = +p; int a005 = 3; int b005 = +p + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid argument type 'int *' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: redefinition of 'a005'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: invalid argument type 'int *' to unary expression{{$}}
int a006 = &1; int a006 = 3; int b006 = &1 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: cannot take the address of an rvalue of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: redefinition of 'a006'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: cannot take the address of an rvalue of type 'int'{{$}}
int a007 = &i++; int a007 = 3; int b007 = &i++ + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: cannot take the address of an rvalue of type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: redefinition of 'a007'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: error: cannot take the address of an rvalue of type 'int'{{$}}
int a008 = &bf.m; int a008 = 3; int b008 = &bf.m + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: address of bit-field requested{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a008'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: error: address of bit-field requested{{$}}
int a009 = ++1; int a009 = 3; int b009 = ++1 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: redefinition of 'a009'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:42: error: expression is not assignable{{$}}
int a010 = s++; int a010 = 3; int b010 = s++ + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: cannot increment value of type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: redefinition of 'a010'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: error: cannot increment value of type 'struct S'{{$}}
int a011 = 1++; int a011 = 3; int b011 = 1++ + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: redefinition of 'a011'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: error: expression is not assignable{{$}}
int a012 = --ci; int a012 = 3; int b012 = --ci + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: cannot assign to variable 'ci' with const-qualified type 'const int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-66]]:21: note: variable 'ci' declared const here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: error: redefinition of 'a012'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:43: error: cannot assign to variable 'ci' with const-qualified type 'const int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-70]]:21: note: variable 'ci' declared const here{{$}}
// the binary operators,
int a013 = s + 1; int a013 = 3; int b013 = s + 1 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a013'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
int a014 = p + p; int a014 = 3; int b014 = p + p + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid operands to binary expression ('int *' and 'int *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a014'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: error: invalid operands to binary expression ('int *' and 'int *'){{$}}
int a015 = i % d; int a015 = 3; int b015 = i % d + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid operands to binary expression ('int' and 'double'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a015'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: error: invalid operands to binary expression ('int' and 'double'){{$}}
int a016 = s < 1; int a016 = 3; int b016 = (s < 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a016'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
int a017 = s && 1; int a017 = 3; int b017 = (s && 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: redefinition of 'a017'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: error: invalid operands to binary expression ('struct S' and 'int'){{$}}
int a018 = i << d; int a018 = 3; int b018 = (i << d) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid operands to binary expression ('int' and 'double'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: redefinition of 'a018'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: error: invalid operands to binary expression ('int' and 'double'){{$}}
int a019 = p & 1; int a019 = 3; int b019 = (p & 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid operands to binary expression ('int *' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a019'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: invalid operands to binary expression ('int *' and 'int'){{$}}
int a020 = p - dp; int a020 = 3; int b020 = p - dp + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: 'int *' and 'double *' are not pointers to compatible types{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: redefinition of 'a020'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: 'int *' and 'double *' are not pointers to compatible types{{$}}
// the assignments,
int a021 = 1 = 2; int a021 = 3; int b021 = (1 = 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a021'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: expression is not assignable{{$}}
int a022 = i = s; int a022 = 3; int b022 = (i = s) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: assigning to 'int' from incompatible type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a022'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: assigning to 'int' from incompatible type 'struct S'{{$}}
int a023 = s = 1; int a023 = 3; int b023 = (s = 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: assigning to 'struct S' from incompatible type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a023'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: assigning to 'struct S' from incompatible type 'int'{{$}}
int a024 = p = d; int a024 = 3; int b024 = (p = d) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: assigning to 'int *' from incompatible type 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a024'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: assigning to 'int *' from incompatible type 'double'{{$}}
int a025 = ci = 1; int a025 = 3; int b025 = (ci = 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: cannot assign to variable 'ci' with const-qualified type 'const int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-135]]:21: note: variable 'ci' declared const here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: error: redefinition of 'a025'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:49: error: cannot assign to variable 'ci' with const-qualified type 'const int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-139]]:21: note: variable 'ci' declared const here{{$}}
int a026 = i += s; int a026 = 3; int b026 = (i += s) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: redefinition of 'a026'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a027 = 1 += 2; int a027 = 3; int b027 = (1 += 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: redefinition of 'a027'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: error: expression is not assignable{{$}}
int a028 = ci += 1; int a028 = 3; int b028 = (ci += 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: cannot assign to variable 'ci' with const-qualified type 'const int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-152]]:21: note: variable 'ci' declared const here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: error: redefinition of 'a028'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:50: error: cannot assign to variable 'ci' with const-qualified type 'const int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-156]]:21: note: variable 'ci' declared const here{{$}}
int a029 = p *= 2; int a029 = 3; int b029 = (p *= 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: invalid operands to binary expression ('int *' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: redefinition of 'a029'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: error: invalid operands to binary expression ('int *' and 'int'){{$}}
// the conditional operators,
int a030 = s ? 1 : 2; int a030 = 3; int b030 = (s ? 1 : 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: used type 'struct S' where arithmetic or pointer type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: redefinition of 'a030'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: error: used type 'struct S' where arithmetic or pointer type is required{{$}}
int a031 = i ? s : 1; int a031 = 3; int b031 = (i ? s : 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: incompatible operand types ('struct S' and 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: redefinition of 'a031'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: error: incompatible operand types ('struct S' and 'int'){{$}}
int a032 = i ? p : d; int a032 = 3; int b032 = (i ? p : d) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: incompatible operand types ('int *' and 'double'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: redefinition of 'a032'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:51: error: incompatible operand types ('int *' and 'double'){{$}}
int a033 = s ?: 1; int a033 = 3; int b033 = (s ?: 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: used type 'struct S' where arithmetic or pointer type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: redefinition of 'a033'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: error: used type 'struct S' where arithmetic or pointer type is required{{$}}
// the calls (one with an argument of which nothing is left leaves nothing),
int a034 = f1(); int a034 = 3; int b034 = f1() + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-184]]:19: note: 'f1' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: error: redefinition of 'a034'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:46: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-188]]:19: note: 'f1' declared here{{$}}
int a035 = f1(1, 2); int a035 = 3; int b035 = f1(1, 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-191]]:19: note: 'f1' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: error: redefinition of 'a035'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:53: error: too many arguments to function call, expected 1, have 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-195]]:19: note: 'f1' declared here{{$}}
int a036 = f1(s); int a036 = 3; int b036 = f1(s) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: passing 'struct S' to parameter of incompatible type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-198]]:25: note: passing argument to parameter here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: error: redefinition of 'a036'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:47: error: passing 'struct S' to parameter of incompatible type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-202]]:25: note: passing argument to parameter here{{$}}
int a037 = fvar(); int a037 = 3; int b037 = fvar() + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: too few arguments to function call, expected at least 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-205]]:75: note: 'fvar' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: error: redefinition of 'a037'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:50: error: too few arguments to function call, expected at least 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-209]]:75: note: 'fvar' declared here{{$}}
int a038 = i(1); int a038 = 3; int b038 = i(1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: called object type 'int' is not a function or function pointer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: redefinition of 'a038'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: error: called object type 'int' is not a function or function pointer{{$}}
int a039 = fn(fv()); int a039 = 3; int b039 = fn(fv()) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: warning: passing arguments to 'fn' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: argument type 'void' is incomplete{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: error: redefinition of 'a039'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:49: warning: passing arguments to 'fn' without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:50: error: argument type 'void' is incomplete{{$}}
int a040 = f1(1, 2, i[1]); int a040 = 3; int b040 = f1(1, 2, i[1]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: error: subscripted value is not an array, pointer, or vector{{$}}
// the members,
int a041 = s.c; int a041 = 3; int b041 = s.c + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: no member named 'c' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: redefinition of 'a041'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: error: no member named 'c' in 'struct S'{{$}}
int a042 = i.a; int a042 = 3; int b042 = i.a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: member reference base type 'int' is not a structure or union{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: redefinition of 'a042'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: error: member reference base type 'int' is not a structure or union{{$}}
int a043 = p.a; int a043 = 3; int b043 = p.a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: member reference base type 'int *' is not a structure or union{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: redefinition of 'a043'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: error: member reference base type 'int *' is not a structure or union{{$}}
int a044 = ps->c; int a044 = 3; int b044 = ps->c + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: no member named 'c' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a044'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: error: no member named 'c' in 'struct S'{{$}}
int a045 = i->a; int a045 = 3; int b045 = i->a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: member reference type 'int' is not a pointer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: redefinition of 'a045'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: error: member reference type 'int' is not a pointer{{$}}
int a046 = pi->a; int a046 = 3; int b046 = pi->a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: incomplete definition of type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-254]]:46: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: error: redefinition of 'a046'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:46: error: incomplete definition of type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-258]]:46: note: forward declaration of 'struct I'{{$}}
int a047 = inc.a; int a047 = 3; int b047 = inc.a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: incomplete definition of type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-261]]:46: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: error: redefinition of 'a047'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:47: error: incomplete definition of type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-265]]:46: note: forward declaration of 'struct I'{{$}}
int a048 = f0.a; int a048 = 3; int b048 = f0.a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: member reference base type 'int (void)' is not a structure or union{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: redefinition of 'a048'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: error: member reference base type 'int (void)' is not a structure or union{{$}}
// the builtins that sema checks,
int a049 = __atomic_load_n(i, 0); int a049 = 3; int b049 = __atomic_load_n(i, 0) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: address argument to atomic builtin must be a pointer ('int' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: redefinition of 'a049'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:60: error: address argument to atomic builtin must be a pointer ('int' invalid){{$}}
int a050 = __builtin_bswap16(s); int a050 = 3; int b050 = __builtin_bswap16(s) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: passing 'struct S' to parameter of incompatible type 'unsigned short'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: redefinition of 'a050'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:77: error: passing 'struct S' to parameter of incompatible type 'unsigned short'{{$}}
int a051 = __builtin_expect(1); int a051 = 3; int b051 = __builtin_expect(1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: too few arguments to function call, expected 2, have 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: redefinition of 'a051'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:76: error: too few arguments to function call, expected 2, have 1{{$}}
int a052 = __c11_atomic_load(p, 0); int a052 = 3; int b052 = __c11_atomic_load(p, 0) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: address argument to atomic operation must be a pointer to _Atomic type ('int *' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: redefinition of 'a052'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: error: address argument to atomic operation must be a pointer to _Atomic type ('int *' invalid){{$}}
int a053 = __sync_fetch_and_add(i, 1); int a053 = 3; int b053 = __sync_fetch_and_add(i, 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: address argument to atomic builtin must be a pointer ('int' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: redefinition of 'a053'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:65: error: address argument to atomic builtin must be a pointer ('int' invalid){{$}}
int a054 = __builtin_constant_p(); int a054 = 3; int b054 = __builtin_constant_p() + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: redefinition of 'a054'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:82: error: too few arguments to function call, expected 1, have 0{{$}}
// and one without children: a use of an invalid declaration, an undeclared identifier, a typedef
// name where an expression ends.
int a055 = undecl_arr; int a055 = 3; int b055 = undecl_arr + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: redefinition of 'a055'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
int a056 = nope; int a056 = 3; int b056 = nope + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: redefinition of 'a056'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: error: use of undeclared identifier 'nope'{{$}}
int a057 = T; int a057 = 3; int b057 = T + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: unexpected type name 'T': expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: redefinition of 'a057'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:40: error: unexpected type name 'T': expected expression{{$}}
int a058 = -T; int a058 = 3; int b058 = -T + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: unexpected type name 'T': expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: redefinition of 'a058'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:42: error: unexpected type name 'T': expected expression{{$}}
int a059 = f1(T); int a059 = 3; int b059 = f1(T) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: unexpected type name 'T': expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a059'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: unexpected type name 'T': expected expression{{$}}
int a060 = T + 1; int a060 = 3; int b060 = T + 1 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: unexpected type name 'T': expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a060'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: error: unexpected type name 'T': expected expression{{$}}
// The recovery expression of a call of functions that all return `int`, none of which fits, or two
// equally, has that type; not one of functions that return different ones, nor another use of them.
// (Clang gives the candidates in the opposite order.)
int a061 = ov(s); int a061 = 3; int b061 = ov(s) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: no matching function for call to 'ov'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-334]]:35: note: candidate function not viable: no known conversion from 'struct S' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-335]]:78: note: candidate function not viable: no known conversion from 'struct S' to 'int *' for 1st argument; take the address of the argument with &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:23: error: redefinition of 'a061'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:44: error: no matching function for call to 'ov'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-339]]:35: note: candidate function not viable: no known conversion from 'struct S' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-340]]:78: note: candidate function not viable: no known conversion from 'struct S' to 'int *' for 1st argument; take the address of the argument with &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:50: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a062 = ov(1, 2); int a062 = 3; int b062 = ov(1, 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: no matching function for call to 'ov'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-344]]:78: note: candidate function not viable: requires 1 argument, but 2 were provided{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-345]]:35: note: candidate function not viable: requires 1 argument, but 2 were provided{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:26: error: redefinition of 'a062'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:47: error: no matching function for call to 'ov'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-349]]:78: note: candidate function not viable: requires 1 argument, but 2 were provided{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-350]]:35: note: candidate function not viable: requires 1 argument, but 2 were provided{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:56: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a063 = ow(s); int a063 = 3; int b063 = ow(s) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: no matching function for call to 'ow'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-353]]:35: note: candidate function not viable: no known conversion from 'struct S' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-354]]:81: note: candidate function not viable: no known conversion from 'struct S' to 'double *' for 1st argument; take the address of the argument with &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:23: error: redefinition of 'a063'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:44: error: no matching function for call to 'ow'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-358]]:35: note: candidate function not viable: no known conversion from 'struct S' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-359]]:81: note: candidate function not viable: no known conversion from 'struct S' to 'double *' for 1st argument; take the address of the argument with &{{$}}
int a064 = ov(dp); int a064 = 3; int b064 = ov(dp) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: warning: incompatible pointer types passing 'double *' to parameter of type 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-363]]:86: note: passing argument to parameter here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: error: redefinition of 'a064'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:48: warning: incompatible pointer types passing 'double *' to parameter of type 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-368]]:86: note: passing argument to parameter here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:52: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a065 = ov; int a065 = 3; int b065 = ov + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: initializing 'int' with an expression of incompatible type '<overloaded function type>'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-372]]:78: note: candidate function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-373]]:35: note: candidate function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:20: error: redefinition of 'a065'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:41: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-377]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-378]]:35: note: possible target for call{{$}}
int a066 = &ov; int a066 = 3; int b066 = &ov + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: initializing 'int' with an expression of incompatible type '<overloaded function type>'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-381]]:78: note: candidate function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-382]]:35: note: candidate function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:21: error: redefinition of 'a066'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:42: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-386]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-387]]:35: note: possible target for call{{$}}
int a067 = ov + 1; int a067 = 3; int b067 = ov + 1 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-390]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-391]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: error: redefinition of 'a067'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:45: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-395]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-396]]:35: note: possible target for call{{$}}
// Nothing is left: syntax errors, subscripts, casts, `sizeof` and `_Alignof`, `_Generic`, the
// builtins that are keywords, compound literals, malformed constants; nor of what is around them.
int a068 = (); int a068 = 3; int b068 = () + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expected expression{{$}}
int a069 = (1 + ); int a069 = 3; int b069 = (1 + ) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: expected expression{{$}}
int a070 = (1 + i[1]); int a070 = 3; int b070 = (1 + i[1]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: subscripted value is not an array, pointer, or vector{{$}}
int a071 = i[1]; int a071 = 3; int b071 = i[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: subscripted value is not an array, pointer, or vector{{$}}
int a072 = p[s]; int a072 = 3; int b072 = p[s] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: array subscript is not an integer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: array subscript is not an integer{{$}}
int a073 = pi[1]; int a073 = 3; int b073 = pi[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: subscript of pointer to incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-419]]:46: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: error: subscript of pointer to incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-421]]:46: note: forward declaration of 'struct I'{{$}}
int a074 = s[1]; int a074 = 3; int b074 = s[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: subscripted value is not an array, pointer, or vector{{$}}
int a075 = fp[1]; int a075 = 3; int b075 = fp[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: subscript of pointer to function type 'int (int)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: subscript of pointer to function type 'int (int)'{{$}}
int a076 = f0[1]; int a076 = 3; int b076 = f0[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: subscript of pointer to function type 'int (void)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: subscript of pointer to function type 'int (void)'{{$}}
int a077 = (struct S)1; int a077 = 3; int b077 = (struct S)1 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: used type 'struct S' where arithmetic or pointer type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: used type 'struct S' where arithmetic or pointer type is required{{$}}
int a078 = (int)s; int a078 = 3; int b078 = (int)s + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: operand of type 'struct S' where arithmetic or pointer type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: operand of type 'struct S' where arithmetic or pointer type is required{{$}}
int a079 = (int *)d; int a079 = 3; int b079 = (int *)d + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: operand of type 'double' cannot be cast to a pointer type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: operand of type 'double' cannot be cast to a pointer type{{$}}
int a080 = (double)p; int a080 = 3; int b080 = (double)p + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: pointer cannot be cast to type 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: pointer cannot be cast to type 'double'{{$}}
int a081 = (struct I)1; int a081 = 3; int b081 = (struct I)1 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: cast to incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-445]]:46: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: error: cast to incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-447]]:46: note: forward declaration of 'struct I'{{$}}
int a082 = (int[3])p; int a082 = 3; int b082 = (int[3])p + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: used type 'int[3]' where arithmetic or pointer type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: used type 'int[3]' where arithmetic or pointer type is required{{$}}
int a083 = (nopetype)1; int a083 = 3; int b083 = (nopetype)1 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: use of undeclared identifier 'nopetype'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: use of undeclared identifier 'nopetype'{{$}}
int a084 = sizeof(struct I); int a084 = 3; int b084 = sizeof(struct I) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid application of 'sizeof' to an incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-456]]:46: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: invalid application of 'sizeof' to an incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-458]]:46: note: forward declaration of 'struct I'{{$}}
int a085 = sizeof(bf.m); int a085 = 3; int b085 = sizeof(bf.m) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid application of 'sizeof' to bit-field{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: error: invalid application of 'sizeof' to bit-field{{$}}
int a086 = _Alignof(struct I); int a086 = 3; int b086 = _Alignof(struct I) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid application of 'alignof' to an incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-464]]:46: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:57: error: invalid application of 'alignof' to an incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-466]]:46: note: forward declaration of 'struct I'{{$}}
int a087 = sizeof bf.m; int a087 = 3; int b087 = sizeof bf.m + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: invalid application of 'sizeof' to bit-field{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: error: invalid application of 'sizeof' to bit-field{{$}}
int a088 = _Alignof(inc); int a088 = 3; int b088 = _Alignof(inc) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: invalid application of 'alignof' to an incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-473]]:46: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:52: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:60: error: invalid application of 'alignof' to an incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-476]]:46: note: forward declaration of 'struct I'{{$}}
int a089 = _Generic(1, double: 1); int a089 = 3; int b089 = _Generic(1, double: 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: controlling expression type 'int' not compatible with any generic association type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:70: error: controlling expression type 'int' not compatible with any generic association type{{$}}
int a090 = _Generic(1, int: 1, int: 2); int a090 = 3; int b090 = _Generic(1, int: 1, int: 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: type 'int' in generic association compatible with previously specified type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: compatible type 'int' specified here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:86: error: type 'int' in generic association compatible with previously specified type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:78: note: compatible type 'int' specified here{{$}}
int a091 = _Generic(1, struct I: 1, default: 2); int a091 = 3; int b091 = _Generic(1, struct I: 1, default: 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: type 'struct I' in generic association incomplete{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:87: error: type 'struct I' in generic association incomplete{{$}}
int a092 = _Generic(1, int: ); int a092 = 3; int b092 = _Generic(1, int: ) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:74: error: expected expression{{$}}
int a093 = _Generic(1, int[-1]: 1, default: 2); int a093 = 3; int b093 = _Generic(1, int[-1]: 1, default: 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:90: error: array size is negative{{$}}
int a094 = __builtin_choose_expr(i, 1, 2); int a094 = 3; int b094 = __builtin_choose_expr(i, 1, 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: '__builtin_choose_expr' requires a constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:91: error: '__builtin_choose_expr' requires a constant expression{{$}}
int a095 = __builtin_offsetof(struct S, zz); int a095 = 3; int b095 = __builtin_offsetof(struct S, zz) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: no member named 'zz' in 'S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:71: error: no member named 'zz' in 'S'{{$}}
int a096 = __builtin_offsetof(int, a); int a096 = 3; int b096 = __builtin_offsetof(int, a) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: offsetof requires struct, union, or class type, 'int' invalid{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: error: offsetof requires struct, union, or class type, 'int' invalid{{$}}
int a097 = __builtin_offsetof(struct S, b[d]); int a097 = 3; int b097 = __builtin_offsetof(struct S, b[d]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: array subscript is not an integer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:104: error: array subscript is not an integer{{$}}
int a098 = __builtin_offsetof(struct S, a[1]); int a098 = 3; int b098 = __builtin_offsetof(struct S, a[1]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: offsetof requires array type, 'int' invalid{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:105: error: offsetof requires array type, 'int' invalid{{$}}
int a099 = __builtin_offsetof(struct BF, m); int a099 = 3; int b099 = __builtin_offsetof(struct BF, m) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: cannot compute offset of bit-field 'm'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-511]]:90: note: bit-field is declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:101: error: cannot compute offset of bit-field 'm'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-513]]:90: note: bit-field is declared here{{$}}
int a100 = __builtin_offsetof(struct S, ); int a100 = 3; int b100 = __builtin_offsetof(struct S, ) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:98: error: expected identifier{{$}}
int a101 = __builtin_offsetof(struct I, a); int a101 = 3; int b101 = __builtin_offsetof(struct I, a) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: offsetof of incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-519]]:46: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: error: offsetof of incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-521]]:46: note: forward declaration of 'struct I'{{$}}
int a102 = __builtin_va_arg(1, int); int a102 = 3; int b102 = __builtin_va_arg(1, int) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: first argument to 'va_arg' is of type 'int' and not 'va_list'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:80: error: first argument to 'va_arg' is of type 'int' and not 'va_list'{{$}}
int a103 = __builtin_va_arg(ap, struct I); int a103 = 3; int b103 = __builtin_va_arg(ap, struct I) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: second argument to 'va_arg' is of incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-527]]:46: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:90: error: second argument to 'va_arg' is of incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-529]]:46: note: forward declaration of 'struct I'{{$}}
int a104 = __builtin_va_arg(ap, ); int a104 = 3; int b104 = __builtin_va_arg(ap, ) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expected a type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:82: error: expected a type{{$}}
int a105 = __builtin_types_compatible_p(int, int[-1]); int a105 = 3; int b105 = __builtin_types_compatible_p(int, int[-1]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:119: error: array size is negative{{$}}
int a106 = __builtin_types_compatible_p(int); int a106 = 3; int b106 = __builtin_types_compatible_p(int) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: type trait requires 2 arguments; have 1 argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:72: error: type trait requires 2 arguments; have 1 argument{{$}}
int a107 = (int){s}; int a107 = 3; int b107 = (int){s} + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
int a108 = (struct S){.zz = 1}; int a108 = 3; int b108 = ((struct S){.zz = 1}) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: field designator 'zz' does not refer to any field in type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:71: error: field designator 'zz' does not refer to any field in type 'struct S'{{$}}
int a109 = (struct I){1}; int a109 = 3; int b109 = (struct I){1} + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: variable has incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-547]]:46: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: variable has incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-549]]:46: note: forward declaration of 'struct I'{{$}}
int a110 = (int[]){[-1] = 1}; int a110 = 3; int b110 = ((int[]){[-1] = 1}) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: array designator value '-1' is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:66: error: array designator value '-1' is negative{{$}}
int a111 = (int){.a = 1}; int a111 = 3; int b111 = ((int){.a = 1}) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: initialization of non-aggregate type 'int' with a designated initializer list{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: initialization of non-aggregate type 'int' with a designated initializer list{{$}}
// (The texts of these four are subc's own.)
int a112 = 09; int a112 = 3; int b112 = 09 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid octal constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: invalid octal constant{{$}}
int a113 = 0x; int a113 = 3; int b113 = 0x + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid hex constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: invalid hex constant{{$}}
int a114 = 1.5x; int a114 = 3; int b114 = 1.5x + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid floating-point constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: invalid floating-point constant{{$}}
int a115 = ''; int a115 = 3; int b115 = '' + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: empty character constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: empty character constant{{$}}
int a116 = L"a" u"b"; int a116 = 3; int b116 = L"a" u"b" + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: unsupported non-standard concatenation of string literals{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: unsupported non-standard concatenation of string literals{{$}}
int a117 = ({ 1; }); int a117 = 3; int b117 = ({ 1; }) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: statement expression not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: statement expression not allowed at file scope{{$}}
int a118 = 1 + i[1]; int a118 = 3; int b118 = 1 + i[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: subscripted value is not an array, pointer, or vector{{$}}
int a119 = f2(1 = 2, i[1]); int a119 = 3; int b119 = f2(1 = 2, i[1]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:59: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:65: error: subscripted value is not an array, pointer, or vector{{$}}
int a120 = s.zz + i[1]; int a120 = 3; int b120 = s.zz + i[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: no member named 'zz' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: no member named 'zz' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:58: error: subscripted value is not an array, pointer, or vector{{$}}
int a121 = (int)i[1]; int a121 = 3; int b121 = (int)i[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: subscripted value is not an array, pointer, or vector{{$}}
int a122 = i[1] + s.zz; int a122 = 3; int b122 = i[1] + s.zz + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: no member named 'zz' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:59: error: no member named 'zz' in 'struct S'{{$}}
int a123 = i[1] ? 1 = 2 : s.zz; int a123 = 3; int b123 = (i[1] ? 1 = 2 : s.zz) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: no member named 'zz' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:60: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:68: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:76: error: no member named 'zz' in 'struct S'{{$}}
int a124 = -i[1]; int a124 = 3; int b124 = -i[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: subscripted value is not an array, pointer, or vector{{$}}
int a125 = i[1].a; int a125 = 3; int b125 = i[1].a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: subscripted value is not an array, pointer, or vector{{$}}
int a126 = i[1]++; int a126 = 3; int b126 = i[1]++ + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: subscripted value is not an array, pointer, or vector{{$}}
int a127 = i[1] = 1; int a127 = 3; int b127 = (i[1] = 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: subscripted value is not an array, pointer, or vector{{$}}
int a128 = f1(i[1]); int a128 = 3; int b128 = f1(i[1]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: subscripted value is not an array, pointer, or vector{{$}}
int a129 = i ? i[1] : 1; int a129 = 3; int b129 = (i ? i[1] : 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: error: subscripted value is not an array, pointer, or vector{{$}}
int a130 = i ?: i[1]; int a130 = 3; int b130 = (i ?: i[1]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: subscripted value is not an array, pointer, or vector{{$}}
int a131 = _Generic(i[1], int: 1); int a131 = 3; int b131 = _Generic(i[1], int: 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:71: error: subscripted value is not an array, pointer, or vector{{$}}
int a132 = _Generic(1, int: 1, default: i[1]); int a132 = 3; int b132 = _Generic(1, int: 1, default: i[1]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:103: error: subscripted value is not an array, pointer, or vector{{$}}
int a133 = sizeof(i[1]); int a133 = 3; int b133 = sizeof(i[1]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: error: subscripted value is not an array, pointer, or vector{{$}}
int a134 = sizeof i[1]; int a134 = 3; int b134 = sizeof i[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: error: subscripted value is not an array, pointer, or vector{{$}}
int a135 = (i[1]); int a135 = 3; int b135 = (i[1]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: subscripted value is not an array, pointer, or vector{{$}}
int a136 = arr[i[1]]; int a136 = 3; int b136 = arr[i[1]] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: subscripted value is not an array, pointer, or vector{{$}}
int a137 = __builtin_choose_expr(1, 1, i[1]); int a137 = 3; int b137 = __builtin_choose_expr(1, 1, i[1]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:101: error: subscripted value is not an array, pointer, or vector{{$}}
int a138 = (int){i[1]}; int a138 = 3; int b138 = (int){i[1]} + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: error: subscripted value is not an array, pointer, or vector{{$}}
int a139 = __builtin_offsetof(struct S, b[i[1]]); int a139 = 3; int b139 = __builtin_offsetof(struct S, b[i[1]]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:108: error: subscripted value is not an array, pointer, or vector{{$}}
int a140 = __builtin_va_arg(i[1], int); int a140 = 3; int b140 = __builtin_va_arg(i[1], int) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:84: error: subscripted value is not an array, pointer, or vector{{$}}
int a141 = &i[1]; int a141 = 3; int b141 = &i[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: subscripted value is not an array, pointer, or vector{{$}}
int a142 = *i[1]; int a142 = 3; int b142 = *i[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: subscripted value is not an array, pointer, or vector{{$}}
int a143 = __builtin_constant_p(i[1]); int a143 = 3; int b143 = __builtin_constant_p(i[1]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:87: error: subscripted value is not an array, pointer, or vector{{$}}
int a144 = i[1](1); int a144 = 3; int b144 = i[1](1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: subscripted value is not an array, pointer, or vector{{$}}
// Of an undeclared identifier: nothing of the innermost parentheses, operand of a cast, subscript,
// control or association of `_Generic` or element of a list it is in, and nothing around that; a
// recovery expression elsewhere. (Clang reports it at the end of these, after the errors to its
// right; subc where it stands.)
int a145 = (nope); int a145 = 3; int b145 = (nope) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: use of undeclared identifier 'nope'{{$}}
int a146 = (int)nope; int a146 = 3; int b146 = (int)nope + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: use of undeclared identifier 'nope'{{$}}
int a147 = (int)-nope; int a147 = 3; int b147 = (int)-nope + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: use of undeclared identifier 'nope'{{$}}
int a148 = sizeof(nope); int a148 = 3; int b148 = sizeof(nope) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: error: use of undeclared identifier 'nope'{{$}}
int a149 = sizeof (nope)[1]; int a149 = 3; int b149 = sizeof (nope)[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: error: use of undeclared identifier 'nope'{{$}}
int a150 = nope[1]; int a150 = 3; int b150 = nope[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: use of undeclared identifier 'nope'{{$}}
int a151 = arr[nope]; int a151 = 3; int b151 = arr[nope] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: use of undeclared identifier 'nope'{{$}}
int a152 = _Generic(nope, int: 1); int a152 = 3; int b152 = _Generic(nope, int: 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:70: error: use of undeclared identifier 'nope'{{$}}
int a153 = _Generic(1, int: nope); int a153 = 3; int b153 = _Generic(1, int: nope) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:78: error: use of undeclared identifier 'nope'{{$}}
int a154 = _Generic(1, int: 1, default: nope); int a154 = 3; int b154 = _Generic(1, int: 1, default: nope) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:102: error: use of undeclared identifier 'nope'{{$}}
int a155 = (int){nope}; int a155 = 3; int b155 = (int){nope} + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: use of undeclared identifier 'nope'{{$}}
int a156 = (nope + 1); int a156 = 3; int b156 = (nope + 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: use of undeclared identifier 'nope'{{$}}
int a157 = (f1(nope, 2)); int a157 = 3; int b157 = (f1(nope, 2)) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: use of undeclared identifier 'nope'{{$}}
int a158 = (i = nope); int a158 = 3; int b158 = (i = nope) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: use of undeclared identifier 'nope'{{$}}
int a159 = (-s + nope); int a159 = 3; int b159 = (-s + nope) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:56: error: use of undeclared identifier 'nope'{{$}}
int a160 = sizeof(nope + 1); int a160 = 3; int b160 = sizeof(nope + 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: error: use of undeclared identifier 'nope'{{$}}
int a161 = (int)f1(nope); int a161 = 3; int b161 = (int)f1(nope) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: error: use of undeclared identifier 'nope'{{$}}
int a162 = arr[f1(nope)]; int a162 = 3; int b162 = arr[f1(nope)] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: error: use of undeclared identifier 'nope'{{$}}
int a163 = f1(nope)[1]; int a163 = 3; int b163 = f1(nope)[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: use of undeclared identifier 'nope'{{$}}
int a164 = ((nope + 1)); int a164 = 3; int b164 = ((nope + 1)) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: use of undeclared identifier 'nope'{{$}}
int a165 = f1((nope)); int a165 = 3; int b165 = f1((nope)) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: use of undeclared identifier 'nope'{{$}}
int a166 = (int)nope + 1; int a166 = 3; int b166 = (int)nope + 1 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: error: use of undeclared identifier 'nope'{{$}}
int a167 = nope + 1; int a167 = 3; int b167 = nope + 1 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: redefinition of 'a167'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: use of undeclared identifier 'nope'{{$}}
int a168 = f1(nope + 1); int a168 = 3; int b168 = f1(nope + 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: redefinition of 'a168'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:54: error: use of undeclared identifier 'nope'{{$}}
int a169 = sizeof -nope; int a169 = 3; int b169 = sizeof -nope + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: redefinition of 'a169'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:59: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:64: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
int a170 = i ? nope : s; int a170 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: redefinition of 'a170'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int a171 = i = nope; int a171 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: redefinition of 'a171'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int a172 = nope.a; int a172 = 3; int b172 = nope.a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: redefinition of 'a172'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: error: use of undeclared identifier 'nope'{{$}}
int a173 = f1(nope); int a173 = 3; int b173 = f1(nope) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: redefinition of 'a173'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: error: use of undeclared identifier 'nope'{{$}}
int a174 = f1(1)(nope); int a174 = 3; int b174 = f1(1)(nope) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: redefinition of 'a174'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:56: error: use of undeclared identifier 'nope'{{$}}
int a175 = nope ? 1 : 2; int a175 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: redefinition of 'a175'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int a176 = nope ?: 1; int a176 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: redefinition of 'a176'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int a177 = -nope; int a177 = 3; int b177 = -nope + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a177'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: error: use of undeclared identifier 'nope'{{$}}
int a178 = &nope; int a178 = 3; int b178 = &nope + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: redefinition of 'a178'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: error: use of undeclared identifier 'nope'{{$}}
int a179 = nope++; int a179 = 3; int b179 = nope++ + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: redefinition of 'a179'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: error: use of undeclared identifier 'nope'{{$}}
int a180 = nope->a; int a180 = 3; int b180 = nope->a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: redefinition of 'a180'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: error: use of undeclared identifier 'nope'{{$}}
int a181 = f1(nope, nope2); int a181 = 3; int b181 = f1(nope, nope2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: use of undeclared identifier 'nope2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: error: redefinition of 'a181'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:57: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:63: error: use of undeclared identifier 'nope2'{{$}}
int a182 = (nope, nope2); int a182 = 3; int b182 = (nope, nope2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: use of undeclared identifier 'nope2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:59: error: use of undeclared identifier 'nope2'{{$}}
int a183 = nope + nope2; int a183 = 3; int b183 = nope + nope2 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: use of undeclared identifier 'nope2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: error: redefinition of 'a183'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:51: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:58: error: use of undeclared identifier 'nope2'{{$}}
int a184 = nope2 + (nope); int a184 = 3; int b184 = nope2 + (nope) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nope2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: error: use of undeclared identifier 'nope2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: error: use of undeclared identifier 'nope'{{$}}
int a185 = f1(nope) + (1 = 2); int a185 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: error: redefinition of 'a185'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
int a186 = nope + (1 = 2); int a186 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: error: redefinition of 'a186'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
int a187 = sizeof nope; int a187 = 3; int b187 = sizeof nope + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: redefinition of 'a187'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:62: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
int a188 = _Alignof nope; int a188 = 3; int b188 = _Alignof nope + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: redefinition of 'a188'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:61: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:52: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:66: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
int a189 = __builtin_choose_expr(1, nope, 2); int a189 = 3; int b189 = __builtin_choose_expr(1, nope, 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: redefinition of 'a189'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:97: error: use of undeclared identifier 'nope'{{$}}
int a190 = __builtin_choose_expr(nope, 1, 2); int a190 = 3; int b190 = __builtin_choose_expr(nope, 1, 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: redefinition of 'a190'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:94: error: use of undeclared identifier 'nope'{{$}}
int a191 = __builtin_choose_expr(1, 2, nope); int a191 = 3; int b191 = __builtin_choose_expr(1, 2, nope) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: redefinition of 'a191'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:100: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:106: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a192 = __builtin_expect(nope, 1); int a192 = 3; int b192 = __builtin_expect(nope, 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: redefinition of 'a192'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:81: error: use of undeclared identifier 'nope'{{$}}
int a193 = __builtin_offsetof(struct S, b[nope]); int a193 = 3; int b193 = __builtin_offsetof(struct S, b[nope]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: redefinition of 'a193'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:107: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:114: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
int a194 = __builtin_offsetof(struct S, b[nope + 1]); int a194 = 3; int b194 = __builtin_offsetof(struct S, b[nope + 1]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: error: redefinition of 'a194'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:111: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:122: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
int a195 = __builtin_va_arg(nope, int); int a195 = 3; int b195 = __builtin_va_arg(nope, int) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: redefinition of 'a195'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:83: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:94: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a196 = __builtin_types_compatible_p(int, __typeof__(nope)); int a196 = 3; int b196 = __builtin_types_compatible_p(int, __typeof__(nope)) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:135: error: use of undeclared identifier 'nope'{{$}}
int a197 = __extension__ nope; int a197 = 3; int b197 = __extension__ nope + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: redefinition of 'a197'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:71: error: use of undeclared identifier 'nope'{{$}}
int a198 = __alignof__(nope); int a198 = 3; int b198 = __alignof__(nope) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:68: error: use of undeclared identifier 'nope'{{$}}
// The corrected expression, with its type.
int a199 = undeclf1(3); int a199 = 3; int b199 = undeclf1(3) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: call to undeclared function 'undeclf1'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: redefinition of 'a199'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:62: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a200 = undeclf2(s); int a200 = 3; int b200 = undeclf2(s) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: call to undeclared function 'undeclf2'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: redefinition of 'a200'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:62: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a201 = &arr[1]; int a201 = 3; int b201 = &arr[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int *'; remove &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: error: redefinition of 'a201'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:54: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
int a202 = p; int a202 = 3; int b202 = p + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int *'; dereference with *{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: error: redefinition of 'a202'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:42: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
int a203 = i ? 1 : p; int a203 = 3; int b203 = (i ? 1 : p) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: warning: pointer/integer type mismatch in conditional expression ('int' and 'int *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int *'; dereference with *{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:27: error: redefinition of 'a203'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:51: warning: pointer/integer type mismatch in conditional expression ('int' and 'int *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:60: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
int a204 = 99999999999999999999999; int a204 = 3; int b204 = 99999999999999999999999 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: integer literal is too large to be represented in any integer type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: warning: implicit conversion from 'unsigned long long' to 'int' changes value from 200376420520689663 to -159383553{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: redefinition of 'a204'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:62: error: integer literal is too large to be represented in any integer type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:86: error: invalid operands to binary expression ('unsigned long long' and 'struct S'){{$}}
// (A warning in Clang, which keeps the `q`.)
int a205 = '\q'; int a205 = 3; int b205 = '\q' + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: unknown escape sequence '\q' in character constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: redefinition of 'a205'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: error: unknown escape sequence '\q' in character constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:48: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a206 = *"a\q"; int a206 = 3; int b206 = *"a\q" + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: unknown escape sequence '\q' in string literal{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: redefinition of 'a206'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: error: unknown escape sequence '\q' in string literal{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:52: error: invalid operands to binary expression ('char' and 'struct S'){{$}}
int a207 = f1(p); int a207 = 3; int b207 = f1(p) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-957]]:25: note: passing argument to parameter here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:23: error: redefinition of 'a207'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:47: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with *{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-962]]:25: note: passing argument to parameter here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:50: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// Right after a cast, the parentheses hold a list of expressions, all parsed before the comma
// operators are made. Nothing is left if nothing is left of one, or of a comma operator,
int a208 = (int)(i, 1); int a208 = 3; int b208 = (int)(i, 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: redefinition of 'a208'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:56: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:62: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a209 = (int)(i, i++, 2); int a209 = 3; int b209 = (int)(i, i++, 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: error: redefinition of 'a209'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:61: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:72: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a210 = (int)(i, 1 = 2); int a210 = 3; int b210 = (int)(i, 1 = 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: redefinition of 'a210'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:65: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:70: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a211 = (int)(1 = 2, i); int a211 = 3; int b211 = (int)(1 = 2, i) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: redefinition of 'a211'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:62: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:70: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a212 = (int)(i[1], 1 = 2); int a212 = 3; int b212 = (int)(i[1], 1 = 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: error: subscripted value is not an array, pointer, or vector{{$}}
int a213 = (int)(1 = 2, i[1], 3 = 4); int a213 = 3; int b213 = (int)(1 = 2, i[1], 3 = 4) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:72: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:78: error: subscripted value is not an array, pointer, or vector{{$}}
int a214 = (int)(1, 2 +); int a214 = 3; int b214 = (int)(1, 2 +) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: error: expected expression{{$}}
int a215 = (int)(i++, ov); int a215 = 3; int b215 = (int)(i++, ov) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1003]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1004]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:64: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1006]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1007]]:35: note: possible target for call{{$}}
int a216 = (int)(i++, ov, 2); int a216 = 3; int b216 = (int)(i++, ov, 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1010]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1011]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:67: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1013]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1014]]:35: note: possible target for call{{$}}
int a217 = (int)(ov(s), 1); int a217 = 3; int b217 = (int)(ov(s), 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: no matching function for call to 'ov'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1017]]:35: note: candidate function not viable: no known conversion from 'struct S' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1018]]:78: note: candidate function not viable: no known conversion from 'struct S' to 'int *' for 1st argument; take the address of the argument with &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:33: error: redefinition of 'a217'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:60: error: no matching function for call to 'ov'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1022]]:35: note: candidate function not viable: no known conversion from 'struct S' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1023]]:78: note: candidate function not viable: no known conversion from 'struct S' to 'int *' for 1st argument; take the address of the argument with &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:70: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a218 = (int)(1, nope); int a218 = 3; int b218 = (int)(1, nope) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: error: use of undeclared identifier 'nope'{{$}}
int a219 = (int)(nope, 1); int a219 = 3; int b219 = (int)(nope, 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: error: use of undeclared identifier 'nope'{{$}}
int a220 = (int)(1, nope + 1, 2); int a220 = 3; int b220 = (int)(1, nope + 1, 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:69: error: use of undeclared identifier 'nope'{{$}}
int a221 = (int)(); int a221 = 3; int b221 = (int)() + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: expected expression{{$}}
int a222 = (int)(1, (1 = 2, nope)); int a222 = 3; int b222 = (int)(1, (1 = 2, nope)) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:74: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:79: error: use of undeclared identifier 'nope'{{$}}
// and a recovery expression over the list if a call, a member access or `++` follows such a comma
// operator, but not a subscript. (Clang prints the list in parentheses, and no operator.)
int a223 = (int)(i++, ov)[1]; int a223 = 3; int b223 = (int)(i++, ov)[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1046]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1047]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:67: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1049]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1050]]:35: note: possible target for call{{$}}
int a224 = (int)(i++, ov)(1); int a224 = 3; int b224 = (int)(i++, ov)(1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1053]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1054]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: error: redefinition of 'a224'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:67: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1058]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1059]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:74: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a225 = (int)(i++, ov).a; int a225 = 3; int b225 = (int)(i++, ov).a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1063]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1064]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:34: error: redefinition of 'a225'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:66: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1068]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1069]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:72: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a226 = (int)(i++, ov)++; int a226 = 3; int b226 = (int)(i++, ov)++ + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1073]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1074]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:34: error: redefinition of 'a226'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:66: error: reference to overloaded function could not be resolved; did you mean to call it?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1078]]:78: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1079]]:35: note: possible target for call{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:72: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a227 = (int)(i, p)[1]; int a227 = 3; int b227 = (int)(i, p)[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: error: redefinition of 'a227'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:59: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:68: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a228 = (int)(i, f1)(1); int a228 = 3; int b228 = (int)(i, f1)(1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: error: redefinition of 'a228'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:60: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:70: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a229 = (int)(i, f1)(s); int a229 = 3; int b229 = (int)(i, f1)(s) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: passing 'struct S' to parameter of incompatible type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: error: redefinition of 'a229'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:60: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:67: error: passing 'struct S' to parameter of incompatible type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:70: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a230 = (int)(i, s).a; int a230 = 3; int b230 = (int)(i, s).a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: redefinition of 'a230'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:58: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:66: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a231 = (int)(i, s).c; int a231 = 3; int b231 = (int)(i, s).c + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: no member named 'c' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: redefinition of 'a231'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:58: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:64: error: no member named 'c' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:66: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a232 = (int)(i, 1)++; int a232 = 3; int b232 = (int)(i, 1)++ + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: redefinition of 'a232'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:58: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:63: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:66: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a233 = (int)(1, nope)[1]; int a233 = 3; int b233 = (int)(1, nope)[1] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: error: use of undeclared identifier 'nope'{{$}}
int a234 = (int)(1, nope)(1); int a234 = 3; int b234 = (int)(1, nope)(1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: error: use of undeclared identifier 'nope'{{$}}
int a235 = (int)(1, nope).a; int a235 = 3; int b235 = (int)(1, nope).a + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: error: use of undeclared identifier 'nope'{{$}}
int a236 = (int[-1])(1, 2); int a236 = 3; int b236 = (int[-1])(1, 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: error: array size is negative{{$}}
int a237 = (struct S)(1, 2); int a237 = 3; int b237 = (struct S)(1, 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: error: used type 'struct S' where arithmetic or pointer type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:66: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: error: used type 'struct S' where arithmetic or pointer type is required{{$}}
// Nothing is said of the value of a recovery expression that a comma operator drops.
int a238 = (ov(s), 1); int a238 = 3; int b238 = (ov(s), 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: no matching function for call to 'ov'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1146]]:35: note: candidate function not viable: no known conversion from 'struct S' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1147]]:78: note: candidate function not viable: no known conversion from 'struct S' to 'int *' for 1st argument; take the address of the argument with &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:28: error: redefinition of 'a238'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:50: error: no matching function for call to 'ov'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1151]]:35: note: candidate function not viable: no known conversion from 'struct S' to 'int' for 1st argument{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1152]]:78: note: candidate function not viable: no known conversion from 'struct S' to 'int *' for 1st argument; take the address of the argument with &{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:60: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int a239 = (1 = 2, 1); int a239 = 3; int b239 = (1 = 2, 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: redefinition of 'a239'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:52: error: expression is not assignable{{$}}
int a240 = (i, 1); int a240 = 3; int b240 = (i, 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: error: redefinition of 'a240'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:46: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:52: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// A type name with an error in a bound leaves a recovery expression, but not if there is another
// error in it.
int a241 = sizeof(int[-s][s]); int a241 = 3; int b241 = sizeof(int[-s][s]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: size of array has non-integer type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:68: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:72: error: size of array has non-integer type 'struct S'{{$}}
int a242 = sizeof(int[-1][-s]); int a242 = 3; int b242 = sizeof(int[-1][-s]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:73: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:69: error: array size is negative{{$}}
int a243 = (int[-s][s])1; int a243 = 3; int b243 = (int[-s][s])1 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: size of array has non-integer type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:57: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:61: error: size of array has non-integer type 'struct S'{{$}}
int a244 = sizeof(_Atomic(int[-s])[-s]); int a244 = 3; int b244 = sizeof(_Atomic(int[-s])[-s]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:86: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:91: error: invalid argument type 'struct S' to unary expression{{$}}
// An undeclared identifier in each constant expression, bare, in brackets, in an operator and in
// a call: one error, and what follows is parsed.
_Static_assert(nope, ""); int c1 = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: invalid argument type 'struct S' to unary expression{{$}}
_Static_assert((nope), ""); int c2 = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: invalid argument type 'struct S' to unary expression{{$}}
_Static_assert(nope + 1, ""); int c3 = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: invalid argument type 'struct S' to unary expression{{$}}
_Static_assert(f1(nope), ""); int c4 = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: invalid argument type 'struct S' to unary expression{{$}}
enum { EA = nope, EB }; int c5 = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: invalid argument type 'struct S' to unary expression{{$}}
enum { EC = (nope), ED = 1 }; int c6 = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: invalid argument type 'struct S' to unary expression{{$}}
enum { EE = nope + 1, EF = f1(nope) }; int c7 = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: invalid argument type 'struct S' to unary expression{{$}}
int c8[nope], c9 = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: expected ';' after top level declarator{{$}}
int c10[(nope)], c11 = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: expected ';' after top level declarator{{$}}
int c12[nope + 1], c13[f1(nope)], c14 = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: error: expected ';' after top level declarator{{$}}
struct W1 { int m : nope; int n : (nope); int o : nope + 1; int q : f1(nope); }; int c15 = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:72: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:92: error: invalid argument type 'struct S' to unary expression{{$}}
_Alignas(nope) int c16 = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: invalid argument type 'struct S' to unary expression{{$}}
_Alignas((nope)) int c17 = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: invalid argument type 'struct S' to unary expression{{$}}
_Alignas(nope + 1) _Alignas(f1(nope)) int c18 = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: invalid argument type 'struct S' to unary expression{{$}}
int c19 __attribute__((aligned(nope))) = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: invalid argument type 'struct S' to unary expression{{$}}
int c20 __attribute__((aligned((nope)))) = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: invalid argument type 'struct S' to unary expression{{$}}
int c21 __attribute__((aligned(nope + 1), aligned(f1(nope)))) = -s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: error: invalid argument type 'struct S' to unary expression{{$}}
int c22[4] = {[nope] = 1, -s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: invalid argument type 'struct S' to unary expression{{$}}
int c23[4] = {[(nope)] = 1, -s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'nope'{{$}}
int c24[4] = {[nope + 1] = 1, [f1(nope)] = 2, -s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: error: invalid argument type 'struct S' to unary expression{{$}}
int c25[4] = {[nope ... 2] = 1, [1 ... nope] = 1, [nope ... nope2] = 2, -s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: use of undeclared identifier 'nope'{{$}}
// What each has: `aNNN` the expression if there is one, else the 3 of its second declaration.
// CHECK-NEXT: {{^}}a001: <recovery-expr>(s){{$}}
// CHECK-NEXT: {{^}}b001: <recovery-expr>(s) + s{{$}}
// CHECK-NEXT: {{^}}a002: <recovery-expr>(s){{$}}
// CHECK-NEXT: {{^}}b002: <recovery-expr>(s) + s{{$}}
// CHECK-NEXT: {{^}}a003: <recovery-expr>(s){{$}}
// CHECK-NEXT: {{^}}b003: <recovery-expr>(s) + s{{$}}
// CHECK-NEXT: {{^}}a004: <recovery-expr>(d){{$}}
// CHECK-NEXT: {{^}}b004: <recovery-expr>(d) + s{{$}}
// CHECK-NEXT: {{^}}a005: <recovery-expr>(p){{$}}
// CHECK-NEXT: {{^}}b005: <recovery-expr>(p) + s{{$}}
// CHECK-NEXT: {{^}}a006: <recovery-expr>(1){{$}}
// CHECK-NEXT: {{^}}b006: <recovery-expr>(1) + s{{$}}
// CHECK-NEXT: {{^}}a007: <recovery-expr>(i++){{$}}
// CHECK-NEXT: {{^}}b007: <recovery-expr>(i++) + s{{$}}
// CHECK-NEXT: {{^}}a008: <recovery-expr>(bf.m){{$}}
// CHECK-NEXT: {{^}}b008: <recovery-expr>(bf.m) + s{{$}}
// CHECK-NEXT: {{^}}a009: <recovery-expr>(1){{$}}
// CHECK-NEXT: {{^}}b009: <recovery-expr>(1) + s{{$}}
// CHECK-NEXT: {{^}}a010: <recovery-expr>(s){{$}}
// CHECK-NEXT: {{^}}b010: <recovery-expr>(s) + s{{$}}
// CHECK-NEXT: {{^}}a011: <recovery-expr>(1){{$}}
// CHECK-NEXT: {{^}}b011: <recovery-expr>(1) + s{{$}}
// CHECK-NEXT: {{^}}a012: <recovery-expr>(ci){{$}}
// CHECK-NEXT: {{^}}b012: <recovery-expr>(ci) + s{{$}}
// CHECK-NEXT: {{^}}a013: <recovery-expr>(s, 1){{$}}
// CHECK-NEXT: {{^}}b013: <recovery-expr>(s, 1) + s{{$}}
// CHECK-NEXT: {{^}}a014: <recovery-expr>(p, p){{$}}
// CHECK-NEXT: {{^}}b014: <recovery-expr>(p, p) + s{{$}}
// CHECK-NEXT: {{^}}a015: <recovery-expr>(i, d){{$}}
// CHECK-NEXT: {{^}}b015: <recovery-expr>(i, d) + s{{$}}
// CHECK-NEXT: {{^}}a016: <recovery-expr>(s, 1){{$}}
// CHECK-NEXT: {{^}}b016: (<recovery-expr>(s, 1)) + s{{$}}
// CHECK-NEXT: {{^}}a017: <recovery-expr>(s, 1){{$}}
// CHECK-NEXT: {{^}}b017: (<recovery-expr>(s, 1)) + s{{$}}
// CHECK-NEXT: {{^}}a018: <recovery-expr>(i, d){{$}}
// CHECK-NEXT: {{^}}b018: (<recovery-expr>(i, d)) + s{{$}}
// CHECK-NEXT: {{^}}a019: <recovery-expr>(p, 1){{$}}
// CHECK-NEXT: {{^}}b019: (<recovery-expr>(p, 1)) + s{{$}}
// CHECK-NEXT: {{^}}a020: <recovery-expr>(p, dp){{$}}
// CHECK-NEXT: {{^}}b020: <recovery-expr>(p, dp) + s{{$}}
// CHECK-NEXT: {{^}}a021: <recovery-expr>(1, 2){{$}}
// CHECK-NEXT: {{^}}b021: (<recovery-expr>(1, 2)) + s{{$}}
// CHECK-NEXT: {{^}}a022: <recovery-expr>(i, s){{$}}
// CHECK-NEXT: {{^}}b022: (<recovery-expr>(i, s)) + s{{$}}
// CHECK-NEXT: {{^}}a023: <recovery-expr>(s, 1){{$}}
// CHECK-NEXT: {{^}}b023: (<recovery-expr>(s, 1)) + s{{$}}
// CHECK-NEXT: {{^}}a024: <recovery-expr>(p, d){{$}}
// CHECK-NEXT: {{^}}b024: (<recovery-expr>(p, d)) + s{{$}}
// CHECK-NEXT: {{^}}a025: <recovery-expr>(ci, 1){{$}}
// CHECK-NEXT: {{^}}b025: (<recovery-expr>(ci, 1)) + s{{$}}
// CHECK-NEXT: {{^}}a026: <recovery-expr>(i, s){{$}}
// CHECK-NEXT: {{^}}b026: (<recovery-expr>(i, s)) + s{{$}}
// CHECK-NEXT: {{^}}a027: <recovery-expr>(1, 2){{$}}
// CHECK-NEXT: {{^}}b027: (<recovery-expr>(1, 2)) + s{{$}}
// CHECK-NEXT: {{^}}a028: <recovery-expr>(ci, 1){{$}}
// CHECK-NEXT: {{^}}b028: (<recovery-expr>(ci, 1)) + s{{$}}
// CHECK-NEXT: {{^}}a029: <recovery-expr>(p, 2){{$}}
// CHECK-NEXT: {{^}}b029: (<recovery-expr>(p, 2)) + s{{$}}
// CHECK-NEXT: {{^}}a030: <recovery-expr>(s, 1, 2){{$}}
// CHECK-NEXT: {{^}}b030: (<recovery-expr>(s, 1, 2)) + s{{$}}
// CHECK-NEXT: {{^}}a031: <recovery-expr>(i, s, 1){{$}}
// CHECK-NEXT: {{^}}b031: (<recovery-expr>(i, s, 1)) + s{{$}}
// CHECK-NEXT: {{^}}a032: <recovery-expr>(i, p, d){{$}}
// CHECK-NEXT: {{^}}b032: (<recovery-expr>(i, p, d)) + s{{$}}
// CHECK-NEXT: {{^}}a033: <recovery-expr>(s, 1){{$}}
// CHECK-NEXT: {{^}}b033: (<recovery-expr>(s, 1)) + s{{$}}
// CHECK-NEXT: {{^}}a034: <recovery-expr>(f1){{$}}
// CHECK-NEXT: {{^}}b034: <recovery-expr>(f1) + s{{$}}
// CHECK-NEXT: {{^}}a035: <recovery-expr>(f1, 1, 2){{$}}
// CHECK-NEXT: {{^}}b035: <recovery-expr>(f1, 1, 2) + s{{$}}
// CHECK-NEXT: {{^}}a036: <recovery-expr>(f1, s){{$}}
// CHECK-NEXT: {{^}}b036: <recovery-expr>(f1, s) + s{{$}}
// CHECK-NEXT: {{^}}a037: <recovery-expr>(fvar){{$}}
// CHECK-NEXT: {{^}}b037: <recovery-expr>(fvar) + s{{$}}
// CHECK-NEXT: {{^}}a038: <recovery-expr>(i, 1){{$}}
// CHECK-NEXT: {{^}}b038: <recovery-expr>(i, 1) + s{{$}}
// CHECK-NEXT: {{^}}a039: <recovery-expr>(fn, fv()){{$}}
// CHECK-NEXT: {{^}}b039: <recovery-expr>(fn, fv()) + s{{$}}
// CHECK-NEXT: {{^}}a040: 3{{$}}
// CHECK-NEXT: {{^}}a041: <recovery-expr>(s){{$}}
// CHECK-NEXT: {{^}}b041: <recovery-expr>(s) + s{{$}}
// CHECK-NEXT: {{^}}a042: <recovery-expr>(i){{$}}
// CHECK-NEXT: {{^}}b042: <recovery-expr>(i) + s{{$}}
// CHECK-NEXT: {{^}}a043: <recovery-expr>(p){{$}}
// CHECK-NEXT: {{^}}b043: <recovery-expr>(p) + s{{$}}
// CHECK-NEXT: {{^}}a044: <recovery-expr>(ps){{$}}
// CHECK-NEXT: {{^}}b044: <recovery-expr>(ps) + s{{$}}
// CHECK-NEXT: {{^}}a045: <recovery-expr>(i){{$}}
// CHECK-NEXT: {{^}}b045: <recovery-expr>(i) + s{{$}}
// CHECK-NEXT: {{^}}a046: <recovery-expr>(pi){{$}}
// CHECK-NEXT: {{^}}b046: <recovery-expr>(pi) + s{{$}}
// CHECK-NEXT: {{^}}a047: <recovery-expr>(inc){{$}}
// CHECK-NEXT: {{^}}b047: <recovery-expr>(inc) + s{{$}}
// CHECK-NEXT: {{^}}a048: <recovery-expr>(f0){{$}}
// CHECK-NEXT: {{^}}b048: <recovery-expr>(f0) + s{{$}}
// CHECK-NEXT: {{^}}a049: <recovery-expr>(__atomic_load_n, i, 0){{$}}
// CHECK-NEXT: {{^}}b049: <recovery-expr>(__atomic_load_n, i, 0) + s{{$}}
// CHECK-NEXT: {{^}}a050: <recovery-expr>(__builtin_bswap16, s){{$}}
// CHECK-NEXT: {{^}}b050: <recovery-expr>(__builtin_bswap16, s) + s{{$}}
// CHECK-NEXT: {{^}}a051: <recovery-expr>(__builtin_expect, 1){{$}}
// CHECK-NEXT: {{^}}b051: <recovery-expr>(__builtin_expect, 1) + s{{$}}
// CHECK-NEXT: {{^}}a052: <recovery-expr>(__c11_atomic_load, p, 0){{$}}
// CHECK-NEXT: {{^}}b052: <recovery-expr>(__c11_atomic_load, p, 0) + s{{$}}
// CHECK-NEXT: {{^}}a053: <recovery-expr>(__sync_fetch_and_add, i, 1){{$}}
// CHECK-NEXT: {{^}}b053: <recovery-expr>(__sync_fetch_and_add, i, 1) + s{{$}}
// CHECK-NEXT: {{^}}a054: <recovery-expr>(__builtin_constant_p){{$}}
// CHECK-NEXT: {{^}}b054: <recovery-expr>(__builtin_constant_p) + s{{$}}
// CHECK-NEXT: {{^}}a055: <recovery-expr>(){{$}}
// CHECK-NEXT: {{^}}b055: <recovery-expr>() + s{{$}}
// CHECK-NEXT: {{^}}a056: <recovery-expr>(){{$}}
// CHECK-NEXT: {{^}}b056: <recovery-expr>() + s{{$}}
// CHECK-NEXT: {{^}}a057: <recovery-expr>(){{$}}
// CHECK-NEXT: {{^}}b057: <recovery-expr>() + s{{$}}
// CHECK-NEXT: {{^}}a058: -<recovery-expr>(){{$}}
// CHECK-NEXT: {{^}}b058: -<recovery-expr>() + s{{$}}
// CHECK-NEXT: {{^}}a059: f1(<recovery-expr>()){{$}}
// CHECK-NEXT: {{^}}b059: f1(<recovery-expr>()) + s{{$}}
// CHECK-NEXT: {{^}}a060: <recovery-expr>() + 1{{$}}
// CHECK-NEXT: {{^}}b060: <recovery-expr>() + 1 + s{{$}}
// CHECK-NEXT: {{^}}a061: <recovery-expr>(ov, s){{$}}
// CHECK-NEXT: {{^}}b061: <recovery-expr>(<recovery-expr>(ov, s), s){{$}}
// CHECK-NEXT: {{^}}a062: <recovery-expr>(ov, 1, 2){{$}}
// CHECK-NEXT: {{^}}b062: <recovery-expr>(<recovery-expr>(ov, 1, 2), s){{$}}
// CHECK-NEXT: {{^}}a063: <recovery-expr>(ow, s){{$}}
// CHECK-NEXT: {{^}}b063: <recovery-expr>(ow, s) + s{{$}}
// CHECK-NEXT: {{^}}a064: ov(dp){{$}}
// CHECK-NEXT: {{^}}b064: <recovery-expr>(ov(dp), s){{$}}
// CHECK-NEXT: {{^}}a065: <recovery-expr>(ov){{$}}
// CHECK-NEXT: {{^}}b065: <recovery-expr>(ov, s){{$}}
// CHECK-NEXT: {{^}}a066: <recovery-expr>(&ov){{$}}
// CHECK-NEXT: {{^}}b066: <recovery-expr>(&ov, s){{$}}
// CHECK-NEXT: {{^}}a067: <recovery-expr>(ov, 1){{$}}
// CHECK-NEXT: {{^}}b067: <recovery-expr>(ov, 1) + s{{$}}
// CHECK-NEXT: {{^}}a068: 3{{$}}
// CHECK-NEXT: {{^}}a069: 3{{$}}
// CHECK-NEXT: {{^}}a070: 3{{$}}
// CHECK-NEXT: {{^}}a071: 3{{$}}
// CHECK-NEXT: {{^}}a072: 3{{$}}
// CHECK-NEXT: {{^}}a073: 3{{$}}
// CHECK-NEXT: {{^}}a074: 3{{$}}
// CHECK-NEXT: {{^}}a075: 3{{$}}
// CHECK-NEXT: {{^}}a076: 3{{$}}
// CHECK-NEXT: {{^}}a077: 3{{$}}
// CHECK-NEXT: {{^}}a078: 3{{$}}
// CHECK-NEXT: {{^}}a079: 3{{$}}
// CHECK-NEXT: {{^}}a080: 3{{$}}
// CHECK-NEXT: {{^}}a081: 3{{$}}
// CHECK-NEXT: {{^}}a082: 3{{$}}
// CHECK-NEXT: {{^}}a083: 3{{$}}
// CHECK-NEXT: {{^}}a084: 3{{$}}
// CHECK-NEXT: {{^}}a085: 3{{$}}
// CHECK-NEXT: {{^}}a086: 3{{$}}
// CHECK-NEXT: {{^}}a087: 3{{$}}
// CHECK-NEXT: {{^}}a088: 3{{$}}
// CHECK-NEXT: {{^}}a089: 3{{$}}
// CHECK-NEXT: {{^}}a090: 3{{$}}
// CHECK-NEXT: {{^}}a091: 3{{$}}
// CHECK-NEXT: {{^}}a092: 3{{$}}
// CHECK-NEXT: {{^}}a093: 3{{$}}
// CHECK-NEXT: {{^}}a094: 3{{$}}
// CHECK-NEXT: {{^}}a095: 3{{$}}
// CHECK-NEXT: {{^}}a096: 3{{$}}
// CHECK-NEXT: {{^}}a097: 3{{$}}
// CHECK-NEXT: {{^}}a098: 3{{$}}
// CHECK-NEXT: {{^}}a099: 3{{$}}
// CHECK-NEXT: {{^}}a100: 3{{$}}
// CHECK-NEXT: {{^}}a101: 3{{$}}
// CHECK-NEXT: {{^}}a102: 3{{$}}
// CHECK-NEXT: {{^}}a103: 3{{$}}
// CHECK-NEXT: {{^}}a104: 3{{$}}
// CHECK-NEXT: {{^}}a105: 3{{$}}
// CHECK-NEXT: {{^}}a106: 3{{$}}
// CHECK-NEXT: {{^}}a107: 3{{$}}
// CHECK-NEXT: {{^}}a108: 3{{$}}
// CHECK-NEXT: {{^}}a109: 3{{$}}
// CHECK-NEXT: {{^}}a110: 3{{$}}
// CHECK-NEXT: {{^}}a111: 3{{$}}
// CHECK-NEXT: {{^}}a112: 3{{$}}
// CHECK-NEXT: {{^}}a113: 3{{$}}
// CHECK-NEXT: {{^}}a114: 3{{$}}
// CHECK-NEXT: {{^}}a115: 3{{$}}
// CHECK-NEXT: {{^}}a116: 3{{$}}
// CHECK-NEXT: {{^}}a117: 3{{$}}
// CHECK-NEXT: {{^}}a118: 3{{$}}
// CHECK-NEXT: {{^}}a119: 3{{$}}
// CHECK-NEXT: {{^}}a120: 3{{$}}
// CHECK-NEXT: {{^}}a121: 3{{$}}
// CHECK-NEXT: {{^}}a122: 3{{$}}
// CHECK-NEXT: {{^}}a123: 3{{$}}
// CHECK-NEXT: {{^}}a124: 3{{$}}
// CHECK-NEXT: {{^}}a125: 3{{$}}
// CHECK-NEXT: {{^}}a126: 3{{$}}
// CHECK-NEXT: {{^}}a127: 3{{$}}
// CHECK-NEXT: {{^}}a128: 3{{$}}
// CHECK-NEXT: {{^}}a129: 3{{$}}
// CHECK-NEXT: {{^}}a130: 3{{$}}
// CHECK-NEXT: {{^}}a131: 3{{$}}
// CHECK-NEXT: {{^}}a132: 3{{$}}
// CHECK-NEXT: {{^}}a133: 3{{$}}
// CHECK-NEXT: {{^}}a134: 3{{$}}
// CHECK-NEXT: {{^}}a135: 3{{$}}
// CHECK-NEXT: {{^}}a136: 3{{$}}
// CHECK-NEXT: {{^}}a137: 3{{$}}
// CHECK-NEXT: {{^}}a138: 3{{$}}
// CHECK-NEXT: {{^}}a139: 3{{$}}
// CHECK-NEXT: {{^}}a140: 3{{$}}
// CHECK-NEXT: {{^}}a141: 3{{$}}
// CHECK-NEXT: {{^}}a142: 3{{$}}
// CHECK-NEXT: {{^}}a143: 3{{$}}
// CHECK-NEXT: {{^}}a144: 3{{$}}
// CHECK-NEXT: {{^}}a145: 3{{$}}
// CHECK-NEXT: {{^}}a146: 3{{$}}
// CHECK-NEXT: {{^}}a147: 3{{$}}
// CHECK-NEXT: {{^}}a148: 3{{$}}
// CHECK-NEXT: {{^}}a149: 3{{$}}
// CHECK-NEXT: {{^}}a150: 3{{$}}
// CHECK-NEXT: {{^}}a151: 3{{$}}
// CHECK-NEXT: {{^}}a152: 3{{$}}
// CHECK-NEXT: {{^}}a153: 3{{$}}
// CHECK-NEXT: {{^}}a154: 3{{$}}
// CHECK-NEXT: {{^}}a155: 3{{$}}
// CHECK-NEXT: {{^}}a156: 3{{$}}
// CHECK-NEXT: {{^}}a157: 3{{$}}
// CHECK-NEXT: {{^}}a158: 3{{$}}
// CHECK-NEXT: {{^}}a159: 3{{$}}
// CHECK-NEXT: {{^}}a160: 3{{$}}
// CHECK-NEXT: {{^}}a161: 3{{$}}
// CHECK-NEXT: {{^}}a162: 3{{$}}
// CHECK-NEXT: {{^}}a163: 3{{$}}
// CHECK-NEXT: {{^}}a164: 3{{$}}
// CHECK-NEXT: {{^}}a165: 3{{$}}
// CHECK-NEXT: {{^}}a166: 3{{$}}
// CHECK-NEXT: {{^}}a167: <recovery-expr>() + 1{{$}}
// CHECK-NEXT: {{^}}b167: <recovery-expr>() + 1 + s{{$}}
// CHECK-NEXT: {{^}}a168: f1(<recovery-expr>() + 1){{$}}
// CHECK-NEXT: {{^}}b168: f1(<recovery-expr>() + 1) + s{{$}}
// CHECK-NEXT: {{^}}a169: sizeof -<recovery-expr>(){{$}}
// CHECK-NEXT: {{^}}b169: <recovery-expr>(sizeof -<recovery-expr>(), s){{$}}
// CHECK-NEXT: {{^}}a170: i ? <recovery-expr>() : s{{$}}
// CHECK-NEXT: {{^}}a171: i = <recovery-expr>(){{$}}
// CHECK-NEXT: {{^}}a172: <recovery-expr>().a{{$}}
// CHECK-NEXT: {{^}}b172: <recovery-expr>().a + s{{$}}
// CHECK-NEXT: {{^}}a173: f1(<recovery-expr>()){{$}}
// CHECK-NEXT: {{^}}b173: f1(<recovery-expr>()) + s{{$}}
// CHECK-NEXT: {{^}}a174: f1(1)(<recovery-expr>()){{$}}
// CHECK-NEXT: {{^}}b174: f1(1)(<recovery-expr>()) + s{{$}}
// CHECK-NEXT: {{^}}a175: <recovery-expr>() ? 1 : 2{{$}}
// CHECK-NEXT: {{^}}a176: <recovery-expr>() ?: 1{{$}}
// CHECK-NEXT: {{^}}a177: -<recovery-expr>(){{$}}
// CHECK-NEXT: {{^}}b177: -<recovery-expr>() + s{{$}}
// CHECK-NEXT: {{^}}a178: &<recovery-expr>(){{$}}
// CHECK-NEXT: {{^}}b178: &<recovery-expr>() + s{{$}}
// CHECK-NEXT: {{^}}a179: <recovery-expr>()++{{$}}
// CHECK-NEXT: {{^}}b179: <recovery-expr>()++ + s{{$}}
// CHECK-NEXT: {{^}}a180: <recovery-expr>()->a{{$}}
// CHECK-NEXT: {{^}}b180: <recovery-expr>()->a + s{{$}}
// CHECK-NEXT: {{^}}a181: f1(<recovery-expr>(), <recovery-expr>()){{$}}
// CHECK-NEXT: {{^}}b181: f1(<recovery-expr>(), <recovery-expr>()) + s{{$}}
// CHECK-NEXT: {{^}}a182: 3{{$}}
// CHECK-NEXT: {{^}}a183: <recovery-expr>() + <recovery-expr>(){{$}}
// CHECK-NEXT: {{^}}b183: <recovery-expr>() + <recovery-expr>() + s{{$}}
// CHECK-NEXT: {{^}}a184: 3{{$}}
// CHECK-NEXT: {{^}}a185: f1(<recovery-expr>()) + (<recovery-expr>(1, 2)){{$}}
// CHECK-NEXT: {{^}}a186: <recovery-expr>() + (<recovery-expr>(1, 2)){{$}}
// CHECK-NEXT: {{^}}a187: sizeof <recovery-expr>(){{$}}
// CHECK-NEXT: {{^}}b187: <recovery-expr>(sizeof <recovery-expr>(), s){{$}}
// CHECK-NEXT: {{^}}a188: _Alignof <recovery-expr>(){{$}}
// CHECK-NEXT: {{^}}b188: <recovery-expr>(_Alignof <recovery-expr>(), s){{$}}
// CHECK-NEXT: {{^}}a189: __builtin_choose_expr(1, <recovery-expr>(), 2){{$}}
// CHECK-NEXT: {{^}}b189: __builtin_choose_expr(1, <recovery-expr>(), 2) + s{{$}}
// CHECK-NEXT: {{^}}a190: __builtin_choose_expr(<recovery-expr>(), 1, 2){{$}}
// CHECK-NEXT: {{^}}b190: __builtin_choose_expr(<recovery-expr>(), 1, 2) + s{{$}}
// CHECK-NEXT: {{^}}a191: __builtin_choose_expr(1, 2, <recovery-expr>()){{$}}
// CHECK-NEXT: {{^}}b191: <recovery-expr>(__builtin_choose_expr(1, 2, <recovery-expr>()), s){{$}}
// CHECK-NEXT: {{^}}a192: __builtin_expect(<recovery-expr>(), 1){{$}}
// CHECK-NEXT: {{^}}b192: __builtin_expect(<recovery-expr>(), 1) + s{{$}}
// CHECK-NEXT: {{^}}a193: __builtin_offsetof(struct S, b[<recovery-expr>()]){{$}}
// CHECK-NEXT: {{^}}b193: <recovery-expr>(__builtin_offsetof(struct S, b[<recovery-expr>()]), s){{$}}
// CHECK-NEXT: {{^}}a194: __builtin_offsetof(struct S, b[<recovery-expr>() + 1]){{$}}
// CHECK-NEXT: {{^}}b194: <recovery-expr>(__builtin_offsetof(struct S, b[<recovery-expr>() + 1]), s){{$}}
// CHECK-NEXT: {{^}}a195: __builtin_va_arg(<recovery-expr>(), int){{$}}
// CHECK-NEXT: {{^}}b195: <recovery-expr>(__builtin_va_arg(<recovery-expr>(), int), s){{$}}
// CHECK-NEXT: {{^}}a196: 3{{$}}
// CHECK-NEXT: {{^}}a197: __extension__ <recovery-expr>(){{$}}
// CHECK-NEXT: {{^}}b197: __extension__ <recovery-expr>() + s{{$}}
// CHECK-NEXT: {{^}}a198: 3{{$}}
// CHECK-NEXT: {{^}}a199: undeclf1(3){{$}}
// CHECK-NEXT: {{^}}b199: <recovery-expr>(undeclf1(3), s){{$}}
// CHECK-NEXT: {{^}}a200: undeclf2(s){{$}}
// CHECK-NEXT: {{^}}b200: <recovery-expr>(undeclf2(s), s){{$}}
// CHECK-NEXT: {{^}}a201: &arr[1]{{$}}
// CHECK-NEXT: {{^}}b201: <recovery-expr>(&arr[1], s){{$}}
// CHECK-NEXT: {{^}}a202: p{{$}}
// CHECK-NEXT: {{^}}b202: <recovery-expr>(p, s){{$}}
// CHECK-NEXT: {{^}}a203: i ? 1 : p{{$}}
// CHECK-NEXT: {{^}}b203: <recovery-expr>((i ? 1 : p), s){{$}}
// CHECK-NEXT: {{^}}a204: 200376420520689663ULL{{$}}
// CHECK-NEXT: {{^}}b204: <recovery-expr>(200376420520689663ULL, s){{$}}
// CHECK-NEXT: {{^}}a205: '\x00'{{$}}
// CHECK-NEXT: {{^}}b205: <recovery-expr>('\x00', s){{$}}
// CHECK-NEXT: {{^}}a206: *""{{$}}
// CHECK-NEXT: {{^}}b206: <recovery-expr>(*"", s){{$}}
// CHECK-NEXT: {{^}}a207: f1(p){{$}}
// CHECK-NEXT: {{^}}b207: <recovery-expr>(f1(p), s){{$}}
// CHECK-NEXT: {{^}}a208: (int)(i , 1){{$}}
// CHECK-NEXT: {{^}}b208: <recovery-expr>((int)(i , 1), s){{$}}
// CHECK-NEXT: {{^}}a209: (int)(i , i++ , 2){{$}}
// CHECK-NEXT: {{^}}b209: <recovery-expr>((int)(i , i++ , 2), s){{$}}
// CHECK-NEXT: {{^}}a210: (int)(i , <recovery-expr>(1, 2)){{$}}
// CHECK-NEXT: {{^}}b210: <recovery-expr>((int)(i , <recovery-expr>(1, 2)), s){{$}}
// CHECK-NEXT: {{^}}a211: (int)(<recovery-expr>(1, 2) , i){{$}}
// CHECK-NEXT: {{^}}b211: <recovery-expr>((int)(<recovery-expr>(1, 2) , i), s){{$}}
// CHECK-NEXT: {{^}}a212: 3{{$}}
// CHECK-NEXT: {{^}}a213: 3{{$}}
// CHECK-NEXT: {{^}}a214: 3{{$}}
// CHECK-NEXT: {{^}}a215: 3{{$}}
// CHECK-NEXT: {{^}}a216: 3{{$}}
// CHECK-NEXT: {{^}}a217: (int)(<recovery-expr>(ov, s) , 1){{$}}
// CHECK-NEXT: {{^}}b217: <recovery-expr>((int)(<recovery-expr>(ov, s) , 1), s){{$}}
// CHECK-NEXT: {{^}}a218: 3{{$}}
// CHECK-NEXT: {{^}}a219: 3{{$}}
// CHECK-NEXT: {{^}}a220: 3{{$}}
// CHECK-NEXT: {{^}}a221: 3{{$}}
// CHECK-NEXT: {{^}}a222: 3{{$}}
// CHECK-NEXT: {{^}}a223: 3{{$}}
// CHECK-NEXT: {{^}}a224: (int)<recovery-expr>(i++, ov)(1){{$}}
// CHECK-NEXT: {{^}}b224: <recovery-expr>((int)<recovery-expr>(i++, ov)(1), s){{$}}
// CHECK-NEXT: {{^}}a225: (int)<recovery-expr>(i++, ov).a{{$}}
// CHECK-NEXT: {{^}}b225: <recovery-expr>((int)<recovery-expr>(i++, ov).a, s){{$}}
// CHECK-NEXT: {{^}}a226: (int)<recovery-expr>(i++, ov)++{{$}}
// CHECK-NEXT: {{^}}b226: <recovery-expr>((int)<recovery-expr>(i++, ov)++, s){{$}}
// CHECK-NEXT: {{^}}a227: (int)(i , p)[1]{{$}}
// CHECK-NEXT: {{^}}b227: <recovery-expr>((int)(i , p)[1], s){{$}}
// CHECK-NEXT: {{^}}a228: (int)(i , f1)(1){{$}}
// CHECK-NEXT: {{^}}b228: <recovery-expr>((int)(i , f1)(1), s){{$}}
// CHECK-NEXT: {{^}}a229: (int)<recovery-expr>((i , f1), s){{$}}
// CHECK-NEXT: {{^}}b229: <recovery-expr>((int)<recovery-expr>((i , f1), s), s){{$}}
// CHECK-NEXT: {{^}}a230: (int)(i , s).a{{$}}
// CHECK-NEXT: {{^}}b230: <recovery-expr>((int)(i , s).a, s){{$}}
// CHECK-NEXT: {{^}}a231: (int)<recovery-expr>((i , s)){{$}}
// CHECK-NEXT: {{^}}b231: <recovery-expr>((int)<recovery-expr>((i , s)), s){{$}}
// CHECK-NEXT: {{^}}a232: (int)<recovery-expr>((i , 1)){{$}}
// CHECK-NEXT: {{^}}b232: <recovery-expr>((int)<recovery-expr>((i , 1)), s){{$}}
// CHECK-NEXT: {{^}}a233: 3{{$}}
// CHECK-NEXT: {{^}}a234: 3{{$}}
// CHECK-NEXT: {{^}}a235: 3{{$}}
// CHECK-NEXT: {{^}}a236: 3{{$}}
// CHECK-NEXT: {{^}}a237: 3{{$}}
// CHECK-NEXT: {{^}}a238: (<recovery-expr>(ov, s) , 1){{$}}
// CHECK-NEXT: {{^}}b238: <recovery-expr>((<recovery-expr>(ov, s) , 1), s){{$}}
// CHECK-NEXT: {{^}}a239: (<recovery-expr>(1, 2) , 1){{$}}
// CHECK-NEXT: {{^}}b239: (<recovery-expr>(1, 2) , 1) + s{{$}}
// CHECK-NEXT: {{^}}a240: (i , 1){{$}}
// CHECK-NEXT: {{^}}b240: <recovery-expr>((i , 1), s){{$}}
// CHECK-NEXT: {{^}}a241: 3{{$}}
// CHECK-NEXT: {{^}}a242: 3{{$}}
// CHECK-NEXT: {{^}}a243: 3{{$}}
// CHECK-NEXT: {{^}}a244: 3{{$}}
// CHECK-NEXT: {{^}}END{{$}}
