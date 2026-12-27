// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -w -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A `;` missing: after an expression the next token begins a statement, after `return` and the like
// the rest is skipped. `i = (1 = 2);` shows where the parse goes on.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; _Complex double cd;
struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; enum E { EA, EB, EC = 5 } e;
struct I; extern struct I inc; struct I *pi;
int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int);
void a001(void) { i = 1 i = (1 = 2); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expression is not assignable{{$}}
void a002(void) { i = 1
 i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: expression is not assignable{{$}}
void a003(void) { f0() i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
void a004(void) { i i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: expression is not assignable{{$}}
void a005(void) { return i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expression is not assignable{{$}}
void a006(void) { return 1 i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: void function 'a006' should not return a value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected ';' after return statement{{$}}
void a007(void) { break i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: 'break' statement not in loop or switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expression is not assignable{{$}}
void a008(void) { continue i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: 'continue' statement not in loop statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expression is not assignable{{$}}
void a009(void) { do ; while (i) i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expected ';' after do/while statement{{$}}
void a010(void) { i = 1 2; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expression is not assignable{{$}}
void a011(void) { i = 1 j = 2; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
void a012(void) { i = 1; ; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expression is not assignable{{$}}
void a013(void) { i = 1,; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a014(void) { i j; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
void a015(void) { i j k; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: error: expression is not assignable{{$}}
void a016(void) { i 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
void a017(void) { return 1 2; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: void function 'a017' should not return a value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected ';' after return statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: error: expression is not assignable{{$}}
void a018(void) { break 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: 'break' statement not in loop or switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expression is not assignable{{$}}
void a019(void) { i = 1, j = 2 i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
void a020(void) { f0() f0(); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expression is not assignable{{$}}
void a021(void) { "a" i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expression is not assignable{{$}}
void a022(void) { i++ i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expression is not assignable{{$}}
void a023(void) { { i = 1 } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expression is not assignable{{$}}
void a024(void) { { return } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expression is not assignable{{$}}
void a025(void) { { f0() } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expression is not assignable{{$}}
void a026(void) { while (i) i = 1 i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expression is not assignable{{$}}
void a027(void) { if (i) i = 1 i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
void a028(void) { if (i) i = 1 else j = 2; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: expression is not assignable{{$}}
void a029(void) { if (i) return else j = 2; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: expression is not assignable{{$}}
void a030(void) { if (i) break else j = 2; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: 'break' statement not in loop or switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: expression is not assignable{{$}}
void a031(void) { i = 1) i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected expression{{$}}
void a032(void) { i = 1]; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: extraneous ']' before ';'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a033(void) { i = 1) + 2; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: error: expression is not assignable{{$}}
void a034(void) { f1(1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: error: expression is not assignable{{$}}
void a035(void) { arr[1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:33: error: expression is not assignable{{$}}
void a036(void) { i = 1
if (j) j = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: expression is not assignable{{$}}
void a037(void) { f1(1),; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a038(void) { break: i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: 'break' statement not in loop or switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: expected expression{{$}}
void a039(void) { for (;;) break: i = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expected ';' after break statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: expression is not assignable{{$}}
void a040(void) { return 1, i = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: void function 'a040' should not return a value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: expression is not assignable{{$}}
void a041(void) { do ; while (i), i = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expected ';' after do/while statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}END{{$}}
