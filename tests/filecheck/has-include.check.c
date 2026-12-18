// RUN: { echo BEGIN; %subc -nostdinc -E -I %S/Inputs/has-include/inc %s 2>&1; echo "status=$?"; %subc -nostdinc -E -DNO_DIRS %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// __has_include is true when #include with the same operand would find a file, and the file is
// not read. Without -I, only the directory of the asking file is searched: the main file has no
// sibling.h, and a header that asks is answered from its own directory.
#ifndef NO_DIRS
#if __has_include(<found.h>)
int angle_found;
#endif
#if __has_include("found.h")
int quote_found;
#endif
#if __has_include(<missing.h>)
int missing_found;
#else
int missing_not_found;
#endif
#else
#if __has_include("sibling.h")
int main_found_sibling;
#else
int main_no_sibling;
#endif
#include "Inputs/has-include/inc/asks.h"
#endif

// Diagnostics come out before the output: none comes before the first line of each run.
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NOT: {{warning:|error:}}
// CHECK-NOT: found_var
// CHECK: {{^}}int angle_found;{{$}}
// CHECK-NOT: found_var
// CHECK-NOT: missing_found
// CHECK: {{^}}int quote_found;{{$}}
// CHECK: {{^}}int missing_not_found;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NOT: {{warning:|error:}}
// CHECK-NOT: main_found_sibling
// CHECK: {{^}}int main_no_sibling;{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/Inputs/has-include/inc/asks.h" 1{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}int asks_found_sibling;{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}/has-include.check.c" 2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
