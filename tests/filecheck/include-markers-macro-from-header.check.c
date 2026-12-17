// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/markers/macro-from-header/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A macro defined in a header and used in the main file: its tokens are in the main file.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/markers/macro-from-header/m.c"{{$}}
// CHECK-NEXT: {{^}}int x;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
