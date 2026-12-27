// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A statement that starts with an undeclared name: Clang corrects it before it decides what the
// statement is; types.
// clang-format off
int zzz; typedef int Count; struct Tagged { int a; } tagged; int number; enum { Enumer }; int function(int); union Uni { int a; }; enum Enn { AA };
void f0(void) { Countt x; x = 1; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:17: error: unknown type name 'Countt'; did you mean 'Count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: 'Count' declared here{{$}}
void f1(void) { Countt * x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: unknown type name 'Countt'; did you mean 'Count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:22: note: 'Count' declared here{{$}}
void f2(void) { Countt x, y = zz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: unknown type name 'Countt'; did you mean 'Count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:22: note: 'Count' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: use of undeclared identifier 'zz'{{$}}
void f3(void) { Countt; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'Countt'{{$}}
void f4(void) { Countt + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'Countt'{{$}}
void f5(void) { Countt = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'Countt'{{$}}
void f6(void) { Tagged x; x.a = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: must use 'struct' tag to refer to type 'Tagged'{{$}}
void f7(void) { Tagged *x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: must use 'struct' tag to refer to type 'Tagged'{{$}}
void f8(void) { Tagged; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: must use 'struct' tag to refer to type 'Tagged'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: warning: declaration does not declare anything{{$}}
void f9(void) { Tagged = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: must use 'struct' tag to refer to type 'Tagged'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected identifier or '('{{$}}
void f10(void) { Tagged + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: must use 'struct' tag to refer to type 'Tagged'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expected identifier or '('{{$}}
void f12(void) { strct Tagged x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'strct'; did you mean 'struct'?{{$}}
void f13(void) { Tagged; Tagged x; x.a = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: must use 'struct' tag to refer to type 'Tagged'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: declaration does not declare anything{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: error: must use 'struct' tag to refer to type 'Tagged'{{$}}
void f16(void) { Uni x; Enn y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: must use 'union' tag to refer to type 'Uni'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: must use 'enum' tag to refer to type 'Enn'{{$}}
void f17(void) { Countt & x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: unknown type name 'Countt'; did you mean 'Count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-41]]:22: note: 'Count' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: error: expected identifier or '('{{$}}
void f18(void) { Countt [1]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: unknown type name 'Countt'; did you mean 'Count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-45]]:22: note: 'Count' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: error: expected identifier or '('{{$}}
void f19(void) { Countt.a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'Countt'{{$}}
void f20(void) { Countt { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'Countt'{{$}}
void f21(void) { Countt int x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'Countt'{{$}}
void f23(void) { struct Loc { int a; }; Loc x; x.a = 1; Locc y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: must use 'struct' tag to refer to type 'Loc'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: error: use of undeclared identifier 'Locc'{{$}}
void f24(void) { { struct Loc { int a; }; } Loc x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: use of undeclared identifier 'Loc'{{$}}
void f25(void) { struct Loc { int a; }; Loc(x); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: call to undeclared function 'Loc'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: use of undeclared identifier 'x'{{$}}
void f27(void) { int Tagged = 1; Tagged = 2; }
void f28(void) { Uni x; x.a = 1; Enn e = AA; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: must use 'union' tag to refer to type 'Uni'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: must use 'enum' tag to refer to type 'Enn'{{$}}
void f29(void) { Uni *x = 0; x->a = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: must use 'union' tag to refer to type 'Uni'{{$}}
void f30(void) { Uni [3]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: must use 'union' tag to refer to type 'Uni'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: expected identifier or '('{{$}}
// CHECK-NEXT: {{^}}END{{$}}
