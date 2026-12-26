// RUN: { echo BEGIN; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// After an index of an array designator with an error that leaves an expression, the parse goes on
// as in Clang: a missing ']' is reported with its note, then a missing '=' and value. After one
// that leaves nothing, it skips to the ']' (braces in it as a unit) but not past the '}' of its
// list, nor past a ';'. The declarations after it are parsed, their own errors reported. (Clang
// skips past the '}', in c_5 and c_7 to the end of the file.)
// clang-format off
int c_1[] = { [1 = 2 };
int bad_1 = &1;
int c_2[2] = { [0] [1 = 2 , 3};
int bad_2 = &2;
int c_3[] = { [1 = 2 ; };
int bad_3 = &3;
int c_4[] = { [1 = 2 {3} ] = 4, [1 = 2 };
int bad_4 = &4;
int c_5[] = { [1[1] };
int bad_5 = &5;
int c_6[] = { [1[1] ; };
int bad_6 = &6;
int c_7[] = { [1[1] {3} ] = 4, [1[1] };
int bad_7 = &7;
// clang-format on

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:9:18: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:9:22: error: expected ']'
// CHECK-NEXT: {{.*}}.c:9:15: note: to match this '['
// CHECK-NEXT: {{.*}}.c:9:22: warning: use of GNU 'missing =' extension in designator
// CHECK-NEXT: {{.*}}.c:9:22: error: expected expression
// CHECK-NEXT: {{.*}}.c:10:13: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:11:23: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:11:27: error: expected ']'
// CHECK-NEXT: {{.*}}.c:11:20: note: to match this '['
// CHECK-NEXT: {{.*}}.c:11:30: error: expected '=' or another designator
// CHECK-NEXT: {{.*}}.c:12:13: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:13:18: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:13:22: error: expected ']'
// CHECK-NEXT: {{.*}}.c:13:15: note: to match this '['
// CHECK-NEXT: {{.*}}.c:13:22: warning: use of GNU 'missing =' extension in designator
// CHECK-NEXT: {{.*}}.c:13:22: error: expected expression
// CHECK-NEXT: {{.*}}.c:14:13: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:15:18: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:15:22: error: expected ']'
// CHECK-NEXT: {{.*}}.c:15:15: note: to match this '['
// CHECK-NEXT: {{.*}}.c:15:36: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:15:40: error: expected ']'
// CHECK-NEXT: {{.*}}.c:15:33: note: to match this '['
// CHECK-NEXT: {{.*}}.c:15:40: warning: use of GNU 'missing =' extension in designator
// CHECK-NEXT: {{.*}}.c:15:40: error: expected expression
// CHECK-NEXT: {{.*}}.c:16:13: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:17:17: error: subscripted value is not an array, pointer, or vector
// CHECK-NEXT: {{.*}}.c:18:13: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:19:17: error: subscripted value is not an array, pointer, or vector
// CHECK-NEXT: {{.*}}.c:20:13: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:21:17: error: subscripted value is not an array, pointer, or vector
// CHECK-NEXT: {{.*}}.c:22:13: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{^}}END{{$}}
