// RUN: { echo BEGIN; PATH="$(dirname %subc):$PATH" subc -E -v -nostdlibinc %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// subc started by its bare name, found through PATH, finds its resource directory: argv[0] has
// no directory then, so the system must tell where the executable is.
int through_path;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}# 5 "{{.*}}resource-dir-path.check.c"{{$}}
// CHECK-NEXT: {{^}}int through_path;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
