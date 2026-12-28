// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Semicolons at file scope: one warning for all that stand together on a line.
// clang-format off
int x;; ; int y; ;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:7: warning: extra ';' outside of a function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:18: warning: extra ';' outside of a function{{$}}
;; int z;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: warning: extra ';' outside of a function{{$}}
#define EMPTY
; EMPTY ;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: warning: extra ';' outside of a function{{$}}
__extension__ ;; __attribute__((unused)) ;; __extension__ ;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: warning: extra ';' outside of a function{{$}}
void f(void) {}; ;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: extra ';' outside of a function{{$}}
int last = nothing;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: use of undeclared identifier 'nothing'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
