// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=arm64-apple-macos; echo END; } | %filecheck %s

// `availability` is kept on a function, as in Clang 18: added after the definition, it is
// `attribute declaration must precede definition`; before it, or on it too, it is not.
// clang-format off
void f5(void) {}
void f5(void) __attribute__((availability(macos,introduced=10.1)));
void f7(void) __attribute__((availability(macos,introduced=10.1)));
void f7(void) {}
void f8(void) __attribute__((availability(macos,introduced=10.1))) {}
void f8(void) __attribute__((availability(macos,introduced=10.1)));

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:7:30: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:6:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:7:30: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:6:6: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
