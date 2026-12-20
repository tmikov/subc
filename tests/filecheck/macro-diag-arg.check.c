// RUN: { ! %subc -Xsubc-token-stream -c %s 2>&1; } | %filecheck %s

#define ID(x) x
#define A "\q"
#define G F
#define F(a) a

// A token produced by one macro and passed to another.
ID(A)
// CHECK: {{.*}}.c:[[@LINE-1]]:4: error: unknown escape sequence '\q' in string literal
// CHECK-NEXT: {{^}}ID(A){{$}}
// CHECK-NEXT: {{^}}   ^{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-9]]:12: note: expanded from macro 'A'
// CHECK-NEXT: {{^}}#define A "\q"{{$}}
// CHECK-NEXT: {{^}}           ^~{{$}}

// A macro name followed by arguments from the source.
G(@)
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: stray '@' in program
// CHECK-NEXT: {{^}}G(@){{$}}
// CHECK-NEXT: {{^}}  ^{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-17]]:11: note: expanded from macro 'G'
// CHECK-NEXT: {{^}}#define G F{{$}}
// CHECK-NEXT: {{^}}          ^{{$}}

// The walk leaves F's expansion through the argument and never reaches G.
G(A)
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:3: error: unknown escape sequence '\q' in string literal
// CHECK-NEXT: {{^}}G(A){{$}}
// CHECK-NEXT: {{^}}  ^{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-27]]:12: note: expanded from macro 'A'
// CHECK-NEXT: {{^}}#define A "\q"{{$}}
// CHECK-NEXT: {{^}}           ^~{{$}}

// An argument the user wrote has no notes.
ID(@)
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:4: error: stray '@' in program
// CHECK-NEXT: {{^}}ID(@){{$}}
// CHECK-NEXT: {{^}}   ^{{$}}
// CHECK-NOT: expanded from macro
