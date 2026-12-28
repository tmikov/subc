// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// Clang warns of the functions that are not defined before it completes the tentative definitions,
// so that an error there does not keep it from it. The expectations are Clang 18's.

static int u1(void); int f(void) { return u1(); }
int arr[];
static int u2(void); int g(void) { return u2(); }
int arr2[]; static int un;
#pragma pack(push, 4)
struct never sn;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:10:9: warning: unterminated '#pragma pack (push, ...)' at end of file
// CHECK-NEXT: {{.*}}.c:6:12: warning: function 'u1' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:6:43: note: used here
// CHECK-NEXT: {{.*}}.c:8:12: warning: function 'u2' has internal linkage but is not defined
// CHECK-NEXT: {{.*}}.c:8:43: note: used here
// CHECK-NEXT: {{.*}}.c:7:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{.*}}.c:9:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{.*}}.c:11:14: error: tentative definition has type 'struct never' that is never completed
// CHECK-NEXT: {{.*}}.c:11:8: note: forward declaration of 'struct never'
// CHECK-NEXT: {{^}}END{{$}}
