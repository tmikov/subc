// RUN: { ! %subc -E %s 2>&1; } | %filecheck %s
#define BAD x
#line BAD
__LINE__
#define N 100
#define NAME "foo.c"
#line N NAME
__LINE__ __FILE__
#define BOTH 200 "bar.c"
#line BOTH
__LINE__ __FILE__
#define LN __LINE__
#line LN
__LINE__ __FILE__

// The operands of #line are macro-expanded: the number and the name from two macros, both
// from one macro, and the number from __LINE__ through a macro (the line of the directive, 202,
// numbers the line after it). -E prints a line marker where the file name changes or the line
// numbers go back. An operand that expands to something else is an error at the macro name,
// with the note of the macro; the directive has no effect. The diagnostic is on stderr, which
// is not buffered, so it comes before the output.
// CHECK-NOT: {{^}}
// CHECK: {{^}}{{.*}}/pp-line-macros.check.c:3:7: error: invalid line directive: expected integer{{$}}
// CHECK-NEXT: {{^}}#line BAD{{$}}
// CHECK-NEXT: {{^}}      ^~~{{$}}
// CHECK-NEXT: {{^}}{{.*}}/pp-line-macros.check.c:2:13: note: expanded from macro 'BAD'{{$}}
// CHECK-NEXT: {{^}}#define BAD x{{$}}
// CHECK-NEXT: {{^}}            ^{{$}}
// CHECK-NEXT: {{^}}# 4 "{{.*}}/pp-line-macros.check.c"{{$}}
// CHECK-NEXT: {{^}}4{{$}}
// CHECK-NEXT: {{^}}# 100 "foo.c"{{$}}
// CHECK-NEXT: {{^}}100 "foo.c"{{$}}
// CHECK-NEXT: {{^}}# 200 "bar.c"{{$}}
// CHECK-NEXT: {{^}}200 "bar.c"{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}202 "bar.c"{{$}}
// CHECK-NOT: {{^}}
