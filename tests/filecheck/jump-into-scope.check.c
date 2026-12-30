// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The jumps of `goto` and of `switch` into the scope of an identifier of variably modified type, or
// of an object with `cleanup`. The diagnostics are Clang 18's, but where a comment says it.
// clang-format off
void c(void *); int g(void);
#define GOTO(label) goto label
#define ARRAY(name) name[n]
// C11 6.8.6.1p1: what makes a scope that no jump may enter. An object of variably modified type, in
// whatever part of it the array of variable length is.
void a001(int n) { goto L; int x[n]; L: ; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: jump bypasses initialization of variable length array{{$}}
void a002(int n) { goto L; int x[3][n], (*y[3])[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: jump bypasses initialization of variable length array{{$}}
void a003(int n) { goto L; int (*x)[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: note: jump bypasses initialization of variable length array{{$}}
void a004(int n) { goto L; int (*(*x)(void))[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: note: jump bypasses initialization of variable length array{{$}}
void a005(int n) { goto L; __typeof__(int[n]) *x; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: note: jump bypasses initialization of variable length array{{$}}
void a006(int n) { goto L; _Atomic(int (*)[n]) x; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: note: jump bypasses initialization of variable length array{{$}}
void a007(int n) { goto L; static int (*x)[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: note: jump bypasses initialization of variable length array{{$}}
void a008(int n) { goto L; register int x[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: note: jump bypasses initialization of variable length array{{$}}
void a009(int n) { goto L; const int k = 3; int x[k]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: note: jump bypasses initialization of variable length array{{$}}
void a010(int n) { goto L; __extension__ int x[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:46: note: jump bypasses initialization of variable length array{{$}}
void a011(int n) { goto L; __attribute__((unused)) int x[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: note: jump bypasses initialization of variable length array{{$}}
void a012(int n) { typedef int T[n]; goto L; T x; const T y; T *z; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:59: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:48: note: jump bypasses initialization of variable length array{{$}}
// A typedef name of such a type.
void a013(int n) { goto L; typedef int T[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: note: jump bypasses initialization of VLA typedef{{$}}
void a014(int n) { goto L; typedef int (*T)[n]; typedef T U; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: note: jump bypasses initialization of VLA typedef{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: note: jump bypasses initialization of VLA typedef{{$}}
// An object with `cleanup`, also if its type makes one.
void a015(int n) { goto L; int x __attribute__((cleanup(c))); L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: jump bypasses initialization of variable with __attribute__((cleanup)){{$}}
void a016(int n) { goto L; __attribute__((cleanup(c))) int x, y = 1; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: note: jump bypasses initialization of variable with __attribute__((cleanup)){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: note: jump bypasses initialization of variable with __attribute__((cleanup)){{$}}
void a017(int n) { goto L; int x[n] __attribute__((cleanup(c))); L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: jump bypasses initialization of variable with __attribute__((cleanup)){{$}}
void a018(int n) { goto L; int x __attribute__((cleanup(c), cleanup(c))); L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: jump bypasses initialization of variable with __attribute__((cleanup)){{$}}
// What makes none: parameters, functions and pointers to them, types in expressions, constant
// bounds, what is no object of the block.
void a019(int n) { goto L; L: ; }
void a020(int n) { goto L; void h(int a[n]); void (*p)(int k, int (*a)[k]); L: ; }
void a021(int n) { goto L; int *k(int (*a)[n]); int (*p)(int a[n]); L: ; }
void a022(int n) { goto L; int x = sizeof(int[n]), y[3], *z = (int *)(int (*)[n])0; L: ; }
void a023(int n) { goto L; struct S { int (*a)[3]; } x; L: ; }
void a024(int n) { goto L; int x[(int)1.5], (*y)[2 + 1]; typedef int T[3]; L: ; }
void a025(int n) { goto L; int x = n, y[] = {n, n}; L: ; }
void a026(int n) { goto L; extern int e; static int x; enum { E = 3 }; int y[E]; L: ; }
void a027(int n) { goto L; __attribute__((cleanup(c))) static int x; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: warning: 'cleanup' attribute only applies to local variables{{$}}
void a028(int n) { goto L; int x[nope]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: use of undeclared identifier 'nope'{{$}}
// The scope starts after the declaration and ends with the block or the `for` it is in.
void a029(int n) { goto L; { int x[n]; } L: ; }
void a030(int n) { goto L; for (int x[n]; n; ) { } L: ; }
void a031(int n) { goto L; for (int x[n]; n; ) L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: jump bypasses initialization of variable length array{{$}}
void a032(int n) { goto L; for (int i = 0, x[n]; i < n; ++i) { L: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: note: jump bypasses initialization of variable length array{{$}}
void a033(int n) { for (int i = 0, x[n]; i < n; ++i) { goto L; L: ; } }
void a034(int n) { goto L; for (__attribute__((cleanup(c))) int i = 0; i < n; ++i) { L: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:65: note: jump bypasses initialization of variable with __attribute__((cleanup)){{$}}
void a035(int n) { goto L; if (n) L: ; int x[n]; }
void a036(int n) { goto L; int x[n]; if (n) while (n) L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: jump bypasses initialization of variable length array{{$}}
void a037(int n) { goto L; { int x[n]; { { do L: ; while (n); } } } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: note: jump bypasses initialization of variable length array{{$}}
void a038(int n) { goto L; { int x[n]; } { L: ; } }
void a039(int n) { { goto L; } int x[n]; { L: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: note: jump bypasses initialization of variable length array{{$}}
// Out of a scope, back before it, and inside of it.
void a040(int n) { { int x[n]; goto L; } L: ; }
void a041(int n) { L: ; int x[n]; if (n) goto L; }
void a042(int n) { int x[n]; goto L; L: ; goto L; }
void a043(int n) { int x[n]; { goto L; int y; } if (n) { L: ; } }
void a044(int n) { int x[n]; { int y[n]; goto L; } L: ; int z[n]; }
void a045(int n) { goto L; int x[n]; L: ; goto L; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: jump bypasses initialization of variable length array{{$}}
// From one block into the one beside it, which is as deep.
void a046(int n) { { int a[n]; goto L; } { int b[n]; L: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: note: jump bypasses initialization of variable length array{{$}}
void a047(int n) { { int b[n]; L: ; } { int a[n]; goto L; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: note: jump bypasses initialization of variable length array{{$}}
void a048(int n) { int a[n]; { int b[n]; goto L; } { int c[n]; { int d[n]; L: ; } } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:70: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:58: note: jump bypasses initialization of variable length array{{$}}
void a049(int n) { goto L; { int a[n]; goto M; L: ; } { int b[n]; M: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:61: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:34: note: jump bypasses initialization of variable length array{{$}}
// Each scope it enters has a note, the innermost first.
void a050(int n) { goto L; int x[n], y, z[n]; typedef int w[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: note: jump bypasses initialization of VLA typedef{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:32: note: jump bypasses initialization of variable length array{{$}}
void a051(int n) { goto L; int x[n]; { int y __attribute__((cleanup(c))); L: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: note: jump bypasses initialization of variable with __attribute__((cleanup)){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: jump bypasses initialization of variable length array{{$}}
void a052(int n) { int w[n]; goto L; int x[n]; { int y[n]; } { int z[n]; L: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:68: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: note: jump bypasses initialization of variable length array{{$}}
// The last jump comes first, and of a `switch` its last label.
void a053(int n) { goto L; goto M; int x[n]; { __attribute__((cleanup(c))) int y; L: ; } M: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:80: note: jump bypasses initialization of variable with __attribute__((cleanup)){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:40: note: jump bypasses initialization of variable length array{{$}}
void a054(int n) { switch (n) { int x[n]; case 1: ; case 2: ; } goto L; int y[n]; L: ; goto L; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:65: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:77: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:43: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:37: note: jump bypasses initialization of variable length array{{$}}
void a055(int n) { switch (n) { int x[n]; default: ; case 2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:54: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: note: jump bypasses initialization of variable length array{{$}}
void a056(int n) { switch (n) { int x[n]; default: case 5: case 6: ; case 2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:43: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:60: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:37: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:52: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:37: note: jump bypasses initialization of variable length array{{$}}
void a057(int n) { switch (n) { int x[n]; case 1: switch (n) { int y[n]; case 1: ; } case 2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:74: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:68: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:86: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:43: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:37: note: jump bypasses initialization of variable length array{{$}}
void a058(int n) { switch (n) { case 1: ; int x[n]; switch (n) { case 1: ; } case 2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:78: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: note: jump bypasses initialization of variable length array{{$}}
void a059(int n) { switch (n) { int x[n]; case 1: goto L; int y[n]; case 2: goto L; L: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:63: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:37: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:43: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:37: note: jump bypasses initialization of variable length array{{$}}
void a060(int n) { goto L; switch (n) { int x[n]; while (n) { goto L; } L: ; case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:78: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:45: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:45: note: jump bypasses initialization of variable length array{{$}}
// A `case` in the body of a loop, after a declaration of it or before.
void a061(int n) { switch (n) { case 1: while (n) { int x[n]; case 2: ; } case 3: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:63: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:57: note: jump bypasses initialization of variable length array{{$}}
void a062(int n) { switch (n) { case 1: do { case 2: ; int x[n]; } while (n); case 3: ; } }
void a063(int n) { switch (n) for (int x[n]; n; ) case 1: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: note: jump bypasses initialization of variable length array{{$}}
void a064(int n) { switch (n) { case 1: { int x[n]; } case 2: ; } }
void a065(int n) { switch (n) case 1: ; int x[n]; }
// A declaration after a label is one of the block.
void a066(int n) { goto L; M: int x[n]; L: ; goto M; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: label followed by a declaration is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:35: note: jump bypasses initialization of variable length array{{$}}
void a067(int n) { switch (n) { case 1: case 3: int x[n]; case 2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:49: warning: label followed by a declaration is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:59: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:53: note: jump bypasses initialization of variable length array{{$}}
void a068(int n) { switch (n) { default: int x[n]; case 2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: label followed by a declaration is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: note: jump bypasses initialization of variable length array{{$}}
// The names of a macro.
void a069(int n) { GOTO(L); int ARRAY(x); L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-219]]:21: note: expanded from macro 'GOTO'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: note: jump bypasses initialization of variable length array{{$}}
// With other errors in the body: a declaration that is invalid has a scope if its type is known.
void a070(int n) { goto L; int x[n] = {0}; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: variable-sized object may not be initialized{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: jump bypasses initialization of variable length array{{$}}
void a071(int n) { goto L; int x[n]; int x[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: redefinition of 'x'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:42: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:32: note: jump bypasses initialization of variable length array{{$}}
void a072(int n) { goto L; int x; int x[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: redefinition of 'x' with a different type: 'int[n]' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:39: note: jump bypasses initialization of variable length array{{$}}
void a073(int n) { goto L; typedef int T[3]; typedef int T[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: redefinition of typedef for variably-modified type 'int[n]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:40: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:58: note: jump bypasses initialization of VLA typedef{{$}}
void a074(int n) { goto L; extern int x[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: variable length array declaration cannot have 'extern' linkage{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: note: jump bypasses initialization of variable length array{{$}}
void a075(int n) { goto L; static int x[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: variable length array declaration cannot have 'static' storage duration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: note: jump bypasses initialization of variable length array{{$}}
void a076(int n) { goto L; for (static int (*x)[n]; n; ) L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: declaration of non-local variable in 'for' loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: note: jump bypasses initialization of variable length array{{$}}
void a077(int n) { goto L; for (typedef int T[n]; n; ) L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: non-variable declaration in 'for' loop{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:45: note: jump bypasses initialization of VLA typedef{{$}}
void a078(int n) { goto L; int x __attribute__((cleanup(nope))); L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:57: error: use of undeclared identifier 'nope'{{$}}
void a079(int n) { goto L; int x[n] nope; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: expected ';' at end of declaration{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: jump bypasses initialization of variable length array{{$}}
void a080(int n) { goto L; nope = 1; int x[n]; L: nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:42: note: jump bypasses initialization of variable length array{{$}}
void a081(int n) { goto L; int x[n]; L: n = n << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: warning: shift count >= width of type{{$}}
void a082(int n) { goto L; int x[n]; if () L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: jump bypasses initialization of variable length array{{$}}
void a083(int n) { goto L; int x[n]; do L: ; while (nope); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: jump bypasses initialization of variable length array{{$}}
void a084(int n) { goto L; int x[n]; for (nope; nope; nope) L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:55: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:32: note: jump bypasses initialization of variable length array{{$}}
void a085(int n) { goto L; int x[n]; switch () L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: jump bypasses initialization of variable length array{{$}}
void a086(int n) { goto L; int x[n]; case 1: L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: 'case' statement not in switch statement{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: jump bypasses initialization of variable length array{{$}}
// One with an error in its declarator has none, unless there is another scope beside it.
void a087(int n) { goto L; int x[n][nope]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: use of undeclared identifier 'nope'{{$}}
void a088(int n) { goto L; int (*x[nope])[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: use of undeclared identifier 'nope'{{$}}
void a089(int n) { goto L; int x[static n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: 'static' used in array declarator outside of function prototype{{$}}
void a090(int n) { goto L; int x[-1] __attribute__((cleanup(c))); L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: 'x' declared as an array with a negative size{{$}}
void a091(int n) { switch (n) { int x[static n]; case 1: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: 'static' used in array declarator outside of function prototype{{$}}
void a092(int n) { goto L; for (int x[n][-1]; n; ) L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: 'x' declared as an array with a negative size{{$}}
void a093(int n) { goto L; int x[static n], y[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: 'static' used in array declarator outside of function prototype{{$}}
void a094(int n) { goto L; int y[n], x[static n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: 'static' used in array declarator outside of function prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:32: note: jump bypasses initialization of variable length array{{$}}
void a095(int n) { goto L; typedef int T[static n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: 'static' used in array declarator outside of function prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: note: jump bypasses initialization of VLA typedef{{$}}
// An attribute that comes after the definition is dropped.
void a096(int n) { goto L; int x; int x __attribute__((cleanup(c))); L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: redefinition of 'x'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:32: note: previous definition is here{{$}}
void a097(int n) { goto L; int x; int x[n] __attribute__((cleanup(c))); L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:32: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:39: error: redefinition of 'x' with a different type: 'int[n]' vs 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:32: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:39: note: jump bypasses initialization of variable length array{{$}}
void a098(int n) { goto L; int y[static n]; int x; int x __attribute__((cleanup(c))); L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: 'static' used in array declarator outside of function prototype{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:73: warning: attribute declaration must precede definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:49: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:56: error: redefinition of 'x'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:49: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:32: note: jump bypasses initialization of variable length array{{$}}
// A label that is there twice counts where it is first; one that is not there has no scope.
void a099(int n) { goto L; int x[n]; L: ; { int y[n]; L: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: redefinition of label 'L'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:32: note: jump bypasses initialization of variable length array{{$}}
void a100(int n) { goto L; L: ; int x[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: redefinition of label 'L'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: note: previous definition is here{{$}}
void a101(int n) { goto L; int x[n]; goto M; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: use of undeclared label 'M'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:32: note: jump bypasses initialization of variable length array{{$}}
// What is left of a `switch` and of its labels.
void a102(int n) { switch (nope) { int x[n]; case 1: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:40: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:46: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:40: note: jump bypasses initialization of variable length array{{$}}
void a103(int n) { switch (n) { int x[n]; case nope: ; case n: ; default: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:48: error: use of undeclared identifier 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:61: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:66: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: note: jump bypasses initialization of variable length array{{$}}
void a104(int n) { switch (n) { int x[n]; 1 + 2: ; (4): ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: expected 'case' keyword before expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:52: error: expected 'case' keyword before expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:45: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:37: note: jump bypasses initialization of variable length array{{$}}
void a105(int n) { switch (n) { int x[n]; case 1: ; case 1: ; } goto L; int y[n]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: duplicate case value '1'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:48: note: previous case defined here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:65: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:77: note: jump bypasses initialization of variable length array{{$}}
void a106(int n) { goto L; int y[n]; switch (n) { int x[n]; default: ; default: ; L: ; } goto L; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: error: multiple default labels in one switch{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:72: note: previous case defined here{{$}}
// The scope of a declaration after a label is that of the block (C23), also if the label has an
// attribute: these are Clang 23's, and Clang 18 has none.
void b001(int n) { switch (n) { __attribute__((nomerge)) case 1: int x[g()]; case 2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: warning: label followed by a declaration is a C23 extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:78: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:70: note: jump bypasses initialization of variable length array{{$}}
// CHECK-NEXT: {{^}}END{{$}}
