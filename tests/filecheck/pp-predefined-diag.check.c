// RUN: { ! %subc -E %s 2>&1; } | %filecheck %s
#line __FILE__
#define M __FILE__
#line M

// A diagnostic at the token of a predefined macro: the first line is at the name where it was
// written, highlighted as a macro name, and the token adds the note "expanded from here" at its
// text in scratch space. Through the object-like macro M, the note of M comes before it. The
// directives print nothing, so the whole output is the two diagnostics.
// CHECK-NOT: {{^}}
// CHECK: {{^}}{{.*}}/pp-predefined-diag.check.c:2:7: error: invalid line directive: expected integer{{$}}
// CHECK-NEXT: {{^}}#line __FILE__{{$}}
// CHECK-NEXT: {{^}}      ^~~~~~~~{{$}}
// CHECK-NEXT: {{^}}<scratch space>:{{[0-9]+}}:1: note: expanded from here{{$}}
// CHECK-NEXT: {{^}}"{{.*}}/pp-predefined-diag.check.c"{{$}}
// CHECK-NEXT: {{^}}^{{$}}
// CHECK-NEXT: {{^}}{{.*}}/pp-predefined-diag.check.c:4:7: error: invalid line directive: expected integer{{$}}
// CHECK-NEXT: {{^}}#line M{{$}}
// CHECK-NEXT: {{^}}      ^{{$}}
// CHECK-NEXT: {{^}}{{.*}}/pp-predefined-diag.check.c:3:11: note: expanded from macro 'M'{{$}}
// CHECK-NEXT: {{^}}#define M __FILE__{{$}}
// CHECK-NEXT: {{^}}          ^{{$}}
// CHECK-NEXT: {{^}}<scratch space>:{{[0-9]+}}:1: note: expanded from here{{$}}
// CHECK-NEXT: {{^}}"{{.*}}/pp-predefined-diag.check.c"{{$}}
// CHECK-NEXT: {{^}}^{{$}}
// CHECK-NOT: {{^}}
