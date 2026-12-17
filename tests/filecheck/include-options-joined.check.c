// RUN: %subc -nostdinc -E -idirafter%S/Inputs/include/order/after -isystem%S/Inputs/include/order/s -I%S/Inputs/include/order/i -iquote%S/Inputs/include/order/q %s | %filecheck %s

// The options with the directory joined to them: the same results as with separate arguments.
#include "x.h"
#include <x.h>
#include "only_s.h"
#include "only_after.h"
#include <sa.h>

// CHECK-NOT: {{^}}int {{(s|after)}};
// CHECK: {{^}}int q;{{$}}
// CHECK-NOT: {{^}}int {{(s|after)}};
// CHECK: {{^}}int i;{{$}}
// CHECK-NOT: {{^}}int {{(s|after)}};
// CHECK: {{^}}int only_s;{{$}}
// CHECK: {{^}}int only_after;{{$}}
// CHECK-NOT: {{^}}int {{(s|after)}};
// CHECK-NOT: {{^}}int sa_after;
// CHECK: {{^}}int sa_s;{{$}}
// CHECK-NOT: {{^}}int sa_after;
