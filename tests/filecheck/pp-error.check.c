// RUN: { ! %subc -E %s 2>&1; } | %filecheck %s

// The message is the tokens of the directive; an unmatched quote is not reported.
#error this is "an error 'x
// CHECK: {{.*}}.c:[[@LINE-1]]:2: error: this is "an error 'x{{$}}
// CHECK-NEXT: {{^}}#error this is "an error 'x{{$}}
// CHECK-NEXT: {{^}} ^{{$}}

// One space where white space or a comment separated two tokens.
  #  error   spaced   out   /* c */ text  
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:6: error: spaced out text{{$}}
// CHECK-NEXT: {{^}}  #  error   spaced   out   /* c */ text  {{$}}
// CHECK-NEXT: {{^}}     ^{{$}}

// An empty message.
#error
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:2: error: {{$}}
// CHECK-NEXT: {{^}}#error{{$}}
// CHECK-NEXT: {{^}} ^{{$}}
// CHECK-NOT: error:

// Preprocessing goes on after the errors.
int after;
// CHECK: {{^}}int after;{{$}}
