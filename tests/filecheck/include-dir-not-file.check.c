// RUN: { %subc -nostdinc -E -I %S/Inputs/include/dirnf/d1 -I %S/Inputs/include/dirnf/d2 %s 2>&1; echo "status=$?"; } | %filecheck %s

// The first directory holds a directory named x.h: it is passed over, and the file x.h in the
// second directory is found.
#include <x.h>

// CHECK: {{^}}int found;{{$}}
// CHECK: {{^}}status=0{{$}}
