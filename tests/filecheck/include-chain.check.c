// RUN: { echo BEGIN; %subc -nostdinc %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// An error in a header nested two deep is preceded by the chain of including files, outermost
// first; the next error in the same header shares it.
#include "Inputs/include/chain/b.h"

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}In file included from {{.*}}.check.c:[[@LINE-3]]:{{$}}
// CHECK-NEXT: {{^}}In file included from {{.*}}/Inputs/include/chain/b.h:1:{{$}}
// CHECK-NEXT: {{.*}}/Inputs/include/chain/c.h:2:2: error: first{{$}}
// CHECK-NEXT: {{^}}#error first{{$}}
// CHECK-NEXT: {{^}} ^{{$}}
// CHECK-NEXT: {{.*}}/Inputs/include/chain/c.h:3:2: error: second{{$}}
// CHECK-NEXT: {{^}}#error second{{$}}
// CHECK-NEXT: {{^}} ^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}END{{$}}
