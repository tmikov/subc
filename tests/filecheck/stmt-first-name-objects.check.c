// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A statement that starts with an undeclared name: Clang corrects it before it decides what the
// statement is; objects.
// clang-format off
int zzz; typedef int Count; struct Tagged { int a; } tagged; int number; enum { Enumer }; int function(int); union Uni { int a; }; enum Enn { AA };
void f0(void) { int count; coutn = zz; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'coutn'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: use of undeclared identifier 'zz'{{$}}
void f1(void) { int count; coutn = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'coutn'{{$}}
void f2(void) { int count; cunt + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'cunt'; did you mean 'count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: 'count' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: warning: expression result unused{{$}}
void f3(void) { int count; cunt; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'cunt'; did you mean 'count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: 'count' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: warning: expression result unused{{$}}
void f4(void) { int count; cunt++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'cunt'; did you mean 'count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: 'count' declared here{{$}}
void f5(void) { int count; cunt * 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'cunt'; did you mean 'count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: 'count' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: warning: expression result unused{{$}}
void f6(void) { int count; cunt * x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'cunt'; did you mean 'count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: 'count' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: use of undeclared identifier 'x'{{$}}
void f7(void) { int count; cunt.a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'cunt'; did you mean 'count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: 'count' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: error: member reference base type 'int' is not a structure or union{{$}}
void f8(void) { int count; cunt[1]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'cunt'; did you mean 'count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: 'count' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: error: subscripted value is not an array, pointer, or vector{{$}}
void f9(void) { int count; cunt x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'cunt'; did you mean 'count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: 'count' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:33: error: use of undeclared identifier 'x'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:28: warning: expression result unused{{$}}
void f10(void) { int count; cunt ? 1 : 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'cunt'; did you mean 'count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'count' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: warning: expression result unused{{$}}
void f11(void) { do countr + und; while (zzzz); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: use of undeclared identifier 'countr'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: use of undeclared identifier 'und'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: error: use of undeclared identifier 'zzzz'; did you mean 'zzz'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-47]]:5: note: 'zzz' declared here{{$}}
void f12(void) { int countt; do countr + und; while (zzzz); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: use of undeclared identifier 'countr'; did you mean 'countt'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'countt' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: error: use of undeclared identifier 'und'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:54: error: use of undeclared identifier 'zzzz'; did you mean 'zzz'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-53]]:5: note: 'zzz' declared here{{$}}
void f13(void) { int countt; countr + und; zzzz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'countr'; did you mean 'countt'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'countt' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: use of undeclared identifier 'und'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: error: use of undeclared identifier 'zzzz'; did you mean 'zzz'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-59]]:5: note: 'zzz' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:44: warning: expression result unused{{$}}
void f14(void) { typedeff int T; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'typedeff'{{$}}
void f15(void) { int intx; intt = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'intt'; did you mean 'intx'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'intx' declared here{{$}}
void f16(void) { int intx; intt + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'intt'; did you mean 'intx'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'intx' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: warning: expression result unused{{$}}
void f17(void) { int intx; intt.a; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'intt'{{$}}
void f18(void) { int charr1; charr = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'charr'; did you mean 'charr1'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'charr1' declared here{{$}}
void f19(void) { int charrx; chars = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'chars'{{$}}
void f20(void) { extern int foo(int); fooo; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: use of undeclared identifier 'fooo'; did you mean 'foo'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: 'foo' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: warning: expression result unused{{$}}
void f21(void) { extern int foo(int); fooo + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: use of undeclared identifier 'fooo'; did you mean 'foo'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: 'foo' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: warning: expression result unused{{$}}
void f22(void) { extern int foo(int); fooo = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: use of undeclared identifier 'fooo'{{$}}
void f23(void) { extern int foo(int); foooo(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: call to undeclared function 'foooo'; ISO C99 and later do not support implicit function declarations{{$}}
void f24(void) { int (*fpp)(int); fppp = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: use of undeclared identifier 'fppp'; did you mean 'fpp'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: 'fpp' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: incompatible integer to pointer conversion assigning to 'int (*)(int)' from 'int'{{$}}
void f25(void) { int countr; countrr = countrs; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'countrr'; did you mean 'countr'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'countr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: use of undeclared identifier 'countrs'; did you mean 'countr'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:22: note: 'countr' declared here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
