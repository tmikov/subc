// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; echo END; } | %filecheck %s

// An anonymous structure, union or enumeration that a typedef's specifiers define is named after
// the first typedef of its exact type, as Clang 18 names it: `struct J`; one that is qualified,
// under a pointer or an array keeps its place as its name.
// clang-format off
typedef struct { int a; } J; typedef struct { int a; } J;
typedef struct { int a; } K, K2; typedef int K2;
typedef const struct { int a; } C; typedef int C;
typedef struct { int a; } *P; typedef int *P;
typedef enum { EA } E; typedef long E;
typedef union { int a; } U; typedef long U;
typedef struct { int a; } A1[2]; typedef int A1;
typedef struct { int a; } __attribute__((aligned(8))) AL; typedef int AL;
typedef struct { int a; } AL2 __attribute__((aligned(8))); typedef int AL2;
struct S0 { int x; }; typedef struct S0 S0; typedef int S0;
typedef struct { int a; } X; typedef X Y; typedef int Y;
typedef struct { int a; } Z; typedef const Z CZ; typedef int CZ;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:7:56: error: typedef redefinition with different types ('struct J' vs 'struct J')
// CHECK-NEXT: {{.*}}.c:7:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:8:46: error: typedef redefinition with different types ('int' vs 'struct K')
// CHECK-NEXT: {{.*}}.c:8:30: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:9:48: error: typedef redefinition with different types ('int' vs 'const struct (unnamed struct at {{.*}}:9:15)')
// CHECK-NEXT: {{.*}}.c:9:33: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:10:44: error: typedef redefinition with different types ('int *' vs 'struct (unnamed struct at {{.*}}:10:9) *')
// CHECK-NEXT: {{.*}}.c:10:28: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:11:37: error: typedef redefinition with different types ('long' vs 'enum E')
// CHECK-NEXT: {{.*}}.c:11:21: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:12:42: error: typedef redefinition with different types ('long' vs 'union U')
// CHECK-NEXT: {{.*}}.c:12:26: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:46: error: typedef redefinition with different types ('int' vs 'struct (unnamed struct at {{.*}}:13:9)[2]')
// CHECK-NEXT: {{.*}}.c:13:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:14:71: error: typedef redefinition with different types ('int' vs 'struct AL')
// CHECK-NEXT: {{.*}}.c:14:55: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:72: error: typedef redefinition with different types ('int' vs 'struct AL2')
// CHECK-NEXT: {{.*}}.c:15:27: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:57: error: typedef redefinition with different types ('int' vs 'struct S0')
// CHECK-NEXT: {{.*}}.c:16:41: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:55: error: typedef redefinition with different types ('int' vs 'X')
// CHECK-NEXT: {{.*}}.c:17:40: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:62: error: typedef redefinition with different types ('int' vs 'const Z')
// CHECK-NEXT: {{.*}}.c:18:46: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
