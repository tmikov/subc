// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Labels and `goto`: a name for the whole function, in a name space of its own; what may follow a
// label, and the forms of GNU C with labels. The diagnostics are Clang's but where a comment says
// it.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; _Complex double cd;
struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; enum E { EA, EB, EC = 5 } e;
struct I; extern struct I inc; struct I *pi;
int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int);
void a001(void) { L: i = 1; goto L; }
void a002(void) { L: ; L: ; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:24: error: redefinition of label 'L'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: previous definition is here{{$}}
void a003(void) { L: ; L: ; L: ; goto L; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: redefinition of label 'L'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: redefinition of label 'L'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: note: previous definition is here{{$}}
void a004(void) { L: L: M: L: 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: error: redefinition of label 'L'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: error: redefinition of label 'L'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:28: note: previous definition is here{{$}}
void a005(void) { { L: ; } { L: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: redefinition of label 'L'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: note: previous definition is here{{$}}
void a006(void) { goto L; { L: ; } }
void a007(void) { while (i) { goto L; { L: ; } } goto L; }
void a008(void) { if (i) L: 1 = 2; else M: 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: expression is not assignable{{$}}
void a009(void) { do L: ; while (i); goto L; }
void a010(void) { for (;;) L: M: break; }
// One that is not there is an error at its first `goto`, at the end of the function.
void a011(void) { goto L; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared label 'L'{{$}}
void a012(void) { goto L; goto L; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared label 'L'{{$}}
void a013(void) { goto L; 1 = 2; { goto M; } goto L; 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: error: use of undeclared label 'L'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: use of undeclared label 'M'{{$}}
void a014(void) { goto M; goto L; goto M; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared label 'M'{{$}}
void a015(void) { L: ; goto l; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: use of undeclared label 'l'{{$}}
void a016(void) { Lonely: ; goto Lonley; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: use of undeclared label 'Lonley'{{$}}
// The ones in files are first, then those of macro expansions.
#define GOTO(label) goto label
#define GOTO_K goto K
void a017(void) { GOTO(K); goto L; GOTO_K; goto M; GOTO(N); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: use of undeclared label 'L'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: use of undeclared label 'M'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: error: use of undeclared label 'K'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: error: use of undeclared label 'N'{{$}}
void a018(void) { GOTO(K); goto K; GOTO(L); L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared label 'K'{{$}}
// Other names are not in the way.
void a019(void) { int L; L: L = 1; goto L; }
void a020(void) { typedef int T; T: ; goto T; }
void a021(void) { i: i = 1; goto i; }
void a022(void) { E: ; S: ; goto E; goto S; }
void a023(void) { f1: f1(1); goto f1; }
// The end of a block, or a declaration, after a label.
void a024(void) { L: }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: label at end of compound statement is a C23 extension{{$}}
void a025(void) { { L: } 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: label at end of compound statement is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: expression is not assignable{{$}}
void a026(void) { { L: M: } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: label at end of compound statement is a C23 extension{{$}}
void a027(void) { switch (i) { case 1: } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: label at end of compound statement is a C23 extension{{$}}
void a028(void) { switch (i) { default: } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: label at end of compound statement is a C23 extension{{$}}
void a029(void) { switch (i) { case 1: case 2: } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: warning: label at end of compound statement is a C23 extension{{$}}
void a030(void) { switch (i) { case 1: L: default: } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: warning: label at end of compound statement is a C23 extension{{$}}
void a031(void) { case 1: }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expected statement{{$}}
void a032(void) { L: int x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: label followed by a declaration is a C23 extension{{$}}
void a033(void) { L: int x = 1; x++; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: label followed by a declaration is a C23 extension{{$}}
void a034(void) { L: typedef int T; T y; y = &y; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: label followed by a declaration is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: incompatible pointer to integer conversion assigning to 'T' (aka 'int') from 'T *' (aka 'int *'); remove &{{$}}
void a035(void) { L: struct S t; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: label followed by a declaration is a C23 extension{{$}}
void a036(void) { L: extern int x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: label followed by a declaration is a C23 extension{{$}}
void a037(void) { L: _Static_assert(1, ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: label followed by a declaration is a C23 extension{{$}}
void a038(void) { L: _Static_assert(0, ""); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: static assertion failed: {{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: warning: label followed by a declaration is a C23 extension{{$}}
void a039(void) { L: int g(void); g(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: warning: label followed by a declaration is a C23 extension{{$}}
void a040(void) { L: M: int x = nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: label followed by a declaration is a C23 extension{{$}}
void a041(void) { switch (i) { case 1: int x; x = &x; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: label followed by a declaration is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: incompatible pointer to integer conversion assigning to 'int' from 'int *'; remove &{{$}}
void a042(void) { switch (i) { default: int x; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: label followed by a declaration is a C23 extension{{$}}
void a043(void) { L: __extension__ int x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expected expression{{$}}
void a044(void) { L: __extension__ 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: expression is not assignable{{$}}
void a045(void) { L: else ; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
void a046(void) { if (i) L: else ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expected expression{{$}}
// No declaration is a part of another statement, with a label or without one.
// Clang takes it as a declaration in a block.
void a047(void) { if (i) L: int x; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: expression is not assignable{{$}}
// Clang takes it as a declaration in a block.
void a048(void) { while (i) case 1: int x; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: error: expression is not assignable{{$}}
// `goto`.
void a049(void) { goto; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: expression is not assignable{{$}}
void a050(void) { goto 1; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: warning: expression result unused{{$}}
void a051(void) { goto L M; L: M: 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected ';' after goto statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expression is not assignable{{$}}
void a052(void) { goto L }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expected ';' after goto statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: use of undeclared label 'L'{{$}}
void a053(void) { goto { 1 = 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: expression is not assignable{{$}}
void a054(void) { goto if; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: expected '(' after 'if'{{$}}
void a055(void) { if (i) goto; else 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
void a056(void) { if (i) goto L; else goto L; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared label 'L'{{$}}
// Attributes.
void a057(void) { L: __attribute__((unused)) ; }
void a058(void) { L: __attribute__((unused)) i = nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: use of undeclared identifier 'nope'{{$}}
void a059(void) { L: __attribute__((unused)) M: 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: expression is not assignable{{$}}
void a060(void) { L: __attribute__((bogus)) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: unknown attribute 'bogus' ignored{{$}}
void a061(void) { L: __attribute__((packed)) ; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: 'packed' attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: expression is not assignable{{$}}
void a062(void) { L: __attribute__((packed)) ; L: __attribute__((packed)) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: 'packed' attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:66: warning: 'packed' attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: error: redefinition of label 'L'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:19: note: previous definition is here{{$}}
void a063(void) { L: __attribute__((unused)) int x; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: warning: label followed by a declaration is a C23 extension{{$}}
// A name before `:` is a label, whatever it is, and one after `case` is not.
void a064(void) { nope: ; goto nope; }
void a065(void) { switch (i) { EA: ; case EA: ; goto EA; } }
void a066(void) { switch (i) { case 1 ? EA : EB: ; } }
void a067(void) { i ? L : 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'L'{{$}}
// Misspelled keywords.
void a068(void) { switch (i) { csae 1: ; csae EA: ; defaul: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'csae'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: use of undeclared identifier 'csae'{{$}}
void a069(void) { switch (i) { csae 1 + 1: 1 = 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'csae'{{$}}
void a070(void) { switch (i) { cse i: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'cse'; did you mean 'case'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expression is not an integer constant expression{{$}}
void a071(void) { switch (i) { cas; 1 = 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'cas'; did you mean 'case'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: expression is not assignable{{$}}
void a072(void) { switch (i) { defaul ; 1 = 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'defaul'; did you mean 'default'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expected ':' after 'default'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: expression is not assignable{{$}}
void a073(void) { switch (i) { i = csae + 1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: use of undeclared identifier 'csae'; did you mean 'case'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expected expression{{$}}
void a074(void) { switch (i) { i = defaul + 1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: use of undeclared identifier 'defaul'; did you mean 'default'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expected expression{{$}}
void a075(void) { i = defaul + 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'defaul'{{$}}
void a076(void) { switch (i) { brek; contine; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: use of undeclared identifier 'contine'{{$}}
void a077(void) { while (i) switch (i) { brek; contine; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: use of undeclared identifier 'brek'; did you mean 'break'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: use of undeclared identifier 'contine'; did you mean 'continue'?{{$}}
void a078(void) { csae EA: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'csae'{{$}}
void a079(void) { swich (i) { case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: call to undeclared function 'swich'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: 'case' statement not in switch statement{{$}}
void a080(void) { goot L; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'goot'{{$}}
// What GNU C has more is one error each, and nothing after it is lost.
void a081(void) { goto *vp; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: 'goto' to a computed address is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
void a082(void) { if (i) goto *nope; else 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: 'goto' to a computed address is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: expression is not assignable{{$}}
void a083(void) { goto *; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: 'goto' to a computed address is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: error: expression is not assignable{{$}}
void a084(void) { vp = &&L; 1 = 2; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: addresses of labels are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: expression is not assignable{{$}}
void a085(void) { i = 1 && && L; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: addresses of labels are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expression is not assignable{{$}}
void a086(void) { vp = &&; 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected identifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: expression is not assignable{{$}}
void a087(void) { { __label__ L, M; goto L; L: 1 = 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: '__label__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: expression is not assignable{{$}}
void a088(void) { { __label__ L; L: ; goto L; } { __label__ L; L: ; goto M; } 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: '__label__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: '__label__' is not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:81: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:74: error: use of undeclared label 'M'{{$}}
void a089(void) { switch (i) { case 1 ... 2: 1 = 2; case 1: ; case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: ranges of 'case' are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:68: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:58: note: previous case defined here{{$}}
void a090(void) { switch (i) { case 1 ... nope: 1 = 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: ranges of 'case' are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: expression is not assignable{{$}}
void a091(void) { switch (i) { case 1 ... : 1 = 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: ranges of 'case' are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: expression is not assignable{{$}}
void a092(void) { case 1 ... 2: 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: ranges of 'case' are not supported yet{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}END{{$}}
