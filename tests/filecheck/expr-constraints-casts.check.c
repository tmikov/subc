// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// Casts between pointers and integers of another size (`cast to smaller integer type 'int' from
// 'int *'`, `cast to 'int *' from smaller integer type 'int'`, not from a constant, `_Bool` or an
// enumeration), checked even where they are not evaluated, on the four targets.
// clang-format off
int *p; char c; int i; long l; _Bool b; void (*fp)(void); enum E { X } e; unsigned long long ull;
__int128 i128; void *v; struct S { int m; } s;
int k1 = sizeof((int)p);
int k2 = sizeof((char)p);
int k3 = sizeof((long)p);
int k4 = sizeof((_Bool)p);
int k5 = sizeof((int *)c);
int k6 = sizeof((int *)i);
int k7 = sizeof((int *)l);
int k8 = sizeof((int)fp);
int k9 = sizeof((void (*)(void))i);
int k10 = sizeof((enum E)p);
int k11 = sizeof((int *)e);
int k12 = sizeof((unsigned long long)p);
int k13 = sizeof((__int128)p);
int k14 = sizeof((int *)i128);
int k15 = sizeof((int *)b);
int k16 = sizeof((short)p);
int k17 = sizeof((int *)1234);
int k18 = sizeof((int)v);
int k19 = sizeof((void *)i);
int k20 = sizeof((struct S *)i);
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:9:17: warning: cast to smaller integer type 'int' from 'int *'
// CHECK-NEXT: {{.*}}.c:10:17: warning: cast to smaller integer type 'char' from 'int *'
// CHECK-NEXT: {{.*}}.c:13:17: warning: cast to 'int *' from smaller integer type 'char'
// CHECK-NEXT: {{.*}}.c:14:17: warning: cast to 'int *' from smaller integer type 'int'
// CHECK-NEXT: {{.*}}.c:16:17: warning: cast to smaller integer type 'int' from 'void (*)(void)'
// CHECK-NEXT: {{.*}}.c:17:17: warning: cast to 'void (*)(void)' from smaller integer type 'int'
// CHECK-NEXT: {{.*}}.c:18:18: warning: cast to smaller integer type 'enum E' from 'int *'
// CHECK-NEXT: {{.*}}.c:24:18: warning: cast to smaller integer type 'short' from 'int *'
// CHECK-NEXT: {{.*}}.c:26:18: warning: cast to smaller integer type 'int' from 'void *'
// CHECK-NEXT: {{.*}}.c:27:18: warning: cast to 'void *' from smaller integer type 'int'
// CHECK-NEXT: {{.*}}.c:28:18: warning: cast to 'struct S *' from smaller integer type 'int'
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:9:17: warning: cast to smaller integer type 'int' from 'int *'
// CHECK-NEXT: {{.*}}.c:10:17: warning: cast to smaller integer type 'char' from 'int *'
// CHECK-NEXT: {{.*}}.c:13:17: warning: cast to 'int *' from smaller integer type 'char'
// CHECK-NEXT: {{.*}}.c:14:17: warning: cast to 'int *' from smaller integer type 'int'
// CHECK-NEXT: {{.*}}.c:16:17: warning: cast to smaller integer type 'int' from 'void (*)(void)'
// CHECK-NEXT: {{.*}}.c:17:17: warning: cast to 'void (*)(void)' from smaller integer type 'int'
// CHECK-NEXT: {{.*}}.c:18:18: warning: cast to smaller integer type 'enum E' from 'int *'
// CHECK-NEXT: {{.*}}.c:24:18: warning: cast to smaller integer type 'short' from 'int *'
// CHECK-NEXT: {{.*}}.c:26:18: warning: cast to smaller integer type 'int' from 'void *'
// CHECK-NEXT: {{.*}}.c:27:18: warning: cast to 'void *' from smaller integer type 'int'
// CHECK-NEXT: {{.*}}.c:28:18: warning: cast to 'struct S *' from smaller integer type 'int'
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:9:17: warning: cast to smaller integer type 'int' from 'int *'
// CHECK-NEXT: {{.*}}.c:10:17: warning: cast to smaller integer type 'char' from 'int *'
// CHECK-NEXT: {{.*}}.c:13:17: warning: cast to 'int *' from smaller integer type 'char'
// CHECK-NEXT: {{.*}}.c:14:17: warning: cast to 'int *' from smaller integer type 'int'
// CHECK-NEXT: {{.*}}.c:16:17: warning: cast to smaller integer type 'int' from 'void (*)(void)'
// CHECK-NEXT: {{.*}}.c:17:17: warning: cast to 'void (*)(void)' from smaller integer type 'int'
// CHECK-NEXT: {{.*}}.c:18:18: warning: cast to smaller integer type 'enum E' from 'int *'
// CHECK-NEXT: {{.*}}.c:24:18: warning: cast to smaller integer type 'short' from 'int *'
// CHECK-NEXT: {{.*}}.c:26:18: warning: cast to smaller integer type 'int' from 'void *'
// CHECK-NEXT: {{.*}}.c:27:18: warning: cast to 'void *' from smaller integer type 'int'
// CHECK-NEXT: {{.*}}.c:28:18: warning: cast to 'struct S *' from smaller integer type 'int'
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:9:17: warning: cast to smaller integer type 'int' from 'int *'
// CHECK-NEXT: {{.*}}.c:10:17: warning: cast to smaller integer type 'char' from 'int *'
// CHECK-NEXT: {{.*}}.c:13:17: warning: cast to 'int *' from smaller integer type 'char'
// CHECK-NEXT: {{.*}}.c:14:17: warning: cast to 'int *' from smaller integer type 'int'
// CHECK-NEXT: {{.*}}.c:16:17: warning: cast to smaller integer type 'int' from 'void (*)(void)'
// CHECK-NEXT: {{.*}}.c:17:17: warning: cast to 'void (*)(void)' from smaller integer type 'int'
// CHECK-NEXT: {{.*}}.c:18:18: warning: cast to smaller integer type 'enum E' from 'int *'
// CHECK-NEXT: {{.*}}.c:24:18: warning: cast to smaller integer type 'short' from 'int *'
// CHECK-NEXT: {{.*}}.c:26:18: warning: cast to smaller integer type 'int' from 'void *'
// CHECK-NEXT: {{.*}}.c:27:18: warning: cast to 'void *' from smaller integer type 'int'
// CHECK-NEXT: {{.*}}.c:28:18: warning: cast to 'struct S *' from smaller integer type 'int'
// CHECK-NEXT: {{^}}END{{$}}
