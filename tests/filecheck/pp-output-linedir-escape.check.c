// RUN: %subc -E %s | %filecheck %s
// RUN: %subc -E %s > %t && %subc -E %t | %filecheck %s

// A file name in a line marker is printed as a string literal: `"` and `\` are escaped, so the
// marker reads back as the same name. The second RUN line reads the output back.
#line 100 "a\"b\\c"
x
// CHECK: {{^}}# 100 "a\"b\\c"{{$}}
// CHECK-NEXT: {{^}}x{{$}}
