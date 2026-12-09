// RUN: %subc -E %s | %filecheck %s

// White space at the start of a line is kept in full, even when an empty macro expansion
// splits it into several white space tokens.
#define EMPTY
x
  EMPTY  y
// CHECK: {{^}}x{{$}}
// CHECK-NEXT: {{^}}    y{{$}}
