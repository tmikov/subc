// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies -Xsubc-dump-decls %s 2>/dev/null && echo END; } | awk '/^[^ ]/ { p = $1 == "function" && $2 ~ /^[a-z]+[0-9][0-9]$/; if (p) print $1, $2; if (/^END/) print; next } p' | %filecheck %s

// The bodies in the dump of the declarations (see DeclDump.h). The trees are Clang's, the implicit
// conversions of a whole expression included.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; _Complex double cd;
struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; enum E { EA, EB, EC = 5 } e;
struct I; extern struct I inc; struct I *pi;
int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int);
void a01(void) { i = 1; }
// CHECK: {{^}}function a01{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr i = 1 'int'{{$}}
void a02(void) { ; }
// CHECK-NEXT: {{^}}function a02{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    null{{$}}
void a03(void) { { } }
// CHECK-NEXT: {{^}}function a03{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    compound{{$}}
void a04(void) { { { i; } ; } }
// CHECK-NEXT: {{^}}function a04{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    compound{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        expr i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a05(void) { if (i) i = 1; }
// CHECK-NEXT: {{^}}function a05{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      expr i = 1 'int'{{$}}
void a06(void) { if (i) i = 1; else ; }
// CHECK-NEXT: {{^}}function a06{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}    else{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a07(void) { if (b) ; else if (d) ; }
// CHECK-NEXT: {{^}}function a07{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if b '_Bool' <LValueToRValue '_Bool'>{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
// CHECK-NEXT: {{^}}    else{{$}}
// CHECK-NEXT: {{^}}      if d 'double' <LValueToRValue 'double'>{{$}}
// CHECK-NEXT: {{^}}        null{{$}}
void a08(void) { if (i) if (j) ; else i = 1; }
// CHECK-NEXT: {{^}}function a08{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      if j 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}        null{{$}}
// CHECK-NEXT: {{^}}      else{{$}}
// CHECK-NEXT: {{^}}        expr i = 1 'int'{{$}}
void a09(void) { if (i) { if (j) ; } else i = 1; }
// CHECK-NEXT: {{^}}function a09{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        if j 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
// CHECK-NEXT: {{^}}    else{{$}}
// CHECK-NEXT: {{^}}      expr i = 1 'int'{{$}}
void a10(void) { if (i) ; else if (j) { } else return; }
// CHECK-NEXT: {{^}}function a10{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
// CHECK-NEXT: {{^}}    else{{$}}
// CHECK-NEXT: {{^}}      if j 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}        compound{{$}}
// CHECK-NEXT: {{^}}      else{{$}}
// CHECK-NEXT: {{^}}        return{{$}}
void a11(void) { while (p) continue; }
// CHECK-NEXT: {{^}}function a11{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    while p 'int *' <LValueToRValue 'int *'>{{$}}
// CHECK-NEXT: {{^}}      continue -> while [[@LINE-4]]:18{{$}}
void a12(void) { do i++; while (i); }
// CHECK-NEXT: {{^}}function a12{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    do{{$}}
// CHECK-NEXT: {{^}}      expr i++ 'int'{{$}}
// CHECK-NEXT: {{^}}    while i 'int' <LValueToRValue 'int'>{{$}}
void a13(void) { for (;;) break; }
// CHECK-NEXT: {{^}}function a13{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    for{{$}}
// CHECK-NEXT: {{^}}      break -> for [[@LINE-4]]:18{{$}}
void a14(void) { for (i = 0; ; ) ; }
// CHECK-NEXT: {{^}}function a14{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    for{{$}}
// CHECK-NEXT: {{^}}      init i = 0 'int'{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a15(void) { for (i = 0; i < 3; i++) { if (j) continue; j = i; } }
// CHECK-NEXT: {{^}}function a15{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    for{{$}}
// CHECK-NEXT: {{^}}      init i = 0 'int'{{$}}
// CHECK-NEXT: {{^}}      cond i < 3 'int'{{$}}
// CHECK-NEXT: {{^}}      step i++ 'int'{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        if j 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}          continue -> for [[@LINE-9]]:18{{$}}
// CHECK-NEXT: {{^}}        expr j = i 'int'{{$}}
void a16(void) { for (s; ; arr) ; }
// CHECK-NEXT: {{^}}function a16{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    for{{$}}
// CHECK-NEXT: {{^}}      init s 'struct S' <LValueToRValue 'struct S'>{{$}}
// CHECK-NEXT: {{^}}      step arr 'int[3]' <ArrayToPointerDecay 'int *'>{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a17(void) { for (; ; ) for (; i; ) while (j) break; }
// CHECK-NEXT: {{^}}function a17{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    for{{$}}
// CHECK-NEXT: {{^}}      for{{$}}
// CHECK-NEXT: {{^}}        cond i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}        while j 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}          break -> while [[@LINE-7]]:41{{$}}
void a18(void) { while (i) { while (j) break; break; do { continue; } while (k); continue; } }
// CHECK-NEXT: {{^}}function a18{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    while i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        while j 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}          break -> while [[@LINE-6]]:30{{$}}
// CHECK-NEXT: {{^}}        break -> while [[@LINE-7]]:18{{$}}
// CHECK-NEXT: {{^}}        do{{$}}
// CHECK-NEXT: {{^}}          compound{{$}}
// CHECK-NEXT: {{^}}            continue -> do [[@LINE-10]]:54{{$}}
// CHECK-NEXT: {{^}}        while k 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}        continue -> while [[@LINE-12]]:18{{$}}
void a19(void) { i; }
// CHECK-NEXT: {{^}}function a19{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr i 'int' <LValueToRValue 'int'>{{$}}
void a20(void) { s; }
// CHECK-NEXT: {{^}}function a20{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr s 'struct S' <LValueToRValue 'struct S'>{{$}}
void a21(void) { arr; }
// CHECK-NEXT: {{^}}function a21{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr arr 'int[3]' <ArrayToPointerDecay 'int *'>{{$}}
void a22(void) { f0; }
// CHECK-NEXT: {{^}}function a22{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr f0 'int (void)' <FunctionToPointerDecay 'int (*)(void)'>{{$}}
void a23(void) { ai; }
// CHECK-NEXT: {{^}}function a23{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr ai '_Atomic(int)' <LValueToRValue '_Atomic(int)'> <AtomicToNonAtomic 'int'>{{$}}
void a24(void) { (i); }
// CHECK-NEXT: {{^}}function a24{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr (i) 'int' <LValueToRValue 'int'>{{$}}
void a25(void) { i, j; }
// CHECK-NEXT: {{^}}function a25{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr i , j 'int'{{$}}
void a26(void) { c + 1; }
// CHECK-NEXT: {{^}}function a26{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr c + 1 'int'{{$}}
void a27(void) { "a\n"; }
// CHECK-NEXT: {{^}}function a27{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr "a\n" 'char[3]' <ArrayToPointerDecay 'char *'>{{$}}
void a28(void) { (void)i; }
// CHECK-NEXT: {{^}}function a28{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr (void)i 'void'{{$}}
void a29(void) { fv(); }
// CHECK-NEXT: {{^}}function a29{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr fv() 'void'{{$}}
void a30(void) { if (arr) ; }
// CHECK-NEXT: {{^}}function a30{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if arr 'int[3]' <ArrayToPointerDecay 'int *'>{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a31(void) { if (f0) ; }
// CHECK-NEXT: {{^}}function a31{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if f0 'int (void)' <FunctionToPointerDecay 'int (*)(void)'>{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a32(void) { if (cd) ; }
// CHECK-NEXT: {{^}}function a32{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if cd '_Complex double' <LValueToRValue '_Complex double'>{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a33(void) { if (ai) ; }
// CHECK-NEXT: {{^}}function a33{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if ai '_Atomic(int)' <LValueToRValue '_Atomic(int)'> <AtomicToNonAtomic 'int'>{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a34(void) { if (e) ; }
// CHECK-NEXT: {{^}}function a34{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if e 'enum E' <LValueToRValue 'enum E'>{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a35(void) { if (0.5) ; }
// CHECK-NEXT: {{^}}function a35{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if 0.5 'double'{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a36(void) { if (!s.a) ; }
// CHECK-NEXT: {{^}}function a36{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if !s.a 'int'{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a37(void) { while (c = 1) ; }
// CHECK-NEXT: {{^}}function a37{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    while c = 1 'char'{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a38(void) { do ; while (arr); }
// CHECK-NEXT: {{^}}function a38{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    do{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
// CHECK-NEXT: {{^}}    while arr 'int[3]' <ArrayToPointerDecay 'int *'>{{$}}
void a39(void) { for (; "x"; ) ; }
// CHECK-NEXT: {{^}}function a39{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    for{{$}}
// CHECK-NEXT: {{^}}      cond "x" 'char[2]' <ArrayToPointerDecay 'char *'>{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
// The values of `return`.
int r01(int a) { return 1; }
// CHECK-NEXT: {{^}}function r01{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return 1 'int'{{$}}
int r02(int a) { return c; }
// CHECK-NEXT: {{^}}function r02{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return c 'char' <LValueToRValue 'char'> <IntegralCast 'int'>{{$}}
_Bool r03(int a) { return p; }
// CHECK-NEXT: {{^}}function r03{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return p 'int *' <LValueToRValue 'int *'> <PointerToBoolean '_Bool'>{{$}}
_Atomic int r04(int a) { return 1; }
// CHECK-NEXT: {{^}}function r04{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return 1 'int' <NonAtomicToAtomic '_Atomic(int)'>{{$}}
double r05(int a) { return i; }
// CHECK-NEXT: {{^}}function r05{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return i 'int' <LValueToRValue 'int'> <IntegralToFloating 'double'>{{$}}
void * r06(int a) { return arr; }
// CHECK-NEXT: {{^}}function r06{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return arr 'int[3]' <ArrayToPointerDecay 'int *'> <BitCast 'void *'>{{$}}
struct S r07(int a) { return s; }
// CHECK-NEXT: {{^}}function r07{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return s 'struct S' <LValueToRValue 'struct S'>{{$}}
void r08(int a) { return; }
// CHECK-NEXT: {{^}}function r08{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return{{$}}
void r09(int a) { return fv(); }
// CHECK-NEXT: {{^}}function r09{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return fv() 'void'{{$}}
char * r10(int a) { return 0; }
// CHECK-NEXT: {{^}}function r10{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return 0 'int' <NullToPointer 'char *'>{{$}}
const int r11(int a) { return ci; }
// CHECK-NEXT: {{^}}function r11{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    return ci 'const int' <LValueToRValue 'int'>{{$}}
// A body may use its parameters, and the tags and enumeration constants declared among them.
int p01(int a, enum P { PA, PB } b, struct Q { int m; } *c, int v[]) {
  if (a == PB) { return b; }
  return c->m + v[a];
}
// CHECK-NEXT: {{^}}function p01{{$}}
// CHECK-NEXT: {{^}}  param a 'int'{{$}}
// CHECK-NEXT: {{^}}  param b 'enum P'{{$}}
// CHECK-NEXT: {{^}}  param c 'struct Q *'{{$}}
// CHECK-NEXT: {{^}}  param v 'int *'{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if a == PB 'int'{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        return b 'enum P' <LValueToRValue 'enum P'> <IntegralCast 'int'>{{$}}
// CHECK-NEXT: {{^}}    return c->m + v[a] 'int'{{$}}
// The place of the loop that is left, on another line.
void m01(void) {
  while (i)
    do
      if (j) break;
      else continue;
    while (k);
}
// CHECK-NEXT: {{^}}function m01{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    while i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      do{{$}}
// CHECK-NEXT: {{^}}        if j 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}          break -> do [[@LINE-10]]:5{{$}}
// CHECK-NEXT: {{^}}        else{{$}}
// CHECK-NEXT: {{^}}          continue -> do [[@LINE-12]]:5{{$}}
// CHECK-NEXT: {{^}}      while k 'int' <LValueToRValue 'int'>{{$}}
// An object of an incomplete enumeration type has no value.
enum N; extern enum N *pn; void m02(void) { *pn; }
// CHECK-NEXT: {{^}}function m02{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr *pn 'enum N' <ToVoid 'void'>{{$}}
// CHECK-NEXT: {{^}}END{{$}}
