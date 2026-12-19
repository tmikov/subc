// RUN: %subc -E %s | %filecheck %s
// RUN: %subc -E %s > %t && %subc -E %t | %filecheck %s

// -E prints a space between two tokens brought together by macro expansion exactly when
// printing them adjacently would read back as different tokens or start a comment. The second
// RUN line reads the output back, which must not change it.
// clang-format off

#define P +
#define M -
#define E
#define F(a) a
#define CAT(a, b) a##b

// Punctuators. The output of x/F(*)y must not start a comment.
+P -M x/F(*)y F(/)/ -F(>) -F(=) <F(<) <F(:) <F(%) >F(>) %F(>) %F(:) :F(>) -E-
// CHECK: {{^}}+ + - - x/ *y / / - > - = < < < : < % > > % > % : : > - -{{$}}
&F(&) |F(|) !F(=) =F(=) *F(=) ^F(=) CAT(<,<)F(=) CAT(>,>)F(=) x#F(#) CAT(%:,)F(%:) x%F(:%>)
// CHECK: {{^}}& & | | ! = = = * = ^ = << = >> = x# # %: %: x% :%>{{$}}

// Identifiers, numbers and the '.' runs.
a F(b) aF(b) F(1)x F(x)1 F(1)2 F(1).2 F(1.)F(.) F(1e)+3 F(1E)-3 F(0x1p)-3 F(\)u00e9 F(é)x
// CHECK: {{^}}a b aF(b) 1 x x 1 1 2 1 .2 1. . 1e +3 1E -3 0x1p -3 \ u00e9 é x{{$}}
F(.)5 F(.)F(.)F(.) F(.)F(...) F(...)F(.) F(.)F(.)F(.5)
// CHECK: {{^}}. 5 .. . . ... .... .. .5{{$}}

// Encoding prefixes.
F(L)"s" F(L)'c' F(u)"s" F(U)"s" F(u8)"s" F(a)L"s"
// CHECK: {{^}}L "s" L 'c' u "s" U "s" u8 "s" a L"s"{{$}}
// An identifier spelled as a prefix stays apart from a literal it was apart from (in C, Clang
// does so only after L). C11 has no u8 character constant, so u8 needs no space before one.
F(u)'c' F(U)'c' F(u8)'c' u E"s" U E's' L E's' u8 E"s" F(U8)"s" F(l)"s" F(uu)"s" F(u8x)'c'
// CHECK: {{^}}u 'c' U 'c' u8'c' u "s" U 's' L 's' u8 "s" U8"s" l"s" uu"s" u8x'c'{{$}}

// No space where the tokens stay apart.
F(x)"s" F(1)+3 F(-)F(+) F(a)+F(b) F(.)F(.) F(++)F(+) F(->)F(>) F(&&)F(&) F(=)F(+) F(#)F(%:)
// CHECK: {{^}}x"s" 1+3 -+ a+b .. +++ ->> &&& =+ #%:{{$}}

// A backslash printed last on a line is followed by a space: read back, a backslash right before
// the new-line would splice the two lines.
F(a)F(\)
b
// CHECK: {{^}}a \ {{$}}
// CHECK-NEXT: {{^}}b{{$}}
