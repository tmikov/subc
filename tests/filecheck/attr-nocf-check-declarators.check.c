// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; echo END; } | grep -E '^(BEGIN|END)$|^[^ ]+: (error|warning|note): ' | %filecheck %s

// `nocf_check` among the specifiers is reported once, with the first declarator, as Clang 18; at a
// declarator, for that one. Other attributes of function types are reported for each declarator.
// clang-format off
// CHECK: {{^}}BEGIN{{$}}
static __attribute__((nocf_check)) void a1(void), a2(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
__attribute__((nocf_check, nocf_check(1))) int b1, *b2, b3[2];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
__attribute__((nocf_check)) typedef int T1, T2(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
__attribute__((nocf_check)) int c1 __attribute__((nocf_check)), __attribute__((nocf_check)) c2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:51: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:80: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
struct S { __attribute__((nocf_check)) int a : 3, : 2, b; void __attribute__((nocf_check)) (*c)(void), (*d)(void); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:79: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
__attribute__((nocf_check)) struct { int a; } d1, d2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
__attribute__((nocf_check, cdecl)) int e1, e2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: warning: 'cdecl' only applies to function types; type here is 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:28: warning: 'cdecl' only applies to function types; type here is 'int'{{$}}
static __attribute__((nocf_check, weakref)) int f1, f2;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: weakref declaration of 'f1' must also have an alias attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: error: weakref declaration of 'f2' must also have an alias attribute{{$}}
void g(void) {
  __attribute__((nocf_check)) int a, b;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
  extern __attribute__((nocf_check)) void h1(void), h2(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
  for (__attribute__((nocf_check)) int i = 0, j = 0; i < j;) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
}
int k(a, b) __attribute__((nocf_check)) int a, b; { return a + b; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: GCC does not allow 'nocf_check' attribute in this position on a function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:28: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23{{$}}
// CHECK-NEXT: {{^}}END{{$}}
