// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: (error|warning|note): ' | %filecheck %s

// An array whose bound is a constant for Clang and not computed by subc is one of variable length
// where only the one or the other is allowed. Clang 18 accepts all of these.
// clang-format off
// CHECK: BEGIN
unsigned long strlen(const char *);
#define LEN (strlen("abc") + 1)
char e01[LEN];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: variable length array declaration not allowed at file scope{{$}}
struct S { char m[LEN]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
void e02(void) { static char b[LEN]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: variable length array declaration cannot have 'static' storage duration{{$}}
void e03(void) { char b[LEN] = "abc"; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: variable-sized object may not be initialized{{$}}
int e04(void) { return sizeof(char[LEN]){ 0 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: variable-sized object may not be initialized{{$}}
int e05(void) { return (char[LEN]){ 1 }[0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: variable-sized object may not be initialized{{$}}
void e06(int n) { switch (n) { case 1: ; char b[LEN]; case 2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:55: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: note: jump bypasses initialization of variable length array{{$}}
void e07(int n) { switch (n) { case 1: ; typedef char T[LEN]; case 2: ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:63: error: cannot jump from switch statement to this case label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:55: note: jump bypasses initialization of VLA typedef{{$}}
void e08(void) { goto L; char b[LEN]; L: ; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: cannot jump from this goto statement to its label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: note: jump bypasses initialization of variable length array{{$}}
void e09(int n) { switch (n) { case sizeof(char[LEN]): ; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: expression is not an integer constant expression{{$}}
enum { E = sizeof(char[LEN]) };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expression is not an integer constant expression{{$}}
// One whose value is known all the same is folded.
void e10(void) { char b[1 ? 4 : strlen("abc")] = "abc"; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: variable length array folded to constant array as an extension{{$}}
// CHECK-NEXT: END
