// RUN: { echo BEGIN; %subc -nostdinc -I %S/Inputs/include/dup/s -isystem %S/Inputs/include/dup/s %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A directory given with both -I and -isystem stays a system directory: the macro redefined in
// its x.h is not reported.
#include <x.h>

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
