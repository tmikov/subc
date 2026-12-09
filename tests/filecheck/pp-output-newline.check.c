// RUN: { %subc -E %s; %subc -E %s; } | %filecheck %s

// The -E output ends with a new-line: the line marker that starts the second output is on a line
// of its own.
// CHECK: {{^}}# {{[0-9]+}} "{{.*}}pp-output-newline.check.c"{{$}}
// CHECK-NEXT: {{^}}last line{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}pp-output-newline.check.c"{{$}}
// CHECK-NEXT: {{^}}last line{{$}}
last line
