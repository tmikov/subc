// `-w` drops the warnings about deprecated declarations and leaves the errors about unavailable
// ones.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -w -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

int old(void) __attribute__((deprecated));
int gone(void) __attribute__((unavailable));
int f(void) {
  return old() + gone();
// CHECK: {{^}}{{.*}}availability-warnings-off.check.c:[[@LINE-1]]:18: error: 'gone' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-warnings-off.check.c:[[@LINE-4]]:5: note: 'gone' has been explicitly marked unavailable here{{$}}
}
// CHECK-NEXT: END
