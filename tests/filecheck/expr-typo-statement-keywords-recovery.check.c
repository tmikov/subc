// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// What is parsed after a keyword that a correction put in an expression.
// clang-format off
void f101(int n) { --whlie; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:22: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected expression{{$}}
void f102(int n) { ++*whlie; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected expression{{$}}
void f103(int n) { if (n) ++whlie; else n = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected expression{{$}}
void f104(int n) { if (whlie + 1) n = 1; else n = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected expression{{$}}
void f105(int n) { while (whlie + 1) n = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected expression{{$}}
void f106(int n) { for (n = whlie; n; ) n = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expected expression{{$}}
void f107(int n) { for (; whlie; ) n = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected expression{{$}}
void f108(int n) { for (; whlie == 1; ) n = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected expression{{$}}
void f109(int n) { for (; ; whlie++) n = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: note: to match this '('{{$}}
void f110(int n) { do n = 1; while (whlie + 1); zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: use of undeclared identifier 'zz'{{$}}
void f111(int n) { return whlie + zz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected expression{{$}}
void f112(int n) { n = whlie, n = zz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected expression{{$}}
void f113(int n) { int a = whlie, b = zz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: use of undeclared identifier 'zz'{{$}}
void f114(int n) { int a[] = {whlie, zz}, b = zz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: error: use of undeclared identifier 'zz'{{$}}
void f115(int n) { int a[whlie], b = zz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: expected ';' at end of declaration{{$}}
void f116(int n) { ++ ++whlie + zz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected expression{{$}}
void f117(int n) { ++ --whlie; zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: error: use of undeclared identifier 'zz'{{$}}
void f118(int n) { n = -++whlie; zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: error: use of undeclared identifier 'zz'{{$}}
void f119(int n) { n = ++szeof n; zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'szeof'; did you mean 'sizeof'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: use of undeclared identifier 'zz'{{$}}
void f120(int n) { n = (++whlie); zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'whlie'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: use of undeclared identifier 'zz'{{$}}
void f121(int n) { n = (++whlie + 1); zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: use of undeclared identifier 'zz'{{$}}
void f122(int n) { int a = ++whlie, b = zz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: use of undeclared identifier 'zz'{{$}}
void f123(int n) { if (++whlie > 1) n = zz; else n = zy; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: use of undeclared identifier 'zz'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:54: error: use of undeclared identifier 'zy'{{$}}
void f138(int n) { n = foq + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'foq'; did you mean 'for'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected expression{{$}}
void f140(int n) { n = n[whlie]; zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'whlie'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:25: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:34: error: use of undeclared identifier 'zz'{{$}}
void f141(int n) { n = _Generic(n, int: retrun, default: 1); zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: use of undeclared identifier 'retrun'; did you mean 'return'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: error: use of undeclared identifier 'zz'{{$}}
int f142(int n) { return n + retrun 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'retrun'; did you mean 'return'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expected expression{{$}}
int f143(int n) { return esle; zz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'esle'; did you mean 'else'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: error: use of undeclared identifier 'zz'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
