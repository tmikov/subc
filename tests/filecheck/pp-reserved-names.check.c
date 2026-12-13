// RUN: { ! %subc -E %s 2>&1; } | %filecheck %s

// `defined` cannot be a macro name: the directive does nothing.
#define defined 1
// CHECK: {{.*}}.c:[[@LINE-1]]:9: error: 'defined' cannot be used as a macro name{{$}}
// CHECK-NEXT: {{^}}#define defined 1{{$}}
// CHECK-NEXT: {{^}}        ^{{$}}

// A predefined macro name: a warning, and the directive takes effect.
#define __LINE__ 3
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:9: warning: redefining builtin macro{{$}}
// CHECK-NEXT: {{^}}#define __LINE__ 3{{$}}
// CHECK-NEXT: {{^}}        ^{{$}}

#define __STDC__ 2
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:9: warning: redefining builtin macro{{$}}
// CHECK-NEXT: {{^}}#define __STDC__ 2{{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
#undef __STDC__
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: warning: undefining builtin macro{{$}}
// CHECK-NEXT: {{^}}#undef __STDC__{{$}}
// CHECK-NEXT: {{^}}       ^{{$}}

[defined] [__LINE__] [__STDC__]
// CHECK: {{^}}[defined] [3] [__STDC__]{{$}}
