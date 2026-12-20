// RUN: { ! %subc -Xsubc-token-stream -c %s 2>&1; } | %filecheck %s

// A token of the replacement list.
#define BAD "\q"
char *a = BAD;
// CHECK: {{.*}}.c:[[@LINE-1]]:11: error: unknown escape sequence '\q' in string literal
// CHECK-NEXT: {{^}}char *a = BAD;{{$}}
// CHECK-NEXT: {{^}}          ^~~{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-5]]:14: note: expanded from macro 'BAD'
// CHECK-NEXT: {{^}}#define BAD "\q"{{$}}
// CHECK-NEXT: {{^}}             ^~{{$}}

// A macro name produced by another macro.
#define A B
#define B "\q"
A
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:1: error: unknown escape sequence '\q' in string literal
// CHECK-NEXT: {{^}}A{{$}}
// CHECK-NEXT: {{^}}^{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-6]]:11: note: expanded from macro 'A'
// CHECK-NEXT: {{^}}#define A B{{$}}
// CHECK-NEXT: {{^}}          ^{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-8]]:12: note: expanded from macro 'B'
// CHECK-NEXT: {{^}}#define B "\q"{{$}}
// CHECK-NEXT: {{^}}           ^~{{$}}
// CHECK-NOT: expanded from macro
