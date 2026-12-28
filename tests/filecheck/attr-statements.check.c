// RUN: { s() { %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies "$@" %s 2>&1; }; echo BEGIN; s | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; s -Xsubc-dump-decls | grep -A999 '^function b1 '; echo END; } | %filecheck %s

// Attributes before a statement, with Clang 18's diagnostics, and what the statement keeps: those
// that can be on it and those that cannot, before each kind of statement, before a label and a
// `case`, several lists, and what is taken for a declaration, an identifier that is declared being
// no declarator's name.
// clang-format off
void a(int *);
int i;
typedef int T;
void b1(void) { switch (i) { case 0: i = 1; __attribute__((fallthrough));
  case 1: __attribute__((__fallthrough__)) ; default: ; } }
void b2(void) { __attribute__((fallthrough)) i = 1; __attribute__((fallthrough(1)));
  __attribute__((fallthrough)) { } }
void b3(void) { switch (i) { __attribute__((fallthrough)) case 1: ; __attribute__((fallthrough))
  default: ; } }
void c1(void) { __attribute__((unused)) ; __attribute__((unused, cold)) { }
  __attribute__((aligned(1, 2))) return; }
void c2(void) { __attribute__((foo, device, suppress)) ; __attribute__((suppress("x"))) i = 1;
  __attribute__((vector_size(8))) ; }
void c3(void) { __attribute__((unused)) if (i) i = 1; __attribute__((cold)) while (i) i = 1 = 2; }
void c4(void) { __attribute__((noinline)) a(&i); __attribute__((always_inline)) i = 1;
  __attribute__((noinline(1))) ; }
void c5(void) { __attribute__((nomerge)) a(&i); __attribute__((nomerge)) i = 1;
  __attribute__((nomerge)) if (i) { a(&i); } }
void c6(void) { __attribute__((nomerge)) i = sizeof(c5(), 1); __attribute__((nomerge(1))) a(&i); }
void c7(void) { __attribute__((opencl_unroll_hint(4))) while (i) i = 0;
  __attribute__((opencl_unroll_hint)) for (;;) i = 0; }
void c8(void) { __attribute__((opencl_unroll_hint(0))) while (i) i = 0;
  __attribute__((opencl_unroll_hint(i))) do i = 0; while (i);
  __attribute__((opencl_unroll_hint("x"))) while (i) i = 0; __attribute__((opencl_unroll_hint))
  i = 0; }
void d1(void) { switch (i) { __attribute__((unused)) case 1: case 2: __attribute__((unused))
  default: ; } }
void d2(void) { __attribute__((unused)) L: i = 1; __attribute__((cold))
  M: __attribute__((unused, hot)) i = 2; goto L; goto M; }
void d3(void) { if (i) __attribute__((nomerge)) a(&i); else __attribute__((nomerge)) a(&i);
  do __attribute__((nomerge)) a(&i); while (i); }
void d4(void) { __attribute__((nomerge)) __attribute__((nomerge)) { __attribute__((nomerge)) a(&i);
  } }
void d5(void) { __attribute__((nomerge)) return a(&i); }
void d6(void) { __attribute__((musttail)) i = 1; __attribute__((musttail(1))) return; }
void e1(void) { __attribute__((unused)) int x = 1; __attribute__((unused)) T y;
  __attribute__((unused)) struct S { int a; }; }
void e2(void) { __attribute__((noinline)) int x = 1; __attribute__((unused)) x = 1; a(&x); }
void e3(void) { __attribute__((unused)) i = 1; a(&i); }
void e4(void) { __attribute__((unused)) a(&i); __attribute__(()) i = 1; if (i)
  __attribute__((unused)) i = 1; else i = 2; }
void e5(void) { __attribute__((unused)) zz = 1; __attribute__((unused)) 1; __attribute__((unused))
  *i; }
void e6(void) { __attribute__((noinline)) zz = 1; __attribute__((nomerge)) }
void e7(void) { __attribute__((unused)) }
void e8(void) { __attribute__((nomerge)) __extension__ a(&i); __attribute__((nomerge)) (a)(&i); }
void e9(void) { __attribute__((unused)) _Static_assert(1, ""); }
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:13:32: error: 'fallthrough' attribute only applies to empty statements
// CHECK-NEXT: {{.*}}.c:13:68: error: 'fallthrough' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:14:18: error: 'fallthrough' attribute only applies to empty statements
// CHECK-NEXT: {{.*}}.c:15:45: error: 'fallthrough' attribute is only allowed on empty statements
// CHECK-NEXT: {{.*}}.c:15:58: note: did you forget ';'?
// CHECK-NEXT: {{.*}}.c:15:84: error: 'fallthrough' attribute is only allowed on empty statements
// CHECK-NEXT: {{.*}}.c:15:97: note: did you forget ';'?
// CHECK-NEXT: {{.*}}.c:17:32: error: 'unused' attribute cannot be applied to a statement
// CHECK-NEXT: {{.*}}.c:17:58: error: 'unused' attribute cannot be applied to a statement
// CHECK-NEXT: {{.*}}.c:17:66: error: 'cold' attribute cannot be applied to a statement
// CHECK-NEXT: {{.*}}.c:18:18: error: 'aligned' attribute takes no more than 1 argument
// CHECK-NEXT: {{.*}}.c:19:32: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:19:37: warning: 'device' attribute ignored
// CHECK-NEXT: {{.*}}.c:20:18: error: 'vector_size' attribute is not supported
// CHECK-NEXT: {{.*}}.c:21:32: error: 'unused' attribute cannot be applied to a statement
// CHECK-NEXT: {{.*}}.c:21:93: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:21:70: error: 'cold' attribute cannot be applied to a statement
// CHECK-NEXT: {{.*}}.c:22:43: warning: attribute is ignored on this statement as it only applies to functions; use '{{\[\[}}clang::noinline]]' on statements
// CHECK-NEXT: {{.*}}.c:22:81: warning: attribute is ignored on this statement as it only applies to functions; use '{{\[\[}}clang::always_inline]]' on statements
// CHECK-NEXT: {{.*}}.c:23:18: error: 'noinline' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:24:74: warning: 'nomerge' attribute is ignored because there exists no call expression inside the statement
// CHECK-NEXT: {{.*}}.c:26:42: warning: 'nomerge' attribute is ignored because there exists no call expression inside the statement
// CHECK-NEXT: {{.*}}.c:26:78: error: 'nomerge' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:29:32: error: 'opencl_unroll_hint' attribute requires a positive integral compile time constant expression
// CHECK-NEXT: {{.*}}.c:30:18: error: 'opencl_unroll_hint' attribute requires an integer constant
// CHECK-NEXT: {{.*}}.c:31:18: error: 'opencl_unroll_hint' attribute requires an integer constant
// CHECK-NEXT: {{.*}}.c:31:76: error: 'opencl_unroll_hint' attribute only applies to 'for', 'while', and 'do' statements
// CHECK-NEXT: {{.*}}.c:33:85: error: 'unused' attribute cannot be applied to a statement
// CHECK-NEXT: {{.*}}.c:33:45: error: 'unused' attribute cannot be applied to a statement
// CHECK-NEXT: {{.*}}.c:36:29: warning: 'hot' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:35:66: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:42:32: error: 'musttail' attribute only applies to return statements
// CHECK-NEXT: {{.*}}.c:42:65: error: 'musttail' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:44:18: warning: attribute 'unused' is ignored, place it after "struct" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}.c:45:32: warning: 'noinline' attribute only applies to functions and statements
// CHECK-NEXT: {{.*}}.c:45:78: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:46:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:47:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:47:66: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:48:27: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:49:41: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:49:73: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:50:4: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:51:43: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:51:76: error: expected statement
// CHECK-NEXT: {{.*}}.c:52:41: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:54:17: error: an attribute list cannot appear here
// CHECK-NEXT: {{^}}function b1 'void (void)' external definition 11:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case 0 'int' = 0 -> switch 11:17{{$}}
// CHECK-NEXT: {{^}}        expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}        attributed fallthrough{{$}}
// CHECK-NEXT: {{^}}        null{{$}}
// CHECK-NEXT: {{^}}        case 1 'int' = 1 -> switch 11:17{{$}}
// CHECK-NEXT: {{^}}        attributed fallthrough{{$}}
// CHECK-NEXT: {{^}}        null{{$}}
// CHECK-NEXT: {{^}}        default -> switch 11:17{{$}}
// CHECK-NEXT: {{^}}        null{{$}}
// CHECK-NEXT: {{^}}function b2 'void (void)' external definition 13:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}    null{{$}}
// CHECK-NEXT: {{^}}    compound{{$}}
// CHECK-NEXT: {{^}}function b3 'void (void)' external definition 15:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case 1 'int' = 1 -> switch 15:17{{$}}
// CHECK-NEXT: {{^}}        null{{$}}
// CHECK-NEXT: {{^}}        default -> switch 15:17{{$}}
// CHECK-NEXT: {{^}}        null{{$}}
// CHECK-NEXT: {{^}}function c1 'void (void)' external definition 17:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    null{{$}}
// CHECK-NEXT: {{^}}    compound{{$}}
// CHECK-NEXT: {{^}}    return{{$}}
// CHECK-NEXT: {{^}}function c2 'void (void)' external definition 19:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    attributed suppress{{$}}
// CHECK-NEXT: {{^}}    null{{$}}
// CHECK-NEXT: {{^}}    attributed suppress{{$}}
// CHECK-NEXT: {{^}}    expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}    null{{$}}
// CHECK-NEXT: {{^}}function c3 'void (void)' external definition 21:6{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}    while i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      expr i = <recovery-expr>(1, 2) unchecked error{{$}}
// CHECK-NEXT: {{^}}function c4 'void (void)' external definition 22:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr a(&i) 'void'{{$}}
// CHECK-NEXT: {{^}}    expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}    null{{$}}
// CHECK-NEXT: {{^}}function c5 'void (void)' external definition 24:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    attributed nomerge{{$}}
// CHECK-NEXT: {{^}}    expr a(&i) 'void'{{$}}
// CHECK-NEXT: {{^}}    expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}    attributed nomerge{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        expr a(&i) 'void'{{$}}
// CHECK-NEXT: {{^}}function c6 'void (void)' external definition 26:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr i = sizeof (c5() , 1) 'int'{{$}}
// CHECK-NEXT: {{^}}    expr a(&i) 'void'{{$}}
// CHECK-NEXT: {{^}}function c7 'void (void)' external definition 27:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    attributed opencl_unroll_hint{{$}}
// CHECK-NEXT: {{^}}    while i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      expr i = 0 'int'{{$}}
// CHECK-NEXT: {{^}}    attributed opencl_unroll_hint{{$}}
// CHECK-NEXT: {{^}}    for{{$}}
// CHECK-NEXT: {{^}}      expr i = 0 'int'{{$}}
// CHECK-NEXT: {{^}}function c8 'void (void)' external definition 29:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    while i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      expr i = 0 'int'{{$}}
// CHECK-NEXT: {{^}}    do{{$}}
// CHECK-NEXT: {{^}}      expr i = 0 'int'{{$}}
// CHECK-NEXT: {{^}}    while i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}    while i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      expr i = 0 'int'{{$}}
// CHECK-NEXT: {{^}}    expr i = 0 'int'{{$}}
// CHECK-NEXT: {{^}}function d1 'void (void)' external definition 33:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    switch i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      compound{{$}}
// CHECK-NEXT: {{^}}        case 1 'int' = 1 -> switch 33:17{{$}}
// CHECK-NEXT: {{^}}        case 2 'int' = 2 -> switch 33:17{{$}}
// CHECK-NEXT: {{^}}        default -> switch 33:17{{$}}
// CHECK-NEXT: {{^}}        null{{$}}
// CHECK-NEXT: {{^}}function d2 'void (void)' external definition 35:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    label L{{$}}
// CHECK-NEXT: {{^}}    expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}    label M{{$}}
// CHECK-NEXT: {{^}}    expr i = 2 'int'{{$}}
// CHECK-NEXT: {{^}}    goto L -> label 35:41{{$}}
// CHECK-NEXT: {{^}}    goto M -> label 36:3{{$}}
// CHECK-NEXT: {{^}}function d3 'void (void)' external definition 37:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}      attributed nomerge{{$}}
// CHECK-NEXT: {{^}}      expr a(&i) 'void'{{$}}
// CHECK-NEXT: {{^}}    else{{$}}
// CHECK-NEXT: {{^}}      attributed nomerge{{$}}
// CHECK-NEXT: {{^}}      expr a(&i) 'void'{{$}}
// CHECK-NEXT: {{^}}    do{{$}}
// CHECK-NEXT: {{^}}      attributed nomerge{{$}}
// CHECK-NEXT: {{^}}      expr a(&i) 'void'{{$}}
// CHECK-NEXT: {{^}}    while i 'int' <LValueToRValue 'int'>{{$}}
// CHECK-NEXT: {{^}}function d4 'void (void)' external definition 39:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    attributed nomerge nomerge{{$}}
// CHECK-NEXT: {{^}}    compound{{$}}
// CHECK-NEXT: {{^}}      attributed nomerge{{$}}
// CHECK-NEXT: {{^}}      expr a(&i) 'void'{{$}}
// CHECK-NEXT: {{^}}function d5 'void (void)' external definition 41:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    attributed nomerge{{$}}
// CHECK-NEXT: {{^}}    return a(&i) 'void'{{$}}
// CHECK-NEXT: {{^}}function d6 'void (void)' external definition 42:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    expr i = 1 'int'{{$}}
// CHECK-NEXT: {{^}}    return{{$}}
// CHECK-NEXT: {{^}}function e1 'void (void)' external definition 43:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'int' none definition 43:45 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        init 1{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var y 'T' (aka 'int') none definition 43:78 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      struct S 'struct S' none definition 44:34 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        member a 'int' offset=0{{$}}
// CHECK-NEXT: {{^}}function e2 'void (void)' external definition 45:6{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    decl{{$}}
// CHECK-NEXT: {{^}}      var x 'int' none definition 45:47 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        init 1{{$}}
// CHECK-NEXT: {{^}}    expr a(&x) 'void'{{$}}
// CHECK-NEXT: {{^}}function e3 'void (void)' external definition 46:6{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    expr a(&i) 'void'{{$}}
// CHECK-NEXT: {{^}}function e4 'void (void)' external definition 47:6{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    if i 'int' <LValueToRValue 'int'> error{{$}}
// CHECK-NEXT: {{^}}      null error{{$}}
// CHECK-NEXT: {{^}}    else{{$}}
// CHECK-NEXT: {{^}}      expr i = 2 'int'{{$}}
// CHECK-NEXT: {{^}}function e5 'void (void)' external definition 49:6{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    decl error{{$}}
// CHECK-NEXT: {{^}}      var zz 'int' none definition 49:41 size=4 align=4{{$}}
// CHECK-NEXT: {{^}}        init 1{{$}}
// CHECK-NEXT: {{^}}    decl error{{$}}
// CHECK-NEXT: {{^}}      var i 'int *' none definition 50:4 size=8 align=8{{$}}
// CHECK-NEXT: {{^}}function e6 'void (void)' external definition 51:6{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}function e7 'void (void)' external definition 52:6{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}function e8 'void (void)' external definition 53:6{{$}}
// CHECK-NEXT: {{^}}  compound{{$}}
// CHECK-NEXT: {{^}}    attributed nomerge{{$}}
// CHECK-NEXT: {{^}}    expr __extension__ a(&i) 'void'{{$}}
// CHECK-NEXT: {{^}}    attributed nomerge{{$}}
// CHECK-NEXT: {{^}}    expr (a)(&i) 'void'{{$}}
// CHECK-NEXT: {{^}}function e9 'void (void)' external definition 54:6{{$}}
// CHECK-NEXT: {{^}}  compound error{{$}}
// CHECK-NEXT: {{^}}    decl error{{$}}
// CHECK-NEXT: {{^}}      static-assert (unnamed) 'void' none 54:41{{$}}
// CHECK-NEXT: {{^}}END{{$}}
