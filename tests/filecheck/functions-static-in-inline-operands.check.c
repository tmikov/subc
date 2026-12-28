// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -pedantic -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// A static function named in an inline function with external linkage, in operands that Clang builds
// again: its warning, with `-pedantic`, comes again. The expectations are Clang 18's.

static int g(void) { return 1; }
inline unsigned long f1(int n) { return sizeof(int[sizeof(g())]); }
inline unsigned long f2(int n) { return sizeof(int[n + sizeof(g())]); }
inline unsigned long f3(int n) { return sizeof(int[n + sizeof(sizeof(g()))]); }
inline unsigned long f4(int n) { return sizeof(sizeof(int[n + sizeof(g())])); }
inline unsigned long f5(int n) { int a[n]; return sizeof(a[sizeof(g())]); }
inline unsigned long f6(int n) { int a[n][n]; return sizeof(a[sizeof(g())]); }
inline unsigned long f7(int n) { int a[n][n]; return sizeof(a[sizeof(int[sizeof(g())])]); }

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:7:59: warning: static function 'g' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:7:1: note: use 'static' to give inline function 'f1' internal linkage
// CHECK-NEXT: {{.*}}.c:6:12: note: 'g' declared here
// CHECK-NEXT: {{.*}}.c:8:63: warning: static function 'g' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:8:1: note: use 'static' to give inline function 'f2' internal linkage
// CHECK-NEXT: {{.*}}.c:6:12: note: 'g' declared here
// CHECK-NEXT: {{.*}}.c:8:63: warning: static function 'g' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:8:1: note: use 'static' to give inline function 'f2' internal linkage
// CHECK-NEXT: {{.*}}.c:6:12: note: 'g' declared here
// CHECK-NEXT: {{.*}}.c:9:70: warning: static function 'g' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:9:1: note: use 'static' to give inline function 'f3' internal linkage
// CHECK-NEXT: {{.*}}.c:6:12: note: 'g' declared here
// CHECK-NEXT: {{.*}}.c:9:70: warning: static function 'g' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:9:1: note: use 'static' to give inline function 'f3' internal linkage
// CHECK-NEXT: {{.*}}.c:6:12: note: 'g' declared here
// CHECK-NEXT: {{.*}}.c:10:70: warning: static function 'g' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:10:1: note: use 'static' to give inline function 'f4' internal linkage
// CHECK-NEXT: {{.*}}.c:6:12: note: 'g' declared here
// CHECK-NEXT: {{.*}}.c:11:67: warning: static function 'g' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:11:1: note: use 'static' to give inline function 'f5' internal linkage
// CHECK-NEXT: {{.*}}.c:6:12: note: 'g' declared here
// CHECK-NEXT: {{.*}}.c:12:70: warning: static function 'g' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:12:1: note: use 'static' to give inline function 'f6' internal linkage
// CHECK-NEXT: {{.*}}.c:6:12: note: 'g' declared here
// CHECK-NEXT: {{.*}}.c:12:70: warning: static function 'g' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:12:1: note: use 'static' to give inline function 'f6' internal linkage
// CHECK-NEXT: {{.*}}.c:6:12: note: 'g' declared here
// CHECK-NEXT: {{.*}}.c:13:81: warning: static function 'g' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:13:1: note: use 'static' to give inline function 'f7' internal linkage
// CHECK-NEXT: {{.*}}.c:6:12: note: 'g' declared here
// CHECK-NEXT: {{.*}}.c:13:81: warning: static function 'g' is used in an inline function with external linkage
// CHECK-NEXT: {{.*}}.c:13:1: note: use 'static' to give inline function 'f7' internal linkage
// CHECK-NEXT: {{.*}}.c:6:12: note: 'g' declared here
// CHECK-NEXT: {{^}}END{{$}}
