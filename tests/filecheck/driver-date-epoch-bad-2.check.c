// RUN: { SOURCE_DATE_EPOCH='-1' %subc -E %s 2>&1; echo "status=$?"; } | %filecheck %s
__DATE__ __TIME__

// A SOURCE_DATE_EPOCH that is negative is an error, reported before anything is printed.
// CHECK-NOT: {{^}}
// CHECK: {{^}}Error: environment variable 'SOURCE_DATE_EPOCH' ('-1') must be a non-negative decimal integer <= 253402300799{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NOT: {{^}}
