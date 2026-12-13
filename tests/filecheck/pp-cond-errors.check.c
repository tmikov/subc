// RUN: { ! %subc -E %s 2>&1; } | %filecheck %s
// CHECK-NOT: {{error:|warning:|note:}}

// Errors of structure are located at the directive name.
#else
// CHECK: {{.*}}.c:[[@LINE-1]]:2: error: #else without #if{{$}}
// CHECK-NEXT: {{^}}#else{{$}}
// CHECK-NEXT: {{^}} ^{{$}}

#if 1
#else
#else
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:2: error: #else after #else{{$}}
// CHECK-NEXT: {{^}}#else{{$}}
// CHECK-NEXT: {{^}} ^{{$}}
#endif

// A missing value is reported at the end of the directive.
#if
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:4: error: expected value in expression{{$}}
// CHECK-NEXT: {{^}}#if{{$}}
// CHECK-NEXT: {{^}}   ^{{$}}
#endif

#if 1 +
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: expected value in expression{{$}}
// CHECK-NEXT: {{^}}#if 1 +{{$}}
// CHECK-NEXT: {{^}}       ^{{$}}
#endif

// A division by zero is reported at the operator.
#if 4 / (2 - 2)
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: division by zero in preprocessor expression{{$}}
// CHECK-NEXT: {{^}}#if 4 / (2 - 2){{$}}
// CHECK-NEXT: {{^}}      ^{{$}}
#endif

// The missing ')' is reported where it should be, with a note at the '('.
#if (1 + 2 * 3
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:15: error: expected ')' in preprocessor expression{{$}}
// CHECK-NEXT: {{^}}#if (1 + 2 * 3{{$}}
// CHECK-NEXT: {{^}}              ^{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-4]]:5: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}#if (1 + 2 * 3{{$}}
// CHECK-NEXT: {{^}}    ^{{$}}
#endif

// Extra tokens after #endif are a warning at the first of them.
#if 1
#endif extra tokens
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: warning: extra tokens at end of #endif directive{{$}}
// CHECK-NEXT: {{^}}#endif extra tokens{{$}}
// CHECK-NEXT: {{^}}       ^{{$}}

// At the end of the file, one error for each open conditional, the innermost first, at the
// directive name that opened it; the inner one is nested in a skipped group.
  #  ifdef NOT_DEFINED
#if 1
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:2: error: unterminated conditional directive{{$}}
// CHECK-NEXT: {{^}}#if 1{{$}}
// CHECK-NEXT: {{^}} ^{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-5]]:6: error: unterminated conditional directive{{$}}
// CHECK-NEXT: {{^}}  #  ifdef NOT_DEFINED{{$}}
// CHECK-NEXT: {{^}}     ^{{$}}
// CHECK-NOT: {{error:|warning:|note:}}
