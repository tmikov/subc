// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies -Xsubc-dump-decls %s 2>/dev/null && echo END; } | awk '/^[^ ]/ { p = $1 == "function" && $2 ~ /^[a-z]+[0-9][0-9]$/; if (p) print $1, $2; if (/^END/) print; next } p' | %filecheck %s

// The declarations of blocks in the dump (see DeclDump.h), under the line of theirs. The trees are
// Clang's.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; _Complex double cd;
struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; enum E { EA, EB, EC = 5 } e;
struct I; extern struct I inc; struct I *pi;
int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int);
struct S r07(int a) { return s; }
void a01(void) { int x; }
// CHECK: {{^}}function a01{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'int' none definition [[@LINE-4]]:22 size=4 align=4{{$}}
void a02(void) { int x = 1, *y = &x; }
// CHECK-NEXT: {{^}}function a02{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'int' none definition [[@LINE-4]]:22 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        init 1{{$}}
// CHECK-NEXT: {{^}}      var y 'int *' none definition [[@LINE-6]]:30 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}        init &x{{$}}
void a03(void) { struct Q { int a; } x; }
// CHECK-NEXT: {{^}}function a03{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      struct Q 'struct Q' none definition [[@LINE-4]]:25 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        member a 'int' offset=0{{$}}
// CHECK-NEXT: {{^}}      var x 'struct Q' none definition [[@LINE-6]]:38 size=4 align=4{{$}}
void a04(void) { struct Q { int a; }; }
// CHECK-NEXT: {{^}}function a04{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      struct Q 'struct Q' none definition [[@LINE-4]]:25 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        member a 'int' offset=0{{$}}
void a05(void) { struct Q *x; struct Q { char c; struct { int d, e; }; }; struct Q *y; }
// CHECK-NEXT: {{^}}function a05{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      struct Q 'struct Q' none [[@LINE-4]]:25{{$}}
// CHECK-NEXT: {{^}}      var x 'struct Q *' none definition [[@LINE-5]]:28 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      struct Q 'struct Q' none definition [[@LINE-7]]:38 size=12 align=4{{$}}
// CHECK-NEXT: {{^}}        member c 'char' offset=0{{$}}
// CHECK-NEXT: {{^}}        member (anonymous) 'struct (unnamed struct at {{.*}}:[[@LINE-9]]:50)' offset=4{{$}}
// CHECK-NEXT: {{^}}          member d 'int' offset=4{{$}}
// CHECK-NEXT: {{^}}          member e 'int' offset=8{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var y 'struct Q *' none definition [[@LINE-13]]:85 size=8 align=8{{$}}
void a06(void) { enum { A1 = 1 } x = A1; }
// CHECK-NEXT: {{^}}function a06{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      enum (unnamed) 'enum (unnamed enum at {{.*}}:[[@LINE-4]]:18)' none definition [[@LINE-4]]:18 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        enum-const A1 'int' = 1{{$}}
// CHECK-NEXT: {{^}}      var x 'enum (unnamed enum at {{.*}}:[[@LINE-6]]:18)' none definition [[@LINE-6]]:34 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        init A1{{$}}
void a07(void) { typedef int T; T x; { T T; } }
// CHECK-NEXT: {{^}}function a07{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      typedef T 'int' none [[@LINE-4]]:30 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'T' (aka 'int') none definition [[@LINE-6]]:35 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}    compound{{$}}
// CHECK-NEXT: {{^}}      decl{{$}}
// CHECK-NEXT: {{^}}        var T 'T' (aka 'int') none definition [[@LINE-9]]:42 size=4 align=4{{$}}
void a08(void) { typedef struct { int a; } T; T x[2] = {[1].a = 3}; }
// CHECK-NEXT: {{^}}function a08{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      struct (unnamed) 'struct T' none definition [[@LINE-4]]:26 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        member a 'int' offset=0{{$}}
// CHECK-NEXT: {{^}}      typedef T 'struct T' none [[@LINE-6]]:44 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'T[2]' none definition [[@LINE-8]]:49 size=8 align=4{{$}}
// CHECK-NEXT: {{^}}        init-list 'T[2]'{{$}}
// CHECK-NEXT: {{^}}          [1] init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}            .a init 3{{$}}
void a09(void) { extern int x; extern int i; { extern float ex; } }
// CHECK-NEXT: {{^}}function a09{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'int' extern external [[@LINE-4]]:29 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var i 'int' extern external [[@LINE-6]]:43 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}    compound{{$}}
// CHECK-NEXT: {{^}}      decl{{$}}
// CHECK-NEXT: {{^}}        var ex 'float' extern external [[@LINE-9]]:61 size=4 align=4{{$}}
void a10(void) { static int x = 1; static _Thread_local int y; }
// CHECK-NEXT: {{^}}function a10{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'int' static none definition [[@LINE-4]]:29 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        init 1{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var y 'int' static none definition [[@LINE-7]]:61 size=4 align=4{{$}}
void a11(void) { int g(void), h(int a, char); }
// CHECK-NEXT: {{^}}function a11{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      function g 'int (void)' external [[@LINE-4]]:22{{$}}
// CHECK-NEXT: {{^}}      function h 'int (int, char)' external [[@LINE-5]]:31{{$}}
// CHECK-NEXT: {{^}}        param a 'int'{{$}}
// CHECK-NEXT: {{^}}        param (unnamed) 'char'{{$}}
void a12(void) { _Static_assert(1, "a"); int; ; }
// CHECK-NEXT: {{^}}function a12{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      static-assert (unnamed) 'void' none [[@LINE-4]]:18{{$}}
// CHECK-NEXT: {{^}}    null{{$}}
void a13(void) { int x __attribute__((unused)); __attribute__((unused)) int y; __extension__ int z; }
// CHECK-NEXT: {{^}}function a13{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'int' none definition [[@LINE-4]]:22 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var y 'int' none definition [[@LINE-6]]:77 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var z 'int' none definition [[@LINE-8]]:98 size=4 align=4{{$}}
void a14(void) { int x = {1}, y[3] = {1}, z[] = {[2] = i, 1}; char v[] = "ab", w[4] = "ab"; }
// CHECK-NEXT: {{^}}function a14{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'int' none definition [[@LINE-4]]:22 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        init-list 'int'{{$}}
// CHECK-NEXT: {{^}}          init 1{{$}}
// CHECK-NEXT: {{^}}      var y 'int[3]' none definition [[@LINE-7]]:31 size=12 align=4{{$}}
// CHECK-NEXT: {{^}}        init-list 'int[3]'{{$}}
// CHECK-NEXT: {{^}}          [0] init 1{{$}}
// CHECK-NEXT: {{^}}      var z 'int[4]' none definition [[@LINE-10]]:43 size=16 align=4{{$}}
// CHECK-NEXT: {{^}}        init-list 'int[4]'{{$}}
// CHECK-NEXT: {{^}}          [2] init i{{$}}
// CHECK-NEXT: {{^}}          [3] init 1{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var v 'char[3]' none definition [[@LINE-15]]:68 size=3 align=1{{$}}
// CHECK-NEXT: {{^}}        string "ab" length=3{{$}}
// CHECK-NEXT: {{^}}      var w 'char[4]' none definition [[@LINE-17]]:80 size=4 align=1{{$}}
// CHECK-NEXT: {{^}}        string "ab" length=3{{$}}
void a15(void) { struct S x = {.b = i}, y = s, z = fs(), w = (struct S){1}; }
// CHECK-NEXT: {{^}}function a15{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'struct S' none definition [[@LINE-4]]:27 size=8 align=4{{$}}
// CHECK-NEXT: {{^}}        init-list 'struct S'{{$}}
// CHECK-NEXT: {{^}}          .b init i{{$}}
// CHECK-NEXT: {{^}}      var y 'struct S' none definition [[@LINE-7]]:41 size=8 align=4{{$}}
// CHECK-NEXT: {{^}}        init s{{$}}
// CHECK-NEXT: {{^}}      var z 'struct S' none definition [[@LINE-9]]:48 size=8 align=4{{$}}
// CHECK-NEXT: {{^}}        init fs(){{$}}
// CHECK-NEXT: {{^}}      var w 'struct S' none definition [[@LINE-11]]:58 size=8 align=4{{$}}
// CHECK-NEXT: {{^}}        init (struct S){1}{{$}}
void a16(void) { for (int x = 0; x < 3; x++) ; }
// CHECK-NEXT: {{^}}function a16{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    for{{$}}
// CHECK-NEXT: {{^}}      init{{$}}
// CHECK-NEXT: {{^}}        var x 'int' none definition [[@LINE-5]]:27 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}          init 0{{$}}
// CHECK-NEXT: {{^}}      cond x < 3 'int'{{$}}
// CHECK-NEXT: {{^}}      step x++ 'int'{{$}}
// CHECK-NEXT: {{^}}      null{{$}}
void a17(void) { for (struct { int a; } x = {1}, *y = &x; ; ) { int z = y->a; } }
// CHECK-NEXT: {{^}}function a17{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    for{{$}}
// CHECK-NEXT: {{^}}      init{{$}}
// CHECK-NEXT: {{^}}        struct (unnamed) 'struct (unnamed struct at {{.*}}:[[@LINE-5]]:23)' none definition [[@LINE-5]]:23 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}          member a 'int' offset=0{{$}}
// CHECK-NEXT: {{^}}        var x 'struct (unnamed struct at {{.*}}:[[@LINE-7]]:23)' none definition [[@LINE-7]]:41 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}          init-list 'struct (unnamed struct at {{.*}}:[[@LINE-8]]:23)'{{$}}
// CHECK-NEXT: {{^}}            .a init 1{{$}}
// CHECK-NEXT: {{^}}        var y 'struct (unnamed struct at {{.*}}:[[@LINE-10]]:23) *' none definition [[@LINE-10]]:51 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}          init &x{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        decl{{$}}
// CHECK-NEXT: {{^}}          var z 'int' none definition [[@LINE-14]]:69 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}            init y->a{{$}}
void a18(void) { if (i) { int x = 1; } else { float x = 1; } }
// CHECK-NEXT: {{^}}function a18{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        decl{{$}}
// CHECK-NEXT: {{^}}          var x 'int' none definition [[@LINE-6]]:31 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}            init 1{{$}}
// CHECK-NEXT: {{^}}    else{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        decl{{$}}
// CHECK-NEXT: {{^}}          var x 'float' none definition [[@LINE-11]]:53 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}            init 1{{$}}
void a19(void) { struct S x[2] = {[0 ... 1] = {1, 2}}, y[2] = {[0 ... 1] = {3}}; }
// CHECK-NEXT: {{^}}function a19{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'struct S[2]' none definition [[@LINE-4]]:27 size=16 align=4{{$}}
// CHECK-NEXT: {{^}}        init-list 'struct S[2]'{{$}}
// CHECK-NEXT: {{^}}          [0...1] init-list 'struct S' #1{{$}}
// CHECK-NEXT: {{^}}            .a init 1{{$}}
// CHECK-NEXT: {{^}}            .b init 2{{$}}
// CHECK-NEXT: {{^}}      var y 'struct S[2]' none definition [[@LINE-9]]:56 size=16 align=4{{$}}
// CHECK-NEXT: {{^}}        init-list 'struct S[2]'{{$}}
// CHECK-NEXT: {{^}}          [0...1] init-list 'struct S' #2{{$}}
// CHECK-NEXT: {{^}}            .a init 3{{$}}
void a20(void) { struct S x[2] = {[0 ... 1] = {1, 2}}; }
// CHECK-NEXT: {{^}}function a20{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'struct S[2]' none definition [[@LINE-4]]:27 size=16 align=4{{$}}
// CHECK-NEXT: {{^}}        init-list 'struct S[2]'{{$}}
// CHECK-NEXT: {{^}}          [0...1] init-list 'struct S' #1{{$}}
// CHECK-NEXT: {{^}}            .a init 1{{$}}
// CHECK-NEXT: {{^}}            .b init 2{{$}}
void a21(void) { int x = nope, y = 1; int x; void z; y = 2; }
// CHECK-NEXT: {{^}}function a21{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    decl error{{$}}
// CHECK-NEXT: {{^}}      var x 'int' none definition [[@LINE-4]]:22 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        init <recovery-expr>(){{$}}
// CHECK-NEXT: {{^}}      var y 'int' none definition [[@LINE-6]]:32 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        init 1{{$}}
// CHECK-NEXT: {{^}}    decl error{{$}}
// CHECK-NEXT: {{^}}      var x 'int' none definition invalid [[@LINE-9]]:43 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}    decl error{{$}}
// CHECK-NEXT: {{^}}      var z 'void' none definition invalid [[@LINE-11]]:51{{$}}
// CHECK-NEXT: {{^}}    expr y = 2 'int'{{$}}
void a22(void) { int g(void) { } i = 1; int a, bb(void) { } }
// CHECK-NEXT: {{^}}function a22{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}    decl error{{$}}
// CHECK-NEXT: {{^}}      var a 'int' none definition [[@LINE-5]]:45 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}      function bb 'int (void)' external [[@LINE-6]]:48{{$}}
void a23(void) { { int; } { int 1; } if (i) { int x = nope; } }
// CHECK-NEXT: {{^}}function a23{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    compound{{$}}
// CHECK-NEXT: {{^}}    compound error{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      compound error{{$}}
// CHECK-NEXT: {{^}}        decl error{{$}}
// CHECK-NEXT: {{^}}          var x 'int' none definition [[@LINE-8]]:51 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}            init <recovery-expr>(){{$}}
// CHECK-NEXT: {{^}}END{{$}}
