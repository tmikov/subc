// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; echo END; } | grep -E '^(BEGIN|END)$|^[^ ]+: (error|warning|note): ' | %filecheck %s

// `nocf_check` where no type takes it: on tags, enumeration constants, labels and statements it is
// an attribute like others, of function types, as Clang 18.
// clang-format off
// CHECK: {{^}}BEGIN{{$}}
struct __attribute__((nocf_check(1))) S2 { int a; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: 'nocf_check' attribute only applies to functions and function pointers{{$}}
struct S3 { int a; } __attribute__((nocf_check));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: 'nocf_check' attribute only applies to functions and function pointers{{$}}
enum E1 { A1 __attribute__((nocf_check(1))), A2 __attribute__((nocf_check)) };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: 'nocf_check' attribute only applies to functions and function pointers{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: warning: 'nocf_check' attribute only applies to functions and function pointers{{$}}
__attribute__((nocf_check(1))) struct S4;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: attribute 'nocf_check' is ignored, place it after "struct" to apply attribute to type declaration{{$}}
void b01(void) {
  __attribute__((nocf_check(1))) int i;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
  extern void g(void) __attribute__((nocf_check(1)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
  __attribute__((nocf_check(1)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'nocf_check' attribute cannot be applied to a statement{{$}}
  __attribute__((nocf_check)) return;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: 'nocf_check' attribute cannot be applied to a statement{{$}}
l:
  __attribute__((nocf_check(1)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: 'nocf_check' attribute only applies to functions and function pointers{{$}}
  goto l;
}
// CHECK-NEXT: {{^}}END{{$}}
