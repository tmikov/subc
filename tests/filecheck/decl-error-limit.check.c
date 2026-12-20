// RUN: { o() { echo "== $*"; %subc -fsyntax-only "$@" %s 2>&1 | grep -E 'error|warning'; }; echo BEGIN; o; o -ferror-limit=3; echo END; } | %filecheck %s

// The error limit in declarations, 19 by default as in Clang: the 20th error is replaced by a
// fatal error without a location, after which nothing is reported.
// clang-format off
int a1[-1];
int a2[-1];
int a3[-1];
int a4[-1];
int a5[-1];
int a6[-1];
int a7[-1];
int a8[-1];
int a9[-1];
int a10[-1];
int a11[-1];
int a12[-1];
int a13[-1];
int a14[-1];
int a15[-1];
int a16[-1];
int a17[-1];
int a18[-1];
int a19[-1];
int a20[-1];
int a21[-1];
int a22[-1];
int a23[-1];
int a24[-1];
int a25[-1];
int x; long x;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:6:8: error: 'a1' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:7:8: error: 'a2' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:8:8: error: 'a3' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:9:8: error: 'a4' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:10:8: error: 'a5' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:11:8: error: 'a6' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:12:8: error: 'a7' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:13:8: error: 'a8' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:14:8: error: 'a9' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:15:9: error: 'a10' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:16:9: error: 'a11' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:17:9: error: 'a12' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:18:9: error: 'a13' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:19:9: error: 'a14' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:20:9: error: 'a15' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:21:9: error: 'a16' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:22:9: error: 'a17' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:23:9: error: 'a18' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:24:9: error: 'a19' declared as an array with a negative size
// CHECK-NEXT: fatal error: too many errors emitted, stopping now
// CHECK-NEXT: {{^}}== -ferror-limit=3{{$}}
// CHECK-NEXT: {{.*}}.c:6:8: error: 'a1' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:7:8: error: 'a2' declared as an array with a negative size
// CHECK-NEXT: {{.*}}.c:8:8: error: 'a3' declared as an array with a negative size
// CHECK-NEXT: fatal error: too many errors emitted, stopping now
// CHECK-NEXT: {{^}}END{{$}}
