// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// The alignment of an expression (`__alignof__ e`, `_Alignof(e)`): of an object or a member, its
// declaration's (raised or lowered by `aligned`, raised by `_Alignas`, 1 in a packed record or for
// a packed member, at most what its offset allows), distinct from its type's; of any other
// expression, its type's. Shown by redeclaring typedefs of arrays of that size, on the four
// targets.
// clang-format off
int x __attribute__((aligned(32))); _Alignas(16) int y; char c __attribute__((aligned(2)));
int z __attribute__((aligned(1)));
struct P { char c; int i; } __attribute__((packed)) p;
struct Q { char c; int i __attribute__((aligned(8))); short s __attribute__((packed)); } q;
struct R { char c; _Alignas(16) int i; } r; struct P *pp; int arr[4] __attribute__((aligned(64)));
int arr2[5]; long double ld; typedef int A8 __attribute__((aligned(8))); A8 a8;
#pragma pack(1)
struct K { char c; int i; } k;
#pragma pack()
typedef char T1[__alignof__(x)]; typedef struct Z T1;
typedef char T2[_Alignof(x)]; typedef struct Z T2;
typedef char T3[__alignof__(y)]; typedef struct Z T3;
typedef char T4[__alignof__(c)]; typedef struct Z T4;
typedef char T5[__alignof__(z)]; typedef struct Z T5;
typedef char T6[__alignof__(p.i)]; typedef struct Z T6;
typedef char T7[__alignof__(q.i)]; typedef struct Z T7;
typedef char T8[__alignof__(q.s)]; typedef struct Z T8;
typedef char T9[__alignof__(r.i)]; typedef struct Z T9;
typedef char T10[__alignof__(pp->i)]; typedef struct Z T10;
typedef char T11[__alignof__(arr)]; typedef struct Z T11;
typedef char T12[__alignof__(arr[1])]; typedef struct Z T12;
typedef char T13[__alignof__(arr2)]; typedef struct Z T13;
typedef char T14[__alignof__(ld)]; typedef struct Z T14;
typedef char T15[__alignof__(a8)]; typedef struct Z T15;
typedef char T16[__alignof__((x))]; typedef struct Z T16;
typedef char T17[__alignof__(x + 0)]; typedef struct Z T17;
typedef char T18[__alignof__(*&x)]; typedef struct Z T18;
typedef char T19[__alignof__(k.i)]; typedef struct Z T19;
typedef char T20[__alignof__(int)]; typedef struct Z T20;
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:18:51: error: typedef redefinition with different types ('struct Z' vs 'char[32]')
// CHECK-NEXT: {{.*}}.c:18:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:17: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}.c:19:48: error: typedef redefinition with different types ('struct Z' vs 'char[32]')
// CHECK-NEXT: {{.*}}.c:19:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:51: error: typedef redefinition with different types ('struct Z' vs 'char[16]')
// CHECK-NEXT: {{.*}}.c:20:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:51: error: typedef redefinition with different types ('struct Z' vs 'char[2]')
// CHECK-NEXT: {{.*}}.c:21:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:51: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:22:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:53: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:23:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:53: error: typedef redefinition with different types ('struct Z' vs 'char[8]')
// CHECK-NEXT: {{.*}}.c:24:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:53: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:25:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:53: error: typedef redefinition with different types ('struct Z' vs 'char[16]')
// CHECK-NEXT: {{.*}}.c:26:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:56: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:27:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:54: error: typedef redefinition with different types ('struct Z' vs 'char[64]')
// CHECK-NEXT: {{.*}}.c:28:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:57: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:29:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:55: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:30:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:31:53: error: typedef redefinition with different types ('struct Z' vs 'char[16]')
// CHECK-NEXT: {{.*}}.c:31:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:32:53: error: typedef redefinition with different types ('struct Z' vs 'char[8]')
// CHECK-NEXT: {{.*}}.c:32:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:54: error: typedef redefinition with different types ('struct Z' vs 'char[32]')
// CHECK-NEXT: {{.*}}.c:33:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:56: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:34:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:54: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:35:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:36:54: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:36:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:54: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:37:14: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:18:51: error: typedef redefinition with different types ('struct Z' vs 'char[32]')
// CHECK-NEXT: {{.*}}.c:18:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:17: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}.c:19:48: error: typedef redefinition with different types ('struct Z' vs 'char[32]')
// CHECK-NEXT: {{.*}}.c:19:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:51: error: typedef redefinition with different types ('struct Z' vs 'char[16]')
// CHECK-NEXT: {{.*}}.c:20:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:51: error: typedef redefinition with different types ('struct Z' vs 'char[2]')
// CHECK-NEXT: {{.*}}.c:21:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:51: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:22:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:53: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:23:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:53: error: typedef redefinition with different types ('struct Z' vs 'char[8]')
// CHECK-NEXT: {{.*}}.c:24:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:53: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:25:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:53: error: typedef redefinition with different types ('struct Z' vs 'char[16]')
// CHECK-NEXT: {{.*}}.c:26:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:56: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:27:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:54: error: typedef redefinition with different types ('struct Z' vs 'char[64]')
// CHECK-NEXT: {{.*}}.c:28:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:57: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:29:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:55: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:30:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:31:53: error: typedef redefinition with different types ('struct Z' vs 'char[16]')
// CHECK-NEXT: {{.*}}.c:31:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:32:53: error: typedef redefinition with different types ('struct Z' vs 'char[8]')
// CHECK-NEXT: {{.*}}.c:32:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:54: error: typedef redefinition with different types ('struct Z' vs 'char[32]')
// CHECK-NEXT: {{.*}}.c:33:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:56: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:34:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:54: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:35:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:36:54: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:36:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:54: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:37:14: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:18:51: error: typedef redefinition with different types ('struct Z' vs 'char[32]')
// CHECK-NEXT: {{.*}}.c:18:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:17: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}.c:19:48: error: typedef redefinition with different types ('struct Z' vs 'char[32]')
// CHECK-NEXT: {{.*}}.c:19:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:51: error: typedef redefinition with different types ('struct Z' vs 'char[16]')
// CHECK-NEXT: {{.*}}.c:20:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:51: error: typedef redefinition with different types ('struct Z' vs 'char[2]')
// CHECK-NEXT: {{.*}}.c:21:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:51: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:22:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:53: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:23:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:53: error: typedef redefinition with different types ('struct Z' vs 'char[8]')
// CHECK-NEXT: {{.*}}.c:24:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:53: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:25:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:53: error: typedef redefinition with different types ('struct Z' vs 'char[16]')
// CHECK-NEXT: {{.*}}.c:26:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:56: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:27:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:54: error: typedef redefinition with different types ('struct Z' vs 'char[64]')
// CHECK-NEXT: {{.*}}.c:28:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:57: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:29:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:55: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:30:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:31:53: error: typedef redefinition with different types ('struct Z' vs 'char[8]')
// CHECK-NEXT: {{.*}}.c:31:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:32:53: error: typedef redefinition with different types ('struct Z' vs 'char[8]')
// CHECK-NEXT: {{.*}}.c:32:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:54: error: typedef redefinition with different types ('struct Z' vs 'char[32]')
// CHECK-NEXT: {{.*}}.c:33:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:56: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:34:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:54: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:35:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:36:54: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:36:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:54: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:37:14: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:18:51: error: typedef redefinition with different types ('struct Z' vs 'char[32]')
// CHECK-NEXT: {{.*}}.c:18:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:19:17: warning: '_Alignof' applied to an expression is a GNU extension
// CHECK-NEXT: {{.*}}.c:19:48: error: typedef redefinition with different types ('struct Z' vs 'char[32]')
// CHECK-NEXT: {{.*}}.c:19:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:20:51: error: typedef redefinition with different types ('struct Z' vs 'char[16]')
// CHECK-NEXT: {{.*}}.c:20:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:21:51: error: typedef redefinition with different types ('struct Z' vs 'char[2]')
// CHECK-NEXT: {{.*}}.c:21:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:22:51: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:22:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:53: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:23:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:24:53: error: typedef redefinition with different types ('struct Z' vs 'char[8]')
// CHECK-NEXT: {{.*}}.c:24:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:53: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:25:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:26:53: error: typedef redefinition with different types ('struct Z' vs 'char[16]')
// CHECK-NEXT: {{.*}}.c:26:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:56: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:27:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:28:54: error: typedef redefinition with different types ('struct Z' vs 'char[64]')
// CHECK-NEXT: {{.*}}.c:28:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:29:57: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:29:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:30:55: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:30:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:31:53: error: typedef redefinition with different types ('struct Z' vs 'char[16]')
// CHECK-NEXT: {{.*}}.c:31:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:32:53: error: typedef redefinition with different types ('struct Z' vs 'char[8]')
// CHECK-NEXT: {{.*}}.c:32:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:54: error: typedef redefinition with different types ('struct Z' vs 'char[32]')
// CHECK-NEXT: {{.*}}.c:33:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:34:56: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:34:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:54: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:35:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:36:54: error: typedef redefinition with different types ('struct Z' vs 'char[1]')
// CHECK-NEXT: {{.*}}.c:36:14: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:54: error: typedef redefinition with different types ('struct Z' vs 'char[4]')
// CHECK-NEXT: {{.*}}.c:37:14: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
