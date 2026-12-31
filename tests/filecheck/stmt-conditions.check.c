// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The conditions of `if` and of the loops: any scalar type will do, and arrays and functions decay;
// an error is at the keyword, as Clang has it.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; _Complex double cd;
struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; enum E { EA, EB, EC = 5 } e;
struct I; extern struct I inc; struct I *pi;
int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int);
void a001(void) { if (s) ; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:26: note: put the semicolon on a separate line to silence this warning{{$}}
void a002(void) { if (s) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('struct S' invalid){{$}}
void a003(void) { if (un) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('union U' invalid){{$}}
void a004(void) { if (fv()) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('void' invalid){{$}}
void a005(void) { while (s) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('struct S' invalid){{$}}
void a006(void) { do { } while (s); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('struct S' invalid){{$}}
void a007(void) { for (; s; ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('struct S' invalid){{$}}
void a008(void) { for (; fv(); ) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('void' invalid){{$}}
void a009(void) { if (arr) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: address of array 'arr' will always evaluate to 'true'{{$}}
void a010(void) { if (f0) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: address of function 'f0' will always evaluate to 'true'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: note: prefix with the address-of operator to silence this warning{{$}}
void a011(void) { if (&i) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: address of 'i' will always evaluate to 'true'{{$}}
void a012(void) { if (cd) { } }
void a013(void) { if (p) { } }
void a014(void) { if (ai) { } }
void a015(void) { if (b) { } }
void a016(void) { if (e) { } }
void a017(void) { if (d) { } }
void a018(void) { if (1.0) { } }
void a019(void) { if ("x") { } }
void a020(void) { if (inc) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('struct I' invalid){{$}}
void a021(void) { if ((void)0) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('void' invalid){{$}}
void a022(void) { if (vp) { } }
void a023(void) { if (fs()) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('struct S' invalid){{$}}
void a024(void) { while (arr) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: address of array 'arr' will always evaluate to 'true'{{$}}
void a025(void) { while ("x") { } }
void a026(void) { if (0.5) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true{{$}}
void a027(void) { while (f0) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: address of function 'f0' will always evaluate to 'true'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: note: prefix with the address-of operator to silence this warning{{$}}
void a028(void) { if (*vp) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: ISO C does not allow indirection on operand of type 'void *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: statement requires expression of scalar type ('void' invalid){{$}}
void a029(void) { if (nope) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: use of undeclared identifier 'nope'{{$}}
void a030(void) { if (undefd(1)) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: call to undeclared function 'undefd'; ISO C99 and later do not support implicit function declarations{{$}}
void a031(void) { if ('a') { } }
void a032(void) { if (!arr) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: address of array 'arr' will always evaluate to 'true'{{$}}
void a033(void) { if (p == 0) { } }
void a900(void) { while (inc) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('struct I' invalid){{$}}
void a901(void) { do ; while (inc); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('struct I' invalid){{$}}
void a902(void) { for (; un; ) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('union U' invalid){{$}}
// In a macro.
#define IF(x) if (x) ;
void a903(void) { IF(s) IF(arr) }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: note: expanded from macro 'IF'{{$}}
// An overflow, an array as the condition of a `for`, and no `;` after it.
void a904(void) { if (2147483647 + 1) { } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
void a905(void) { do ; while (2147483647 + 1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: overflow in expression; result is -2147483648 with type 'int'{{$}}
void a906(void) { for (; arr; ) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: address of array 'arr' will always evaluate to 'true'{{$}}
void a907(void) { for (; i) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected ';' in 'for' statement specifier{{$}}
void a908(void) { for (; i i) ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: expected ';' in 'for' statement specifier{{$}}
// After a condition that is none, nothing is left of a `do`, and a missing `;` is not reported;
// after an error in its syntax, or in an expression in it, it is.
void b001(void) { do ; while (s) nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: use of undeclared identifier 'nope'{{$}}
void b002(void) { if (i) do ; while (s) else nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: statement requires expression of scalar type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: use of undeclared identifier 'nope'{{$}}
void b003(void) { do ; while (__builtin_fabs) nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: use of undeclared identifier 'nope'{{$}}
void b004(void) { do ; while (fv()) nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: statement requires expression of scalar type ('void' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: use of undeclared identifier 'nope'{{$}}
void b005(void) { do ; while (s;) nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: unexpected ';' before ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: statement requires expression of scalar type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: error: use of undeclared identifier 'nope'{{$}}
void b006(void) { do ; while (s i) nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: error: statement requires expression of scalar type ('struct S' invalid){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:36: error: use of undeclared identifier 'nope'{{$}}
void b007(void) { do ; while () nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: expected ';' after do/while statement{{$}}
void b008(void) { do ; while (nope) i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expected ';' after do/while statement{{$}}
void b009(void) { if (__builtin_fabs i) nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:41: error: use of undeclared identifier 'nope'{{$}}
void b010(void) { while (__builtin_fabs i) nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: error: use of undeclared identifier 'nope'{{$}}
void b011(void) { for (; __builtin_fabs i; ) nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: expected ';' in 'for' statement specifier{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: error: use of undeclared identifier 'nope'{{$}}
void b012(void) { do ; while (__builtin_fabs) nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
