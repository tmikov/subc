// RUN: { ! %subc -Xsubc-token-stream -c %s 2>&1; } | %filecheck %s

// An invalid paste, reported at the outermost invocation, with a note at the ##.
#define PASTE(a, b) a ## b
#define INNER(x) PASTE(x, +)
int v = INNER(-);
// CHECK: {{.*}}.c:[[@LINE-1]]:9: error: pasting formed '-+', an invalid preprocessing token
// CHECK-NEXT: {{^}}int v = INNER(-);{{$}}
// CHECK-NEXT: {{^}}        ^~~~~{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-5]]:18: note: expanded from macro 'INNER'
// CHECK-NEXT: {{^}}#define INNER(x) PASTE(x, +){{$}}
// CHECK-NEXT: {{^}}                 ^~~~~{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-9]]:23: note: expanded from macro 'PASTE'
// CHECK-NEXT: {{^}}#define PASTE(a, b) a ## b{{$}}
// CHECK-NEXT: {{^}}                      ^{{$}}

// A final backslash in the result of #, reported at the invocation, with a note at the #.
#define STR(x) # x
STR(\)
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:1: warning: invalid string literal, ignoring final '\'
// CHECK-NEXT: {{^}}STR(\){{$}}
// CHECK-NEXT: {{^}}^~~{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-5]]:16: note: expanded from macro 'STR'
// CHECK-NEXT: {{^}}#define STR(x) # x{{$}}
// CHECK-NEXT: {{^}}               ^{{$}}

// An unterminated invocation whose name comes from a replacement list. It swallows the rest
// of the file, so it comes last.
#define G F
#define F(a) a
 G(1
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:2: error: unterminated function-like macro invocation
// CHECK-NEXT: {{^}} G(1{{$}}
// CHECK-NEXT: {{^}} ^{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-6]]:11: note: expanded from macro 'G'
// CHECK-NEXT: {{^}}#define G F{{$}}
// CHECK-NEXT: {{^}}          ^{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-8]]:9: note: macro 'F' defined here
// CHECK-NEXT: {{^}}#define F(a) a{{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
// CHECK-NOT: expanded from macro
