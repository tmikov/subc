// RUN: %subc -nostdinc -E %s | %filecheck %s

// A header next to the main file, which includes one next to itself: the tokens of the three
// files in order, and __FILE__ in the header is the path it was found by.
int m1;
#include "Inputs/include/basic/b.h"
int m2;

// CHECK: {{^}}int m1;{{$}}
// CHECK: {{^}}int b1;{{$}}
// CHECK: {{^}}int c;{{$}}
// CHECK: {{^}}const char *f = "{{.*}}/Inputs/include/basic/b.h";{{$}}
// CHECK: {{^}}int b2;{{$}}
// CHECK: {{^}}int m2;{{$}}
