// RUN: %subc -D__LINE__=3 -E %s 2>&1 | %filecheck %s

// A -D option goes through #define: the warning is located in the buffer of the option.
// CHECK: <command-line>:1:9: warning: redefining builtin macro{{$}}
// CHECK-NEXT: {{^}}#define __LINE__ 3 {{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
[__LINE__]
// CHECK: {{^}}[3]{{$}}
