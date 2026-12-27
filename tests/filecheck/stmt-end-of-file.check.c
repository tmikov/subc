// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -w -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The end of the file in a body: the open statement says what it wants, then each open brace is
// reported, the inner one first.
// clang-format off
int i, j;
// CHECK: {{^}}{{.*}}:[[@LINE+12]]:26: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE+11]]:26: error: expected '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE+10]]:5: note: to match this '{'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE+9]]:26: error: expected '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE+6]]:10: note: to match this '{'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE+7]]:26: error: expected '}'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE+2]]:14: note: to match this '{'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
void f(void) {
  i = 1;
  if (i) {
    while (j) { }
    { if (j) return; else
