// RUN: { echo BEGIN; %subc -E --target=x86_64-linux-gnu --sysroot=%S/Inputs/sysroot %S/Inputs/default-dirs/m.c 2>&1; echo "status=$?"; echo CROSS; %subc -E --target=x86_64-linux-gnu --sysroot=%S/Inputs/sysroot -DCROSS %S/Inputs/default-dirs/m.c 2>&1 >/dev/null; echo "status=$?"; echo AARCH64; %subc -E --target=aarch64-linux-gnu --sysroot=%S/Inputs/sysroot -DCROSS %S/Inputs/default-dirs/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// The default directories of a Linux target under a constructed sysroot, searched in the order
// usr/local/include, usr/TARGET/include, usr/include/TARGET, usr/include. Every header found in
// them is a system header (flag 3). For x86-64, both.h comes from the multiarch directory and
// cross.h, which is only in the directory of AArch64's C library, is not found. For AArch64,
// cross.h is found, arch.h is AArch64's and both.h comes from usr/include.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/default-dirs/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/local/include/local.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_local_include_local;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/Inputs/default-dirs/m.c" 2{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/include/x86_64-linux-gnu/arch.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_include_x86_64_linux_gnu_arch;{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/Inputs/default-dirs/m.c" 2{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/include/x86_64-linux-gnu/both.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_include_x86_64_linux_gnu_both;{{$}}
// CHECK-NEXT: {{^}}# 4 "{{.*}}/Inputs/default-dirs/m.c" 2{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/include/common.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_include_common;{{$}}
// CHECK-NEXT: {{^}}# 5 "{{.*}}/Inputs/default-dirs/m.c" 2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// CHECK-NEXT: {{^}}CROSS{{$}}
// CHECK-NEXT: {{^.*}}/Inputs/default-dirs/m.c:6:10: fatal error: 'cross.h' file not found{{$}}
// CHECK-NEXT: {{^}}#include <cross.h>{{$}}
// CHECK-NEXT: {{^}}         ^~~~~~~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// CHECK-NEXT: {{^}}AARCH64{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/default-dirs/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/local/include/local.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_local_include_local;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/Inputs/default-dirs/m.c" 2{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/include/aarch64-linux-gnu/arch.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_include_aarch64_linux_gnu_arch;{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/Inputs/default-dirs/m.c" 2{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/include/both.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_include_both;{{$}}
// CHECK-NEXT: {{^}}# 4 "{{.*}}/Inputs/default-dirs/m.c" 2{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/include/common.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_include_common;{{$}}
// CHECK-NEXT: {{^}}# 5 "{{.*}}/Inputs/default-dirs/m.c" 2{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/sysroot/usr/aarch64-linux-gnu/include/cross.h" 1 3{{$}}
// CHECK-NEXT: {{^}}int usr_aarch64_linux_gnu_include_cross;{{$}}
// CHECK-NEXT: {{^}}# 7 "{{.*}}/Inputs/default-dirs/m.c" 2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
