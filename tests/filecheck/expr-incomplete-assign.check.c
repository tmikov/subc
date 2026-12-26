// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Assignments to lvalues of incomplete types: the error names the type with its qualifiers.
// clang-format off
struct In; typedef struct In TI; extern volatile struct In i1, i2; extern volatile TI t1; extern struct In n1; extern volatile void *pv; extern void *v;
int assign1 = sizeof(i1 = i2);
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:25: error: incomplete type 'volatile struct In' is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: forward declaration of 'struct In'{{$}}
int assign2 = sizeof(t1 = i2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: incomplete type 'volatile TI' (aka 'volatile struct In') is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:8: note: forward declaration of 'struct In'{{$}}
int assign3 = sizeof(n1 = i2);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: incomplete type 'struct In' is not assignable{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:8: note: forward declaration of 'struct In'{{$}}
int assign4 = sizeof(*pv = 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: incomplete type 'volatile void' is not assignable{{$}}
int assign5 = sizeof(*v = 1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: incomplete type 'void' is not assignable{{$}}
// CHECK-NEXT: END
