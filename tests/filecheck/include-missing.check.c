// RUN: { echo BEGIN; %subc -nostdinc -E %s 2>&1 >/dev/null; echo "status=$?"; echo OUTPUT; %subc -nostdinc -E %s 2>/dev/null; echo "status=$?"; echo END; } | %filecheck %s

// A header that is not found is a fatal error: nothing after it is preprocessed, and the output
// before it is printed.
int before;
#include "nope.h"
#error not reached
int after;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.check.c:[[@LINE-5]]:10: fatal error: 'nope.h' file not found{{$}}
// CHECK-NEXT: {{^}}#include "nope.h"{{$}}
// CHECK-NEXT: {{^}}         ^~~~~~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}OUTPUT{{$}}
// CHECK: {{^}}int before;{{$}}
// CHECK-NOT: after
// CHECK: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}END{{$}}
