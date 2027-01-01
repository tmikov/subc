// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A range of `case`, which is not supported yet, may be the `case` of any constant: nothing is said
// of what a `switch` with one leaves out or cannot have.
enum E { EA, EB, EC } e;
void a(void) {
  // CHECK: {{^}}{{.*}}:[[@LINE+3]]:11: error: ranges of 'case' are not supported yet{{$}}
  switch (e) {
  case 7:;
  case EA ... EB:;
  }
  // CHECK-NEXT: {{^}}{{.*}}:[[@LINE+2]]:10: error: ranges of 'case' are not supported yet{{$}}
  switch (3) {
  case 1 ... 5:;
  }
  // CHECK-NEXT: {{^}}{{.*}}:[[@LINE+1]]:11: warning: enumeration values 'EB' and 'EC' not handled in switch{{$}}
  switch (e) {
  case EA:;
  }
}
// CHECK-NEXT: {{^}}END{{$}}
