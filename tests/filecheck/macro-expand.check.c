// RUN: %subc -E %s | %filecheck %s

#define F(x) [x]
#define G F
#define H(y) <y>
#define S(x) #x
#define CAT(a, b) a ## b
#define V(...) {__VA_ARGS__}

// The name comes from a replacement list and the '(' from the next line: the expansion is placed
// at the invocation, not at the definition of G.
start G
(1) end
// CHECK: start [1]
// CHECK-NEXT: end

// The '(' after a name at the end of an argument is not part of an invocation.
F(H)(2) F(F(3))
// CHECK: [H](2) [[3]]

// New-lines are white space in an invocation, also before the '('. Each expansion is placed on
// the line of its macro name.
F
(4) S(a
  b) F
next
// CHECK: [4]
// CHECK-NEXT: "a b"
// CHECK-NEXT: F
// CHECK-NEXT: next

// A new-line inside the arguments is a space in the output, not a line break. The x after the
// invocation stays on its own line, like with GCC.
#define ID(x) x
ID(unsigned
long) x;
// CHECK: {{^}}unsigned long{{$}}
// CHECK-NEXT: x;

// # and ## and __VA_ARGS__.
S( x  "\n" ) CAT(x, y) CAT(1, 2) V(a, b) S(V())
// CHECK: "x \"\\n\"" xy 12 {a, b} "V()"
