// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-dump-decls %s 2>/dev/null | sed -n '/^var FIRST/,$p' | sed 's/ external .*//'; echo END; } | %filecheck %s

// A union in a brace-enclosed initializer whose items initialize one member, then another. When
// the member changes, all that was in the union is gone, the expression an update goes over
// included, and a member gone back to starts from zero: C11's result (6.7.9p19) and GCC's, whose
// bytes are in the comments. Clang 18 differs, and subc differs from it on purpose: it keeps the
// bytes of the expression in each object marked CLANG, whose bytes in Clang are there too.
// clang-format off
struct T { char a, b, c; };
union U { struct T s; int i; char z; short h[2]; char t[4]; };
struct O { char x; union U u; };
struct D { struct O o; };
union A { struct { char a, b; }; int i; };
union N { union U u; char y[4]; };
struct AT { _Atomic union U u; };
struct R { union U u[3]; };
const union U cs = {{1, 2, 3}}, ci = {.i = 0x01020304};
const struct O co = {9, {{1, 2, 3}}};
const union U ca[2] = {{.i = 1}, {{4, 5, 6}}};
int FIRST;

// The member the union has goes on being updated: 01020700 in both.
const union U same[1] = {[0] = (union U){{1, 2, 3}}, [0].s.c = 7};
// Another member, then the first again: 05000700; CLANG 05020700.
const union U back[1] = {[0] = (union U){{1, 2, 3}}, [0].i = 4, [0].s.c = 7, [0].s.a = 5};
// Another member than the literal has: 00000700; CLANG cannot compile it.
const union U other[1] = {[0] = (union U){.i = 0x01020304}, [0].s.c = 7};
// A smaller member, the bytes beyond it: 07000000; CLANG 07020300.
const union U smaller[1] = {[0] = (union U){{1, 2, 3}}, [0].z = 7};
// The union in a structure, whose other members the update keeps: 09000000 07000000; CLANG
// 09000000 07020300.
const struct O inside[1] = {[0] = (struct O){9, {{1, 2, 3}}}, [0].u.i = 4, [0].u.s.a = 7};
// Without an expression: 00000700 in both.
const union U list[1] = {[0] = {{1, 2, 3}}, [0].i = 4, [0].s.c = 7};
// Constant objects, whose member is known as that of a literal is. The first keeps the member it
// has, 01020700, as C11 has it: GCC keeps nothing of a constant object, 00000700, whether the
// member changes or not.
const union U object1[1] = {[0] = cs, [0].s.c = 7};
const union U object2[1] = {[0] = ci, [0].s.c = 7};
const union U object3[1] = {[0] = co.u, [0].i = 7};
const union U object4[1] = {[0] = ca[1], [0].h[1] = 7};
const struct O object5[1] = {[0] = co, [0].u.h[1] = 7};
const union U object6[1] = {[0] = list[0], [0].i = 7};
// Expressions that select one of these. 07000000 in both, then 00070000.
const union U select1[1] = {[0] = __extension__(union U){{1, 2, 3}}, [0].i = 7};
const union U select2[1] = {[0] = _Generic(0, int: (union U){.i = 7}, default: cs), [0].s.b = 7};
const union U select3[1] = {[0] = __builtin_choose_expr(0, 0, (union U){.i = 7}), [0].s.b = 7};
const union U select4[1] = {[0] = 1 ? (union U){.i = 7} : cs, [0].s.b = 7};
const union U select5[1] = {[0] = (0, ci), [0].s.b = 7};
// A member of a structure that is a value itself, no object: 00070000;
// CLANG 07070000. The last keeps the member it has: 01020700, but 00000700 in GCC, as object1.
const struct O oi = {9, {.i = 7}};
const struct D deep = {{9, {.i = 7}}};
const union U part1[1] = {[0] = (0, oi).u, [0].s.b = 7};
const union U part2[1] = {[0] = (1 ? oi : co).u, [0].s.b = 7};
const union U part3[1] = {[0] = _Generic(0, int: (0, oi)).u, [0].s.b = 7};
const union U part4[1] = {[0] = __builtin_choose_expr(1, (0, oi), 0).u, [0].s.b = 7};
const union U part5[1] = {[0] = (0, deep).o.u, [0].s.b = 7};
const union U part6[1] = {[0] = (0, (0, deep).o).u, [0].s.b = 7};
const union U part7[1] = {[0] = (0, co).u, [0].s.c = 7};
// The member of an object that is not constant (an error not shown here) is known too: 00070000.
int variable;
const struct O computed = {variable, {.i = 7}};
const union U part8[1] = {[0] = (0, computed).u, [0].s.b = 7};
// Members of an anonymous structure: 00070000; CLANG cannot compile it.
const union A anonymous[1] = {[0] = (union A){.i = 0x01020304}, [0].b = 7};
// A union in a union: 00070000; CLANG 01070300.
const union N nested1[1] = {[0] = (union N){{{1, 2, 3}}}, [0].u.i = 4, [0].u.s.b = 7};
const union N nested2[1] = {[0] = (union N){{{1, 2, 3}}}, [0].y[0] = 4, [0].u.s.b = 7};
// GNU ranges: [0] 07000000, [1] 00000700, [2]
// 07000000; CLANG 07020300, 01020700, 07020300.
const union U range1[3] = {[0 ... 2] = (union U){{1, 2, 3}}, [0 ... 2].i = 7, [1].s.c = 7};
// Elements that come out differently of one range, by the member each has before it: 01020700
// 00000700 00000700 (and again in the last two); CLANG cannot compile them.
const union U range2[3] = {[0] = (union U){{1, 2, 3}}, [1] = (union U){.i = 4}, [0 ... 2].s.c = 7};
const struct R range3[2] = {
    [0 ... 1] = {{(union U){{1, 2, 3}}, (union U){.i = 4}, (union U){{1, 2, 3}}}},
    [0 ... 1].u[0 ... 2].s.c = 7};
const struct R range4[1] = {[0] = (struct R){{{{1, 2, 3}}, {.i = 4}}}, [0].u[0 ... 2].s.c = 7};
// Strings: 00000078; CLANG 01020378. Then 61620078 and 61620000 in both.
const union U string1[1] = {[0] = (union U){{1, 2, 3}}, [0].t[3] = 'x'};
const union U string2[1] = {[0] = (union U){.t = "ab"}, [0].t[3] = 'x'};
const union U string3[1] = {[0] = (union U){{1, 2, 3}}, [0].i = 7, [0].t = "ab"};
// Atomic objects, which Clang does not initialize so: 00000700.
const _Atomic union U atomic1[1] = {[0] = (union U){{1, 2, 3}}, [0].i = 4, [0].s.c = 7};
const struct AT atomic2[1] = {[0] = (struct AT){{{1, 2, 3}}}, [0].u.i = 4, [0].u.s.c = 7};
// Braces, empty ones too, start from zero whatever the union had: 09000000 00000000; CLANG
// 09000000 01020300. Then 09000000 00070000 in both.
const struct O empty1[1] = {[0] = (struct O){9, {{1, 2, 3}}}, [0].u = {}};
const struct O empty2[1] = {[0] = (struct O){9, {}}, [0].u.i = 4, [0].u = {}, [0].u.s.b = 7};
// The braces of the union elided, which initialize its first member: 05000000 in both; 05000000,
// CLANG 05040000; 05000700, CLANG 05020700.
const union U elided1[1] = {[0].i = 4, [0] = 5};
const struct O elided2[1] = {[0].u.h[1] = 4, [0].u = 5};
const struct O elided3[1] = {
    [0] = (struct O){9, {{1, 2, 3}}}, [0].u.i = 4, [0].u = 5, [0].u.s.c = 7};
// Expressions whose member is not known (they are not constant either: errors not shown here).
// The first member designated is taken for it, so the update keeps the rest of the value, as
// Clang does; another one after it takes all away. GCC keeps nothing of the value in either.
union U v, f(void);
extern const union U unseen;
const volatile union U changes = {.i = 1};
union U unknown1[1] = {[0] = v, [0].s.c = 7};
union U unknown2[1] = {[0] = v, [0].s.c = 7, [0].i = 4, [0].s.a = 5};
union U unknown3[1] = {[0] = f(), [0].s.c = 7};
union U unknown4[1] = {[0] = unseen, [0].s.c = 7};
union U unknown5[1] = {[0] = changes, [0].s.c = 7};

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}var FIRST 'int'{{$}}
// CHECK-NEXT: {{^}}var same 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init (union U){{[{][{]}}1, 2, 3}}{{$}}
// CHECK-NEXT: {{^}}      init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}        .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}          .c init 7{{$}}
// CHECK-NEXT: {{^}}var back 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .a init 5{{$}}
// CHECK-NEXT: {{^}}        .b zero{{$}}
// CHECK-NEXT: {{^}}        .c init 7{{$}}
// CHECK-NEXT: {{^}}var other 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .c init 7{{$}}
// CHECK-NEXT: {{^}}var smaller 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .z init 7{{$}}
// CHECK-NEXT: {{^}}var inside 'const struct O[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct O[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init (struct O){9, {{[{][{]}}1, 2, 3}}}{{$}}
// CHECK-NEXT: {{^}}      init-list 'const struct O'{{$}}
// CHECK-NEXT: {{^}}        .u init-list 'union U' from zero{{$}}
// CHECK-NEXT: {{^}}          .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}            .a init 7{{$}}
// CHECK-NEXT: {{^}}var list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .c init 7{{$}}
// CHECK-NEXT: {{^}}var object1 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init cs{{$}}
// CHECK-NEXT: {{^}}      init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}        .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}          .c init 7{{$}}
// CHECK-NEXT: {{^}}var object2 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .c init 7{{$}}
// CHECK-NEXT: {{^}}var object3 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .i init 7{{$}}
// CHECK-NEXT: {{^}}var object4 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .h init-list 'short[2]'{{$}}
// CHECK-NEXT: {{^}}        [1] init 7{{$}}
// CHECK-NEXT: {{^}}var object5 'const struct O[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct O[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init co{{$}}
// CHECK-NEXT: {{^}}      init-list 'const struct O'{{$}}
// CHECK-NEXT: {{^}}        .u init-list 'union U' from zero{{$}}
// CHECK-NEXT: {{^}}          .h init-list 'short[2]'{{$}}
// CHECK-NEXT: {{^}}            [1] init 7{{$}}
// CHECK-NEXT: {{^}}var object6 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .i init 7{{$}}
// CHECK-NEXT: {{^}}var select1 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .i init 7{{$}}
// CHECK-NEXT: {{^}}var select2 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .b init 7{{$}}
// CHECK-NEXT: {{^}}var select3 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .b init 7{{$}}
// CHECK-NEXT: {{^}}var select4 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .b init 7{{$}}
// CHECK-NEXT: {{^}}var select5 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .b init 7{{$}}
// CHECK-NEXT: {{^}}var oi 'const struct O'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct O'{{$}}
// CHECK-NEXT: {{^}}    .x init 9{{$}}
// CHECK-NEXT: {{^}}    .u init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}      .i init 7{{$}}
// CHECK-NEXT: {{^}}var deep 'const struct D'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct D'{{$}}
// CHECK-NEXT: {{^}}    .o init-list 'struct O'{{$}}
// CHECK-NEXT: {{^}}      .x init 9{{$}}
// CHECK-NEXT: {{^}}      .u init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}        .i init 7{{$}}
// CHECK-NEXT: {{^}}var part1 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .b init 7{{$}}
// CHECK-NEXT: {{^}}var part2 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .b init 7{{$}}
// CHECK-NEXT: {{^}}var part3 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .b init 7{{$}}
// CHECK-NEXT: {{^}}var part4 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .b init 7{{$}}
// CHECK-NEXT: {{^}}var part5 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .b init 7{{$}}
// CHECK-NEXT: {{^}}var part6 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .b init 7{{$}}
// CHECK-NEXT: {{^}}var part7 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init (0 , co).u{{$}}
// CHECK-NEXT: {{^}}      init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}        .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}          .c init 7{{$}}
// CHECK-NEXT: {{^}}var variable 'int'{{$}}
// CHECK-NEXT: {{^}}var computed 'const struct O'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct O'{{$}}
// CHECK-NEXT: {{^}}    .x init variable{{$}}
// CHECK-NEXT: {{^}}    .u init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}      .i init 7{{$}}
// CHECK-NEXT: {{^}}var part8 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .b init 7{{$}}
// CHECK-NEXT: {{^}}var anonymous 'const union A[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union A[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union A'{{$}}
// CHECK-NEXT: {{^}}      .(anonymous) init-list 'struct (unnamed struct at {{.*}})'{{$}}
// CHECK-NEXT: {{^}}        .b init 7{{$}}
// CHECK-NEXT: {{^}}var nested1 'const union N[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union N[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init (union N){{[{][{][{]}}1, 2, 3}}}{{$}}
// CHECK-NEXT: {{^}}      init-list 'const union N'{{$}}
// CHECK-NEXT: {{^}}        .u init-list 'union U' from zero{{$}}
// CHECK-NEXT: {{^}}          .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}            .b init 7{{$}}
// CHECK-NEXT: {{^}}var nested2 'const union N[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union N[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union N'{{$}}
// CHECK-NEXT: {{^}}      .u init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}        .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}          .b init 7{{$}}
// CHECK-NEXT: {{^}}var range1 'const union U[3]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[3]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U' #1{{$}}
// CHECK-NEXT: {{^}}      .i init 7 #2{{$}}
// CHECK-NEXT: {{^}}    [1] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .c init 7{{$}}
// CHECK-NEXT: {{^}}    [2] init-list 'const union U' #3{{$}}
// CHECK-NEXT: {{^}}      .i -> #2{{$}}
// CHECK-NEXT: {{^}}var range2 'const union U[3]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[3]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init (union U){{[{][{]}}1, 2, 3}}{{$}}
// CHECK-NEXT: {{^}}      init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}        .s init-list 'struct T' #4{{$}}
// CHECK-NEXT: {{^}}          .c init 7 #5{{$}}
// CHECK-NEXT: {{^}}    [1] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T' #6{{$}}
// CHECK-NEXT: {{^}}        .c -> #5{{$}}
// CHECK-NEXT: {{^}}    [2] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T' #7{{$}}
// CHECK-NEXT: {{^}}        .c -> #5{{$}}
// CHECK-NEXT: {{^}}var range3 'const struct R[2]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct R[2]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const struct R'{{$}}
// CHECK-NEXT: {{^}}      .u init-list 'union U[3]'{{$}}
// CHECK-NEXT: {{^}}        [0] update{{$}}
// CHECK-NEXT: {{^}}          init (union U){{[{][{]}}1, 2, 3}} #8{{$}}
// CHECK-NEXT: {{^}}          init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}            .s init-list 'struct T' #9{{$}}
// CHECK-NEXT: {{^}}              .c init 7 #10{{$}}
// CHECK-NEXT: {{^}}        [1] init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}          .s init-list 'struct T' #11{{$}}
// CHECK-NEXT: {{^}}            .c -> #10{{$}}
// CHECK-NEXT: {{^}}        [2] update{{$}}
// CHECK-NEXT: {{^}}          init (union U){{[{][{]}}1, 2, 3}} #12{{$}}
// CHECK-NEXT: {{^}}          init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}            .s init-list 'struct T' #13{{$}}
// CHECK-NEXT: {{^}}              .c -> #10{{$}}
// CHECK-NEXT: {{^}}    [1] init-list 'const struct R'{{$}}
// CHECK-NEXT: {{^}}      .u init-list 'union U[3]'{{$}}
// CHECK-NEXT: {{^}}        [0] update{{$}}
// CHECK-NEXT: {{^}}          -> #8{{$}}
// CHECK-NEXT: {{^}}          init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}            .s init-list 'struct T' #14{{$}}
// CHECK-NEXT: {{^}}              .c -> #10{{$}}
// CHECK-NEXT: {{^}}        [1] init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}          .s init-list 'struct T' #15{{$}}
// CHECK-NEXT: {{^}}            .c -> #10{{$}}
// CHECK-NEXT: {{^}}        [2] update{{$}}
// CHECK-NEXT: {{^}}          -> #12{{$}}
// CHECK-NEXT: {{^}}          init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}            .s init-list 'struct T' #16{{$}}
// CHECK-NEXT: {{^}}              .c -> #10{{$}}
// CHECK-NEXT: {{^}}var range4 'const struct R[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct R[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init (struct R){{[{][{][{][{]}}1, 2, 3}}, {.i = 4}}}{{$}}
// CHECK-NEXT: {{^}}      init-list 'const struct R'{{$}}
// CHECK-NEXT: {{^}}        .u init-list 'union U[3]'{{$}}
// CHECK-NEXT: {{^}}          [0] init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}            .s init-list 'struct T' #17{{$}}
// CHECK-NEXT: {{^}}              .c init 7 #18{{$}}
// CHECK-NEXT: {{^}}          [1] init-list 'union U' from zero{{$}}
// CHECK-NEXT: {{^}}            .s init-list 'struct T' #19{{$}}
// CHECK-NEXT: {{^}}              .c -> #18{{$}}
// CHECK-NEXT: {{^}}          [2] init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}            .s init-list 'struct T' #20{{$}}
// CHECK-NEXT: {{^}}              .c -> #18{{$}}
// CHECK-NEXT: {{^}}var string1 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .t init-list 'char[4]'{{$}}
// CHECK-NEXT: {{^}}        [3] init 'x'{{$}}
// CHECK-NEXT: {{^}}var string2 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init (union U){.t = "ab"}{{$}}
// CHECK-NEXT: {{^}}      init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}        .t init-list 'char[4]'{{$}}
// CHECK-NEXT: {{^}}          [3] init 'x'{{$}}
// CHECK-NEXT: {{^}}var string3 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .t string "ab" length=3{{$}}
// CHECK-NEXT: {{^}}var atomic1 'const _Atomic(union U)[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const _Atomic(union U)[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] atomic 'const _Atomic(union U)'{{$}}
// CHECK-NEXT: {{^}}      init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}        .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}          .c init 7{{$}}
// CHECK-NEXT: {{^}}var atomic2 'const struct AT[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct AT[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init (struct AT){{[{][{][{]}}1, 2, 3}}}{{$}}
// CHECK-NEXT: {{^}}      init-list 'const struct AT'{{$}}
// CHECK-NEXT: {{^}}        .u atomic '_Atomic(union U)'{{$}}
// CHECK-NEXT: {{^}}          init-list 'union U' from zero{{$}}
// CHECK-NEXT: {{^}}            .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}              .c init 7{{$}}
// CHECK-NEXT: {{^}}var empty1 'const struct O[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct O[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init (struct O){9, {{[{][{]}}1, 2, 3}}}{{$}}
// CHECK-NEXT: {{^}}      init-list 'const struct O'{{$}}
// CHECK-NEXT: {{^}}        .u init-list 'union U' from zero{{$}}
// CHECK-NEXT: {{^}}var empty2 'const struct O[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct O[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init (struct O){9, {}}{{$}}
// CHECK-NEXT: {{^}}      init-list 'const struct O'{{$}}
// CHECK-NEXT: {{^}}        .u init-list 'union U' from zero{{$}}
// CHECK-NEXT: {{^}}          .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}            .b init 7{{$}}
// CHECK-NEXT: {{^}}var elided1 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .a init 5{{$}}
// CHECK-NEXT: {{^}}var elided2 'const struct O[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct O[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'const struct O'{{$}}
// CHECK-NEXT: {{^}}      .u init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}        .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}          .a init 5{{$}}
// CHECK-NEXT: {{^}}var elided3 'const struct O[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const struct O[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init (struct O){9, {{[{][{]}}1, 2, 3}}}{{$}}
// CHECK-NEXT: {{^}}      init-list 'const struct O'{{$}}
// CHECK-NEXT: {{^}}        .u init-list 'union U' from zero{{$}}
// CHECK-NEXT: {{^}}          .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}            .a init 5{{$}}
// CHECK-NEXT: {{^}}            .b zero{{$}}
// CHECK-NEXT: {{^}}            .c init 7{{$}}
// CHECK-NEXT: {{^}}var v 'union U'{{$}}
// CHECK-NEXT: {{^}}function f 'union U (void)'{{$}}
// CHECK-NEXT: {{^}}var unseen 'const union U' extern{{$}}
// CHECK-NEXT: {{^}}var changes 'const volatile union U'{{$}}
// CHECK-NEXT: {{^}}  init-list 'const volatile union U'{{$}}
// CHECK-NEXT: {{^}}    .i init 1{{$}}
// CHECK-NEXT: {{^}}var unknown1 'union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init v{{$}}
// CHECK-NEXT: {{^}}      init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}        .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}          .c init 7{{$}}
// CHECK-NEXT: {{^}}var unknown2 'union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}      .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}        .a init 5{{$}}
// CHECK-NEXT: {{^}}var unknown3 'union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init f(){{$}}
// CHECK-NEXT: {{^}}      init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}        .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}          .c init 7{{$}}
// CHECK-NEXT: {{^}}var unknown4 'union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init unseen{{$}}
// CHECK-NEXT: {{^}}      init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}        .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}          .c init 7{{$}}
// CHECK-NEXT: {{^}}var unknown5 'union U[1]'{{$}}
// CHECK-NEXT: {{^}}  init-list 'union U[1]'{{$}}
// CHECK-NEXT: {{^}}    [0] update{{$}}
// CHECK-NEXT: {{^}}      init changes{{$}}
// CHECK-NEXT: {{^}}      init-list 'union U'{{$}}
// CHECK-NEXT: {{^}}        .s init-list 'struct T'{{$}}
// CHECK-NEXT: {{^}}          .c init 7{{$}}
// CHECK-NEXT: {{^}}END{{$}}
