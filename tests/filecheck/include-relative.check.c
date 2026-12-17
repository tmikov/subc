// RUN: %subc -nostdinc -E -I %S/Inputs/include/rel %S/Inputs/include/rel/sub/a.c | %filecheck %s

// sub/a.c includes "y.h", found next to it; y.h includes "z.h", which is both next to it in sub/
// and in the -I directory one level up: the directory of the including file is searched first.

// CHECK: {{^}}int a;{{$}}
// CHECK: {{^}}int y;{{$}}
// CHECK-NOT: z_up
// CHECK: {{^}}int z_sub;{{$}}
// CHECK-NOT: z_up
