typedef char Six[6];
char string_initializer[6] = ("abc");
char string_braces[4] = {"abc"};
Six string_typedef = {"xy"};
char *string_literal = (char[]){("ab")};
int array_literal[2] = ((int[2]){1, 2});
int *pointer_literal = (int[2]){5, 6};
void shadowing(void) { typedef char Six[3]; Six text = "ab"; }
Six after_shadowing = "abc";
