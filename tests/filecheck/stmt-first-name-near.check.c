// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A statement that starts with an undeclared name: Clang corrects it before it decides what the
// statement is; what is near it but cannot be there.
// clang-format off
int zzz; typedef int Count; struct Tagged { int a; } tagged; int number; enum { Enumer }; int function(int); union Uni { int a; }; enum Enn { AA };
void f26(void) { int countr; countrr + countrs; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'countrr'; did you mean 'countr'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'countr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: use of undeclared identifier 'countrs'; did you mean 'countr'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:22: note: 'countr' declared here{{$}}
void f28(void) { int countr; countrr; countrr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'countrr'; did you mean 'countr'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'countr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: use of undeclared identifier 'countrr'; did you mean 'countr'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:22: note: 'countr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:30: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:39: warning: expression result unused{{$}}
void f29(void) { int countr; qqqqqq + countrs; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'qqqqqq'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: use of undeclared identifier 'countrs'; did you mean 'countr'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: 'countr' declared here{{$}}
void f30(void) { int countr; countrr.x + countrs; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'countrr'; did you mean 'countr'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'countr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: member reference base type 'int' is not a structure or union{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:42: error: use of undeclared identifier 'countrs'; did you mean 'countr'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:22: note: 'countr' declared here{{$}}
void f31(void) { static int counter; countr += zz; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: error: use of undeclared identifier 'zz'{{$}}
void f32(void) { if (number) countr = 1; else countr = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'countr'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: use of undeclared identifier 'countr'{{$}}
void f33(void) { int bcdeh(int); int bcdxy; bcdef = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: use of undeclared identifier 'bcdef'{{$}}
void f34(void) { typedef int bcdeh; int bcdxy; bcdef.x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: use of undeclared identifier 'bcdef'{{$}}
void f35(void) { enum { bcdeh }; int bcdxy; bcdef = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: use of undeclared identifier 'bcdef'{{$}}
void f36(void) { int doubxy; doublf = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'doublf'; did you mean 'doubxy'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'doubxy' declared here{{$}}
void f37(void) { int doubxy; doublf int; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'doublf'; did you mean 'doubxy'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'doubxy' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: warning: declaration does not declare anything{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:30: warning: expression result unused{{$}}
void f38(void) { int bcdefh(int); int bcdexy; bcdefg = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: use of undeclared identifier 'bcdefg'; did you mean 'bcdexy'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: note: 'bcdexy' declared here{{$}}
void f39(void) { int doubxy; doublf + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'doublf'; did you mean 'doubxy'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'doubxy' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: warning: expression result unused{{$}}
void f40(void) { int chaxy; chars = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'chars'{{$}}
void f41(void) { int chaxy; chars + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'chars'{{$}}
void f42(void) { int longxy; longst = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'longst'; did you mean 'longxy'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'longxy' declared here{{$}}
void f43(void) { int longxz; longst = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'longst'; did you mean 'longxz'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'longxz' declared here{{$}}
void f44(void) { int longsxx; longsty = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared identifier 'longsty'; did you mean 'longsxx'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'longsxx' declared here{{$}}
void f45(void) { int xoid2; int voidz = 1; voidy = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: use of undeclared identifier 'voidy'; did you mean 'voidz'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: note: 'voidz' declared here{{$}}
void f46(void) { int swixyh; switcz = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'switcz'{{$}}
void f47(void) { int whixxe; whilee = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: use of undeclared identifier 'whilee'; did you mean 'whixxe'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'whixxe' declared here{{$}}
void f48(void) { int structy; strucq = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared identifier 'strucq'; did you mean 'structy'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: 'structy' declared here{{$}}
void f49(void) { int bcdxy; bcdef = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'bcdef'{{$}}
void f50(void) { int bcdxy; bcdef + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared identifier 'bcdef'{{$}}
void f51(void) { struct bcdeh { int a; }; int bcdxy; bcdef = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: error: use of undeclared identifier 'bcdef'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
