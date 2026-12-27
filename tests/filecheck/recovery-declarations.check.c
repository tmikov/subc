// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-dump-decls %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): |^(var|typedef) v[0-9a]+ |^function v[0-9]+ ' | %filecheck %s

// What an error in the initializer, in a bound or in the type of a declaration leaves: whether it
// is valid and a definition, its type, and what is reported at its uses and its redeclarations, as
// Clang. The dump of the declarations `vNN` is after the diagnostics.
// clang-format off
struct S { int a; int b[3]; } s; int i; int f1(int); double fd(double);
int bad[nope];
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:9: error: use of undeclared identifier 'nope'{{$}}
#define G _Generic(1, int: 7, default: (1 = 2))
// An initializer that keeps an expression makes a definition,
int v01 = (1 = 2); int v01 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: redefinition of 'v01'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int v02 = bad; int v02 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: redefinition of 'v02'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
int v03 = nope; int v03 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: redefinition of 'v03'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int v04 = s; int v04 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: error: redefinition of 'v04'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int v05 = G; int v05 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: error: redefinition of 'v05'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
struct S v06 = { .nope = 1 }; struct S v06 = {1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: field designator 'nope' does not refer to any field in type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: redefinition of 'v06'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:10: note: previous definition is here{{$}}
int v07[3] = { [5] = 1 }; int v07[3];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: array designator index (5) exceeds array bounds (3){{$}}
// one of which nothing is left does not,
int v10 = i[1]; int v10 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: subscripted value is not an array, pointer, or vector{{$}}
int v11 = (1 +); int v11 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expected expression{{$}}
int v13 = {nope}; int v13 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nope'{{$}}
// a later declaration of another type names the one or the other,
int d01 = (1 = 2); double d01;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:27: error: redefinition of 'd01' with a different type: 'double' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
int d02; double d02;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: redefinition of 'd02' with a different type: 'double' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
// and an invalid redefinition is no definition, and what uses it is not checked.
int v14 = 1; int v14 = 2; int v15 = v14 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: redefinition of 'v14'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
// The warning about `extern`: not for an initializer that is not converted, or left out.
extern int e01 = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: warning: 'extern' variable has an initializer{{$}}
extern int e02 = nope;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: warning: 'extern' variable has an initializer{{$}}
extern int e03 = {1 = 2};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: warning: 'extern' variable has an initializer{{$}}
extern int e04 = G;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-59]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: warning: 'extern' variable has an initializer{{$}}
extern int e05 = s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
extern int e06 = (void)bad;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: initializing 'int' with an expression of incompatible type 'void'{{$}}
extern int e07 = i[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: subscripted value is not an array, pointer, or vector{{$}}
extern int e08 = {nope};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: use of undeclared identifier 'nope'{{$}}
// An array of unknown bound whose list has an error that leaves its elements unknown: valid, its
// type like no other.
int v20[] = {1 = 2}; int s20 = sizeof v20; int t20 = v20 + s; int *u20 = v20; int w20 = v20[0] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:96: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
extern int v20[1];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: redeclaration of 'v20' with a different type: 'int[1]' vs 'int[]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: previous definition is here{{$}}
int v21[] = {bad, 1, s}; int s21 = sizeof v21 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:47: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
extern int v21[];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: redeclaration of 'v21' with a different type: 'int[]' vs 'int[]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// One whose values alone are unknown is completed, one with a value is checked;
int v22[] = {(int)bad, i}; _Static_assert(sizeof v22 == 8, "");
int v23[] = {G, 8}; _Static_assert(sizeof v23 == 8, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-86]]:43: note: expanded from macro 'G'{{$}}
int v24[] = {[G] = 1}; _Static_assert(sizeof v24 == 32, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-89]]:43: note: expanded from macro 'G'{{$}}
int v25[] = {G, s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-92]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:17: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
int v26[1] = {G, 2};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-96]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: warning: excess elements in array initializer{{$}}
static int *v27 = G;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-100]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'{{$}}
// one that no list gives a bound stays incomplete.
int v28[] = {s}; int s28 = sizeof v28;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
int v29[] = 1; int s29 = sizeof v29;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: array initializer must be an initializer list or wide string literal{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
int v30[] = bad; int s30 = sizeof v30;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
int v31[] = {nope}; int s31 = sizeof v31; int a31 = _Alignof(v31) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:67: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
int v32[] = {i[1]}; int s32 = sizeof v32;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: subscripted value is not an array, pointer, or vector{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
// The values that a list sets have the error of what it keeps: an excess one has none.
struct S v33 = {1, 2, 3, 4, (int)bad}; __typeof__(v33) t33; int u33 = t33 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: excess elements in struct initializer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:75: error: invalid operands to binary expression ('typeof (v33)' (aka 'struct S') and 'struct S'){{$}}
struct S v34 = {1, {(int)bad}}; __typeof__(v34) t34; int u34 = t34 + s;
struct S v35 = {.a = (int)bad, .a = 1}; __typeof__(v35) t35; int u35 = t35 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: note: previous initialization with side effects is here (side effects will not occur at run time){{$}}
// `__typeof__` of an expression with an error: what is declared is invalid, with a type or not.
__typeof__((1 = 2)) v40; int t40 = v40 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expression is not assignable{{$}}
__typeof__((int)bad) v41; int t41 = v41 + s;
__typeof__(G) v42; int t42 = v42 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-133]]:43: note: expanded from macro 'G'{{$}}
__typeof__(sizeof bad) *v43(int), v44; int t43 = v43(s) + s;
__typeof__(int[(1 = 2)]) v45; int t45 = v45 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// A typedef of one is invalid too: with a type it is that type, without one what it declares is
// invalid.
typedef __typeof__((int)bad) T46; T46 v46; int t46 = v46 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: invalid operands to binary expression ('T46' (aka 'int') and 'struct S'){{$}}
typedef __typeof__(bad) T47; T47 v47; int t47 = v47 + s; int u47 = sizeof(T47) + s;
struct M48 { __typeof__(bad) m; T47 n; int o; } v48; int t48 = v48.m + s; int u48 = v48.o + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:91: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int f49(__typeof__(bad) x); int t49 = f49(1, 2) + s;
// The declarator ends at the first that is invalid.
__typeof__((int)f1()) v49(int), w49;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: too few arguments to function call, expected 1, have 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-151]]:45: note: 'f1' declared here{{$}}
nopetype v50; int t50 = v50 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: error: unknown type name 'nopetype'{{$}}
// An array whose bound has an error: valid, of a type of its own, that no use is checked with.
extern int v60[(1 = 2)]; int a60 = v60 + s; int *b60 = &v60; int c60 = sizeof v60;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
int d60 = (i, v60);
int e60 = f1(v60, s); double f60 = v60; int g60 = v60->a; int h60 = v60.a; int k60 = v60 == s;
extern int v61[bad + 1], v62[(int)bad], v63[sizeof bad];
int a61 = v61 + v62; int b61 = v61 ? s : v63;
extern int v64[2][(1 = 2)], v65[(1 = 2)][2], (*v66)[(1 = 2)], *v67[(1 = 2)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:56: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:71: error: expression is not assignable{{$}}
int a64 = v64[0] + s; int b64 = v65 + s; int c64 = v66 + s; int d64 = v66->a; int e64 = v67 + s;
int f64(int (*p)[(1 = 2)]), (*g64(void))[(1 = 2)], h64(int p[(1 = 2)], int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: error: expression is not assignable{{$}}
int i64 = f64(s, s) + s; int j64 = g64(1) + s; int k64 = h64(1) + s; int l64 = f64.a;
// But the pointer to its element that a unary operator or a subscript makes of it is known,
int a68 = -v60;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: invalid argument type 'int *' to unary expression{{$}}
int b68 = ~v60; int c68 = !v60 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: invalid argument type 'int *' to unary expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int d68 = v60[0] + s; int e68 = *v60 + s; int f68 = &v60[0] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:61: error: invalid operands to binary expression ('int *' and 'struct S'){{$}}
int g68 = v64[0][0] + s; int h68 = v66[0][0] + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// as is the type of a cast, of `sizeof` and of `_Generic`;
int a69 = (int)v60 + s; int b69 = sizeof v60 + s; int c69 = _Generic(v60, int *: 1) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:85: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int d69 = sizeof(int[(1 = 2)]) + s; int e69 = v66.a;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: invalid operands to binary expression ('unsigned long' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: error: member reference base type 'int (*)[(<recovery-expr>(1, 2))]' is not a structure or union{{$}}
int f69 = _Generic(1, int (*)[(1 = 2)]: s, int: 2) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expression is not assignable{{$}}
int g69 = (int (*)[(1 = 2)])0 + s; int h69 = __builtin_types_compatible_p(int[(1 = 2)], int[3]) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:82: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:97: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// the types show each its own expression, qualified, too.
extern const int v70[(1 = 2)], v71[(3 = 4)][2]; typedef int T71[(5 = 6)]; extern volatile T71 v72;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:68: error: expression is not assignable{{$}}
int f71(void)[(1 = 2)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:8: error: function cannot return array type 'int[(<recovery-expr>(1, 2))]'{{$}}
int f72(int (*p)[(1 = 2)], int (*q)[(3 = 4)]); int f72(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: conflicting types for 'f72'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous declaration is here{{$}}
// It is neither compared nor merged with another declaration: the latest counts.
extern int v80[(1 = 2)]; extern double v80; int a80 = v80 + s; extern int v80;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: error: invalid operands to binary expression ('double' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:75: error: redeclaration of 'v80' with a different type: 'int' vs 'double'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:40: note: previous declaration is here{{$}}
extern int v81[(1 = 2)]; extern int v81[3]; extern int v81[4];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: redeclaration of 'v81' with a different type: 'int[4]' vs 'int[3]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:37: note: previous declaration is here{{$}}
extern int v82[3]; extern int v82[(1 = 2)]; extern int v82[4]; int a82 = v82 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:78: error: invalid operands to binary expression ('int[4]' and 'struct S'){{$}}
extern int v83[(1 = 2)]; extern int v83[(3 = 4)]; extern int v83[]; int a83 = sizeof v83;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:86: error: invalid application of 'sizeof' to an incomplete type 'int[]'{{$}}
extern int v84[]; extern int v84[(1 = 2)]; int a84 = v84 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expression is not assignable{{$}}
int v85[(1 = 2)] = {1}; int v85[2] = {1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: error: redefinition of 'v85'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:5: note: previous definition is here{{$}}
// Functions are: such a bound is as another with an error, and as no other.
int f86(int (*)[(1 = 2)]); int f86(int (*)[(1 = 2)]); int a86 = f86 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: error: expression is not assignable{{$}}
int f87(int (*)[(1 = 2)]); int f87(int (*)[5]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: error: conflicting types for 'f87'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous declaration is here{{$}}
int f88(int (*)[]); int f88(int (*)[(1 = 2)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: conflicting types for 'f88'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous declaration is here{{$}}
int f89(int a[(1 = 2)]); int f89(int *); int a89 = f89 + s; int f89(char *);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: error: conflicting types for 'f89'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: note: previous declaration is here{{$}}
int f90(int *); int f90(int a[(1 = 2)]); int a90 = f90 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: invalid operands to binary expression ('int (int *)' and 'struct S'){{$}}
// Its initializer is not checked, but what is no constant is reported; its element is, and a
// second bound.
int v91[(1 = 2)] = {1, s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: initializer element is not a compile-time constant{{$}}
int v92[(1 = 2)] = 5; int v93[(1 = 2)] = "abc"; int v94[(1 = 2)] = {(int)bad, s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: error: expression is not assignable{{$}}
int *v95[(1 = 2)] = {s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: initializer element is not a compile-time constant{{$}}
extern int v96[(1 = 2)] = {1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:12: warning: 'extern' variable has an initializer{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:27: error: initializer element is not a compile-time constant{{$}}
void v97[(1 = 2)]; int v98[(1 = 2)][-1]; int v99[(1 = 2)][i]; int va0[i][(1 = 2)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:9: error: array has incomplete element type 'void'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: error: 'v98' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:53: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:46: error: variably modified type declaration not allowed at file scope{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:77: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:67: error: variable length array declaration not allowed at file scope{{$}}
int (*va1)[(1 = 2)] = f1; int va2 = (int[(1 = 2)]){1, s} + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: error: expression is not assignable{{$}}
// What a typedef name with such a type declares is invalid, and an expression of it nothing.
typedef double T1[(1 = 2)]; T1 v100, *v101; int a101 = v100 + s; int b101 = v101 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:77: error: use of undeclared identifier 'v101'{{$}}
int f102(T1 x); int a102 = f102(1, 2) + s; T1 *f103(void); int a103 = f103() + s;
int a104 = sizeof(T1) + s; int b104 = (T1 *)0 + s; int c104 = _Generic(1, T1 *: 1, int: s) + s;
typedef double T1;
// A member with such a type is invalid, and so is the structure, which is complete all the same;
// one with a bound that has a value is not.
struct M1 { int m[(1 = 2)]; int n; int (*o)[(1 = 2)]; } v110, w110 = {1, s, 3, 4};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: error: expression is not assignable{{$}}
int a110 = v110.m + s;
int b110 = v110.n + s; int c110 = v110.zz; int d110 = v110.o.a; struct M1 e110[] = {{1}, s};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: error: no member named 'zz' in 'struct M1'{{$}}
_Static_assert(sizeof(struct M1) == 1 && _Alignof(struct M1) == 1, "");
int f110 = __builtin_offsetof(struct M1, n);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: initializer element is not a compile-time constant{{$}}
int g110 = ((struct M1){1, s}).n + s;
struct M2 { int m[G]; int n; } v111 = {{1}, s}; _Static_assert(sizeof v111 == 32, "");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-304]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: error: initializing 'int' with an expression of incompatible type 'struct S'{{$}}
struct M3 { struct { int m[(1 = 2)]; int n; }; int o; } v112 = {1}; int a112 = v112.n;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:85: error: no member named 'n' in 'struct M3'{{$}}
// A bound with an error and a value is a bound as any other.
int v120[G]; _Static_assert(sizeof v120 == 28, ""); int v121[G - 8];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-312]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-314]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:62: error: 'v121' declared as an array with a negative size{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-316]]:11: note: expanded from macro 'G'{{$}}
extern int v120[6];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: redeclaration of 'v120' with a different type: 'int[6]' vs 'int[7]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:5: note: previous definition is here{{$}}
typedef int T2[G]; T2 v122; int a122 = v122 + s; int f123(int (*)[G]); int f123(int (*)[7]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-322]]:43: note: expanded from macro 'G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: error: invalid operands to binary expression ('T2' (aka 'int[7]') and 'struct S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:67: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-325]]:43: note: expanded from macro 'G'{{$}}
int f123(int (*)[8]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: conflicting types for 'f123'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:76: note: previous declaration is here{{$}}
// A bound of a wrong type or value, or of which nothing is left, makes the declaration invalid.
int v130[s]; int a130 = v130 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: size of array has non-integer type 'struct S'{{$}}
int v131[-1]; int a131 = v131 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: 'v131' declared as an array with a negative size{{$}}
int v132[1.5]; int a132 = v132 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: size of array has non-integer type 'double'{{$}}
int v133[nope]; int a133 = v133 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: use of undeclared identifier 'nope'{{$}}
// An initializer that is not converted must still be a constant.
int v134[(1 = 2)] = i; int v135[(1 = 2)] = arr; int v136[(1 = 2)] = f1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: initializer element is not a compile-time constant{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:44: error: use of undeclared identifier 'arr'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:61: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:69: error: initializer element is not a compile-time constant{{$}}
int v137[(1 = 2)] = (int[]){1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: expression is not assignable{{$}}
int *v138[(1 = 2)] = &i;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: expression is not assignable{{$}}
// The error of an object read in a bound is in the type made with it.
const int v139 = (1 = 2), v140 = G; int v141 = 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-354]]:43: note: expanded from macro 'G'{{$}}
struct M4 { int m[v139]; int (*n)[v139]; int (*o[2])[v139]; int p[v141][v139]; int q; };
struct M4 v142 = {1, s};
int v143 = v142.m + s; int v144 = v142.o + s; int v145 = v142.p + s; int v146 = v142.q + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:88: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
__typeof__(int[v139]) v147, v148; int v149 = v147 + s; __typeof__(int (*)[v139]) v150;
int v151 = v150 + s;
struct M5 { int m[v140]; int q; } v152 = {1, s}; int v153 = v152.m + s;
// The declarations, valid or not, their types and what defines them.
// CHECK-NEXT: {{^}}var v01 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v01 'int' external invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v02 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v02 'int' external invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v03 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v03 'int' external invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v04 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v04 'int' external invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v05 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v05 'int' external invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v06 'struct S' external definition {{[0-9:]+}} size=16 align=4{{$}}
// CHECK-NEXT: {{^}}var v06 'struct S' external invalid {{[0-9:]+}} size=16 align=4{{$}}
// CHECK-NEXT: {{^}}var v07 'int[3]' external definition {{[0-9:]+}} size=12 align=4{{$}}
// CHECK-NEXT: {{^}}var v07 'int[3]' external tentative {{[0-9:]+}} size=12 align=4{{$}}
// CHECK-NEXT: {{^}}var v10 'int' external {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v10 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v11 'int' external {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v11 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v13 'int' external {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v13 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v14 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v14 'int' external invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v15 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v20 'int[]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v20 'int[1]' extern external invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v21 'int[]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v21 'int[]' extern external invalid {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v22 'int[2]' external definition {{[0-9:]+}} size=8 align=4{{$}}
// CHECK-NEXT: {{^}}var v23 'int[2]' external definition {{[0-9:]+}} size=8 align=4{{$}}
// CHECK-NEXT: {{^}}var v24 'int[8]' external definition {{[0-9:]+}} size=32 align=4{{$}}
// CHECK-NEXT: {{^}}var v25 'int[]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v26 'int[1]' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v27 'int *' static internal definition {{[0-9:]+}} size=8 align=8{{$}}
// CHECK-NEXT: {{^}}var v28 'int[]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v29 'int[]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v30 'int[]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v31 'int[]' external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v32 'int[]' external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v33 'struct S' external definition {{[0-9:]+}} size=16 align=4{{$}}
// CHECK-NEXT: {{^}}var v34 'struct S' external definition {{[0-9:]+}} size=16 align=4{{$}}
// CHECK-NEXT: {{^}}var v35 'struct S' external definition {{[0-9:]+}} size=16 align=4{{$}}
// CHECK-NEXT: {{^}}var v40 'int' external tentative invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v41 'typeof ((int)<recovery-expr>())' (aka 'int') external tentative invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v42 'typeof (_Generic(1, int: 7, default: (<recovery-expr>(1, 2))))' (aka 'int') external tentative invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}function v43 'typeof (sizeof <recovery-expr>()) *(int)' (aka 'unsigned long *(int)') external invalid {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v45 'typeof(int[(<recovery-expr>(1, 2))])' (aka 'int[(<recovery-expr>(1, 2))]') external tentative invalid {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v46 'T46' (aka 'int') external tentative {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v47 'T47' (aka 'int') external tentative invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v48 'struct M48' external tentative {{[0-9:]+}} size=1 align=1{{$}}
// CHECK-NEXT: {{^}}function v49 'typeof ((int)<recovery-expr>(f1)) (int)' (aka 'int (int)') external invalid {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v50 'int' external tentative invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v60 'int[(<recovery-expr>(1, 2))]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v61 'int[<recovery-expr>() + 1]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v62 'int[(int)<recovery-expr>()]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v63 'int[sizeof <recovery-expr>()]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v64 'int[2][(<recovery-expr>(1, 2))]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v65 'int[(<recovery-expr>(1, 2))][2]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v66 'int (*)[(<recovery-expr>(1, 2))]' extern external {{[0-9:]+}} size=8 align=8{{$}}
// CHECK-NEXT: {{^}}var v67 'int *[(<recovery-expr>(1, 2))]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v70 'const int[(<recovery-expr>(1, 2))]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v71 'const int[(<recovery-expr>(3, 4))][2]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v72 'volatile T71' (aka 'volatile int[(<recovery-expr>(5, 6))]') extern external invalid {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v80 'int[(<recovery-expr>(1, 2))]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v80 'double' extern external {{[0-9:]+}} size=8 align=8{{$}}
// CHECK-NEXT: {{^}}var v80 'int' extern external invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v81 'int[(<recovery-expr>(1, 2))]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v81 'int[3]' extern external {{[0-9:]+}} size=12 align=4{{$}}
// CHECK-NEXT: {{^}}var v81 'int[4]' extern external invalid {{[0-9:]+}} size=16 align=4{{$}}
// CHECK-NEXT: {{^}}var v82 'int[3]' extern external {{[0-9:]+}} size=12 align=4{{$}}
// CHECK-NEXT: {{^}}var v82 'int[(<recovery-expr>(1, 2))]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v82 'int[4]' extern external {{[0-9:]+}} size=16 align=4{{$}}
// CHECK-NEXT: {{^}}var v83 'int[(<recovery-expr>(1, 2))]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v83 'int[(<recovery-expr>(3, 4))]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v83 'int[]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v84 'int[]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v84 'int[(<recovery-expr>(1, 2))]' extern external {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v85 'int[(<recovery-expr>(1, 2))]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v85 'int[2]' external invalid {{[0-9:]+}} size=8 align=4{{$}}
// CHECK-NEXT: {{^}}var v91 'int[(<recovery-expr>(1, 2))]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v92 'int[(<recovery-expr>(1, 2))]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v93 'int[(<recovery-expr>(1, 2))]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v94 'int[(<recovery-expr>(1, 2))]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v95 'int *[(<recovery-expr>(1, 2))]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v96 'int[(<recovery-expr>(1, 2))]' extern external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v97 'int' external tentative invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v98 'int[(<recovery-expr>(1, 2))]' external tentative invalid {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v99 'int[(<recovery-expr>(1, 2))][i]' external tentative invalid {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var va0 'int[i][(<recovery-expr>(1, 2))]' external tentative invalid {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var va1 'int (*)[(<recovery-expr>(1, 2))]' external definition {{[0-9:]+}} size=8 align=8{{$}}
// CHECK-NEXT: {{^}}var va2 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v100 'T1' (aka 'double[(<recovery-expr>(1, 2))]') external tentative invalid {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v110 'struct M1' external tentative {{[0-9:]+}} size=1 align=1{{$}}
// CHECK-NEXT: {{^}}var v111 'struct M2' external definition {{[0-9:]+}} size=32 align=4{{$}}
// CHECK-NEXT: {{^}}var v112 'struct M3' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v120 'int[7]' external tentative {{[0-9:]+}} size=28 align=4{{$}}
// CHECK-NEXT: {{^}}var v121 'int' external tentative invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v120 'int[6]' extern external invalid {{[0-9:]+}} size=24 align=4{{$}}
// CHECK-NEXT: {{^}}var v122 'T2' (aka 'int[7]') external tentative {{[0-9:]+}} size=28 align=4{{$}}
// CHECK-NEXT: {{^}}var v130 'int' external tentative invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v131 'int' external tentative invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v132 'int' external tentative invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v133 'int' external tentative invalid {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v134 'int[(<recovery-expr>(1, 2))]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v135 'int[(<recovery-expr>(1, 2))]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v136 'int[(<recovery-expr>(1, 2))]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v137 'int[(<recovery-expr>(1, 2))]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v138 'int *[(<recovery-expr>(1, 2))]' external definition {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v139 'const int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v140 'const int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v141 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v142 'struct M4' external definition {{[0-9:]+}} size=1 align=1{{$}}
// CHECK-NEXT: {{^}}var v143 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v144 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v145 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v146 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v147 'typeof(int[v139])' (aka 'int[v139]') external tentative invalid {{[0-9:]+}}{{$}}
// CHECK-NEXT: {{^}}var v149 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v150 'typeof(int (*)[v139])' (aka 'int (*)[v139]') external tentative invalid {{[0-9:]+}} size=8 align=8{{$}}
// CHECK-NEXT: {{^}}var v151 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}var v152 'struct M5' external definition {{[0-9:]+}} size=1 align=1{{$}}
// CHECK-NEXT: {{^}}var v153 'int' external definition {{[0-9:]+}} size=4 align=4{{$}}
// CHECK-NEXT: {{^}}END{{$}}
