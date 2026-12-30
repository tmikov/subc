// RUN: { ! %subc -pedantic -fsyntax-only --target=x86_64-linux-gnu %s 2>&1; } | grep -E 'error:|warning:' | %filecheck %s

// A string literal and a compound literal initialize an array as well where `_Generic` or
// `__builtin_choose_expr` selects them, or after `__extension__`.

// CHECK-NOT: {{error|warning}}
char generic[] = _Generic(0, int: ("abc"), default: 1);
char chosen[4] = (__builtin_choose_expr(1, "abc", 2));
char extension[] = __extension__ "ab";
char list[2][4] = {_Generic(0, int: "abc"), {__builtin_choose_expr(0, 1, "ab")}};
char braces[] = {_Generic(0, int: "abc")};
int wide[] = _Generic(0, int: L"ab");
struct S { char text[4]; int n; } s = {_Generic(0, int: "abc"), 1};
struct S designated = {.text = __extension__ "xy"};
_Static_assert(sizeof generic == 4 && sizeof extension == 3 && sizeof wide == 12, "");

void in_body(int i) {
  char local[] = _Generic(i, int: "abc", default: "d");
  static char fixed[] = __builtin_choose_expr(1, "abc", "d");
  char *literal = (char[]){_Generic(0, int: "abc")};
  _Static_assert(sizeof local == 4, "");
}

char shorter[2] = __extension__ "abc";
// CHECK: {{.*}}.c:[[@LINE-1]]:19: warning: initializer-string for char array is too long
int narrow[] = _Generic(0, int: "ab");
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:5: error: initializing wide char array with non-wide string literal
char from_wide[] = __extension__ L"ab";
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:6: error: initializing char array with wide string literal
int array[2] = _Generic(0, int: (int[2]){1, 2});
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:5: warning: initialization of an array of type 'int[2]' from a compound literal of type 'int[2]' is a GNU extension
int unknown[] = __builtin_choose_expr(1, (int[3]){1}, 0);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:5: warning: initialization of an array of type 'int[]' from a compound literal of type 'int[3]' is a GNU extension
_Static_assert(sizeof unknown == 12, "");
int other[3] = __extension__(int[2]){1, 2};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:5: error: cannot initialize array of type 'int[3]' with array of type 'int[2]'
char object[] = _Generic(0, int: generic);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:6: error: array initializer must be an initializer list or string literal
// CHECK-NOT: {{error|warning}}
