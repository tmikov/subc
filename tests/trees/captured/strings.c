typedef char Six[6];
char string_initializer[6] = ("abc");
char string_braces[4] = {"abc"};
Six string_typedef = {"xy"};
char *string_literal = (char[]){("ab")};
int array_literal[2] = ((int[2]){1, 2});
int *pointer_literal = (int[2]){5, 6};
void shadowing(void) { typedef char Six[3]; Six text = "ab"; }
Six after_shadowing = "abc";
char string_selected[] = _Generic(0, int: __extension__ "abc");
int array_selected[2] = __builtin_choose_expr(1, __extension__(int[2]){1, 2}, 0);
__typeof__("abc") string_typeof = "abc";
typedef const char Character;
Character string_element[] = "abc";
typedef Character Four[4];
Four string_const = "ab";
const __typeof__("abc") string_const_typeof = "abc";
__typeof__(char) string_of_typeof[4] = "abc";
