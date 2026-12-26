// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The type that the error of an unknown field designator names has the qualifiers of the
// subobject the designator goes into: its own, and those of the structures around it.
// clang-format off
struct S { int count; }; typedef const struct S CS;
struct T { const struct S s; volatile struct S v; struct S p; };
const struct S object1 = {.zz = 1};
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:28: error: field designator 'zz' does not refer to any field in type 'const struct S'{{$}}
CS object2 = {.zz = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: field designator 'zz' does not refer to any field in type 'CS' (aka 'const struct S'){{$}}
const struct S array1[2] = {[1].zz = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: field designator 'zz' does not refer to any field in type 'const struct S'{{$}}
int literal1 = sizeof((const struct S){.zz = 1});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: field designator 'zz' does not refer to any field in type 'const struct S'{{$}}
struct T member1 = {.s.zz = 1, .v.zz = 2, .p.zz = 3};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: field designator 'zz' does not refer to any field in type 'const struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:35: error: field designator 'zz' does not refer to any field in type 'volatile struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: error: field designator 'zz' does not refer to any field in type 'struct S'{{$}}
const struct T member2 = {.s.zz = 1, .v.zz = 2, .p.zz = 3};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: field designator 'zz' does not refer to any field in type 'const struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:41: error: field designator 'zz' does not refer to any field in type 'volatile struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: error: field designator 'zz' does not refer to any field in type 'struct S'{{$}}
struct T member3 = {.s = {.zz = 1}, .v = {.zz = 1}, .p = {.zz = 1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: field designator 'zz' does not refer to any field in type 'const struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: error: field designator 'zz' does not refer to any field in type 'volatile struct S'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: error: field designator 'zz' does not refer to any field in type 'struct S'{{$}}
const volatile struct T member4[2] = {[0 ... 1].p.zz = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: field designator 'zz' does not refer to any field in type 'struct S'{{$}}
const struct S typo1 = {.coumt = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: field designator 'coumt' does not refer to any field in type 'const struct S'; did you mean 'count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:16: note: 'count' declared here{{$}}
struct T typo2 = {.s.coumt = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: field designator 'coumt' does not refer to any field in type 'const struct S'; did you mean 'count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:16: note: 'count' declared here{{$}}
struct T typo3 = {.v = {.coumt = 1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: field designator 'coumt' does not refer to any field in type 'volatile struct S'; did you mean 'count'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-32]]:16: note: 'count' declared here{{$}}
// CHECK-NEXT: END
