// RUN: { echo BEGIN; %subc -E %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A # made by a macro that is the first token of the output has no earlier line to be kept
// on: a space is printed before it, so that it is not in the first column, where a reader of
// preprocessed text takes it for a directive.
#define HASH #
HASH define X 1
int X;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 7 "{{.*}}pp-output-pound-first.check.c"{{$}}
// CHECK-NEXT: {{^}} # define X 1{{$}}
// CHECK-NEXT: {{^}}int X;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
