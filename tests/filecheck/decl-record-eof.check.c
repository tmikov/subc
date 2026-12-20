// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; echo END; } | %filecheck %s

// A structure definition at the end of the file without its `;`: Clang synthesizes it.
struct S { int a; }

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:4:20: error: expected ';' after struct
// CHECK-NEXT: {{^}}END{{$}}
