// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; echo END; } | %filecheck %s

// An enumeration body not closed at the end of the file.
enum E { A, B

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:12:29: error: expected '= constant-expression' or end of enumerator definition
// CHECK-NEXT: {{.*}}.c:12:29: error: expected '}'
// CHECK-NEXT: {{.*}}.c:4:8: note: to match this '{'
// CHECK-NEXT: {{.*}}.c:4:14: error: expected ';' after enum
// CHECK-NEXT: {{^}}END{{$}}
