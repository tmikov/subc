// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The undeclared identifiers in the items of a brace-enclosed list in an index of a
// `__builtin_offsetof`: Clang reports those of an item before it reads the next one.
// clang-format off
int counter;
int number;
struct T { int a[9]; };
struct P { int x, y; };
// Each item is a place of its own.
int one = __builtin_offsetof(struct T, a[(int){countr}]);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:48: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:47: error: initializer element is not a compile-time constant{{$}}
int afterOne = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
int two = __builtin_offsetof(struct T, a[((int[]){countr, numbr, (1 = 2)})[0]]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-13]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:59: error: use of undeclared identifier 'numbr'; did you mean 'number'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:5: note: 'number' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:69: error: expression is not assignable{{$}}
int nested = __builtin_offsetof(struct T, a[((int[2][2]){{countr}, {numbr, (1 = 2)}})[0][0]]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-19]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:69: error: use of undeclared identifier 'numbr'; did you mean 'number'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:5: note: 'number' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:79: error: expression is not assignable{{$}}
int member = __builtin_offsetof(struct T, a[((struct P){.x = countr, .y = (1 = 2)}).x]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-25]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:78: error: expression is not assignable{{$}}
int element = __builtin_offsetof(struct T, a[((int[4]){[1] = countr, [2] = (1 = 2)})[1]]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: error: use of undeclared identifier 'countr'; did you mean 'counter'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:5: note: 'counter' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:79: error: expression is not assignable{{$}}
int unlike = __builtin_offsetof(struct T, a[(int){zzzzzzzz}]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: use of undeclared identifier 'zzzzzzzz'{{$}}
int afterUnlike = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: expression is not assignable{{$}}
// An item that is wrong for its own reason leaves what waits in it to the end of the unit.
int wrong = __builtin_offsetof(struct T, a[((int[4]){[number] = countr, (1 = 2)})[1]]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: expression is not an integer constant expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:76: error: expression is not assignable{{$}}
int last = (1 = 2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: expression is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:65: error: use of undeclared identifier 'countr'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
