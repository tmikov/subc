// RUN: %subc -nostdinc -E -idirafter %S/Inputs/include/order/after -isystem %S/Inputs/include/order/s -I %S/Inputs/include/order/i -iquote %S/Inputs/include/order/q %s | %filecheck %s

// <x.h> is in all four directories: the quote group is not searched, the angled group is next.
#include <x.h>
// <sa.h> is in the system and the after directories: the system group comes first.
#include <sa.h>

// CHECK-NOT: {{^}}int {{(q|s|after)}};
// CHECK: {{^}}int i;{{$}}
// CHECK-NOT: {{^}}int {{(q|s|after)}};
// CHECK-NOT: {{^}}int sa_after;
// CHECK: {{^}}int sa_s;{{$}}
// CHECK-NOT: {{^}}int sa_after;
