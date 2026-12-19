// RUN: %subc -E %s | %filecheck %s
// RUN: %subc -E %s > %t && %subc -E %t | %filecheck %s

// An encoding prefix immediately followed by a quote is part of the literal: a macro named like
// the prefix does not replace it, # spells it with the literal, ## forms it, and -E keeps apart
// what was apart. The second RUN line reads the output back, which must not change it.
// clang-format off

#define S(x) #x
S(u"a\n") S(u8"b") S(L'c') S(U"d")
// CHECK: {{^}}"u\"a\\n\"" "u8\"b\"" "L'c'" "U\"d\""{{$}}

#define CAT(a,b) a##b
CAT(u,"x") CAT(u8,"y") CAT(L,'z')
// CHECK: {{^}}u"x" u8"y" L'z'{{$}}

u "x" U "y" L "z" u8 "w"
// CHECK: {{^}}u "x" U "y" L "z" u8 "w"{{$}}

#define E
u E"x"
// CHECK: {{^}}u "x"{{$}}

#define P L
P'a'
// CHECK: {{^}}L 'a'{{$}}

#define Q u8
Q'a'
// CHECK: {{^}}u8'a'{{$}}

#define u 7
#define U 8
#define u8 9
#define L 10
u"x" U"x" u8"x" L"x" u'x' U'x' L'x' u8'a'
// CHECK: {{^}}u"x" U"x" u8"x" L"x" u'x' U'x' L'x' 9'a'{{$}}
