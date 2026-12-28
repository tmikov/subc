// RUN: { echo BEGIN; %subc -E -nostdlibinc -Wsystem-headers --target=x86_64-linux-gnu %s 2>&1 | grep -e '^# 1 "[^"]*/stddef\.h"' -e 'error' -e 'warning' -e ' size_t' -e '^size_t'; echo "status=${PIPESTATUS[0]}"; echo END; } | %filecheck %s

// subc's headers that need no C library, all but sys/cdefs.h (own-cdefs-found.check.c), are found
// with no directory option, through the default resource directory of the build tree:
// lib/subc/include next to src/ where the executable is. The path of the executable is resolved, so
// the marker names the directory without "..". Warnings in them are reported (-Wsystem-headers) and
// fail the test.

#include <float.h>
#include <iso646.h>
#include <stdalign.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdnoreturn.h>

size_t own_probe;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{([^.]|\.[^.])*}}/lib/subc/include/stddef.h" 1 3{{$}}
// CHECK-NEXT: {{^}}typedef long unsigned int size_t;{{$}}
// CHECK-NEXT: {{^}}size_t own_probe;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
