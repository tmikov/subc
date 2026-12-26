// RUN: for n in 0 1 2 3 4 5 6 7 8 9 10; do { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -DN=$n %s 2>&1 && echo END; }; done | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What is skipped after an error in an expression. Where a recovery expression is left, nothing:
// the closing bracket is wanted, as after a good expression. Where nothing is left, what follows
// up to the bracket, or to the semicolon. Each line is followed by one with an error of its own,
// which must be reported. As Clang, but where it says otherwise.
// clang-format off
#if N == 0
int i, j; int *p; int arr[3]; int f1(int); int f2(int, int); __builtin_va_list ap;
struct S { int a; int b[3]; } s; struct I; typedef int T;
int undecl_arr[nope];
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
// A recovery expression: the bracket is wanted, with what is skipped to it if it is not there.
int y01 = (1 = 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: note: to match this '('{{$}}
int bad01 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y02 = ((1 = 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:18: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:11: note: to match this '('{{$}}
int bad02 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y03 = (undecl_arr;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: note: to match this '('{{$}}
int bad03 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y04 = (-s, 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: note: to match this '('{{$}}
int bad04 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y05 = (1, int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: note: to match this '('{{$}}
int bad05 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y06 = (1 + 2, {1});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:11: note: to match this '('{{$}}
int bad06 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y07 = f1(1 = 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: to match this '('{{$}}
int bad07 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y08 = f1(1 = 2 3);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: to match this '('{{$}}
int bad08 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y09 = f1(1 = 2 3, s) + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:31: error: expression is not assignable{{$}}
int bad09 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y10 = (1 = 2 3) + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:26: error: expression is not assignable{{$}}
int bad10 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y11 = -(1 = 2 3) + (4 = 5);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:27: error: expression is not assignable{{$}}
int bad11 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y12 = arr[1 = 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: to match this '['{{$}}
int bad12 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y13 = arr[1 = 2 3] + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: error: expression is not assignable{{$}}
int bad13 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y14 = sizeof(1 = 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: to match this '('{{$}}
int bad14 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y15 = (int)(1 = 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:16: note: to match this '('{{$}}
int bad15 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y16 = (int){1 = 2 3};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:16: note: to match this '{'{{$}}
int bad16 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y17 = (int){(1 = 2 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: to match this '('{{$}}
int bad17 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y18 = 1 = 2 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: expected ';' after top level declarator{{$}}
int bad18 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y19 = nope 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: expected ';' after top level declarator{{$}}
int bad19 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y20 = s.zz 3, z20 = (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: no member named 'zz' in 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: expected ';' after top level declarator{{$}}
int bad20 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// Nothing: what is left of the brackets is skipped, and none is reported.
int y21 = (i[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: subscripted value is not an array, pointer, or vector{{$}}
int bad21 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y22 = ((int)s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: operand of type 'struct S' where arithmetic or pointer type is required{{$}}
int bad22 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y23 = (nope;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nope'{{$}}
int bad23 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y24 = (nope + 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nope'{{$}}
int bad24 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y25 = (sizeof(struct I);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid application of 'sizeof' to an incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: note: forward declaration of 'struct I'{{$}}
int bad25 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y26 = (1 + ;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expected expression{{$}}
int bad26 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y27 = (i[1] 3) + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expression is not assignable{{$}}
int bad27 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y28 = f1(nope;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: use of undeclared identifier 'nope'{{$}}
int bad28 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y29 = f1(i[1] 3);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: subscripted value is not an array, pointer, or vector{{$}}
int bad29 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y30 = arr[i[1] 3] + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:28: error: expression is not assignable{{$}}
int bad30 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y31 = arr[1 +] + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expression is not assignable{{$}}
int bad31 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y32 = i[1] 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: subscripted value is not an array, pointer, or vector{{$}}
int bad32 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// (The text of this one is subc's own.)
int y33 = (09;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid octal constant{{$}}
int bad33 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// The two in a list,
int y34[] = {1 = 2 3, 4 = 5};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: to match this '{'{{$}}
int bad34 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y35[] = {i[1] 3, 4 = 5};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: subscripted value is not an array, pointer, or vector{{$}}
int bad35 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y36[] = {nope 3, 4 = 5};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: use of undeclared identifier 'nope'{{$}}
int bad36 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y37[] = {(1 = 2 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: to match this '('{{$}}
int bad37 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y38[] = {(1 = 2, 3 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: to match this '('{{$}}
int bad38 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y39[] = {(-s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: to match this '('{{$}}
int bad39 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y40[] = {f1(1 = 2 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:16: note: to match this '('{{$}}
int bad40 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y41[] = {arr[1 = 2 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: to match this '['{{$}}
int bad41 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y42[] = {arr[1 + };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: to match this '['{{$}}
int bad42 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// in a designator,
int y43[] = {[1 = 2 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:21: warning: use of GNU 'missing =' extension in designator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:21: error: expected expression{{$}}
int bad43 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y44[] = {[-s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:17: warning: use of GNU 'missing =' extension in designator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:17: error: expected expression{{$}}
int bad44 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y45[] = {[1 = 2 3] = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: to match this '['{{$}}
int bad45 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y46[] = {[1 = 2] = 1, 3 = 4};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expression is not assignable{{$}}
int bad46 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y47[] = {[i[1]] = 1, 3 = 4};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: subscripted value is not an array, pointer, or vector{{$}}
int bad47 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y48[] = {[nope] = 1, 3 = 4};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: expression is not assignable{{$}}
int bad48 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y49[] = {[1 +] = 1, 3 = 4};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expected expression{{$}}
int bad49 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y50[] = {[(1 = 2 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:22: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:14: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:22: warning: use of GNU 'missing =' extension in designator{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:22: error: expected expression{{$}}
int bad50 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y51[] = {[(1 = 2] = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: note: to match this '('{{$}}
int bad51 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// (the undeclared identifier comes after the bracket in Clang)
int y52[] = {[nope 3] = 1, 3 = 4};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: error: expression is not assignable{{$}}
int bad52 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// in a bound, a width, an enumerator,
int y53[(1 = 2];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: note: to match this '('{{$}}
int bad53 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y54[(-s];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: note: to match this '('{{$}}
int bad54 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y55[1 = 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: to match this '['{{$}}
int bad55 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y56[i[1]];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: subscripted value is not an array, pointer, or vector{{$}}
int bad56 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y57[i[1] 3];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: subscripted value is not an array, pointer, or vector{{$}}
int bad57 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y58[1 = 2 3];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: to match this '['{{$}}
int bad58 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
struct R59 { int m : (1 = 2; int n; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: to match this '('{{$}}
int bad59 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
struct R60 { int m : (1 = 2) 3; int n; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expected ';' at end of declaration list{{$}}
int bad60 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
struct R61 { int m : i[1] 3; int n; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: subscripted value is not an array, pointer, or vector{{$}}
int bad61 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
struct R62 { int m[1 = 2 3]; int n; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: note: to match this '['{{$}}
int bad62 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
enum { A163 = i[1], B163 = (1 = 2) 3, C163 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: error: expected '}' or ','{{$}}
int bad63 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// in `_Static_assert`, a specifier, an attribute,
_Static_assert((1 = 2, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected ','{{$}}
int bad64 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
_Static_assert((1 = 2) 3, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected ','{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: expected identifier or '('{{$}}
int bad65 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
_Static_assert(i[1], "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: subscripted value is not an array, pointer, or vector{{$}}
int bad66 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
_Static_assert((1 = 2));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: '_Static_assert' with no message is a C23 extension{{$}}
int bad67 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
_Alignas((1 = 2) int y68;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:1: warning: declaration does not declare anything{{$}}
int bad68 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
_Alignas(i[1]) int y69;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: subscripted value is not an array, pointer, or vector{{$}}
int bad69 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
__typeof__(1 = 2 3) y70;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: note: to match this '('{{$}}
int bad70 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
__typeof__(i[1]) y71; int z71 = y71 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: subscripted value is not an array, pointer, or vector{{$}}
int bad71 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y72 __attribute__((aligned(1 = 2 3)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: extraneous ')' before ';'{{$}}
int bad72 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y73 __attribute__((aligned(i[1]))) = 3 = 4;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: expression is not assignable{{$}}
int bad73 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// in `_Generic` and the builtins that are keywords,
int y74 = _Generic((1 = 2, int: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: error: expected ','{{$}}
int bad74 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y75 = _Generic(1 = 2 3, int: 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expected ','{{$}}
int bad75 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y76 = _Generic(1, int: 1 = 2 3);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: note: to match this '('{{$}}
int bad76 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y77 = _Generic(i[1] 3, int: 1) + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
int bad77 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y78 = _Generic(1, int: i[1] 3) + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
int bad78 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y79 = __builtin_choose_expr(1 = 2 3, 1, 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: expected ','{{$}}
int bad79 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y80 = __builtin_choose_expr(i[1] 3, 1, 2) + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: expression is not assignable{{$}}
int bad80 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y81 = __builtin_offsetof(struct S, b[1 = 2 3]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: note: to match this '['{{$}}
int bad81 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y82 = __builtin_offsetof(struct S, b[1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: note: to match this '['{{$}}
int bad82 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y83 = __builtin_offsetof(struct S, b[i[1]) + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: expression is not assignable{{$}}
int bad83 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y84 = __builtin_va_arg(1 = 2 3, int) + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: expected ','{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: error: expected a type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:42: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:47: error: expression is not assignable{{$}}
int bad84 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y85 = __builtin_va_arg(i[1] 3, int) + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expected ','{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: expected a type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:46: error: expression is not assignable{{$}}
int bad85 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// (the parenthesis that `__builtin_va_arg` leaves, if nothing is left of it, closes its own)
int y86 = (__builtin_va_arg(p, ) int) + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expected a type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expected ';' after top level declarator{{$}}
int bad86 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y87 = (__builtin_va_arg(i[1], int)) + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: subscripted value is not an array, pointer, or vector{{$}}
int bad87 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y88 = f2(__builtin_va_arg(i[1], int), 1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: error: expected ';' after top level declarator{{$}}
int bad88 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y89 = sizeof(enum { A189 = __builtin_va_arg(p, ) 3 ) });
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: error: expected a type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: expected '}' or ','{{$}}
int bad89 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// in the middle of a conditional operator.
int y90 = i ? 1 = 2 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: expected ':'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: to match this '?'{{$}}
int bad90 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y91 = i ? 1 = 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected ':'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: to match this '?'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:20: error: expected expression{{$}}
int bad91 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y92 = (i ? 1 = 2) + 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: expected ':'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: note: to match this '?'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:21: error: expected expression{{$}}
int bad92 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y93 = i ? i[1] 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected ':'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: to match this '?'{{$}}
int bad93 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y94 = i ? i[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected ':'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: to match this '?'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: error: expected expression{{$}}
int bad94 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// (The undeclared identifier comes last in Clang.)
int y95 = i ? nope;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected ':'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: note: to match this '?'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: error: expected expression{{$}}
int bad95 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// Right after a cast, the parentheses hold a list of expressions: every comma is taken, what is
// after the first expression of which nothing is left is skipped to the parenthesis, and only then
// are the comma operators made, at the parenthesis that opens the list.
int y96 = (int)(i, char);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected expression{{$}}
int bad96 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y97 = (int)(i, T);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: unexpected type name 'T': expected expression{{$}}
int bad97 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y98 = (int)(char)(i, char);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected expression{{$}}
int bad98 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y99 = (int)(i, char)[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected expression{{$}}
int bad99 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y100 = (int)(i, 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:17: error: initializer element is not a compile-time constant{{$}}
int bad100 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y101 = (int)(i, 1 = 2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: to match this '('{{$}}
int bad101 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y102 = (int)(i, i[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: subscripted value is not an array, pointer, or vector{{$}}
int bad102 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y103 = (int)(i, 1 2) + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:31: error: expression is not assignable{{$}}
int bad103 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y104 = (int)(i, j, 1 = 2, i + 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: left operand of comma operator has no effect{{$}}
int bad104 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y105 = (int)(i[1], 1 = 2) + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expression is not assignable{{$}}
int bad105 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y106 = (int)(1 = 2, i[1], 3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: subscripted value is not an array, pointer, or vector{{$}}
int bad106 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y107 = (int)();
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expected expression{{$}}
int bad107 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y108 = (int)(, 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expected expression{{$}}
int bad108 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y109 = (int)(1, );
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expected expression{{$}}
int bad109 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y110 = (int)(1);
int bad110 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y111 = (int)(i == 2 ? 1 : 3, 1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expression is not assignable{{$}}
int bad111 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y112 = (int)(i, (int)(j, char));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expected expression{{$}}
int bad112 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y113 = (int)(i, {1});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expected expression{{$}}
int bad113 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y114 = (int)({ 1; })[1 = 2];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: statement expression not allowed at file scope{{$}}
int bad114 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y115 = f1((int)(i, char), 1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: expression is not assignable{{$}}
int bad115 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y116 = _Generic(1, int: (int)(i, char));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: expected expression{{$}}
int bad116 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y117 = _Generic((int)(i, char), int: 1) + (3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: expression is not assignable{{$}}
int bad117 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y118 = __extension__ (int)(i, char);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expected expression{{$}}
int bad118 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y119 = _Alignof (int)(i, char);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression cannot be followed by a postfix '(' operator; add parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expected expression{{$}}
int bad119 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y120[] = {(int)(i, 1 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:21: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:20: error: initializer element is not a compile-time constant{{$}}
int bad120 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y121[] = {(int)(1 = 2, 3 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: note: to match this '('{{$}}
int bad121 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y122[(int)(i, char)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
int bad122 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
enum { A1123 = (int)(i, char), B1123 = 3 = 4 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expected '}' or ','{{$}}
int bad123 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
_Static_assert((int)(1, 1), "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: left operand of comma operator has no effect{{$}}
int bad124 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// (An undeclared identifier among them: nothing is said of the commas, as nothing is left. It comes
// last in Clang.)
int y125 = (int)(1, 2, nope);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'nope'{{$}}
int bad125 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y126 = (int)(1, nope, 3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expression is not assignable{{$}}
int bad126 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y127 = (int)(1, nope, char);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected expression{{$}}
int bad127 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y128 = (int)(1, nope;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: to match this '('{{$}}
int bad128 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y129 = (int)(1, nope 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: note: to match this '('{{$}}
int bad129 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// The postfix operators after the list are parsed if something is left of each expression, and
// before the commas are made; nothing is said of these if nothing is left of the operator.
int y130 = (int)(i, p)[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: initializer element is not a compile-time constant{{$}}
int bad130 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y131 = (int)(i, p)[1 = 2];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: left operand of comma operator has no effect{{$}}
int bad131 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y132 = (int)(i, p)[i[1]];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: subscripted value is not an array, pointer, or vector{{$}}
int bad132 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y133 = (int)(i, p)[1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: to match this '['{{$}}
int bad133 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y134 = (int)(i, f1)(1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: left operand of comma operator has no effect{{$}}
int bad134 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y135 = (int)(i, f1)(i[1]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: subscripted value is not an array, pointer, or vector{{$}}
int bad135 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y136 = (int)(i, f1)(1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: to match this '('{{$}}
int bad136 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y137 = (int)(i, s).a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: initializer element is not a compile-time constant{{$}}
int bad137 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y138 = (int)(i, s).1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: operand of type 'struct S' where arithmetic or pointer type is required{{$}}
int bad138 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y139 = (int)(i, j)++;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expression is not assignable{{$}}
int bad139 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y140 = (int)(i[1])[1 = 2];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: subscripted value is not an array, pointer, or vector{{$}}
int bad140 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y141 = (int)(i[1], 2)(1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: subscripted value is not an array, pointer, or vector{{$}}
int bad141 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y142 = (int)()[1 = 2];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expected expression{{$}}
int bad142 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y143 = (int)(1, nope)[1 = 2];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expression is not assignable{{$}}
int bad143 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y144 = (int)(1, 2, nope).a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: left operand of comma operator has no effect{{$}}
int bad144 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// The type of the cast: after an error in a bound the commas are made, but not for a type that
// is invalid, unless an operator follows. (Clang reports the negative size last.)
int y145 = (int[1 = 2])(i, 3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expression is not assignable{{$}}
int bad145 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y146 = (int[-1])(i, 3 = 4);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expression is not assignable{{$}}
int bad146 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y147 = (int[-1])(i, p)[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: warning: left operand of comma operator has no effect{{$}}
int bad147 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y148 = (struct I)(i, 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: left operand of comma operator has no effect{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: error: cast to incomplete type 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: note: forward declaration of 'struct I'{{$}}
int bad148 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y149 = (nopetype)(i, 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: use of undeclared identifier 'nopetype'{{$}}
int bad149 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// Not so in other parentheses, where an expression is parsed.
int y150 = (i, char);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: error: initializer element is not a compile-time constant{{$}}
int bad150 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y151 = (int)((i, char));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: error: initializer element is not a compile-time constant{{$}}
int bad151 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y152 = (int)-(i, char);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: error: initializer element is not a compile-time constant{{$}}
int bad152 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y153 = sizeof(i, char);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: to match this '('{{$}}
int bad153 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y154 = sizeof (int)(i, char);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expression cannot be followed by a postfix '(' operator; add parentheses{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: expected expression{{$}}
int bad154 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y155 = (int){(i, char)};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: error: initializer element is not a compile-time constant{{$}}
int bad155 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// `declaration does not declare anything` after a type specifier with an error in its operand,
_Atomic(int[-s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: warning: declaration does not declare anything{{$}}
int bad156 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
__typeof__(-s);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: warning: declaration does not declare anything{{$}}
int bad157 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
__typeof__(-s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:11: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:1: warning: declaration does not declare anything{{$}}
int bad158 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
__typeof__(int[-s]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: warning: declaration does not declare anything{{$}}
int bad159 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
struct R160 { _Atomic(int[-s]); int n; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:15: warning: declaration does not declare anything{{$}}
int bad160 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// but not after one that is invalid.
_Atomic(int[-1]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: array size is negative{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: warning: declaration does not declare anything{{$}}
int bad161 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
__typeof__(i[1]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: subscripted value is not an array, pointer, or vector{{$}}
int bad162 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// The declaration starts at an `_Alignas` of which nothing is left.
_Alignas(i[1]) int;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: warning: declaration does not declare anything{{$}}
int bad163 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
_Alignas() const int;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:1: warning: declaration does not declare anything{{$}}
int bad164 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// A type name with an error in a bound and another one gives no type: nothing is left.
int y165 = arr[sizeof(int[-s];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:15: note: to match this '['{{$}}
int bad165 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y166 = arr[sizeof(int[-s][s];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: invalid argument type 'struct S' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:31: error: size of array has non-integer type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:33: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:15: note: to match this '['{{$}}
int bad166 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
// Clang skips to the end of the file after these; subc goes on after the brackets, or after the
// semicolon.
_Alignas(i[1] int y167;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:9: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:1: warning: declaration does not declare anything{{$}}
int bad167 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y168[] = {[1 + };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected expression{{$}}
int bad168 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y169[] = {[()};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: expected expression{{$}}
int bad169 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y170[] = {[i[1] };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: subscripted value is not an array, pointer, or vector{{$}}
int bad170 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int y171[] = {[(int)s };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: operand of type 'struct S' where arithmetic or pointer type is required{{$}}
int bad171 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
#endif
// CHECK-NEXT: {{^}}END{{$}}
// After these the search for the bracket or the semicolon takes the rest of the file, as in Clang.
#if N != 0
int i; int f1(int);
#endif
#if N == 1
int y172 = f1(i[1];
int bad172 = 1.0 + "";
#endif
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:16: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}END{{$}}
#if N == 2
int y173 = f1(1 +;
int bad173 = 1.0 + "";
#endif
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}END{{$}}
#if N == 3
int y174 = (int)(i, f1(i[1];
int bad174 = 1.0 + "";
#endif
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}END{{$}}
#if N == 4
_Alignas(f1(int y175;
int bad175 = 1.0 + "";
#endif
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:9: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}END{{$}}
#if N == 5
_Alignas(f1(i[1];
int bad176 = 1.0 + "";
#endif
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:9: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}END{{$}}
#if N == 6
int y177[] = {(i[1] };
int bad177 = 1.0 + "";
#endif
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:14: note: to match this '{'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}END{{$}}
#if N == 7
int y178[] = {(nope };
int bad178 = 1.0 + "";
#endif
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:16: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:14: note: to match this '{'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}END{{$}}
#if N == 8
int y179[] = {(1 + };
int bad179 = 1.0 + "";
#endif
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:14: note: to match this '{'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}END{{$}}
#if N == 9
int y180[] = {f1(i[1] };
int bad180 = 1.0 + "";
#endif
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:14: note: to match this '{'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected ';' after top level declarator{{$}}
// CHECK-NEXT: {{^}}END{{$}}
#if N == 10
enum { A1181 = (1 = 2, B1181 };
int bad181 = 1.0 + "";
#endif
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: error: use of undeclared identifier 'B1181'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected '}' or ','{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:6: note: to match this '{'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:{{[0-9]+:[0-9]+}}: error: expected ';' after enum{{$}}
// CHECK-NEXT: {{^}}END{{$}}
