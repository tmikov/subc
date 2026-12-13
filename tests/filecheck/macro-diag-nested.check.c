// RUN: { ! %subc -c %s 2>&1; } | %filecheck %s

// The name of a function-like macro passed as an argument and expanded later. The names have
// different lengths, so the highlight shows which macro name the first line is at.
#define APPLY(f) f(1)
#define BAD(x) @
APPLY(BAD)
// CHECK: {{.*}}.c:[[@LINE-1]]:7: error: stray '@' in program
// CHECK-NEXT: {{^}}APPLY(BAD){{$}}
// CHECK-NEXT: {{^}}      ^~~{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-5]]:16: note: expanded from macro 'BAD'
// CHECK-NEXT: {{^}}#define BAD(x) @{{$}}
// CHECK-NEXT: {{^}}               ^{{$}}
// CHECK-NOT: expanded from macro
