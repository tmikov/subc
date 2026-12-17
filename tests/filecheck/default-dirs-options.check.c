// RUN: { f() { %subc -E --target=x86_64-linux-gnu "$@" %S/Inputs/default-dirs/one.c 2>&1 | grep -e '^# 1 "[^"]*\.h"' -e 'error' -e '^int '; echo "status=${PIPESTATUS[0]}"; }; S=%S/Inputs/sysroot; N=%S/Inputs/no-such-sysroot; echo BEGIN; echo NOSTDINC; f -nostdinc --sysroot=$S -D'HEADER=<local.h>'; f -nostdinc -D'HEADER=<stddef.h>'; echo NOSTDLIBINC; f -nostdlibinc --sysroot=$S -D'HEADER=<common.h>'; f -nostdlibinc --sysroot=$S -D'HEADER=<stddef.h>'; f -nostdinc -nostdlibinc -D'HEADER=<stddef.h>'; f -nostdlibinc -nostdinc -D'HEADER=<stddef.h>'; echo ISYSROOT; f -isysroot $S -D'HEADER=<common.h>'; f -isysroot$S -D'HEADER=<common.h>'; f --sysroot=$N -isysroot $S -D'HEADER=<common.h>'; f -isysroot $S --sysroot=$N -D'HEADER=<common.h>'; f --sysroot=$S -isysroot $N -D'HEADER=<common.h>'; f -isysroot$N --sysroot=$S -D'HEADER=<common.h>'; echo ORDER; %subc -E -v --target=x86_64-linux-gnu --sysroot=$S -idirafter %S/Inputs/vdirs/a -isystem %S/Inputs/vdirs/s -D'HEADER=<common.h>' %S/Inputs/default-dirs/one.c 2>&1 >/dev/null; echo "status=$?"; echo MISSING; %subc -E -v --target=x86_64-linux-gnu --sysroot=$N -D'HEADER=<stddef.h>' %S/Inputs/default-dirs/one.c 2>&1 >/dev/null; echo "status=$?"; echo RESOURCE; f -nostdlibinc -resource-dir $S/res -D'HEADER=<stddef.h>'; f -nostdlibinc -resource-dir=$S/res -D'HEADER=<stddef.h>'; f -nostdlibinc -resource-dir $N -resource-dir $S/res -D'HEADER=<stddef.h>'; f -nostdlibinc -resource-dir $S/res -resource-dir=$N -D'HEADER=<stddef.h>'; echo VMISSING; %subc -E -v --target=x86_64-linux-gnu -nostdlibinc -resource-dir $N -I $S/usr/include -D'HEADER=<common.h>' %S/Inputs/default-dirs/one.c 2>&1 >/dev/null; echo "status=$?"; echo LAST; f --sysroot $S -D'HEADER=<common.h>'; f --sysroot=$N --sysroot $S -D'HEADER=<common.h>'; f --sysroot $S --sysroot=$N -D'HEADER=<common.h>'; f -isysroot $N -isysroot $S -D'HEADER=<common.h>'; f -isysroot $S -isysroot $N -D'HEADER=<common.h>'; echo END; } | %filecheck %s

// The options that change the default directories. -nostdinc drops all of them and wins over
// -nostdlibinc, which keeps only subc's own. -isysroot, in both spellings, wins over --sysroot
// whatever their order. The user's -isystem directories are searched before the default ones
// and the -idirafter directories after them. A sysroot that does not exist gives no directory
// and no diagnostic. -resource-dir replaces subc's own resource directory. Of two --sysroot,
// two -isysroot or two -resource-dir options, the last one wins.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}NOSTDINC{{$}}
// CHECK-NEXT: {{^.*}}/Inputs/default-dirs/one.c:1:10: fatal error: 'local.h' file not found{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^.*}}/Inputs/default-dirs/one.c:1:10: fatal error: 'stddef.h' file not found{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// CHECK-NEXT: {{^}}NOSTDLIBINC{{$}}
// CHECK-NEXT: {{^.*}}/Inputs/default-dirs/one.c:1:10: fatal error: 'common.h' file not found{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/lib/subc/include/stddef.h" 1 3{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^.*}}/Inputs/default-dirs/one.c:1:10: fatal error: 'stddef.h' file not found{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^.*}}/Inputs/default-dirs/one.c:1:10: fatal error: 'stddef.h' file not found{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// CHECK-NEXT: {{^}}ISYSROOT{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/include/common.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_include_common;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/include/common.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_include_common;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/include/common.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_include_common;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/include/common.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_include_common;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^.*}}/Inputs/default-dirs/one.c:1:10: fatal error: 'common.h' file not found{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^.*}}/Inputs/default-dirs/one.c:1:10: fatal error: 'common.h' file not found{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// CHECK-NEXT: {{^}}ORDER{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/vdirs/s{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/sysroot/usr/local/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/sysroot/usr/include/x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/sysroot/usr/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/vdirs/a{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// CHECK-NEXT: {{^}}MISSING{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// CHECK-NEXT: {{^}}RESOURCE{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/res/include/stddef.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int res_include_stddef;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/res/include/stddef.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int res_include_stddef;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/res/include/stddef.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int res_include_stddef;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^.*}}/Inputs/default-dirs/one.c:1:10: fatal error: 'stddef.h' file not found{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// -v names subc's own include directory if it does not exist, as GCC and Clang do.
// CHECK-NEXT: {{^}}VMISSING{{$}}
// CHECK-NEXT: {{^}}ignoring nonexistent directory "{{.*}}/Inputs/no-such-sysroot/include"{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/sysroot/usr/include{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// --sysroot with its directory as the next argument; the last --sysroot and the last -isysroot.
// CHECK-NEXT: {{^}}LAST{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/include/common.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_include_common;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/include/common.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_include_common;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^.*}}/Inputs/default-dirs/one.c:1:10: fatal error: 'common.h' file not found{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/include/common.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_include_common;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^.*}}/Inputs/default-dirs/one.c:1:10: fatal error: 'common.h' file not found{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}END{{$}}
