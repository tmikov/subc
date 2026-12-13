// RUN: { ! %subc -E %s 2>&1; } | %filecheck %s
// CHECK-NOT: {{error:|warning:|note:}}

// The '(' comes from the macro: the missing ')' is reported at the end of the directive, the
// note about the '(' at the use of the macro, then the note at the definition.
#define A (1
#if A
// CHECK: {{.*}}.c:[[@LINE-1]]:6: error: expected ')' in preprocessor expression{{$}}
// CHECK-NEXT: {{^}}#if A{{$}}
// CHECK-NEXT: {{^}}     ^{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-4]]:5: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}#if A{{$}}
// CHECK-NEXT: {{^}}    ^{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-8]]:11: note: expanded from macro 'A'{{$}}
// CHECK-NEXT: {{^}}#define A (1{{$}}
// CHECK-NEXT: {{^}}          ^{{$}}
#endif
#undef A

// The '/' comes from the macro: the error is at the use, the note at the operator in the
// definition.
#define A 1/0
#if A
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:5: error: division by zero in preprocessor expression{{$}}
// CHECK-NEXT: {{^}}#if A{{$}}
// CHECK-NEXT: {{^}}    ^{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-5]]:12: note: expanded from macro 'A'{{$}}
// CHECK-NEXT: {{^}}#define A 1/0{{$}}
// CHECK-NEXT: {{^}}           ^{{$}}
#endif
// CHECK-NOT: {{error:|warning:|note:}}
