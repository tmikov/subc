// RUN: %subc -DFOO -DBAR= -DBAZ=x+1 '-DF(a)=[a]' -E %s | %filecheck %s

// -DFOO defines FOO as 1, -DBAR= defines BAR as empty.
[FOO] [BAR] [BAZ] F(2)
// CHECK: {{^}}[1] [] [x+1] [2]{{$}}
