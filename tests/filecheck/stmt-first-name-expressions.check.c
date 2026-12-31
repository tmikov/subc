// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A statement that starts with an undeclared name: Clang corrects it before it decides what the
// statement is; keywords and expressions.
// clang-format off
int zzz; typedef int Count; struct Tagged { int a; } tagged; int number; enum { Enumer }; int function(int); union Uni { int a; }; enum Enn { AA };
void f39(void) { registr int x; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'registr'{{$}}
void f40(void) { unsinged; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'unsinged'; did you mean 'unsigned'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: declaration does not declare anything{{$}}
void f41(void) { voidd; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'voidd'; did you mean 'void'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: declaration does not declare anything{{$}}
void f42(void) { charr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'charr'; did you mean 'char'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: declaration does not declare anything{{$}}
void f43(void) { externn; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'externn'{{$}}
void f44(void) { statc; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'statc'{{$}}
void f45(void) { sizeoff; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'sizeoff'{{$}}
void f46(void) { strct; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'strct'{{$}}
void f47(void) { continu; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'continu'{{$}}
void f48(void) { defaultt; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'defaultt'{{$}}
void f49(void) { casee; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'casee'{{$}}
void f50(void) { inlin; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'inlin'{{$}}
void f51(void) { typof; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'typof'{{$}}
void f52(void) { doubl; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'doubl'; did you mean 'double'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: declaration does not declare anything{{$}}
void f53(void) { _Boool; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier '_Boool'{{$}}
void f54(void) { floatt; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'floatt'; did you mean 'float'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: declaration does not declare anything{{$}}
void f55(void) { shrt; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'shrt'; did you mean 'short'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: declaration does not declare anything{{$}}
void f56(void) { lon; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'lon'; did you mean 'long'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: declaration does not declare anything{{$}}
void f57(void) { while (number) { breka; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: use of undeclared identifier 'breka'{{$}}
void f58(void) { while (number) { continu; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: use of undeclared identifier 'continu'; did you mean 'continue'?{{$}}
void f59(void) { while (number) breka; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: use of undeclared identifier 'breka'{{$}}
void f60(void) { do breka; while (number); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'breka'{{$}}
void f61(void) { intt { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'intt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected identifier or '('{{$}}
void f62(void) { whlie (number) { breka; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: call to undeclared function 'whlie'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: use of undeclared identifier 'breka'{{$}}
void f63(void) { unsinged + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'unsinged'{{$}}
void f64(void) { intt->a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'intt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: expected identifier or '('{{$}}
void f65(void) { intt [1]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'intt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected identifier or '('{{$}}
void f66(void) { intt & x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'intt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected identifier or '('{{$}}
void f67(void) { intt < 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'intt'; did you mean 'int'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected identifier or '('{{$}}
void f68(void) { { intt x; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: use of undeclared identifier 'intt'; did you mean 'int'?{{$}}
void f69(void) { for (;;) { breka; contiue; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'breka'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: use of undeclared identifier 'contiue'; did you mean 'continue'?{{$}}
void f70(void) { for (;;) contiue; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'contiue'; did you mean 'continue'?{{$}}
void f71(void) { contiue; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'contiue'{{$}}
void f72(void) { brea; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'brea'{{$}}
void f73(void) { for (;;) brea; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'brea'; did you mean 'break'?{{$}}
void f74(void) { do contiue; while (number); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'contiue'; did you mean 'continue'?{{$}}
void f75(void) { number; numbr; numbr.a.b + numbr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'numbr'; did you mean 'number'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-90]]:66: note: 'number' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: error: use of undeclared identifier 'numbr'; did you mean 'number'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-92]]:66: note: 'number' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:38: error: member reference base type 'int' is not a structure or union{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:45: error: use of undeclared identifier 'numbr'; did you mean 'number'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-95]]:66: note: 'number' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:18: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:26: warning: expression result unused{{$}}
void f76(void) { if (numbr) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: use of undeclared identifier 'numbr'; did you mean 'number'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-100]]:66: note: 'number' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:29: note: put the semicolon on a separate line to silence this warning{{$}}
void f77(void) { while (number) intt = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: use of undeclared identifier 'intt'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
