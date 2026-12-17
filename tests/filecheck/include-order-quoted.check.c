// RUN: %subc -nostdinc -E -idirafter %S/Inputs/include/order/after -isystem %S/Inputs/include/order/s -I %S/Inputs/include/order/i -iquote %S/Inputs/include/order/q %s | %filecheck %s

// "x.h" is in all four directories: the quote group is searched first. The other two names are
// found in the system and the after group.
#include "x.h"
#include "only_s.h"
#include "only_after.h"

// CHECK-NOT: {{^}}int {{(i|s|after)}};
// CHECK: {{^}}int q;{{$}}
// CHECK-NOT: {{^}}int {{(i|s|after)}};
// CHECK: {{^}}int only_s;{{$}}
// CHECK: {{^}}int only_after;{{$}}
// CHECK-NOT: {{^}}int {{(i|s|after)}};
