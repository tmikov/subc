// RUN: { echo BEGIN; %subc -fsyntax-only --target=x86_64-linux-gnu %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// A string pointer plus a character constant: Clang's warning names 'char' for a constant of
// any prefix whose value fits an unsigned char, the constant's own type otherwise.
// clang-format off
const char *cp;
int a1 = sizeof(cp + 'a');
int a2 = sizeof(cp + L'a');
int a3 = sizeof(cp + u'a');
int a4 = sizeof(cp + U'a');
int a5 = sizeof(cp + L'\xff');
int a6 = sizeof(cp + '\xff');
int a7 = sizeof(cp + L'\u0400');
int a8 = sizeof(cp + u'\u0400');
int a9 = sizeof(cp + U'\U00010000');
// clang-format on

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:7:20: warning: adding 'char' to a string pointer does not append to the string
// CHECK-NEXT: {{.*}}.c:7:20: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:8:20: warning: adding 'char' to a string pointer does not append to the string
// CHECK-NEXT: {{.*}}.c:8:20: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:9:20: warning: adding 'char' to a string pointer does not append to the string
// CHECK-NEXT: {{.*}}.c:9:20: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:10:20: warning: adding 'char' to a string pointer does not append to the string
// CHECK-NEXT: {{.*}}.c:10:20: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:11:20: warning: adding 'char' to a string pointer does not append to the string
// CHECK-NEXT: {{.*}}.c:11:20: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:12:20: warning: adding 'int' to a string pointer does not append to the string
// CHECK-NEXT: {{.*}}.c:12:20: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:13:20: warning: adding 'int' to a string pointer does not append to the string
// CHECK-NEXT: {{.*}}.c:13:20: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:14:20: warning: adding 'unsigned short' to a string pointer does not append to the string
// CHECK-NEXT: {{.*}}.c:14:20: note: use array indexing to silence this warning
// CHECK-NEXT: {{.*}}.c:15:20: warning: adding 'unsigned int' to a string pointer does not append to the string
// CHECK-NEXT: {{.*}}.c:15:20: note: use array indexing to silence this warning
// CHECK-NEXT: {{^}}END{{$}}
