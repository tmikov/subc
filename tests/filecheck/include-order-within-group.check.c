// RUN: %subc -nostdinc -E -I %S/Inputs/include/group/i1 -I %S/Inputs/include/group/i2 -isystem %S/Inputs/include/group/s1 -isystem %S/Inputs/include/group/s2 %s | %filecheck %s

// Two directories of one group are searched in the order of the command line, and both are
// searched.

// x.h is in i1 and i2: i1 comes first.
#include <x.h>
// CHECK: {{^}}# 1 "{{.*}}/group/i1/x.h" 1{{$}}
// CHECK-NEXT: {{^}}int x_i1;{{$}}

// z.h is only in i2.
#include <z.h>
// CHECK: {{^}}# 1 "{{.*}}/group/i2/z.h" 1{{$}}
// CHECK-NEXT: {{^}}int z_i2;{{$}}

// y.h is in s1 and s2: s1 comes first.
#include <y.h>
// CHECK: {{^}}# 1 "{{.*}}/group/s1/y.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int y_s1;{{$}}

// w.h is only in s2.
#include <w.h>
// CHECK: {{^}}# 1 "{{.*}}/group/s2/w.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int w_s2;{{$}}
