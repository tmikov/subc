// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A statement that starts with an undeclared name: Clang corrects it before it decides what the
// statement is; keywords.
// clang-format off
int zzz; typedef int Count; struct Tagged { int a; } tagged; int number; enum { Enumer }; int function(int); union Uni { int a; }; enum Enn { AA };
void f0(void) { intt x; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'intt'; did you mean 'int'?{{$}}
void f1(void) { intt x; x = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'intt'; did you mean 'int'?{{$}}
void f2(void) { intt *x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'intt'; did you mean 'int'?{{$}}
void f3(void) { intt (x); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared function 'intt'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: use of undeclared identifier 'x'{{$}}
void f4(void) { intt; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'intt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: warning: declaration does not declare anything{{$}}
void f5(void) { intt x = zz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'intt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: use of undeclared identifier 'zz'{{$}}
void f6(void) { whille (number) number--; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: call to undeclared function 'whille'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expected ';' after expression{{$}}
void f7(void) { whille { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'whille'; did you mean 'while'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected '(' after 'while'{{$}}
void f8(void) { retrun 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'retrun'{{$}}
void f9(void) { retrun; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'retrun'; did you mean 'return'?{{$}}
void f10(void) { taggd.a = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'taggd'; did you mean 'tagged'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:54: note: 'tagged' declared here{{$}}
void f11(void) { taggd = tagged; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'taggd'; did you mean 'tagged'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:54: note: 'tagged' declared here{{$}}
void f12(void) { taggd.b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'taggd'; did you mean 'tagged'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-34]]:54: note: 'tagged' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: error: no member named 'b' in 'struct Tagged'{{$}}
void f13(void) { Enumr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'Enumr'; did you mean 'Enumer'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-38]]:81: note: 'Enumer' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: warning: expression result unused{{$}}
void f14(void) { Enumr = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'Enumr'{{$}}
void f15(void) { functon; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'functon'; did you mean 'function'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-44]]:95: note: 'function' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: warning: expression result unused{{$}}
void f16(void) { functon(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'functon'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: note: did you mean 'function'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-49]]:95: note: 'function' declared here{{$}}
void f17(void) { functon = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'functon'{{$}}
void f18(void) { if (number) retrun 1; else numbr = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'retrun'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: use of undeclared identifier 'numbr'; did you mean 'number'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-55]]:66: note: 'number' declared here{{$}}
void f20(void) { if (number) numbr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'numbr'; did you mean 'number'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-58]]:66: note: 'number' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: warning: expression result unused{{$}}
void f21(void) { breka; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'breka'{{$}}
void f22(void) { els; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'els'; did you mean 'else'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: expected expression{{$}}
void f23(void) { els number; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'els'; did you mean 'else'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: expected expression{{$}}
void f24(void) { contineu; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'contineu'{{$}}
void f25(void) { statc int x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'statc'{{$}}
void f26(void) { conts int x = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'conts'{{$}}
void f27(void) { unsinged x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'unsinged'; did you mean 'unsigned'?{{$}}
void f28(void) { unsinged int x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'unsinged'{{$}}
void f29(void) { strct x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'strct'; did you mean 'struct'?{{$}}
void f30(void) { sizeoff number; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'sizeoff'; did you mean 'sizeof'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: expression result unused{{$}}
void f31(void) { sizeoff(number); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'sizeoff'; ISO C99 and later do not support implicit function declarations{{$}}
void f32(void) { sizof(int); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'sizof'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected expression{{$}}
void f33(void) { fro (;;) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'fro'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected expression{{$}}
void f34(void) { swich (number) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'swich'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expected ';' after expression{{$}}
void f36(void) { doo { } while (number); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'doo'; did you mean 'do'?{{$}}
void f37(void) { voidd *p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'voidd'; did you mean 'void'?{{$}}
void f38(void) { externn int x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'externn'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
