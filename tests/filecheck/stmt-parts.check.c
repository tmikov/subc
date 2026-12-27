// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies -Xsubc-dump-decls %s 2>/dev/null && echo END; } | awk '/^[^ ]/ { p = $1 == "function" && $2 ~ /^[a-z]+[0-9][0-9]$/; if (p) print $1, $2; if (/^END/) print; next } p' | %filecheck %s

// What a statement becomes when an error leaves nothing of one of its parts: a condition stays as a
// recovery expression, but not that of a `for`, of which nothing is left then; so is nothing left
// of a loop without its body, and of an `if` without both statements, while one that is left keeps
// the `if`, with an empty statement in the place of the other.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; _Complex double cd;
struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; enum E { EA, EB, EC = 5 } e;
struct I; extern struct I inc; struct I *pi;
int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int);
void a01(void) { if () ; }
// CHECK: {{^}}function a01{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    if <recovery-expr>() unchecked error{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a02(void) { if (1 +) ; }
// CHECK-NEXT: {{^}}function a02{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    if <recovery-expr>() unchecked error{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a03(void) { while (i[1]) ; }
// CHECK-NEXT: {{^}}function a03{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    while <recovery-expr>() unchecked error{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a04(void) { do ; while (1 +); }
// CHECK-NEXT: {{^}}function a04{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    do error{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
// CHECK-NEXT: {{^}}    while <recovery-expr>() unchecked{{$}}
void a05(void) { for (; i[1]; ) ; }
// CHECK-NEXT: {{^}}function a05{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a06(void) { for (; 1 +; ) i = 1; }
// CHECK-NEXT: {{^}}function a06{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a07(void) { for (i[1]; i; i[1]) ; }
// CHECK-NEXT: {{^}}function a07{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    for error{{$}}
// CHECK-NEXT: {{^}}      cond i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a08(void) { for (nope; i; nope) ; }
// CHECK-NEXT: {{^}}function a08{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    for error{{$}}
// CHECK-NEXT: {{^}}      cond i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      step <recovery-expr>() unchecked{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a09(void) { while (i) i[1]; }
// CHECK-NEXT: {{^}}function a09{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a10(void) { for (;;) i[1]; }
// CHECK-NEXT: {{^}}function a10{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a11(void) { do i[1]; while (i); }
// CHECK-NEXT: {{^}}function a11{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a12(void) { do i[1]; i = 1; }
// CHECK-NEXT: {{^}}function a12{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    expr i = 1 'int'{{$}}
void a13(void) { if (i) i[1]; }
// CHECK-NEXT: {{^}}function a13{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a14(void) { if (i) i[1]; else i[1]; }
// CHECK-NEXT: {{^}}function a14{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a15(void) { if (i) i[1]; else ; }
// CHECK-NEXT: {{^}}function a15{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      null error{{$}}
// CHECK-NEXT: {{^}}    else{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a16(void) { if (i) ; else i[1]; }
// CHECK-NEXT: {{^}}function a16{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
// CHECK-NEXT: {{^}}    else{{$}}
// CHECK-NEXT: {{^}}      null error{{$}}
void a17(void) { if (i) i = 1; else i[1]; }
// CHECK-NEXT: {{^}}function a17{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}    else{{$}}
// CHECK-NEXT: {{^}}      null error{{$}}
void a18(void) { if (i) { i[1]; } }
// CHECK-NEXT: {{^}}function a18{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      compound error{{$}}
void a19(void) { if (nope) nope2; else j; }
// CHECK-NEXT: {{^}}function a19{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    if <recovery-expr>() unchecked error{{$}}
// CHECK-NEXT: {{^}}      null error{{$}}
// CHECK-NEXT: {{^}}    else{{$}}
// CHECK-NEXT: {{^}}      expr j 'int' <LValueToRValue 'int'>{{$}}
void a20(void) { if (i) nope; }
// CHECK-NEXT: {{^}}function a20{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a21(void) { i = nope; }
// CHECK-NEXT: {{^}}function a21{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    expr i = <recovery-expr>() unchecked error{{$}}
void a22(void) { nope; }
// CHECK-NEXT: {{^}}function a22{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a23(void) { if (s) ; }
// CHECK-NEXT: {{^}}function a23{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    if <recovery-expr>(s) unchecked error{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a24(void) { while (s) ; }
// CHECK-NEXT: {{^}}function a24{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    while <recovery-expr>(s) unchecked error{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a25(void) { for (; s; ) ; }
// CHECK-NEXT: {{^}}function a25{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    for error{{$}}
// CHECK-NEXT: {{^}}      cond <recovery-expr>(s) unchecked{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a26(void) { if (i) while (j) i[1]; else j; }
// CHECK-NEXT: {{^}}function a26{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      null error{{$}}
// CHECK-NEXT: {{^}}    else{{$}}
// CHECK-NEXT: {{^}}      expr j 'int' <LValueToRValue 'int'>{{$}}
void a27(void) { if (i) if (j) i[1]; else j; }
// CHECK-NEXT: {{^}}function a27{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      if j 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}        null error{{$}}
// CHECK-NEXT: {{^}}      else{{$}}
// CHECK-NEXT: {{^}}        expr j 'int' <LValueToRValue 'int'>{{$}}
void a28(void) { while (i) if (j) i[1]; }
// CHECK-NEXT: {{^}}function a28{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a29(void) { return i[1]; }
// CHECK-NEXT: {{^}}function a29{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a30(void) { return nope; }
// CHECK-NEXT: {{^}}function a30{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    return <recovery-expr>() unchecked error{{$}}
void a31(void) { return 1 2; }
// CHECK-NEXT: {{^}}function a31{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return 1 'int' <ToVoid 'void'>{{$}}
// CHECK-NEXT: {{^}}    null{{$}}
void a32(void) { break; }
// CHECK-NEXT: {{^}}function a32{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a33(void) { continue; i; }
// CHECK-NEXT: {{^}}function a33{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    expr i 'int' <LValueToRValue 'int'>{{$}}
void a34(void) { do ; j; }
// CHECK-NEXT: {{^}}function a34{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a35(void) { while (i) break 1; }
// CHECK-NEXT: {{^}}function a35{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    while i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      break -> while [[@LINE-4]]:18{{$}}
// CHECK-NEXT: {{^}}    null{{$}}
void a36(void) { if i ; j; }
// CHECK-NEXT: {{^}}function a36{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    expr j 'int' <LValueToRValue 'int'>{{$}}
void a37(void) { while (i j) ; }
// CHECK-NEXT: {{^}}function a37{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    while i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a38(void) { for (i j; ; ) ; }
// CHECK-NEXT: {{^}}function a38{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    for error{{$}}
// CHECK-NEXT: {{^}}      init i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      cond j 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a39(void) { { i[1]; } j; }
// CHECK-NEXT: {{^}}function a39{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    compound error{{$}}
// CHECK-NEXT: {{^}}    expr j 'int' <LValueToRValue 'int'>{{$}}
// With parameters, and a value that is not returned.
int r01(int a) { return s; }
// CHECK-NEXT: {{^}}function r01{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    return <recovery-expr>(s) unchecked error{{$}}
void r02(int a) { return a; }
// CHECK-NEXT: {{^}}function r02{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return a 'int' <LValueToRValue 'int'> <ToVoid 'void'>{{$}}
int r03(int a) { return; }
// CHECK-NEXT: {{^}}function r03{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return{{$}}
// A `;` after a `do` of which nothing is left is no statement.
void s01(void) { do ] ; ; j; }
// CHECK-NEXT: {{^}}function s01{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    expr j 'int' <LValueToRValue 'int'>{{$}}
// A `;` before the end of a list of types or of initializers loses nothing.
void s03(void) { (int[]){1;}; }
// CHECK-NEXT: {{^}}function s03{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr (int[1]){1} 'int[1]' <ArrayToPointerDecay 'int *'>{{$}}
void s04(void) { __builtin_types_compatible_p(int, int;); }
// CHECK-NEXT: {{^}}function s04{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr __builtin_types_compatible_p(int, int) 'int'{{$}}
// Of a `do` nothing is left if its condition is none, but the others stay.
void s05(void) { do ; while (s); do ; while (__builtin_fabs); j; }
// CHECK-NEXT: {{^}}function s05{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    expr j 'int' <LValueToRValue 'int'>{{$}}
void s06(void) { if (__builtin_fabs) ; while (__builtin_fabs) ; for (; __builtin_fabs; ) ; }
// CHECK-NEXT: {{^}}function s06{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    if <recovery-expr>(__builtin_fabs) unchecked error{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
// CHECK-NEXT: {{^}}    while <recovery-expr>(__builtin_fabs) unchecked error{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
// CHECK-NEXT: {{^}}    for error{{$}}
// CHECK-NEXT: {{^}}      cond <recovery-expr>(__builtin_fabs) unchecked{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
// Without its `}`.
void s02(void) { j;
// CHECK-NEXT: {{^}}function s02{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    expr j 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}END{{$}}
