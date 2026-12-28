// RUN: { f() { echo "== $1"; shift; %subc -E "$@" %s 2>&1 | grep -v '^ *$'; echo "status=${PIPESTATUS[0]}"; }; L=--target=x86_64-linux-gnu; S=%S/Inputs/attribute-away; U=$S/usr/include; echo BEGIN; f DEFAULT $L --sysroot=$S; f NOSTDINC $L -nostdinc -isystem $U/x86_64-linux-gnu -isystem $U; f NOSTDLIBINC $L -nostdlibinc; f AFTER $L -nostdlibinc -idirafter $U/x86_64-linux-gnu -idirafter $U; f ISYSTEM $L --sysroot=$S -isystem $U/x86_64-linux-gnu; f MISSING $L --sysroot=%S/Inputs/sysroot; f SECOND_COPY $L --sysroot=$S -isystem %S/../../lib/include; f MACOS --target=arm64-apple-macos -isysroot %S/Inputs/macos-sdk; echo END; } | %filecheck %s
#include <sys/cdefs.h>
#ifdef __attribute__
int defined_away;
#endif
int end;

// The C library's sys/cdefs.h defines __attribute__ as nothing; subc's own, found before it,
// includes it and takes the definition back. Both are system headers.
// CHECK: {{^}}BEGIN{{$}}

// CHECK-NEXT: {{^}}== DEFAULT{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/own-cdefs-found.check.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/lib/subc/include/sys/cdefs.h" 1 3{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/attribute-away/usr/include/x86_64-linux-gnu/sys/cdefs.h" 1 3{{$}}
// CHECK-NEXT: {{^}}extern int library_cdefs;{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}/lib/subc/include/sys/cdefs.h" 2 3{{$}}
// CHECK-NEXT: {{^}}# 6 "{{.*}}/own-cdefs-found.check.c" 2{{$}}
// CHECK-NEXT: {{^}}int end;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// Without subc's own directory, or with the library's in front of it, the library's definition
// stays.
// CHECK-NEXT: {{^}}== NOSTDINC{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/own-cdefs-found.check.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/attribute-away/usr/include/x86_64-linux-gnu/sys/cdefs.h" 1 3{{$}}
// CHECK-NEXT: {{^}}extern int library_cdefs;{{$}}
// CHECK-NEXT: {{^}}# 4 "{{.*}}/own-cdefs-found.check.c" 2{{$}}
// CHECK-NEXT: {{^}}int defined_away;{{$}}
// CHECK-NEXT: {{^}}int end;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// There is no C library, then one that is searched last.
// CHECK-NEXT: {{^}}== NOSTDLIBINC{{$}}
// CHECK-NEXT: {{^}}In file included from {{.*}}/own-cdefs-found.check.c:2:{{$}}
// CHECK-NEXT: {{^.*}}/lib/subc/include/sys/cdefs.h:{{[0-9]+}}:15: fatal error: 'sys/cdefs.h' file not found{{$}}
// CHECK-NEXT: {{^}}#include_next <sys/cdefs.h>{{$}}
// CHECK-NEXT: {{^}}              ^~~~~~~~~~~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// CHECK-NEXT: {{^}}== AFTER{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/own-cdefs-found.check.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/lib/subc/include/sys/cdefs.h" 1 3{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/attribute-away/usr/include/x86_64-linux-gnu/sys/cdefs.h" 1 3{{$}}
// CHECK-NEXT: {{^}}extern int library_cdefs;{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}/lib/subc/include/sys/cdefs.h" 2 3{{$}}
// CHECK-NEXT: {{^}}# 6 "{{.*}}/own-cdefs-found.check.c" 2{{$}}
// CHECK-NEXT: {{^}}int end;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// CHECK-NEXT: {{^}}== ISYSTEM{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/own-cdefs-found.check.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/attribute-away/usr/include/x86_64-linux-gnu/sys/cdefs.h" 1 3{{$}}
// CHECK-NEXT: {{^}}extern int library_cdefs;{{$}}
// CHECK-NEXT: {{^}}# 4 "{{.*}}/own-cdefs-found.check.c" 2{{$}}
// CHECK-NEXT: {{^}}int defined_away;{{$}}
// CHECK-NEXT: {{^}}int end;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// A C library that has no sys/cdefs.h.
// CHECK-NEXT: {{^}}== MISSING{{$}}
// CHECK-NEXT: {{^}}In file included from {{.*}}/own-cdefs-found.check.c:2:{{$}}
// CHECK-NEXT: {{^.*}}/lib/subc/include/sys/cdefs.h:{{[0-9]+}}:15: fatal error: 'sys/cdefs.h' file not found{{$}}
// CHECK-NEXT: {{^}}#include_next <sys/cdefs.h>{{$}}
// CHECK-NEXT: {{^}}              ^~~~~~~~~~~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// A second directory with subc's headers: both files are read, then the library's.
// CHECK-NEXT: {{^}}== SECOND_COPY{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/own-cdefs-found.check.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/tests/filecheck/../../lib/include/sys/cdefs.h" 1 3{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/lib/subc/include/sys/cdefs.h" 1 3{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/attribute-away/usr/include/x86_64-linux-gnu/sys/cdefs.h" 1 3{{$}}
// CHECK-NEXT: {{^}}extern int library_cdefs;{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}/lib/subc/include/sys/cdefs.h" 2 3{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}/tests/filecheck/../../lib/include/sys/cdefs.h" 2 3{{$}}
// CHECK-NEXT: {{^}}# 6 "{{.*}}/own-cdefs-found.check.c" 2{{$}}
// CHECK-NEXT: {{^}}int end;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// The SDK's defines no __attribute__, and nothing changes.
// CHECK-NEXT: {{^}}== MACOS{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/own-cdefs-found.check.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/lib/subc/include/sys/cdefs.h" 1 3{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/macos-sdk/usr/include/sys/cdefs.h" 1 3{{$}}
// CHECK-NEXT: {{^}}void sdk_cdefs(void) __attribute__((__noreturn__));{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}/lib/subc/include/sys/cdefs.h" 2 3{{$}}
// CHECK-NEXT: {{^}}# 6 "{{.*}}/own-cdefs-found.check.c" 2{{$}}
// CHECK-NEXT: {{^}}int end;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
