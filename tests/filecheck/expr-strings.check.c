// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// The types of string literals and character constants on each target: `char` arrays (also for
// `u8`), the target's `wchar_t`, `char16_t` and `char32_t`; adjacent literals joined; their size
// (shown by redeclaring typedefs and arrays of them).
// clang-format off
typedef __typeof__("ab") T1; typedef struct Z T1;
typedef __typeof__(L"ab") T2; typedef struct Z T2;
typedef __typeof__(u"ab") T3; typedef struct Z T3;
typedef __typeof__(U"ab") T4; typedef struct Z T4;
typedef __typeof__(u8"ab") T5; typedef struct Z T5;
typedef __typeof__("a" "b") T6; typedef struct Z T6;
typedef __typeof__(L"a" "b") T7; typedef struct Z T7;
typedef __typeof__(L'a') T8; typedef struct Z T8;
typedef __typeof__(u'a') T9; typedef struct Z T9;
typedef __typeof__(U'a') T10; typedef struct Z T10;
typedef __typeof__("abc"[1]) T11; typedef struct Z T11;
typedef __typeof__(*"abc") T12; typedef struct Z T12;
typedef __typeof__(&"abc") T13; typedef struct Z T13;
int k[sizeof "abc"];
int k[1];
int k2[sizeof L"abc"];
int k2[1];
int k3[sizeof u"\U0001F600"];
int k3[1];

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:7:47: error: typedef redefinition with different types ('struct Z' vs 'typeof ("ab")' (aka 'char[3]'))
// CHECK-NEXT: {{.*}}.c:7:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:8:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (L"ab")' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:8:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:9:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (u"ab")' (aka 'unsigned short[3]'))
// CHECK-NEXT: {{.*}}.c:9:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:10:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (U"ab")' (aka 'unsigned int[3]'))
// CHECK-NEXT: {{.*}}.c:10:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:11:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (u8"ab")' (aka 'char[3]'))
// CHECK-NEXT: {{.*}}.c:11:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:12:50: error: typedef redefinition with different types ('struct Z' vs 'typeof ("ab")' (aka 'char[3]'))
// CHECK-NEXT: {{.*}}.c:12:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:51: error: typedef redefinition with different types ('struct Z' vs 'typeof (L"ab")' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:13:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (L'a')' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:14:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (u'a')' (aka 'unsigned short'))
// CHECK-NEXT: {{.*}}.c:15:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (U'a')' (aka 'unsigned int'))
// CHECK-NEXT: {{.*}}.c:16:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:52: error: typedef redefinition with different types ('struct Z' vs 'typeof ("abc"[1])' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:17:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (*"abc")' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:18:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (&"abc")' (aka 'char (*)[4]'))
// CHECK-NEXT: {{.*}}.c:19:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:5: error: redefinition of 'k' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:20:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:5: error: redefinition of 'k2' with a different type: 'int[1]' vs 'int[16]'
// CHECK-NEXT: {{.*}}.c:22:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:5: error: redefinition of 'k3' with a different type: 'int[1]' vs 'int[6]'
// CHECK-NEXT: {{.*}}.c:24:5: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:7:47: error: typedef redefinition with different types ('struct Z' vs 'typeof ("ab")' (aka 'char[3]'))
// CHECK-NEXT: {{.*}}.c:7:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:8:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (L"ab")' (aka 'unsigned int[3]'))
// CHECK-NEXT: {{.*}}.c:8:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:9:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (u"ab")' (aka 'unsigned short[3]'))
// CHECK-NEXT: {{.*}}.c:9:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:10:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (U"ab")' (aka 'unsigned int[3]'))
// CHECK-NEXT: {{.*}}.c:10:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:11:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (u8"ab")' (aka 'char[3]'))
// CHECK-NEXT: {{.*}}.c:11:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:12:50: error: typedef redefinition with different types ('struct Z' vs 'typeof ("ab")' (aka 'char[3]'))
// CHECK-NEXT: {{.*}}.c:12:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:51: error: typedef redefinition with different types ('struct Z' vs 'typeof (L"ab")' (aka 'unsigned int[3]'))
// CHECK-NEXT: {{.*}}.c:13:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (L'a')' (aka 'unsigned int'))
// CHECK-NEXT: {{.*}}.c:14:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (u'a')' (aka 'unsigned short'))
// CHECK-NEXT: {{.*}}.c:15:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (U'a')' (aka 'unsigned int'))
// CHECK-NEXT: {{.*}}.c:16:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:52: error: typedef redefinition with different types ('struct Z' vs 'typeof ("abc"[1])' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:17:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (*"abc")' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:18:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (&"abc")' (aka 'char (*)[4]'))
// CHECK-NEXT: {{.*}}.c:19:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:5: error: redefinition of 'k' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:20:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:5: error: redefinition of 'k2' with a different type: 'int[1]' vs 'int[16]'
// CHECK-NEXT: {{.*}}.c:22:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:5: error: redefinition of 'k3' with a different type: 'int[1]' vs 'int[6]'
// CHECK-NEXT: {{.*}}.c:24:5: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:7:47: error: typedef redefinition with different types ('struct Z' vs 'typeof ("ab")' (aka 'char[3]'))
// CHECK-NEXT: {{.*}}.c:7:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:8:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (L"ab")' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:8:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:9:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (u"ab")' (aka 'unsigned short[3]'))
// CHECK-NEXT: {{.*}}.c:9:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:10:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (U"ab")' (aka 'unsigned int[3]'))
// CHECK-NEXT: {{.*}}.c:10:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:11:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (u8"ab")' (aka 'char[3]'))
// CHECK-NEXT: {{.*}}.c:11:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:12:50: error: typedef redefinition with different types ('struct Z' vs 'typeof ("ab")' (aka 'char[3]'))
// CHECK-NEXT: {{.*}}.c:12:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:51: error: typedef redefinition with different types ('struct Z' vs 'typeof (L"ab")' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:13:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (L'a')' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:14:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (u'a')' (aka 'unsigned short'))
// CHECK-NEXT: {{.*}}.c:15:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (U'a')' (aka 'unsigned int'))
// CHECK-NEXT: {{.*}}.c:16:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:52: error: typedef redefinition with different types ('struct Z' vs 'typeof ("abc"[1])' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:17:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (*"abc")' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:18:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (&"abc")' (aka 'char (*)[4]'))
// CHECK-NEXT: {{.*}}.c:19:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:5: error: redefinition of 'k' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:20:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:5: error: redefinition of 'k2' with a different type: 'int[1]' vs 'int[16]'
// CHECK-NEXT: {{.*}}.c:22:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:5: error: redefinition of 'k3' with a different type: 'int[1]' vs 'int[6]'
// CHECK-NEXT: {{.*}}.c:24:5: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:7:47: error: typedef redefinition with different types ('struct Z' vs 'typeof ("ab")' (aka 'char[3]'))
// CHECK-NEXT: {{.*}}.c:7:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:8:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (L"ab")' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:8:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:9:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (u"ab")' (aka 'unsigned short[3]'))
// CHECK-NEXT: {{.*}}.c:9:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:10:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (U"ab")' (aka 'unsigned int[3]'))
// CHECK-NEXT: {{.*}}.c:10:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:11:49: error: typedef redefinition with different types ('struct Z' vs 'typeof (u8"ab")' (aka 'char[3]'))
// CHECK-NEXT: {{.*}}.c:11:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:12:50: error: typedef redefinition with different types ('struct Z' vs 'typeof ("ab")' (aka 'char[3]'))
// CHECK-NEXT: {{.*}}.c:12:29: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:51: error: typedef redefinition with different types ('struct Z' vs 'typeof (L"ab")' (aka 'int[3]'))
// CHECK-NEXT: {{.*}}.c:13:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (L'a')' (aka 'int'))
// CHECK-NEXT: {{.*}}.c:14:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:47: error: typedef redefinition with different types ('struct Z' vs 'typeof (u'a')' (aka 'unsigned short'))
// CHECK-NEXT: {{.*}}.c:15:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:48: error: typedef redefinition with different types ('struct Z' vs 'typeof (U'a')' (aka 'unsigned int'))
// CHECK-NEXT: {{.*}}.c:16:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:52: error: typedef redefinition with different types ('struct Z' vs 'typeof ("abc"[1])' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:17:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (*"abc")' (aka 'char'))
// CHECK-NEXT: {{.*}}.c:18:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:50: error: typedef redefinition with different types ('struct Z' vs 'typeof (&"abc")' (aka 'char (*)[4]'))
// CHECK-NEXT: {{.*}}.c:19:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:5: error: redefinition of 'k' with a different type: 'int[1]' vs 'int[4]'
// CHECK-NEXT: {{.*}}.c:20:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:5: error: redefinition of 'k2' with a different type: 'int[1]' vs 'int[16]'
// CHECK-NEXT: {{.*}}.c:22:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:5: error: redefinition of 'k3' with a different type: 'int[1]' vs 'int[6]'
// CHECK-NEXT: {{.*}}.c:24:5: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
