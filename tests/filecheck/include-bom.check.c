// RUN: { echo BEGIN; head -c 3 %S/Inputs/include/bom/guarded.h | od -An -tx1 | tr -d ' \n'; echo; %subc -nostdinc -E -I %S/Inputs/include/bom %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A guarded header that starts with a UTF-8 byte-order mark (its first bytes are printed): the
// mark is skipped, so the header is recognized as guarded and its second #include enters nothing.
#include <guarded.h>
#include <guarded.h>

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}efbbbf{{$}}
// CHECK-NEXT: {{^}}# 5 "{{.*}}include-bom.check.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/include/bom/guarded.h" 1{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}int guarded;{{$}}
// CHECK-NEXT: {{^}}# 6 "{{.*}}include-bom.check.c" 2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
