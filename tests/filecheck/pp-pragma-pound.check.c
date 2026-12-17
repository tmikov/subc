// RUN: { echo BEGIN; %subc -E %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A # made by a macro that starts the output line after a pragma run cannot be kept on an
// earlier line: a space is printed before it, so that it is not in the first column, where a
// reader of preprocessed text takes it for a directive.
#define HASH #
#pragma p
HASH define X 1
int X;
x _Pragma("p")HASH y

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 7 "{{.*}}pp-pragma-pound.check.c"{{$}}
// CHECK-NEXT: {{^}}#pragma p{{$}}
// CHECK-NEXT: {{^}} # define X 1{{$}}
// CHECK-NEXT: {{^}}int X;{{$}}
// CHECK-NEXT: {{^}}x {{$}}
// CHECK-NEXT: {{^}}# 10{{$}}
// CHECK-NEXT: {{^}}#pragma p{{$}}
// CHECK-NEXT: {{^}}# 10{{$}}
// CHECK-NEXT: {{^}} # y{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
