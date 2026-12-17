// RUN: { echo BEGIN; %subc -E --target=x86_64-linux-gnu %s 2>/dev/null; echo "status=$?"; echo AARCH64; %subc -E --target=aarch64-linux-gnu %s 2>/dev/null; echo ARM64; %subc -E --target=arm64-unknown-linux-gnu %s 2>/dev/null; echo DIAGS; %subc -E --target=x86_64-linux-gnu %s 2>&1 >/dev/null; echo END; } | %filecheck %s

// The macros of the target are defined in a buffer named <built-in> before the source file. It
// has no tokens of its own, so the output starts with the marker of the source file.
__x86_64__ __linux__ __LP64__ __SIZEOF_LONG__ __SIZE_TYPE__
__WCHAR_TYPE__ __INT_MAX__ __subc__ __CHAR_UNSIGNED__ __aarch64__
#if 'a' - 'b' < 0
signed_char
#else
unsigned_char
#endif
// They are ordinary macros: redefining one is a warning whose note points into <built-in>.
#define __linux__ 2
__linux__

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}target-macros.check.c"{{$}}
// CHECK-NEXT: {{^}}1 1 1 8 long unsigned int{{$}}
// CHECK-NEXT: {{^}}int 2147483647 1 __CHAR_UNSIGNED__ __aarch64__{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}signed_char{{$}}
// CHECK: {{^}}2{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// AArch64: plain char is unsigned, and wchar_t is unsigned int.
// CHECK-NEXT: {{^}}AARCH64{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}target-macros.check.c"{{$}}
// CHECK-NEXT: {{^}}__x86_64__ 1 1 8 long unsigned int{{$}}
// CHECK-NEXT: {{^}}unsigned int 2147483647 1 1 1{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}unsigned_char{{$}}
// CHECK: {{^}}2{{$}}

// arm64 is another name of the same target.
// CHECK-NEXT: {{^}}ARM64{{$}}
// CHECK-NEXT: {{^}}# {{[0-9]+}} "{{.*}}target-macros.check.c"{{$}}
// CHECK-NEXT: {{^}}__x86_64__ 1 1 8 long unsigned int{{$}}
// CHECK-NEXT: {{^}}unsigned int 2147483647 1 1 1{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}unsigned_char{{$}}
// CHECK: {{^}}2{{$}}

// CHECK-NEXT: {{^}}DIAGS{{$}}
// CHECK-NEXT: target-macros.check.c:[[@LINE-35]]:9: warning: '__linux__' macro redefined{{$}}
// CHECK-NEXT: {{^}}#define __linux__ 2{{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
// CHECK-NEXT: {{^}}<built-in>:{{[0-9]+}}:9: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}#define __linux__ 1{{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
// CHECK-NEXT: {{^}}END{{$}}
