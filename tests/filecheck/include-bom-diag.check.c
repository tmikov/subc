// RUN: { echo BEGIN; head -c 3 %S/Inputs/include/bom/bad.h | od -An -tx1 | tr -d ' \n'; echo; %subc -nostdinc -E -I %S/Inputs/include/bom %s 2>&1 >/dev/null; echo "status=$?"; echo END; } | %filecheck %s

// An error in a header that starts with a UTF-8 byte-order mark (its first bytes are printed):
// the column counts the mark, and the source line leaves it out, so the caret is under the text.
#include <bad.h>

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}efbbbf{{$}}
// CHECK-NEXT: {{^}}In file included from {{.*}}include-bom-diag.check.c:5:{{$}}
// CHECK-NEXT: {{.*}}/Inputs/include/bom/bad.h:1:15: error: unterminated character constant{{$}}
// CHECK-NEXT: {{^}}int h = 'x;{{$}}
// CHECK-NEXT: {{^}}           ^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}END{{$}}
