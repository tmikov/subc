// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; echo END; } | %filecheck %s

// A structure body not closed at the end of the file.
struct S {
  int a;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:12:29: error: expected '}'
// CHECK-NEXT: {{.*}}.c:4:10: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:5:9: error: expected ';' after struct
// CHECK-NEXT: {{^}}END{{$}}
