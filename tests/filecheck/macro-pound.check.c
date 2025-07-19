// RUN: { ! %subc %s 2>&1; } | %filecheck %s

#define FOO ##
// CHECK: {{.*}}.c:[[@LINE-1]]:13: error: '##' cannot appear at start of macro expansion
// CHECK-NEXT: #define FOO ##
// CHECK-NEXT:             ^
#define FOO 1 ##
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:15: error: '##' cannot appear at end of macro expansion
// CHECK-NEXT: #define FOO 1 ##
// CHECK-NEXT:               ^
#define BAR(x, x)
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:16: error: duplicated macro parameter name 'x'
// CHECK-NEXT: #define BAR(x, x)
// CHECK-NEXT:                ^
#define BAZ(x)  #
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:17: error: '#' must be followed by a macro parameter
// CHECK-NEXT: #define BAZ(x)  #
// CHECK-NEXT:                 ^
#define BAZ(x)  # y
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:17: error: '#' must be followed by a macro parameter
// CHECK-NEXT: #define BAZ(x)  # y
// CHECK-NEXT:                 ^~
#define BAZ(x)  # x
