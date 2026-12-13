// RUN: { SOURCE_DATE_EPOCH='' %subc -E %s 2>&1; echo "status=$?"; } | %filecheck %s
__DATE__ __TIME__

// A SOURCE_DATE_EPOCH that is empty is an error, reported before anything is printed.
// CHECK-NOT: {{^}}
// CHECK: {{^}}Error: environment variable 'SOURCE_DATE_EPOCH' ('') must be a non-negative decimal integer <= 253402300799{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NOT: {{^}}
