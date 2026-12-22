// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// Arrays from string literals: the size, too long, an exact fit without the NUL (silent), in
// braces, signed and unsigned characters, wide and Unicode literals into the target's wchar_t,
// char16_t and char32_t (per target), the errors of the mismatches at the name, arrays from
// expressions that are not lists, (GNU) from a compound literal of their type.
// clang-format off
char s1[] = "abc";
char s2[3] = "abc";
char s3[2] = "abc";
char s4[] = {"abc"};
char s5[] = {"abc", "d"};
char s6[] = {{"abc"}};
unsigned char s7[] = "abc";
signed char s8[] = "abc";
char s9[4] = "ab";
char s10[2][4] = {"abc", "def"};
char s11[][4] = {"abc", "defg"};
char s12[][4] = {"abc", "defgh"};
char s13[] = ("abc");
char s14[] = {'a', 'b', 'c'};
char s15[3] = {"abc"};
char s16[1] = "";
char s17[0] = "";
const char s18[] = "x";
char s19[] = (char[]){"a"};
char s20[] = u8"ab";
char s21[2] = {"ab", };
__WCHAR_TYPE__ w1[] = L"ab";
char w2[] = L"ab";
__WCHAR_TYPE__ w3[] = "ab";
__WCHAR_TYPE__ w4[] = u"x";
unsigned short u16[] = u"ab";
unsigned int u32[] = U"ab";
__WCHAR_TYPE__ w5[] = U"ab";
int w6[] = L"ab";
unsigned int w7[] = L"ab";
long w8[] = L"ab";
short w9[] = u"ab";
int w10[] = U"ab";
unsigned short u17[] = U"ab";
__WCHAR_TYPE__ w11[2] = L"abc";
int ia5[] = 1;
int ib5[2] = "ab";
int a1_6[2] = {1, 2};
int a13_6[2] = a1_6;
char *ps_6[] = {"a", "b"};
int *pa_6[] = {a1_6, &a1_6[1], 0};
char s_6[4] = 0;
int z_6[] = {0}, zz_6[] = (int[]){0};
__WCHAR_TYPE__ w1[] = {L"ab"};
__WCHAR_TYPE__ w2[3] = {L"ab", 1};
char c1[] = {L"ab"};
unsigned short u1[] = {u"ab"};
unsigned int u2[][3] = {U"ab", {U"cd"}};
struct W { __WCHAR_TYPE__ w[2]; } sw_q = {L"abc"};
int i1[] = {"ab"};
char c2[2][3] = {{"ab"}, "cd", "ef"};
char c3[] = {"ab" "cd"};
signed char c4[] = {"x"};
char c5[3] = {[0] = "ab"};
char *c6[] = {"a", "b", [5] = "c"};
char c7[] = {("ab")};
char c8[] = {{{"ab"}}};
typedef char T9[];
T9 t9a = "abc", t9b = "de";

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:10:14: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:12:21: warning: excess elements in char array initializer
// CHECK-NEXT: {{.*}}.c:13:15: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[4]'
// CHECK-NEXT: {{.*}}.c:13:14: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:13:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:19:25: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:30:6: error: initializing char array with wide string literal
// CHECK-NEXT: {{.*}}.c:31:16: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:32:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:35:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:37:14: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:38:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:39:7: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:40:5: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:41:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:42:25: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:43:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:44:5: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:46:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:49:6: error: array initializer must be an initializer list or string literal
// CHECK-NEXT: {{.*}}.c:51:16: error: redefinition of 'w1'
// CHECK-NEXT: {{.*}}.c:29:16: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:16: error: redefinition of 'w2' with a different type: 'int[3]' vs 'char[]'
// CHECK-NEXT: {{.*}}.c:30:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:14: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'int[3]'
// CHECK-NEXT: {{.*}}.c:53:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:56:43: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:57:13: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:57:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:58:32: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:61:21: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:61:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:64:15: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:64:16: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:64:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:10:14: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:12:21: warning: excess elements in char array initializer
// CHECK-NEXT: {{.*}}.c:13:15: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[4]'
// CHECK-NEXT: {{.*}}.c:13:14: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:13:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:19:25: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:24:10: warning: zero size arrays are an extension
// CHECK-NEXT: {{.*}}.c:26:6: warning: initialization of an array of type 'char[]' from a compound literal of type 'char[2]' is a GNU extension
// CHECK-NEXT: {{.*}}.c:30:6: error: initializing char array with wide string literal
// CHECK-NEXT: {{.*}}.c:31:16: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:32:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:35:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:37:14: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:38:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:39:7: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:40:5: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:41:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:42:25: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:43:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:44:5: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:46:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:49:6: error: array initializer must be an initializer list or string literal
// CHECK-NEXT: {{.*}}.c:50:18: warning: initialization of an array of type 'int[]' from a compound literal of type 'int[1]' is a GNU extension
// CHECK-NEXT: {{.*}}.c:51:16: error: redefinition of 'w1'
// CHECK-NEXT: {{.*}}.c:29:16: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:16: error: redefinition of 'w2' with a different type: 'int[3]' vs 'char[]'
// CHECK-NEXT: {{.*}}.c:30:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:14: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'int[3]'
// CHECK-NEXT: {{.*}}.c:53:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:56:43: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:57:13: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:57:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:58:32: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:61:21: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:61:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:64:15: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:64:16: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:64:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:10:14: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:12:21: warning: excess elements in char array initializer
// CHECK-NEXT: {{.*}}.c:13:15: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[4]'
// CHECK-NEXT: {{.*}}.c:13:14: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:13:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:19:25: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:30:6: error: initializing char array with wide string literal
// CHECK-NEXT: {{.*}}.c:31:16: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:32:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:36:5: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:38:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:39:7: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:40:5: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:41:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:42:25: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:43:5: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:44:5: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:46:5: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:49:6: error: array initializer must be an initializer list or string literal
// CHECK-NEXT: {{.*}}.c:51:16: error: redefinition of 'w1'
// CHECK-NEXT: {{.*}}.c:29:16: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:16: error: redefinition of 'w2' with a different type: 'unsigned int[3]' vs 'char[]'
// CHECK-NEXT: {{.*}}.c:30:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:14: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'unsigned int[3]'
// CHECK-NEXT: {{.*}}.c:53:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:56:43: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:57:13: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:57:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:58:32: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:61:21: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:61:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:64:15: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:64:16: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:64:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:10:14: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:12:21: warning: excess elements in char array initializer
// CHECK-NEXT: {{.*}}.c:13:15: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[4]'
// CHECK-NEXT: {{.*}}.c:13:14: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:13:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:19:25: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:30:6: error: initializing char array with wide string literal
// CHECK-NEXT: {{.*}}.c:31:16: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:32:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:35:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:37:14: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:38:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:39:7: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:40:5: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:41:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:42:25: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:43:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:44:5: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:46:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:49:6: error: array initializer must be an initializer list or string literal
// CHECK-NEXT: {{.*}}.c:51:16: error: redefinition of 'w1'
// CHECK-NEXT: {{.*}}.c:29:16: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:16: error: redefinition of 'w2' with a different type: 'int[3]' vs 'char[]'
// CHECK-NEXT: {{.*}}.c:30:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:14: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'int[3]'
// CHECK-NEXT: {{.*}}.c:53:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:56:43: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:57:13: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:57:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:58:32: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:61:21: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:61:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:64:15: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:64:16: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:64:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:10:14: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:12:21: warning: excess elements in char array initializer
// CHECK-NEXT: {{.*}}.c:13:15: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[4]'
// CHECK-NEXT: {{.*}}.c:13:14: warning: braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:13:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:19:25: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:30:6: error: initializing char array with wide string literal
// CHECK-NEXT: {{.*}}.c:31:16: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:32:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:35:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:37:14: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:38:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:39:7: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:40:5: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:41:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:42:25: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:43:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:44:5: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:46:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:49:6: error: array initializer must be an initializer list or string literal
// CHECK-NEXT: {{.*}}.c:51:16: error: redefinition of 'w1'
// CHECK-NEXT: {{.*}}.c:29:16: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:52:16: error: redefinition of 'w2' with a different type: 'int[3]' vs 'char[]'
// CHECK-NEXT: {{.*}}.c:30:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:14: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'int[3]'
// CHECK-NEXT: {{.*}}.c:53:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:56:43: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:57:13: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:57:13: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:58:32: warning: excess elements in array initializer
// CHECK-NEXT: {{.*}}.c:61:21: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:61:21: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:64:15: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}.c:64:16: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[3]'
// CHECK-NEXT: {{.*}}.c:64:14: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{^}}END{{$}}
