// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// `break` and `continue` are suggested in an expression where they could be a statement, the
// conditions of a loop included.
// clang-format off
void f201(int n) { for (int i = brek + 1; ; ) ; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:33: error: use of undeclared identifier 'brek'{{$}}
void f202(int n) { for (n = brek + 1; ; ) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'brek'{{$}}
void f203(int n) { while (n) for (n = brek + 1; ; ) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expected expression{{$}}
void f204(int n) { for (; ; brek) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'brek'{{$}}
void f205(int n) { for (; ; ) n = brek; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expected expression{{$}}
void f206(int n) { for (; ; ) { } n = brek; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: use of undeclared identifier 'brek'{{$}}
void f207(int n) { do n = brek; while (n); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected expression{{$}}
void f208(int n) { do { } while (contnue == 1); n = contnue; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: use of undeclared identifier 'contnue'; did you mean 'continue'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: error: use of undeclared identifier 'contnue'{{$}}
void f209(int n) { if (n) n = brek; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared identifier 'brek'{{$}}
void f210(int n) { while (n) { int a = brek; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: expected expression{{$}}
void f211(int n) { while (n) { enum { A = brek }; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: expected expression{{$}}
void f212(int n) { while (n) { struct { int a[brek]; } s; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: use of undeclared identifier 'brek'{{$}}
void f213(int n) { n = brek + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'brek'{{$}}
int f214(int n) { do n = 1; while (brek < 1); while (n) { } n = brek; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: error: use of undeclared identifier 'brek'{{$}}
int f215(int n) { while (n) { for (n = 1; n < brek; n++) ; n = contnue; } n = contnue; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:64: error: use of undeclared identifier 'contnue'; did you mean 'continue'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:64: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:79: error: use of undeclared identifier 'contnue'{{$}}
int f216(int n) { for (; n; ) { do ; while (n < brek); n = brek; } n = brek + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: use of undeclared identifier 'brek'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:72: error: use of undeclared identifier 'brek'{{$}}
int f217(int n) { if (n) n = brek; else n = brek; while (n) if (n) n = 1; else n = brek; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'brek'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: use of undeclared identifier 'brek'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:84: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:84: error: expected expression{{$}}
void f218(int n) { while (brek < n) ; n = brek; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: use of undeclared identifier 'brek'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:37: note: put the semicolon on a separate line to silence this warning{{$}}
void f219(int n) { while (contnue < n) ; n = contnue; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'contnue'; did you mean 'continue'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: error: use of undeclared identifier 'contnue'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:40: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:40: note: put the semicolon on a separate line to silence this warning{{$}}
void f220(int n) { for (; brek < n; ) ; n = brek; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: error: use of undeclared identifier 'brek'{{$}}
void f221(int n) { for (; ; n = brek + 1) ; n = brek; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:49: error: use of undeclared identifier 'brek'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:43: warning: for loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:43: note: put the semicolon on a separate line to silence this warning{{$}}
void f222(int n) { while (n) { while (brek[) ; n = brek; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expected expression{{$}}
// CHECK-NEXT: {{^}}END{{$}}
