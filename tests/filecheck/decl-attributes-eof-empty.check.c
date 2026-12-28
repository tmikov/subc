// RUN: { ! %subc -fsyntax-only %s 2>&1; } | grep -E '^[^ ]+: (error|warning|note): ' | %filecheck %s

// Lists without an attribute in them count as attributes, as in Clang: they cannot be before
// `_Static_assert`, and there must be a declaration after them at the end of the file.
// CHECK: {{^}}{{.*}}.c:[[@LINE+8]]:1: error: an attribute list cannot appear here{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:[[@LINE+8]]:1: error: an attribute list cannot appear here{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:[[@LINE+10]]:3: error: an attribute list cannot appear here{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:[[@LINE+10]]:3: error: an attribute list cannot appear here{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:[[@LINE+13]]:36: error: expected external declaration{{$}}
// CHECK-NOT: {{error|warning|note}}
// clang-format off
int a;
__attribute__(()) _Static_assert(1, "");
__attribute__((,)) _Static_assert(1, "");
void f(void) {
  __extension__ _Static_assert(1, "");
  __attribute__(()) _Static_assert(1, "");
  __attribute__((,)) _Static_assert(1, "");
  __attribute__(()) ;
}
__attribute__(()) ;
__attribute__(()) __attribute__(())
