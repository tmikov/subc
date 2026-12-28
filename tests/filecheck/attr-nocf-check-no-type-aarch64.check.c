// RUN: { echo BEGIN; %subc --target=aarch64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; echo END; } | grep -E '^(BEGIN|END)$|^[^ ]+: (error|warning|note): ' | %filecheck %s

// `nocf_check` where no type takes it: on tags, enumeration constants, labels and statements it is
// an attribute of x86-64, which another target does not know, though the types of declarations take
// it there too, as Clang 18.
// clang-format off
// CHECK: {{^}}BEGIN{{$}}
struct __attribute__((nocf_check(1))) S2 { int a; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: unknown attribute 'nocf_check' ignored{{$}}
struct S3 { int a; } __attribute__((nocf_check));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: unknown attribute 'nocf_check' ignored{{$}}
enum E1 { A1 __attribute__((nocf_check(1))), A2 __attribute__((nocf_check)) };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: unknown attribute 'nocf_check' ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: warning: unknown attribute 'nocf_check' ignored{{$}}
__attribute__((nocf_check(1))) struct S4;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: attribute 'nocf_check' is ignored, place it after "struct" to apply attribute to type declaration{{$}}
void b01(void) {
  __attribute__((nocf_check(1))) int i;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
  extern void g(void) __attribute__((nocf_check(1)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
  __attribute__((nocf_check(1)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: unknown attribute 'nocf_check' ignored{{$}}
  __attribute__((nocf_check)) return;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: unknown attribute 'nocf_check' ignored{{$}}
l:
  __attribute__((nocf_check(1)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: unknown attribute 'nocf_check' ignored{{$}}
  goto l;
}
// CHECK-NEXT: {{^}}END{{$}}
