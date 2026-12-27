// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -w -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The brackets of `if`, `while`, `do` and `for`, missing, or one too many. `i = (1 = 2);` shows
// where the parse goes on.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; _Complex double cd;
struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; enum E { EA, EB, EC = 5 } e;
struct I; extern struct I inc; struct I *pi;
int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int);
void a001(void) { if i) ;; i = (1 = 2); }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected '(' after 'if'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expression is not assignable{{$}}
void a002(void) { if i) j = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected '(' after 'if'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
void a003(void) { if i ;; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected '(' after 'if'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a004(void) { if i { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected '(' after 'if'{{$}}
void a005(void) { if (i ;; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: expression is not assignable{{$}}
void a006(void) { if (i j = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: expression is not assignable{{$}}
void a007(void) { if (i { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: to match this '('{{$}}
void a008(void) { if (i)) ;; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expression is not assignable{{$}}
void a009(void) { if (i)) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: expression is not assignable{{$}}
void a010(void) { if () ;; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expression is not assignable{{$}}
void a011(void) { if () { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expression is not assignable{{$}}
void a012(void) { if ;; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected '(' after 'if'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expression is not assignable{{$}}
void a013(void) { if { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected '(' after 'if'{{$}}
void a014(void) { if (i j) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: expression is not assignable{{$}}
void a015(void) { if (i;) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: expression is not assignable{{$}}
void a016(void) { if (i,) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: expression is not assignable{{$}}
void a017(void) { if (int) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
void a018(void) { if (1 +) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
void a019(void) { if ((i) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: to match this '('{{$}}
void a020(void) { if ((1 = 2)) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: expression is not assignable{{$}}
void a021(void) { if (nope) nope2; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: use of undeclared identifier 'nope2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: expression is not assignable{{$}}
void a022(void) { if (i[1]) nope2; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: use of undeclared identifier 'nope2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: expression is not assignable{{$}}
void a023(void) { if (i[1]) nope2; else nope3; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: use of undeclared identifier 'nope2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: use of undeclared identifier 'nope3'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: error: expression is not assignable{{$}}
void a024(void) { if (i) ) j = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expression is not assignable{{$}}
void a025(void) { if (i) else j = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: expression is not assignable{{$}}
void a026(void) { if (i) else i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected expression{{$}}
void a027(void) { if (i) { } else i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: expression is not assignable{{$}}
void a028(void) { if (i) i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expression is not assignable{{$}}
void a029(void) { while i) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected '(' after 'while'{{$}}
void a030(void) { while () { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
void a031(void) { while (i { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: to match this '('{{$}}
void a032(void) { while ; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected '(' after 'while'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a033(void) { while { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected '(' after 'while'{{$}}
void a034(void) { while (i i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: note: to match this '('{{$}}
void a035(void) { while (i) i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expression is not assignable{{$}}
void a036(void) { while (1 +) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expression is not assignable{{$}}
void a037(void) { while (i)) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
void a038(void) { while (i;) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
void a039(void) { do i = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expected 'while' in do/while loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: to match this 'do'{{$}}
void a040(void) { do i = 1; i = 2; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expected 'while' in do/while loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: to match this 'do'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: expression is not assignable{{$}}
void a041(void) { do { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected 'while' in do/while loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: to match this 'do'{{$}}
void a042(void) { do { } i = 2; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected 'while' in do/while loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: to match this 'do'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: expression is not assignable{{$}}
void a043(void) { do { } while; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expected '(' after 'do/while'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: expression is not assignable{{$}}
void a044(void) { do { } while i; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expected '(' after 'do/while'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expression is not assignable{{$}}
void a045(void) { do { } while (); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: expression is not assignable{{$}}
void a046(void) { do { } while (i; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: expression is not assignable{{$}}
void a047(void) { do { } while (i i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: to match this '('{{$}}
void a048(void) { do { } while (1 +); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: expression is not assignable{{$}}
void a049(void) { do ; ; while (i); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected 'while' in do/while loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: to match this 'do'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:44: error: expression is not assignable{{$}}
void a050(void) { do while (i); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expected 'while' in do/while loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: to match this 'do'{{$}}
void a051(void) { do { } while (i[1]); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: expression is not assignable{{$}}
void a052(void) { while (i) else j = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: expression is not assignable{{$}}
void a053(void) { for ; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected '(' after 'for'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expression is not assignable{{$}}
void a054(void) { for ( i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: expected expression{{$}}
void a055(void) { for () i = (1 = 2); }
void a056(void) { for () { } i = (1 = 2); }
void a057(void) { for (;) { } i = (1 = 2); }
void a058(void) { for (;;) { } i = (1 = 2); }
void a059(void) { for (;;;) { } i = (1 = 2); }
void a060(void) { for (i) { } i = (1 = 2); }
void a061(void) { for (i; i) { } i = (1 = 2); }
void a062(void) { for (i = 0; i < 3) { } i = (1 = 2); }
void a063(void) { for (i = 0) { } i = (1 = 2); }
void a064(void) { for (i = 0, i < 3; i++) { } i = (1 = 2); }
void a065(void) { for (; ; i++; ) { } i = (1 = 2); }
void a066(void) { for (i = 0; i < 3; i++; j++) { } i = (1 = 2); }
void a067(void) { for (i = 0; i < 3; i++ { } i = (1 = 2); }
void a068(void) { for (i = 0 i < 3; i++) { } i = (1 = 2); }
void a069(void) { for (i = 0; i < 3 i++) { } i = (1 = 2); }
void a070(void) { for (1 +; ; ) { } i = (1 = 2); }
void a071(void) { for (; 1 +; ) { } i = (1 = 2); }
void a072(void) { for (; ; 1 +) { } i = (1 = 2); }
void a073(void) { for (1 = 2; ; ) { } i = (1 = 2); }
void a074(void) { for (; 1 = 2; ) { } i = (1 = 2); }
void a075(void) { for (; ; 1 = 2) { } i = (1 = 2); }
void a076(void) { for (nope; nope2; nope3) nope4; i = (1 = 2); }
void a077(void) { for (i[1]; i[1]; i[1]) i[1]; i = (1 = 2); }
void a078(void) { for i = 0; i < 3; i++) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: expression is not assignable{{$}}
void a079(void) { for (i = 0; i < 3; i++)) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: expected expression{{$}}
void a080(void) { for { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected '(' after 'for'{{$}}
void a081(void) { for (;;) i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expression is not assignable{{$}}
void a082(void) { for (;;) else ; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expression is not assignable{{$}}
void a083(void) { for (,;;) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: expression is not assignable{{$}}
void a084(void) { for (; ; ,) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: error: expression is not assignable{{$}}
void a085(void) { for (return; ; ) { } i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: expression is not assignable{{$}}
void a086(void) { i[1; ] = 2; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: unexpected ';' before ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: expression is not assignable{{$}}
void a087(void) { f1(i;); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a088(void) { (i;)++; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
void a089(void) { arr[(i;)] = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
void a090(void) { while (] i < 3) ; ) i = 1; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: error: expression is not assignable{{$}}
void a091(void) { do ; while (i ; while ( ) ) i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:54: error: expression is not assignable{{$}}
void a092(void) { if (i))) ; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: extraneous ')' after condition, expected a statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: expression is not assignable{{$}}
void a093(void) { (i ] ) i; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:21: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:22: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:36: error: expression is not assignable{{$}}
void a094(void) { ( ; : ) i; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: expression is not assignable{{$}}
void a095(void) { if (1 ; : ) i; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:27: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: expression is not assignable{{$}}
void a096(void) { if ( ( ; ) return 1 : ) i; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: void function 'a096' should not return a value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: expected ';' after return statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:53: error: expression is not assignable{{$}}
void a097(void) { ( ) [ ) ] i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: error: expected ']'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:23: note: to match this '['{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:27: error: expected expression{{$}}
void a098(void) { { (int[]){ 1 ] } ( } i; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expected '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: note: to match this '{'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:50: error: expression is not assignable{{$}}
void a099(void) { (int[]){1;}; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: unexpected ';' before '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
void a100(void) { __builtin_types_compatible_p(int, int;); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: error: expression is not assignable{{$}}
void a102(void) { do ] while (s); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expression is not assignable{{$}}
void a103(void) { do i[1]; while (s); i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: expression is not assignable{{$}}
// A `!` between `if` and its condition is consumed.
void b001(void) { if !(i) i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected '(' after 'if'{{$}}
void b002(void) { if !;nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected '(' after 'if'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: use of undeclared identifier 'nope'{{$}}
void b003(void) { if ! nope; nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected '(' after 'if'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: use of undeclared identifier 'nope'{{$}}
void b004(void) { if !!(i) ; nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected '(' after 'if'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: use of undeclared identifier 'nope'{{$}}
void b005(void) { while !(i) ; nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected '(' after 'while'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: use of undeclared identifier 'nope'{{$}}
void b006(void) { if ! } nope; i = (1 = 2); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected '(' after 'if'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}END{{$}}
