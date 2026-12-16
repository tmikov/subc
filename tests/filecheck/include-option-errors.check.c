// RUN: { %subc -I; echo "status=$?"; %subc -iquote; echo "status=$?"; %subc -isystem; echo "status=$?"; %subc -idirafter; echo "status=$?"; } 2>&1 | %filecheck %s

// A directory option as the last argument has no directory.
// CHECK: {{^}}Error: -I requires an argument{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}Error: -iquote requires an argument{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}Error: -isystem requires an argument{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}Error: -idirafter requires an argument{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
