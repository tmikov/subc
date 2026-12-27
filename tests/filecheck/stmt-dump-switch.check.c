// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies -Xsubc-dump-decls %s 2>/dev/null && echo END; } | awk '/^[^ ]/ { p = $1 == "function" && $2 ~ /^[a-z]+[0-9][0-9]$/; if (p) print $1, $2; if (/^END/) print; next } p' | %filecheck %s

// `switch`, its labels, and the labels and `goto`s in the dump of the bodies (see DeclDump.h). The
// trees are Clang's.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; _Complex double cd;
struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; enum E { EA, EB, EC = 5 } e;
struct I; extern struct I inc; struct I *pi;
int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int);
void a01(void) { switch (i) { } }
// CHECK: {{^}}function a01{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
void a02(void) { switch (i) ; }
// CHECK-NEXT: {{^}}function a02{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a03(void) { switch (i) { case 1: i = 1; break; default: ; } }
// CHECK-NEXT: {{^}}function a03{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case 1 'int' = 1 -> switch [[@LINE-5]]:18{{$}}
// CHECK-NEXT: {{^}}          expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}        break -> switch [[@LINE-7]]:18{{$}}
// CHECK-NEXT: {{^}}        default -> switch [[@LINE-8]]:18{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
void a04(void) { switch (c) { case 'a': case 'b' + 1: ; case 353: ; } }
// CHECK-NEXT: {{^}}function a04{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch c 'char' <LValueToRValue 'char'> <IntegralCast 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case 'a' 'int' = 97 -> switch [[@LINE-5]]:18{{$}}
// CHECK-NEXT: {{^}}          case 'b' + 1 'int' = 99 -> switch [[@LINE-6]]:18{{$}}
// CHECK-NEXT: {{^}}            null{{$}}
// CHECK-NEXT: {{^}}        case 353 'int' = 353 -> switch [[@LINE-8]]:18{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
void a05(void) { switch (l) { case -1: ; case 1u: ; } }
// CHECK-NEXT: {{^}}function a05{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch l 'long' <LValueToRValue 'long'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case -1 'int' <IntegralCast 'long'> = -1 -> switch [[@LINE-5]]:18{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
// CHECK-NEXT: {{^}}        case 1U 'unsigned int' <IntegralCast 'long'> = 1 -> switch [[@LINE-7]]:18{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
void a06(void) { switch (i) { case 0xffffffff: ; case 1LL << 40 | 3: ; } }
// CHECK-NEXT: {{^}}function a06{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case 4294967295U 'unsigned int' <IntegralCast 'int'> = -1 -> switch [[@LINE-5]]:18{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
// CHECK-NEXT: {{^}}        case 1LL << 40 | 3 'long long' <IntegralCast 'int'> = 3 -> switch [[@LINE-7]]:18{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
void a07(void) { switch (e) { case EA: case EC: ; default: ; } }
// CHECK-NEXT: {{^}}function a07{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch e 'enum E' <LValueToRValue 'enum E'> <IntegralCast 'unsigned int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case EA 'int' <IntegralCast 'unsigned int'> = 0 -> switch [[@LINE-5]]:18{{$}}
// CHECK-NEXT: {{^}}          case EC 'int' <IntegralCast 'unsigned int'> = 5 -> switch [[@LINE-6]]:18{{$}}
// CHECK-NEXT: {{^}}            null{{$}}
// CHECK-NEXT: {{^}}        default -> switch [[@LINE-8]]:18{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
void a08(void) { switch (b) { case 2: ; } }
// CHECK-NEXT: {{^}}function a08{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch b '_Bool' <LValueToRValue '_Bool'> <IntegralCast 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case 2 'int' = 2 -> switch [[@LINE-5]]:18{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
void a09(void) { switch (i) case 1: switch (j) { case 1: case 2: ; default: ; } }
// CHECK-NEXT: {{^}}function a09{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      case 1 'int' = 1 -> switch [[@LINE-4]]:18{{$}}
// CHECK-NEXT: {{^}}        switch j 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}          compound{{$}}
// CHECK-NEXT: {{^}}            case 1 'int' = 1 -> switch [[@LINE-7]]:37{{$}}
// CHECK-NEXT: {{^}}              case 2 'int' = 2 -> switch [[@LINE-8]]:37{{$}}
// CHECK-NEXT: {{^}}                null{{$}}
// CHECK-NEXT: {{^}}            default -> switch [[@LINE-10]]:37{{$}}
// CHECK-NEXT: {{^}}              null{{$}}
void a10(void) { switch (i) { case 0: do { j = 1; case 1: j = 2; } while (k); } }
// CHECK-NEXT: {{^}}function a10{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case 0 'int' = 0 -> switch [[@LINE-5]]:18{{$}}
// CHECK-NEXT: {{^}}          do{{$}}
// CHECK-NEXT: {{^}}            compound{{$}}
// CHECK-NEXT: {{^}}              expr j = 1 'int'{{$}}
// CHECK-NEXT: {{^}}              case 1 'int' = 1 -> switch [[@LINE-9]]:18{{$}}
// CHECK-NEXT: {{^}}                expr j = 2 'int'{{$}}
// CHECK-NEXT: {{^}}          while k 'int' <LValueToRValue 'int'>{{$}}
void a11(void) { switch (i) { default: if (j) case 1: ; else case 2: ; } }
// CHECK-NEXT: {{^}}function a11{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        default -> switch [[@LINE-5]]:18{{$}}
// CHECK-NEXT: {{^}}          if j 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}            case 1 'int' = 1 -> switch [[@LINE-7]]:18{{$}}
// CHECK-NEXT: {{^}}              null{{$}}
// CHECK-NEXT: {{^}}          else{{$}}
// CHECK-NEXT: {{^}}            case 2 'int' = 2 -> switch [[@LINE-10]]:18{{$}}
// CHECK-NEXT: {{^}}              null{{$}}
void a12(void) { while (i) switch (j) { case 1: continue; default: break; } }
// CHECK-NEXT: {{^}}function a12{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    while i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      switch j 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}        compound{{$}}
// CHECK-NEXT: {{^}}          case 1 'int' = 1 -> switch [[@LINE-6]]:28{{$}}
// CHECK-NEXT: {{^}}            continue -> while [[@LINE-7]]:18{{$}}
// CHECK-NEXT: {{^}}          default -> switch [[@LINE-8]]:28{{$}}
// CHECK-NEXT: {{^}}            break -> switch [[@LINE-9]]:28{{$}}
void a13(void) { switch (i) { case 1: L: default: M: ; } }
// CHECK-NEXT: {{^}}function a13{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case 1 'int' = 1 -> switch [[@LINE-5]]:18{{$}}
// CHECK-NEXT: {{^}}          label L{{$}}
// CHECK-NEXT: {{^}}            default -> switch [[@LINE-7]]:18{{$}}
// CHECK-NEXT: {{^}}              label M{{$}}
// CHECK-NEXT: {{^}}                null{{$}}
void a14(void) { switch (i) { L: case 1: ; } }
// CHECK-NEXT: {{^}}function a14{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        label L{{$}}
// CHECK-NEXT: {{^}}          case 1 'int' = 1 -> switch [[@LINE-6]]:18{{$}}
// CHECK-NEXT: {{^}}            null{{$}}
void a15(void) { switch (i) { case 1: int x = 2; x = 3; } }
// CHECK-NEXT: {{^}}function a15{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case 1 'int' = 1 -> switch [[@LINE-5]]:18{{$}}
// CHECK-NEXT: {{^}}          decl{{$}}
// CHECK-NEXT: {{^}}            var x 'int' none definition [[@LINE-7]]:43 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}              init 2{{$}}
// CHECK-NEXT: {{^}}        expr x = 3 'int'{{$}}
void a16(void) { switch (i) { case 1: } }
// CHECK-NEXT: {{^}}function a16{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case 1 'int' = 1 -> switch [[@LINE-5]]:18{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
void a17(void) { L: i = 1; goto L; }
// CHECK-NEXT: {{^}}function a17{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    label L{{$}}
// CHECK-NEXT: {{^}}      expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}    goto L -> label [[@LINE-5]]:18{{$}}
void a18(void) { goto L; { L: M: ; } goto M; }
// CHECK-NEXT: {{^}}function a18{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    goto L -> label [[@LINE-3]]:28{{$}}
// CHECK-NEXT: {{^}}    compound{{$}}
// CHECK-NEXT: {{^}}      label L{{$}}
// CHECK-NEXT: {{^}}        label M{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
// CHECK-NEXT: {{^}}    goto M -> label [[@LINE-8]]:31{{$}}
void a19(void) { L: int x; x = 1; }
// CHECK-NEXT: {{^}}function a19{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    label L{{$}}
// CHECK-NEXT: {{^}}      decl{{$}}
// CHECK-NEXT: {{^}}        var x 'int' none definition [[@LINE-5]]:25 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}    expr x = 1 'int'{{$}}
void a20(void) { if (i) L: ; else goto L; }
// CHECK-NEXT: {{^}}function a20{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      label L{{$}}
// CHECK-NEXT: {{^}}        null{{$}}
// CHECK-NEXT: {{^}}    else{{$}}
// CHECK-NEXT: {{^}}      goto L -> label [[@LINE-7]]:25{{$}}
void a21(void) { int L; L: L = 1; goto L; }
// CHECK-NEXT: {{^}}function a21{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var L 'int' none definition [[@LINE-4]]:22 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}    label L{{$}}
// CHECK-NEXT: {{^}}      expr L = 1 'int'{{$}}
// CHECK-NEXT: {{^}}    goto L -> label [[@LINE-7]]:25{{$}}
// Errors: what is left.
void a22(void) { goto L; i = 1; }
// CHECK-NEXT: {{^}}function a22{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    goto L{{$}}
// CHECK-NEXT: {{^}}    expr i = 1 'int'{{$}}
void a23(void) { switch (nope) { case 1: ; case 1.0: i = 1; default: ; } }
// CHECK-NEXT: {{^}}function a23{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    switch <recovery-expr>() unchecked error{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case 1 'int' -> switch [[@LINE-5]]:18{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
// CHECK-NEXT: {{^}}        case 1. 'double' -> switch [[@LINE-7]]:18{{$}}
// CHECK-NEXT: {{^}}          expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}        default -> switch [[@LINE-9]]:18{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
void a24(void) { switch (s) { case 1: case 1: ; } }
// CHECK-NEXT: {{^}}function a24{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    switch <recovery-expr>(s) 'int' error{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case 1 'int' = 1 -> switch [[@LINE-5]]:18{{$}}
// CHECK-NEXT: {{^}}          case 1 'int' = 1 -> switch [[@LINE-6]]:18{{$}}
// CHECK-NEXT: {{^}}            null{{$}}
void a25(void) { switch (i) { case nope: i = 1; case 2: ; } }
// CHECK-NEXT: {{^}}function a25{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      compound error{{$}}
// CHECK-NEXT: {{^}}        expr i = 1 'int' error{{$}}
// CHECK-NEXT: {{^}}        case 2 'int' = 2 -> switch [[@LINE-6]]:18{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
void a26(void) { switch (i) { case 1: case nope: i = 1; } }
// CHECK-NEXT: {{^}}function a26{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      compound error{{$}}
// CHECK-NEXT: {{^}}        case 1 'int' = 1 -> switch [[@LINE-5]]:18 error{{$}}
// CHECK-NEXT: {{^}}          expr i = 1 'int'{{$}}
void a27(void) { switch (i) { case 1.0: i = 1; } }
// CHECK-NEXT: {{^}}function a27{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      compound error{{$}}
// CHECK-NEXT: {{^}}        expr i = 1 'int' error{{$}}
void a28(void) { switch (i) { case 1: ; case 1: ; } }
// CHECK-NEXT: {{^}}function a28{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a29(void) { switch (i) { default: ; default: ; } }
// CHECK-NEXT: {{^}}function a29{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
void a30(void) { while (i) { switch (i) { case 1: ; case 1: ; } i = 1; } }
// CHECK-NEXT: {{^}}function a30{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    while i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      compound error{{$}}
// CHECK-NEXT: {{^}}        expr i = 1 'int'{{$}}
void a31(void) { case 1: i = 1; }
// CHECK-NEXT: {{^}}function a31{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    expr i = 1 'int' error{{$}}
void a32(void) { default: i = 1; }
// CHECK-NEXT: {{^}}function a32{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    expr i = 1 'int' error{{$}}
void a33(void) { L: ; L: i = 1; }
// CHECK-NEXT: {{^}}function a33{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    label L{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
// CHECK-NEXT: {{^}}    expr i = 1 'int' error{{$}}
void a34(void) { L: 1 = 2; }
// CHECK-NEXT: {{^}}function a34{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    label L error{{$}}
// CHECK-NEXT: {{^}}      expr <recovery-expr>(1, 2) unchecked error{{$}}
void a35(void) { switch (i) { 1: i = 1; case 2: ; } }
// CHECK-NEXT: {{^}}function a35{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      compound error{{$}}
// CHECK-NEXT: {{^}}        case 1 'int' = 1 -> switch [[@LINE-5]]:18 error{{$}}
// CHECK-NEXT: {{^}}          expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}        case 2 'int' = 2 -> switch [[@LINE-7]]:18{{$}}
// CHECK-NEXT: {{^}}          null{{$}}
void a36(void) { switch (i) { case 1: 1 = 2; } }
// CHECK-NEXT: {{^}}function a36{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      compound error{{$}}
// CHECK-NEXT: {{^}}        case 1 'int' = 1 -> switch [[@LINE-5]]:18 error{{$}}
// CHECK-NEXT: {{^}}          expr <recovery-expr>(1, 2) unchecked error{{$}}
void a37(void) { switch (i) { case 1 ... 2: i = 1; } }
// CHECK-NEXT: {{^}}function a37{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      compound error{{$}}
// CHECK-NEXT: {{^}}        expr i = 1 'int' error{{$}}
void a38(void) { goto *vp; i = 1; }
// CHECK-NEXT: {{^}}function a38{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    expr i = 1 'int'{{$}}
void a39(void) { switch (i) { case 1 = 2: i = 1; } }
// CHECK-NEXT: {{^}}function a39{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      compound error{{$}}
// CHECK-NEXT: {{^}}        case 1 'int' = 1 -> switch [[@LINE-5]]:18 error{{$}}
// CHECK-NEXT: {{^}}          null error{{$}}
void a40(void) { goto; }
// CHECK-NEXT: {{^}}function a40{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}END{{$}}
