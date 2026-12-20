// RUN: { ! %subc -Xsubc-token-stream %s 2>&1; } | %filecheck %s

// The digit sequence of #line is decimal even with leading zeros (C11 6.10.4p3).

#line 010
"\xG";
// CHECK: {{.*}}.c:10:2: error: \x used with no following hex digits

#line 09
"\xH";
// CHECK: {{.*}}.c:9:2: error: \x used with no following hex digits

#line 2147483647 "max.c"
"\xI";
// CHECK: max.c:2147483647:2: error: \x used with no following hex digits

# 0012 "marker.c"
"\xJ";
// CHECK: marker.c:12:2: error: \x used with no following hex digits
