// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// `switch` with its `case`s and its `default`: what it selects by, the constants and their
// conversion, the labels that are there twice, those outside of a `switch`, and the errors in all
// of them. The diagnostics are Clang's.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; _Complex double cd;
struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; enum E { EA, EB, EC = 5 } e;
struct I; extern struct I inc; struct I *pi;
int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int);
// What a `switch` selects by.
void a001(void) { switch (d) { } }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of integer type ('double' invalid){{$}}
void a002(void) { switch (p) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of integer type ('int *' invalid){{$}}
void a003(void) { switch (s) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of integer type ('struct S' invalid){{$}}
void a004(void) { switch (fv()) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of integer type ('void' invalid){{$}}
void a005(void) { switch (cd) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of integer type ('_Complex double' invalid){{$}}
void a006(void) { switch (inc) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of integer type ('struct I' invalid){{$}}
void a007(void) { switch (arr) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of integer type ('int[3]' invalid){{$}}
void a008(void) { switch (f0) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of integer type ('int (void)' invalid){{$}}
void a009(void) { switch (*vp) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: ISO C does not allow indirection on operand of type 'void *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: statement requires expression of integer type ('void' invalid){{$}}
void a010(void) { switch (ai) { case 1: ; } }
void a011(void) { switch (l) { case 0x100000000: ; case 1: ; case 0x100000001: ; } }
void a012(void) { switch (i = 1) { case 1: ; } }
void a013(void) { switch (i) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: put the semicolon on a separate line to silence this warning{{$}}
void a014(void) { switch (i) i = 1; }
void a015(void) { switch (i) case 1: 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: expression is not assignable{{$}}
// One with an error is of type `int`: the constants are checked, but one may be there twice.
void a016(void) { switch (s) case 1: und; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of integer type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: use of undeclared identifier 'und'; did you mean 'un'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-36]]:65: note: 'un' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:38: warning: expression result unused{{$}}
void a017(void) { switch (s) { case 1: ; case 1: ; default: ; default: ; case 1.0: ; case nope: ; case j: ; } 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of integer type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:79: error: integer constant expression must have integer type, not 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:91: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:104: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:113: error: expression is not assignable{{$}}
void a018(void) { switch (1 +) { case 1.0: ; case j: ; default: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: integer constant expression must have integer type, not 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: expression is not an integer constant expression{{$}}
void a019(void) { switch (i[1]) { case 1.0: ; case j: ; default: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: integer constant expression must have integer type, not 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: expression is not an integer constant expression{{$}}
void a020(void) { switch () { case 1.0: ; case s: ; default: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: integer constant expression must have integer type, not 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: error: integer constant expression must have integer type, not 'struct S'{{$}}
void a021(void) { switch (__builtin_abs) { case 1.0: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: integer constant expression must have integer type, not 'double'{{$}}
// One of no known type leaves them alone.
void a022(void) { switch (nope) { case 1.0: ; case j: ; case 1: ; case 1: ; default: ; default: ; break; continue; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:106: error: 'continue' statement not in loop statement{{$}}
void a023(void) { switch (1 = 2) { case 1.0: ; case s: ; default: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expression is not assignable{{$}}
void a024(void) { switch (f1(s)) { case 1.0: ; case s: ; default: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: passing 'struct S' to parameter of incompatible type 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-65]]:25: note: passing argument to parameter here{{$}}
// The parentheses.
void a025(void) { switch (i;) { case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: unexpected ';' before ')'{{$}}
void a026(void) { switch (i)) { case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: extraneous ')' after condition, expected a statement{{$}}
void a027(void) { switch i { case 1: ; } 1 = 2; 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected '(' after 'switch'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: expression is not assignable{{$}}
void a028(void) { switch (i j) { case 1: ; } 1 = 2; 3 = 4; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:55: error: expression is not assignable{{$}}
void a029(void) { switch (int x) { case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected expression{{$}}
// The constants.
void a030(void) { switch (i) { case j: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expression is not an integer constant expression{{$}}
void a031(void) { switch (i) { case 1.0: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: integer constant expression must have integer type, not 'double'{{$}}
void a032(void) { switch (i) { case (int)1.5: ; } }
void a033(void) { switch (i) { case "x": ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: integer constant expression must have integer type, not 'char[2]'{{$}}
void a034(void) { switch (i) { case s: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: integer constant expression must have integer type, not 'struct S'{{$}}
void a035(void) { switch (i) { case p: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: integer constant expression must have integer type, not 'int *'{{$}}
void a036(void) { switch (i) { case f0(): ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expression is not an integer constant expression{{$}}
void a037(void) { switch (i) { case (1, 2): ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: left operand of comma operator has no effect{{$}}
void a038(void) { switch (i) { case 1 / 0: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: note: division by zero{{$}}
void a039(void) { switch (i) { case 2147483647 + 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
void a040(void) { switch (i) { case 1 << 40: ; } }
void a041(void) { switch (i) { case (int)&i: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: cast to smaller integer type 'int' from 'int *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: expression is not an integer constant expression{{$}}
void a042(void) { switch (i) { case nope: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: use of undeclared identifier 'nope'{{$}}
void a043(void) { switch (i) { case sizeof(int): ; case 4: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: duplicate case value '4'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: previous case defined here{{$}}
void a044(void) { switch (i) { case 0 && 1/0: ; } }
void a045(void) { switch (i) { case i = 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expression is not an integer constant expression{{$}}
void a046(void) { switch (i) { case ci: ; case EB: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: duplicate case value: 'ci' and 'EB' both equal '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: previous case defined here{{$}}
void a047(void) { switch (i) { case ai: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: integer constant expression must have integer type, not '_Atomic(int)'{{$}}
void a048(void) { switch (i) { case (void)0: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: integer constant expression must have integer type, not 'void'{{$}}
// Two of one value, by the names of both, or the number, once converted.
void a049(void) { switch (i) { case 1: ; case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: previous case defined here{{$}}
void a050(void) { switch (i) { case 1: ; case 2: ; case 1: ; case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:67: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:57: note: previous case defined here{{$}}
void a051(void) { switch (i) { case 1: ; case EB: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: duplicate case value: '1' and 'EB' both equal '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: previous case defined here{{$}}
void a052(void) { switch (i) { case EA: ; case 0: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: duplicate case value: 'EA' and '0' both equal '0'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: previous case defined here{{$}}
void a053(void) { switch (i) { case EA: ; case (int)(EA): ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: duplicate case value 'EA'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: previous case defined here{{$}}
void a054(void) { switch (i) { case EB: case 1: case EB: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: duplicate case value: 'EB' and '1' both equal '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: duplicate case value: '1' and 'EB' both equal '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: note: previous case defined here{{$}}
void a055(void) { switch (i) { case 0x100000000: ; case 0: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: overflow converting case value to switch condition type (4294967296 to 0){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: error: duplicate case value '0'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: note: previous case defined here{{$}}
void a056(void) { switch (i) { case -1: ; case 0xffffffff: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: duplicate case value '-1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: previous case defined here{{$}}
void a057(void) { switch (u) { case -1: ; case 0xffffffff: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: duplicate case value '4294967295'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: previous case defined here{{$}}
void a058(void) { switch (c) { case 'a': ; case 97: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: duplicate case value '97'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: previous case defined here{{$}}
void a059(void) { switch (l) { case -1: ; case 0xffffffff: ; case 0xffffffffffffffff: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: error: duplicate case value '-1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: previous case defined here{{$}}
void a060(void) { switch (i) { case 1u: ; case 1l: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: previous case defined here{{$}}
void a061(void) { switch ((__int128)i) { case 1: ; case ((__int128)1 << 64) + 1: ; case 1ll: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:89: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: note: previous case defined here{{$}}
// The least value first, whatever the order of the labels.
void a062(void) { switch (i) { case 5: ; case 1: ; case 5: ; case 1: ; case -1: ; case 0xffffffff: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:88: error: duplicate case value '-1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:77: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:67: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:57: error: duplicate case value '5'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:37: note: previous case defined here{{$}}
void a063(void) { switch (u) { case 5: ; case 1: ; case 5: ; case 1: ; case -1: ; case 0xffffffff: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:57: error: duplicate case value '5'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:88: error: duplicate case value '4294967295'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:77: note: previous case defined here{{$}}
void a064(void) { switch ((unsigned __int128)i) { case -1: ; case 1: ; case -1: ; case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:88: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:77: error: duplicate case value '340282366920938463463374607431768211455'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:56: note: previous case defined here{{$}}
// The `default`s from the last one back; one in the statement of another one is before it.
void a065(void) { switch (i) { default: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: note: previous case defined here{{$}}
void a066(void) { switch (i) { default: ; default: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: note: previous case defined here{{$}}
void a067(void) { switch (i) { default: default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous case defined here{{$}}
void a068(void) { switch (i) { default: { default: ; } } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous case defined here{{$}}
void a069(void) { switch (i) { default: ; { default: default: ; } default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:67: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:32: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:54: note: previous case defined here{{$}}
void a070(void) { switch (i) { case 5: ; case 5: ; default: ; default: ; case 1: ; case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:89: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:79: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:47: error: duplicate case value '5'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:37: note: previous case defined here{{$}}
// A constant with an error hides the other values, and the `default`s before it.
void a071(void) { switch (i) { default: ; case 1 = 2: ; default: ; default: ; case 1: ; case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: error: expected ':' after 'case'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:57: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:68: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:32: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:57: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:84: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:48: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:94: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:84: note: previous case defined here{{$}}
void a072(void) { switch (i) { case 1: ; case 1: ; case 1 = 2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: expected ':' after 'case'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:57: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:47: note: previous case defined here{{$}}
void a073(void) { switch (i) { case 1: ; case 1: ; case nope: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: note: previous case defined here{{$}}
void a074(void) { switch (i) { case 1: ; case 1: ; case sizeof(1 = 2): ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: error: expression is not assignable{{$}}
void a075(void) { switch (i) { default: ; default: ; case sizeof(1 = 2): ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:68: error: expression is not assignable{{$}}
void a076(void) { switch (i) { case sizeof(1 = 2): ; default: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: note: previous case defined here{{$}}
// Nothing is left of a `switch` with such labels.
void a077(void) { do switch (i) { case 1: case 1: ; } while (s); 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:68: error: expression is not assignable{{$}}
void a078(void) { if (i) switch (i) { case 1: case 1: ; } else 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:52: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:66: error: expression is not assignable{{$}}
// Labels in the statements in a `switch`, and a `switch` in a `switch`.
void a079(void) { switch (i) { case 0: do { j = 1; case 3: j = 2; case 2: j = 3; case 1: j = 4; } while (k); } }
void a080(void) { switch (i) { case 0: do { case 1: ; } while (k); if (j) case 2: ; else case 3: ; while (j) { { case 1: ; } } } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:119: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: note: previous case defined here{{$}}
void a081(void) { switch (i) if (j) case 1: ; else case 1: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: note: previous case defined here{{$}}
void a082(void) { switch (i) { case 1: switch (j) { case 1: ; case 2: ; case 1: ; default: ; } case 2: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:78: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: note: previous case defined here{{$}}
void a083(void) { switch (i) { case 1: ; switch (j) { case 2: ; } case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:72: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: previous case defined here{{$}}
void a084(void) { switch (i) switch (j) { case 1: ; case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: note: previous case defined here{{$}}
// Outside of a `switch`.
void a085(void) { case 1: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: 'case' statement not in switch statement{{$}}
void a086(void) { default: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: 'default' statement not in switch statement{{$}}
void a087(void) { default: default: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: 'default' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: 'default' statement not in switch statement{{$}}
void a088(void) { if (i) case 1: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: note: put the semicolon on a separate line to silence this warning{{$}}
void a089(void) { case 1: case 2: 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: error: expression is not assignable{{$}}
void a090(void) { case j: case 1.0: case nope: 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:50: error: expression is not assignable{{$}}
void a091(void) { case nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: error: expected ':' after 'case'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:30: error: expected statement{{$}}
void a092(void) { default: 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: 'default' statement not in switch statement{{$}}
void a093(void) { while (i) { case 1: break; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: 'case' statement not in switch statement{{$}}
void a094(void) { switch (i) { } case 1: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: 'case' statement not in switch statement{{$}}
// `break` leaves a `switch`, and `continue` the loop around it.
void a095(void) { switch (i) { break; continue; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: 'continue' statement not in loop statement{{$}}
void a096(void) { switch (i) { case 1: while (j) continue; continue; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: error: 'continue' statement not in loop statement{{$}}
void a097(void) { while (i) switch (i) { case 1: continue; default: break; } }
// A `:` missing, or a constant.
void a098(void) { switch (i) { case 1; 1 = 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: expected ':' after 'case'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expression is not assignable{{$}}
void a099(void) { switch (i) { case 1 1 = 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: expected ':' after 'case'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
void a100(void) { switch (i) { case 1, 2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: expected ':' after 'case'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: expected expression{{$}}
void a101(void) { switch (i) { case ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expected expression{{$}}
void a102(void) { switch (i) { case : ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expected expression{{$}}
void a103(void) { switch (i) { case 1: case ; 1 = 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: expression is not assignable{{$}}
void a104(void) { switch (i) { case 1: case nope; 1 = 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:53: error: expression is not assignable{{$}}
void a105(void) { switch (i) { case 1: L: case 2: case + ; 1 = 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: error: expression is not assignable{{$}}
void a106(void) { switch (i) { case (1: ; } 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: expected ':' after 'case'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:43: warning: label at end of compound statement is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:47: error: expression is not assignable{{$}}
void a107(void) { switch (i) { case [1: ; } 1 = 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expected ':' after 'case'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: expected statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:47: error: expression is not assignable{{$}}
void a108(void) { switch (i) { default 1 = 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: expected ':' after 'default'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: expression is not assignable{{$}}
void a109(void) { switch (i) { default; 1 = 2; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: expected ':' after 'default'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: error: expression is not assignable{{$}}
// The keyword forgotten.
void a110(void) { switch (i) { 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expected 'case' keyword before expression{{$}}
void a111(void) { switch (i) { 1 + 1: 3 = 4; case 2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expected 'case' keyword before expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:51: error: duplicate case value '2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:32: note: previous case defined here{{$}}
void a112(void) { switch (i) { (EA): 3 = 4; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expected 'case' keyword before expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: expression is not assignable{{$}}
void a113(void) { switch (i) { while (j) 1: 3 = 4; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: expected 'case' keyword before expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: expression is not assignable{{$}}
void a114(void) { switch (i) if (j) 1: ; else 2: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expected 'case' keyword before expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: expected 'case' keyword before expression{{$}}
void a115(void) { switch (i) { 1: 2: 1: ; case 2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expected 'case' keyword before expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expected 'case' keyword before expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: error: expected 'case' keyword before expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:38: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:32: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:48: error: duplicate case value '2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:35: note: previous case defined here{{$}}
void a116(void) { switch (i) { case 1: 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: expected 'case' keyword before expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: note: previous case defined here{{$}}
void a117(void) { switch (i) { 1 = 2: ; case 1: ; case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expected 'case' keyword before expression{{$}}
void a118(void) { switch (i) { sizeof(1 = 2): ; case 0: case 0: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expected 'case' keyword before expression{{$}}
void a119(void) { switch (i) { nope + 1: ; case 2: ; case 2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: error: duplicate case value '2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: note: previous case defined here{{$}}
void a120(void) { switch (nope) { 1: ; 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: expected 'case' keyword before expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: error: expected 'case' keyword before expression{{$}}
void a121(void) { switch (i) { 2147483647 + 1: ; case -2147483647 - 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: expected 'case' keyword before expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: error: duplicate case value '-2147483648'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: previous case defined here{{$}}
void a122(void) { switch (i) { i + 1: 3 = 4; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: warning: expression result unused{{$}}
void a123(void) { switch (i) { 1.0: 3 = 4; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: warning: expression result unused{{$}}
void a124(void) { switch (i) { __extension__ 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: warning: expression result unused{{$}}
void a125(void) { 1: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: warning: expression result unused{{$}}
void a126(void) { while (i) 1: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: expected ';' after expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:29: warning: expression result unused{{$}}
// After names that typo correction takes for something.
void a127(void) { switch (i) { case EAA: ; case EA: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: use of undeclared identifier 'EAA'; did you mean 'EA'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-421]]:78: note: 'EA' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: duplicate case value 'EA'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: note: previous case defined here{{$}}
// Clang does not try what is no constant for it.
void a128(void) { switch (i) { case cii: ; case arrr: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: use of undeclared identifier 'cii'; did you mean 'ci'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-428]]:11: note: 'ci' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: error: use of undeclared identifier 'arrr'; did you mean 'arr'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-430]]:56: note: 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:49: error: integer constant expression must have integer type, not 'int[3]'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
