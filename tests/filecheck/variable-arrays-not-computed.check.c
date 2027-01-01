// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { echo BEGIN; %subc --target=arm64-apple-macos -fsyntax-only %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The `sizeof` of an array whose bound is a constant for Clang and not computed by subc is not a
// value of the run: nothing is said that depends on it, as it is a constant for Clang. That of an
// array with a bound that is none for Clang either keeps all its warnings. The diagnostics are
// Clang 18's, but for those named as missing.
// clang-format off
// CHECK: BEGIN
unsigned long strlen(const char *); void sink(int, ...); int gi; int gj; char *gp; struct S { char m[4]; };
#define LEN (strlen("abc") + 1)

// Conditions, operands and returns.
void c01(void) { char b[LEN]; if (sizeof b == 4) { sink(1, b); } else { gi << 40; } }
int c02(void) { char b[LEN]; if (sizeof b == 4) return b[0]; }
int c03(void) { while (sizeof(char[LEN])) sink(1); }
void c04(void) { sink(sizeof(char[LEN]) == 4 ? 1 : gi++ + gi); }
int c05(void) { char b[LEN]; if (!sizeof b) return 1; else return 2; }
int c06(void) { char b[LEN]; switch (sizeof b) { case 4: return 1; } }
int c07(void) { char b[LEN]; for (; sizeof b == 4; ) sink(1); }
int c08(void) { char b[LEN]; do sink(1); while (sizeof b); }
int c09(void) { char b[LEN]; return sizeof b == 4 || gi << 40; }
int c10(void) { char b[LEN]; return sizeof b == 4 ? 1 : gi / 0; }
int c11(int i) { char b[LEN]; return i++ + (sizeof b == 4 ? 1 : i); }
int *c12(void) { char b[LEN]; int k = 1; if (sizeof b == 4) return &gi; return &k; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:81: warning: address of stack memory associated with local variable 'k' returned{{$}}
int c13(void) { if (sizeof(int[1 || strlen("abc")]) == 4) return 1; }
// Clang has `no case matching constant switch condition` here.
int c14(void) { char b[LEN]; switch (sizeof b) { case 3: return 1; } return 2; }

// The type of something else than a declared object.
int t01(void) { typedef char T[LEN]; if (sizeof(T) == 4) return 1; }
int t02(void) { typedef char T[LEN]; typedef T U[3]; if (sizeof(U) == 12) return 1; }
int t03(int p[][LEN]) { if (sizeof *p == 16) return 1; }
int t04(void *p) { if (sizeof *(char (*)[LEN])p == 4) return 1; }
int t05(void *p) { if (sizeof (*(char *(*)[LEN])p)[0] == 8) return 1; else return 2; }
int t06(void) { char b[LEN]; __typeof__(b) k; if (sizeof k == 4) return 1; }
int t07(void) { char b[LEN]; if (sizeof *&b == 4) return 1; }
int t08(void) { if (sizeof((struct S *(*)[LEN])gp)[0][0]->m == 4) return 1; else return 2; }
int t09(void) { struct S b[LEN]; if (sizeof b[1].m == 4) return 1; else return 2; }
int t10(void) { _Atomic(char *) b[LEN]; if (sizeof b == 32) return 1; }
int t11(void) { char b[LEN]; int k[sizeof b]; if (sizeof k == 16) return 1; }
// The size of a pointer to one and the alignment are constants.
int t12(void) { char b[LEN]; if (sizeof &b == 8) return 1; }
int t13(void) { typedef char T[LEN]; typedef T *U[3]; if (sizeof(U) == 24) return 1; }
int t14(void) { if (_Alignof(char[LEN]) == 1) return 1; }
int t15(void) { if (_Alignof(int[LEN]) == 1) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: warning: non-void function does not return a value{{$}}

// Arrays of arrays: one bound that is known only when it runs is enough for the whole.
int n01(void) { char b[3][LEN]; if (sizeof b == 12) return 1; }
int n02(void) { char b[LEN][3]; if (sizeof b == 12) return 1; }
int n03(void) { char b[LEN][LEN]; if (sizeof b == 16) return 1; }
int n04(int n) { char b[n][LEN]; if (sizeof b == 12) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:64: warning: non-void function does not return a value in all control paths{{$}}
int n05(int n) { char b[LEN][n]; if (sizeof b == 12) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:64: warning: non-void function does not return a value in all control paths{{$}}
int n06(int n) { char b[n][LEN]; if (sizeof b[0] == 4) return 1; }
int n07(int n) { char b[LEN][n]; if (sizeof b[0] == 4) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: warning: non-void function does not return a value in all control paths{{$}}
int n08(int n) { char b[3][n]; if (sizeof b == 12) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: warning: non-void function does not return a value in all control paths{{$}}
int n09(int n) { char b[n][3]; if (sizeof b == 12) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:62: warning: non-void function does not return a value in all control paths{{$}}
int n10(int n) { char b[3][LEN][n]; if (sizeof b == 12) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: warning: non-void function does not return a value in all control paths{{$}}
int n11(int n) { typedef char T[LEN]; T b[n]; if (sizeof b == 12) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:77: warning: non-void function does not return a value in all control paths{{$}}
int n12(int n) { typedef char T[n]; T b[LEN]; if (sizeof b == 12) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:77: warning: non-void function does not return a value in all control paths{{$}}

// Arrays of variable length.
void v01(int n) { char b[n]; if (sizeof b == 4) { sink(1, b); } else { gi << 40; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:75: warning: shift count >= width of type{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:75: warning: expression result unused{{$}}
int v02(int n) { char b[n + LEN]; if (sizeof b == 4) return b[0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: warning: non-void function does not return a value in all control paths{{$}}
int v03(int n) { while (sizeof(char[n])) sink(1); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: warning: non-void function does not return a value{{$}}
void v04(int n) { sink(sizeof(char[n]) == 4 ? 1 : gi++ + gi); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: warning: unsequenced modification and access to 'gi'{{$}}
int v05(const char *p) { char b[strlen(p) + 1]; if (sizeof b == 4) return b[0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:81: warning: non-void function does not return a value in all control paths{{$}}
int v06(void) { const int k = 4; char b[k]; if (sizeof b == 4) return b[0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:77: warning: non-void function does not return a value in all control paths{{$}}
int v07(void) { char b[(int)__builtin_fabs(4.0)]; if (sizeof b == 4) return b[0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:83: warning: non-void function does not return a value in all control paths{{$}}
int v08(void) { char b[*&(int){ 4 }]; if (sizeof b == 4) return b[0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:71: warning: non-void function does not return a value in all control paths{{$}}
int v09(int n) { char b[__builtin_constant_p(n) ? 4 : 8]; if (sizeof b == 4) return b[0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:91: warning: non-void function does not return a value{{$}}
int v10(int n) { typedef char T[n]; if (sizeof(T) == 4) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:67: warning: non-void function does not return a value in all control paths{{$}}
int v11(int n, int p[][n]) { if (sizeof *p == 16) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:61: warning: non-void function does not return a value in all control paths{{$}}
int v12(int n, void *p) { if (sizeof *(char (*)[n])p == 4) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: warning: non-void function does not return a value in all control paths{{$}}
int v13(int n) { char b[n]; return sizeof b == 4 || gi << 40; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: warning: shift count >= width of type{{$}}
int v14(int n) { char b[n]; switch (sizeof b) { case 3: return 1; } }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:69: warning: non-void function does not return a value in all control paths{{$}}
int v15(int n) { _Atomic(char *) b[n]; if (sizeof b == 32) return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:70: warning: non-void function does not return a value in all control paths{{$}}
// CHECK-NEXT: END
