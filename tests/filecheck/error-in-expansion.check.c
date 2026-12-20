// RUN: { ! %subc -Xsubc-token-stream -c %s 2>&1; } | %filecheck %s

#define ADD(a, b)  (a + b)
#define FOO(a)     ADD(a, "\xNN")

;FOO("\xTT")
//CHECK:      {{.*}}.c:[[@LINE-1]]:7: error: \x used with no following hex digits in string literal
//CHECK-NEXT: {{^}};FOO("\xTT"){{$}}
//CHECK-NEXT: {{^}}      ^~{{$}}

// The second error is in FOO's body; its step through ADD as an argument adds no note.
//CHECK-NEXT: {{.*}}.c:[[@LINE-6]]:2: error: \x used with no following hex digits in string literal
//CHECK-NEXT: {{^}};FOO("\xTT"){{$}}
//CHECK-NEXT: {{^}} ^~~{{$}}
//CHECK-NEXT: {{.*}}.c:[[@LINE-11]]:28: note: expanded from macro 'FOO'
//CHECK-NEXT: {{^}}#define FOO(a)     ADD(a, "\xNN"){{$}}
//CHECK-NEXT: {{^}}                           ^~{{$}}
//CHECK-NOT: {{.}}
