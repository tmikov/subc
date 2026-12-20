// RUN: { ! %subc -Xsubc-token-stream -c %s 2>&1; } | %filecheck %s

// A pasted token passed to another macro.
#define NUM(s) 12 ## s
#define WRAP(x) x
int n = WRAP(NUM(zz));
// CHECK: {{.*}}.c:[[@LINE-1]]:14: error: invalid integer constant
// CHECK-NEXT: {{^}}int n = WRAP(NUM(zz));{{$}}
// CHECK-NEXT: {{^}}             ^~~{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-6]]:19: note: expanded from macro 'NUM'
// CHECK-NEXT: {{^}}#define NUM(s) 12 ## s{{$}}
// CHECK-NEXT: {{^}}                  ^{{$}}
// CHECK-NEXT: <scratch space>:{{[0-9]+}}:1: note: expanded from here
// CHECK-NEXT: {{^}}12zz{{$}}
// CHECK-NEXT: {{^}}^~~{{$}}

// A stringified token.
#define S(x) #x
char *s = S(\q);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:11: error: unknown escape sequence '\q' in string literal
// CHECK-NEXT: {{^}}char *s = S(\q);{{$}}
// CHECK-NEXT: {{^}}          ^{{$}}
// CHECK-NEXT: {{.*}}.c:[[@LINE-5]]:14: note: expanded from macro 'S'
// CHECK-NEXT: {{^}}#define S(x) #x{{$}}
// CHECK-NEXT: {{^}}             ^{{$}}
// CHECK-NEXT: <scratch space>:{{[0-9]+}}:2: note: expanded from here
// CHECK-NEXT: {{^}}"\q"{{$}}
// CHECK-NEXT: {{^}} ^~{{$}}
// CHECK-NOT: expanded from
