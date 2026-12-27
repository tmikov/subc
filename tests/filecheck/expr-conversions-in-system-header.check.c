// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -Wsystem-headers -Xsubc-parse-bodies -isystem %S/Inputs/system-macros %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// With -Wsystem-headers a conversion in a system header gives its warning, but not one in a macro.

#include <in-header.h>

void f(void) {
  IN_MACRO(301);
  in_header = 302;
}
// CHECK: {{^}}{{.*}}in-header.h:2:25: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: warning: implicit conversion from 'int' to 'char' changes value from 302 to 46{{$}}
// CHECK-NEXT: {{^}}END{{$}}
