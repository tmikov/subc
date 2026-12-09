// RUN: %subc -E %s | %filecheck %s
// RUN: %subc -E %s > %t && %subc -E %t | %filecheck %s

// A '#' produced by a macro is not a directive (C11 6.10.3.4p3), but printed first on a line,
// even after white space, it would start one when the output is read back. -E keeps it on the
// previous output line, and the rest of its line follows after a line marker. The second RUN
// line reads the output back, which must give the same tokens, without errors (the line
// numbers are checked by pp-output-pound-lines.check.c).
// clang-format off

#define F(x) x
#define H #
#define DH %:
#define obj # x ## y #
first
obj
  obj
H
F
H
DH x
F(##) y
F(%:%:)
last
// CHECK: {{^}}first #{{$}}
// CHECK: {{^}} xy # #{{$}}
// CHECK: {{^}} xy # #{{$}}
// CHECK: {{^}}F # %:{{$}}
// CHECK: {{^}} x{{$}}
// A '##' first on a line is not a directive.
// CHECK-NEXT: {{^}}## y{{$}}
// CHECK-NEXT: {{^}}%:%:{{$}}
// CHECK-NEXT: {{^}}last{{$}}
