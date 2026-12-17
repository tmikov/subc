// RUN: { echo BEGIN; %subc -nostdinc -isystem %S/Inputs/include/inherit/sys -I %S/Inputs/include/inherit/inc %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// The system header s.h includes <u.h>, found through -I, which redefines a macro: u.h is a
// system header too, because its includer is one, so there is no warning.
#include <s.h>

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
