// RUN: { ! %subc %s 2>&1; } | %filecheck %s

#define FOO 1
#define FOO 1
#define FOO 2
// CHECK:      {{.*}}.c:[[@LINE-1]]:9: warning: 'FOO' macro redefined
// CHECK-NEXT: #define FOO 2
// CHECK-NEXT:         ^
// CHECK-NEXT: {{.*}}.c:[[@LINE-5]]:9: note: previous definition is here
// CHECK-NEXT: #define FOO 1
// CHECK-NEXT:         ^

#define BAR 1
#define BAR(x) x
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:9: warning: 'BAR' macro redefined
// CHECK-NEXT: #define BAR(x) x
// CHECK-NEXT:         ^
// CHECK-NEXT: {{.*}}.c:[[@LINE-5]]:9: note: previous definition is here
// CHECK-NEXT: #define BAR 1
// CHECK-NEXT:         ^

#define BAZ(a,  b)   a   +   b
#define BAZ(a,b)   a + b

"\xT" // Force an error
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:2: error: \x used with no following hex digits in string literal
// CHECK-NEXT: "\xT" // Force an error
// CHECK-NEXT:  ^~~
