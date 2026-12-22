// RUN: { echo BEGIN; %subc -fsyntax-only --target=x86_64-linux-gnu %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// An index of an array designator with an error skips to its ']' (braces in it as a unit) but
// not past the '}' of its list, nor past a ';': the declarations after it are parsed, their own
// errors reported. (Clang
// keeps a recovery expression for an index whose operator is invalid, and goes on to report the
// missing ']' at the '}' with its note, then the missing '=' and value, before the same
// declarations.)
// clang-format off
int c_1[] = { [1 = 2 };
int bad_1 = &1;
int c_2[2] = { [0] [1 = 2 , 3};
int bad_2 = &2;
int c_3[] = { [1 = 2 ; };
int bad_3 = &3;
int c_4[] = { [1 = 2 {3} ] = 4, [1 = 2 };
int bad_4 = &4;
// clang-format on

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:10:18: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:11:13: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:12:23: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:13:13: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:14:18: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:15:13: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{.*}}.c:16:18: error: expression is not assignable
// CHECK-NEXT: {{.*}}.c:17:13: error: cannot take the address of an rvalue of type 'int'
// CHECK-NEXT: {{^}}END{{$}}
