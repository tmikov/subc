// RUN: { echo BEGIN; %subc -nostdinc -E %S/Inputs/include/once/m.c 2>&1; echo "status=$?"; %subc -nostdinc -E %s 2>&1 >/dev/null; echo "status=$?"; echo END; } | %filecheck %s

// A header with #pragma once, included twice directly, once through a second header and once
// through a symbolic link to it, is entered the first time only. Then this file, which has
// #pragma once itself, is preprocessed as the main file: only the warning is printed.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/include/once/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/include/once/o.h" 1{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}int once;{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/include/once/m.c" 2{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/include/once/second.h" 1{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}int second;{{$}}
// CHECK-NEXT: {{^}}# 5 "{{.*}}/include/once/m.c" 2{{$}}
// CHECK-NEXT: {{^}}int m;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
#pragma once // CHECK-NEXT: {{^.*}}:[[@LINE]]:9: warning: #pragma once in main file{{$}}
// CHECK-NEXT: {{^#pragma once // .*$}}
// CHECK-NEXT: {{^ {8}\^$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
