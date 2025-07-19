// RUN: { ! %subc -c %s 2>&1; } | %filecheck %s

#define ADD(a, b)  (a + b)
#define FOO(a)     ADD(a, "\xNN")

;FOO("\xTT")
//CHECK:      {{.*}}.c:[[@LINE-1]]:7: error: \x used with no following hex digits in string literal
//CHECK-NEXT: ;FOO("\xTT")
//CHECK-NEXT:       ^~~

//CHECK-NEXT: {{.*}}.c:[[@LINE-7]]:28: error: \x used with no following hex digits in string literal
//CHECK-NEXT: #define FOO(a)     ADD(a, "\xNN")
//CHECK-NEXT:                            ^~~
