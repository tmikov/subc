// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The keywords that start a statement, suggested for a name in an expression of a function, are then
// what the parser goes on with.
// clang-format off
void f1(int n) { ypeof x; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'ypeof'{{$}}
void f2(int n) { n = ypeof + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: use of undeclared identifier 'ypeof'{{$}}
void f3(int n) { n = sizeof(ypeof); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'ypeof'{{$}}
int a4 = sizeof(ypeof);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'ypeof'{{$}}
void f5(int n) { n = n + esle; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'esle'; did you mean 'else'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected expression{{$}}
void f6(int n) { n = whlie; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: expected expression{{$}}
void f7(int n) { n = (whlie); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'whlie'{{$}}
void f8(int n) { f8(whlie); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'whlie'{{$}}
int x9 = whlie;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: use of undeclared identifier 'whlie'{{$}}
int x10 = whlie + 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: use of undeclared identifier 'whlie'{{$}}
void f11(int a[whlie]) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'whlie'{{$}}
void f12(int n) { n = n ? whlie : 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:27: error: expected ':'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:25: note: to match this '?'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:27: error: expected expression{{$}}
void f13(int n) { n = dfault; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'dfault'{{$}}
void f14(int n) { int whale; n = whlie + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: use of undeclared identifier 'whlie'; did you mean 'whale'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: 'whale' declared here{{$}}
void f15(int n) { int bile, mile; n = wile + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: use of undeclared identifier 'wile'{{$}}
void f16(int n) { n = elsf + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'elsf'; did you mean 'else'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected expression{{$}}
void f17(int n) { n = doo + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'doo'; did you mean 'do'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected expression{{$}}
void f18(int n) { n = iff + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'iff'; did you mean 'if'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected expression{{$}}
void f19(int n) { return retrun + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'retrun'; did you mean 'return'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected expression{{$}}
void f20(int n) { struct { enum { A = whlie } e; } s; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: use of undeclared identifier 'whlie'{{$}}
void f21(int n) { struct { int a; } s = { whlie }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: expected expression{{$}}
void f22(int n) { struct { int a; int b[sizeof(whlie + 1)]; } s; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: use of undeclared identifier 'whlie'{{$}}
void f23(int n) { enum { A = sizeof(struct { int a[whlie]; }) }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: error: use of undeclared identifier 'whlie'{{$}}
void f24(int n) { enum { A = (itn)1 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared identifier 'itn'{{$}}
void f25(int n) { enum { A = szeof(int) }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: call to undeclared function 'szeof'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expected expression{{$}}
void f26(int n) { enum { A = szeof n }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'szeof'; did you mean 'sizeof'?{{$}}
enum { A = szeof 1 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'szeof'; did you mean 'sizeof'?{{$}}
enum { A = (itn)1 };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: use of undeclared identifier 'itn'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: error: redefinition of enumerator 'A'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:8: note: previous definition is here{{$}}
int a29[(itn)1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: use of undeclared identifier 'itn'{{$}}
int a30[(itn) + 1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: use of undeclared identifier 'itn'{{$}}
void f31(int n) { int a[(itn) + 1]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'itn'{{$}}
void f32(int n) { ++whlie + zz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: expected expression{{$}}
void f33(int n) { n = n ? while : 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected ':'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: note: to match this '?'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:27: error: expected expression{{$}}
void f34(int n) { n = while; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected expression{{$}}
void f35(int n) { n = whlie n; zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: error: use of undeclared identifier 'zz'{{$}}
void f36(int n) { n = whlie + zz; zy = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: use of undeclared identifier 'zy'{{$}}
void f37(int n) { n = f37(whlie, zz, 1); zy = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: error: use of undeclared identifier 'zz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:42: error: use of undeclared identifier 'zy'{{$}}
void f38(int n) { n = gotoo + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'gotoo'; did you mean 'goto'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected expression{{$}}
void f39(int n) { n = whlie + a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected expression{{$}}
void f40(int n) { n = (itn n); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'itn'{{$}}
void f41(int n) { n = (itn, n); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'itn'{{$}}
void f42(int n) { n = n - -whlie; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: expected expression{{$}}
void f43(int n) { n = sizeof -whlie; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expected expression{{$}}
void f44(int n) { n = sizeof ++whlie; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expected expression{{$}}
void f45(int n) { n = __extension__ whlie; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expected expression{{$}}
void f46(int n) { n = (int)++whlie; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: expected expression{{$}}
void f47(int n) { n = &whlie->a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected expression{{$}}
// CHECK-NEXT: {{^}}END{{$}}
