// RUN: { ! %subc -E %s 2>&1; } | %filecheck %s

// No macro name: reported at the end of the directive.
#undef
// CHECK: {{.*}}.c:[[@LINE-1]]:7: error: macro name missing{{$}}
// CHECK-NEXT: {{^}}#undef{{$}}
// CHECK-NEXT: {{^}}      ^{{$}}

#undef 3
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: macro name must be an identifier{{$}}
// CHECK-NEXT: {{^}}#undef 3{{$}}
// CHECK-NEXT: {{^}}       ^{{$}}

// The macro is undefined despite the extra tokens.
#define FOO 1
#undef FOO extra
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:12: warning: extra tokens at end of #undef directive{{$}}
// CHECK-NEXT: {{^}}#undef FOO extra{{$}}
// CHECK-NEXT: {{^}}           ^{{$}}
[FOO]
// CHECK: {{^}}[FOO]{{$}}
