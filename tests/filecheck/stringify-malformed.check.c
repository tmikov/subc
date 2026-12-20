// RUN: { %subc -Xsubc-token-stream -c %s 2>&1; echo "status=$?"; } | %filecheck %s
#define S(x) #x
S(\"x")
S(\")
)

// A backslash outside a literal escapes the backslash that # puts before the quote of a string
// literal, so the result is not a string literal: an error, and the token is not parsed as one.
// With an argument token that the lexer has reported (the unterminated literal of line 4), the
// result is not used either, and nothing more is reported.
// CHECK-NOT: {{^}}
// CHECK: {{^}}{{.*}}.c:3:1: error: '#' formed an invalid string literal{{$}}
// CHECK-NEXT: {{^}}S(\"x"){{$}}
// CHECK-NEXT: {{^}}^{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:2:14: note: expanded from macro 'S'{{$}}
// CHECK-NEXT: {{^}}#define S(x) #x{{$}}
// CHECK-NEXT: {{^}}             ^{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:4:6: error: unterminated string literal{{$}}
// CHECK-NEXT: {{^}}S(\"){{$}}
// CHECK-NEXT: {{^}}     ^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NOT: {{^}}
