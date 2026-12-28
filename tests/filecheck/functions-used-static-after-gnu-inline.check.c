// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// A `static` declaration after a GNU89 inline one gives the function internal linkage, and the
// inline body, if there is one, does not define it: GCC's `used but never defined`, with Clang's
// text for a function with internal linkage. Clang 18 gives it the linkage of the first
// declaration and says nothing. Not after a use before the `static` declaration, as in GCC.
// clang-format off
// CHECK: {{^}}BEGIN{{$}}
#define GI extern inline __attribute__((gnu_inline))
GI int a1(void); static int a1(void); int a2(void) { return a1(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: warning: function 'a1' has internal linkage but is not defined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:61: note: used here{{$}}
GI int b1(void) { return 1; } static int b1(void); int b2(void) { return b1(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: warning: function 'b1' has internal linkage but is not defined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:74: note: used here{{$}}
GI int c1(void); int c2(void) { return c1(); } static int c1(void);
GI int d1(void) { return 1; } int d2(void) { return d1(); } static int d1(void);
GI int g1(void); static int g1(void); int g1(void); int g2(void) { return g1(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: warning: function 'g1' has internal linkage but is not defined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:75: note: used here{{$}}
GI int h1(void); static int h1(void); int h2(void) { extern int h1(void); return h1(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: warning: function 'h1' has internal linkage but is not defined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:82: note: used here{{$}}
GI int i1(void); static inline int i1(void); int i2(void) { return i1(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: warning: function 'i1' has internal linkage but is not defined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:68: note: used here{{$}}
GI int j1(void); static int j1(void); int j2(void) { return sizeof j1(); }
GI int k1(void); int k2(void) { return k1(); }
inline int l1(void); int l2(void) { return l1(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: warning: inline function 'l1' is not defined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:44: note: used here{{$}}
GI int m1(void); static int m1(void); inline int m2(void) { return m1(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: warning: function 'm1' has internal linkage but is not defined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:68: note: used here{{$}}
GI int n1(void) { return 1; } static inline int n1(void); int n2(void) { return n1(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: warning: function 'n1' has internal linkage but is not defined{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:81: note: used here{{$}}
GI int o1(void) { return 1; } inline int o2(void) { return o1(); } static int o1(void);
GI int q1(void) { return 1; } int q2(void) { return q1(); }
GI int r1(void) { return 1; } static int r1(void); int r2(void) { return r1(); }
static int r1(void) { return 2; }
// CHECK-NEXT: {{^}}END{{$}}
