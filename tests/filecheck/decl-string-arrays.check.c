// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic-errors; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// Arrays initialized by a string literal: an array of unknown bound completed by it (shown by
// redeclaring the arrays); a string longer than a known bound (`initializer-string for char
// array is too long`), an exact fit without the NUL silent; the encodings each element type
// takes on each target (narrow into character types, `L` into types compatible with wchar_t,
// `u` and `U` with char16_t and char32_t) and Clang's errors for the others; any other
// initializer that is not brace-enclosed is an error.
// clang-format off
char s1[] = "abc"; char s1[4];
char s2[3] = "abc";
char s3[2] = "abc";
unsigned char s7[] = "abc"; unsigned char s7[4];
signed char s8[] = "abc"; signed char s8[4];
char s9[4] = "ab";
char s13[] = ("abc"); char s13[4];
char s16[1] = "";
const char s18[] = "x"; const char s18[2];
char s20[] = u8"ab"; char s20[3];
char s21[] = "a" "bc"; char s21[4];
extern char s22[]; char s22[] = "abcd"; char s22[5];
typedef char CA[]; CA ca = "ab"; char ca[3];
__WCHAR_TYPE__ w1[] = L"ab"; __WCHAR_TYPE__ w1[3];
char w2[] = L"ab";
__WCHAR_TYPE__ w3[] = "ab";
__WCHAR_TYPE__ w4[] = u"x";
unsigned short u16[] = u"ab"; unsigned short u16[3];
unsigned int u32[] = U"ab"; unsigned int u32[3];
__WCHAR_TYPE__ w5[] = U"ab";
int w6[] = L"ab";
unsigned int w7[] = L"ab";
long w8[] = L"ab";
short w9[] = u"ab";
int w10[] = U"ab";
unsigned short u17[] = U"ab";
__WCHAR_TYPE__ w11[2] = L"abc";
int ia[] = 1;
int ib[2] = "ab";
char s31[2][3] = "ab";
int k[] = (1, "ab");
char c4[4] = 0;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:12:14: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:24:6: error: initializing char array with wide string literal
// CHECK-NEXT: {{.*}}.c:25:16: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:26:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:29:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:31:14: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:32:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:33:7: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:34:5: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:35:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:36:25: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:37:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:38:5: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:39:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:40:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:40:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:41:6: error: array initializer must be an initializer list or string literal
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:12:14: error: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:24:6: error: initializing char array with wide string literal
// CHECK-NEXT: {{.*}}.c:25:16: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:26:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:29:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:31:14: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:32:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:33:7: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:34:5: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:35:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:36:25: error: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:37:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:38:5: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:39:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:40:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:40:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:41:6: error: array initializer must be an initializer list or string literal
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:12:14: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:24:6: error: initializing char array with wide string literal
// CHECK-NEXT: {{.*}}.c:25:16: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:26:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:30:5: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:32:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:33:7: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:34:5: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:35:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:36:25: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:37:5: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:38:5: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:39:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:40:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:40:5: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:41:6: error: array initializer must be an initializer list or string literal
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:12:14: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:24:6: error: initializing char array with wide string literal
// CHECK-NEXT: {{.*}}.c:25:16: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:26:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:29:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:31:14: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:32:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:33:7: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:34:5: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:35:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:36:25: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:37:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:38:5: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:39:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:40:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:40:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:41:6: error: array initializer must be an initializer list or string literal
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:12:14: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:24:6: error: initializing char array with wide string literal
// CHECK-NEXT: {{.*}}.c:25:16: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:26:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:29:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:31:14: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:32:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:33:7: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:34:5: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:35:16: error: initializing wide char array with incompatible wide string literal
// CHECK-NEXT: {{.*}}.c:36:25: warning: initializer-string for char array is too long
// CHECK-NEXT: {{.*}}.c:37:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:38:5: error: initializing wide char array with non-wide string literal
// CHECK-NEXT: {{.*}}.c:39:6: error: array initializer must be an initializer list
// CHECK-NEXT: {{.*}}.c:40:12: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:40:5: error: array initializer must be an initializer list or wide string literal
// CHECK-NEXT: {{.*}}.c:41:6: error: array initializer must be an initializer list or string literal
// CHECK-NEXT: {{^}}END{{$}}
