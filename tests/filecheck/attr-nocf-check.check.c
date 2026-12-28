// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; echo END; } | grep -E '^(BEGIN|END)$|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { echo BEGIN; %subc --target=aarch64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; echo END; } | grep -E '^(BEGIN|END)$|^[^ ]+: (error|warning|note): ' | %filecheck %s

// `nocf_check` without the option that enables it, as Clang 18: the warning says so wherever a type
// takes the attribute, and nothing is said of its arguments nor of a type that is not a function's.
// clang-format off
// CHECK: {{^}}BEGIN{{$}}
void f01(void) __attribute__((nocf_check));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
void f02(void) __attribute__((nocf_check(1)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
void f03(void) __attribute__((nocf_check("a")));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
void f04(void) __attribute__((__nocf_check__(1, 2)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
void f05(void) __attribute__((nocf_check, nocf_check(1)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:43: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
__attribute__((nocf_check(1))) void f06(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
void __attribute__((nocf_check(1))) f07(void) {}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
void f07(void) __attribute__((nocf_check(1)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
void f08(int a __attribute__((nocf_check(1))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
int v01 __attribute__((nocf_check));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
int v02 __attribute__((nocf_check(1)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
int v03 __attribute__((nocf_check("a")));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
int v04[3] __attribute__((nocf_check(1)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
int *__attribute__((nocf_check(1))) v05;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
void (*v06)(void) __attribute__((nocf_check(1)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
void (*__attribute__((nocf_check)) v07)(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
typedef int T1 __attribute__((nocf_check(1)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
typedef void T2(void) __attribute__((nocf_check));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
struct S1 { int a __attribute__((nocf_check(1))); void (*b)(void) __attribute__((nocf_check)); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:82: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
int s01 = sizeof(int __attribute__((nocf_check)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
int s02 = sizeof(int __attribute__((nocf_check(1))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
int s03 = sizeof(void (*__attribute__((nocf_check(1))))(void));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}

// With the type, before the other attributes; `noreturn` is another of these.
int o01(void) __attribute__((unused(1), nocf_check(1), noreturn(2)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: error: 'noreturn' attribute takes no arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: error: 'unused' attribute takes no arguments{{$}}
int o02(void) __attribute__((unused(1), noreturn(2), nocf_check(1)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: error: 'noreturn' attribute takes no arguments{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:54: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:30: error: 'unused' attribute takes no arguments{{$}}
int o03 __attribute__((deprecated(1), nocf_check(1), aligned(3)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: expected string literal as argument of 'deprecated' attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:39: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:54: error: requested alignment is not a power of 2{{$}}
int o04 = sizeof(int __attribute__((unused, nocf_check)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: warning: 'unused' attribute ignored when parsing type{{$}}

// Its arguments are expressions.
int a01 __attribute__((nocf_check(unknown)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: use of undeclared identifier 'unknown'{{$}}
void a02(void) __attribute__((nocf_check(int)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:42: error: expected expression{{$}}

// An error in a list of attributes is at the first one of them; not at one that a function
// derivation has taken, nor at a `noreturn` or a calling convention that no type has.
static int w01 __attribute__((nocf_check, weakref));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: weakref declaration of 'w01' must also have an alias attribute{{$}}
static int w02(void) __attribute__((nocf_check, weakref));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: weakref declaration of 'w02' must also have an alias attribute{{$}}
static int w03[2] __attribute__((nocf_check(1), cdecl, weakref));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: warning: 'cdecl' only applies to function types; type here is 'int[2]'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: error: weakref declaration of 'w03' must also have an alias attribute{{$}}
static T2 w04 __attribute__((nocf_check, weakref));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: error: weakref declaration of 'w04' must also have an alias attribute{{$}}
static T2 *w05 __attribute__((cdecl, weakref));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: weakref declaration of 'w05' must also have an alias attribute{{$}}
static int w06 __attribute__((cdecl, weakref));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: 'cdecl' only applies to function types; type here is 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: error: weakref declaration of 'w06' must also have an alias attribute{{$}}
static __attribute__((nocf_check, weakref)) int w07(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: error: weakref declaration of 'w07' must also have an alias attribute{{$}}
static __attribute__((noreturn, weakref)) int w08(void);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: weakref declaration of 'w08' must also have an alias attribute{{$}}
static void (*w09)(void) __attribute__((nocf_check, noreturn, weakref));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:41: warning: 'nocf_check' attribute ignored; use -fcf-protection to enable the attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: error: weakref declaration of 'w09' must also have an alias attribute{{$}}
// CHECK-NEXT: {{^}}END{{$}}
