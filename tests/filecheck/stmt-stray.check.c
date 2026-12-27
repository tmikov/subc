// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -w -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Tokens where no statement starts, and expressions cut short. `i = (1 = 2);` shows where the parse
// goes on.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; _Complex double cd;
struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; enum E { EA, EB, EC = 5 } e;
struct I; extern struct I inc; struct I *pi;
int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int);
void a001(void) { else ; i = (1 = 2); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: expression is not assignable{{$}}
void a002(void) { else i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
void a003(void) { else { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
void a004(void) { else i = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: expression is not assignable{{$}}
void a005(void) { if (i) j = 1; j = 2; else j = 3; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: error: expression is not assignable{{$}}
void a006(void) { if (i) { } ; else { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expected expression{{$}}
void a007(void) { if (i) ;; else ; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: expression is not assignable{{$}}
void a008(void) { then i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'then'{{$}}
void a009(void) { *; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expression is not assignable{{$}}
void a010(void) { * i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: indirection requires pointer operand ('int' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: expression is not assignable{{$}}
void a011(void) { +; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expression is not assignable{{$}}
void a012(void) { ,; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: expression is not assignable{{$}}
void a013(void) { .; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expression is not assignable{{$}}
void a014(void) { ...; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
void a015(void) { =; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: expression is not assignable{{$}}
void a016(void) { = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
void a017(void) { ) i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
void a018(void) { ) ; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expression is not assignable{{$}}
void a019(void) { ); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expression is not assignable{{$}}
void a020(void) { )); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expression is not assignable{{$}}
void a021(void) { ] i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
void a022(void) { ];  i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expression is not assignable{{$}}
void a023(void) { ]; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expression is not assignable{{$}}
void a024(void) { : i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
void a025(void) { ? ; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:21: error: expected ':'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: note: to match this '?'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:21: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:30: error: expression is not assignable{{$}}
void a026(void) {  i = (1 = 2); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: expression is not assignable{{$}}
void a027(void) { 1 +; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
void a028(void) { ( i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: note: to match this '('{{$}}
void a029(void) { [1]; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
void a030(void) { i = ; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expression is not assignable{{$}}
void a031(void) { i = +; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: expression is not assignable{{$}}
void a032(void) { i = 1 + ; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expression is not assignable{{$}}
void a033(void) { i + i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expression is not assignable{{$}}
void a034(void) { f1(1,); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a035(void) { f1(1 2); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: expression is not assignable{{$}}
void a036(void) { f1(,1); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a037(void) { (1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: error: expression is not assignable{{$}}
void a038(void) { (1 + ; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: expression is not assignable{{$}}
void a039(void) { ((1); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: error: expression is not assignable{{$}}
void a040(void) { p[1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: expression is not assignable{{$}}
void a041(void) { p[1 2]; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: error: expression is not assignable{{$}}
void a042(void) { p[]; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
void a043(void) { s.; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expression is not assignable{{$}}
void a044(void) { s.1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
void a045(void) { ps->; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expression is not assignable{{$}}
void a046(void) { sizeof; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a047(void) { sizeof(); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expression is not assignable{{$}}
void a048(void) { (int); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: expression is not assignable{{$}}
void a049(void) { (int) i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expression is not assignable{{$}}
void a050(void) { (nope)1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expression is not assignable{{$}}
void a051(void) { L i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'L'{{$}}
void a052(void) { L ; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'L'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expression is not assignable{{$}}
void a053(void) { nope; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expression is not assignable{{$}}
void a054(void) { nope i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'nope'{{$}}
void a055(void) { nope x; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a056(void) { nope x = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: expression is not assignable{{$}}
void a057(void) { nope *x; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: use of undeclared identifier 'x'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: expression is not assignable{{$}}
void a058(void) { nope * i; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expression is not assignable{{$}}
void a059(void) { nope(1) i; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: call to undeclared function 'nope'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: expression is not assignable{{$}}
void a060(void) { undef_t x, y; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'undef_t'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: expression is not assignable{{$}}
void a061(void) { while i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected '(' after 'while'{{$}}
void a062(void) { if i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected '(' after 'if'{{$}}
void a063(void) { do i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expected 'while' in do/while loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: note: to match this 'do'{{$}}
void a064(void) { for i = (1 = 2); }
void a065(void) { return +; i = (1 = 2); }
void a066(void) { return (1; i = (1 = 2); }
void a067(void) { return ); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expression is not assignable{{$}}
void a068(void) { return ] i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected expression{{$}}
void a069(void) { break; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: 'break' statement not in loop or switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: expression is not assignable{{$}}
void a070(void) { x = y = z; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'x'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: use of undeclared identifier 'y'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:27: error: use of undeclared identifier 'z'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: error: expression is not assignable{{$}}
void a071(void) { __extension__; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
void a072(void) { __extension__ x; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: use of undeclared identifier 'x'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: expression is not assignable{{$}}
void a073(void) { / 2; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
void a074(void) { ->a; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}END{{$}}
