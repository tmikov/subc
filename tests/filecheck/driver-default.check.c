// RUN: { echo E; %subc -E %s; echo DM; %subc -E -dM /dev/null | grep -x '#define __subc__ 1'; echo UNDEF; %subc -E -dM -undef /dev/null | grep -c __subc__; echo END; } 2>&1 | %filecheck %s

// Without --target subc preprocesses for the host if it has a description of it, otherwise for
// no target; either way it defines __subc__, and -undef does not. What else it defines depends
// on the host.
__subc__

// CHECK: {{^}}E{{$}}
// CHECK: {{^}}1{{$}}
// CHECK-NEXT: {{^}}DM{{$}}
// CHECK-NEXT: {{^}}#define __subc__ 1{{$}}
// CHECK-NEXT: {{^}}UNDEF{{$}}
// CHECK-NEXT: {{^}}0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
