// RUN: SOURCE_DATE_EPOCH=0 %subc -E %s 2>&1 | %filecheck %s
__STDC__ __STDC_HOSTED__ __STDC_VERSION__ __STDC_UTF_16__ __STDC_UTF_32__ __STDC_NO_ATOMICS__
__DATE__
__TIME__
__LINE__
#define F(x) x __LINE__
F(
a
)
__FILE__

// The predefined macros. Both streams are captured and every output line is pinned, so a
// diagnostic anywhere fails the test. SOURCE_DATE_EPOCH=0 is 1970-01-01 00:00:00 UTC. The
// __LINE__ of a function-like macro invoked over three lines is the line of its ')', and the
// expansion is printed on the line of the name.
// CHECK-NOT: {{^}}
// CHECK: {{^}}# 2 "{{.*}}/pp-predefined.check.c"{{$}}
// CHECK-NEXT: {{^}}1 1 201112L 1 1 __STDC_NO_ATOMICS__{{$}}
// CHECK-NEXT: {{^}}"Jan  1 1970"{{$}}
// CHECK-NEXT: {{^}}"00:00:00"{{$}}
// CHECK-NEXT: {{^}}5{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}a 9{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}"{{.*}}/pp-predefined.check.c"{{$}}
// CHECK-NOT: {{^}}
