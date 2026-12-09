// RUN: %subc -E %s | %filecheck %s

// A #line directive that gives the next line the number of the previous one: the tokens of the
// two lines must not be printed on the same output line.
first
#line 5
second
// CHECK: {{^}}first{{$}}
// CHECK-NEXT: {{^}}# 5{{$}}
// CHECK-NEXT: {{^}}second{{$}}
