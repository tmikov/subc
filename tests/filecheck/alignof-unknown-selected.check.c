// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The alignment of a declaration that has an error in it is not known through `__extension__` or
// `_Generic` either.

_Alignas((int){(1 = 2)}) extern int x;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:19: error: expression is not assignable{{$}}
extern int y __attribute__((aligned(sizeof((int[]){1, (1 = 2)}))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: expression is not assignable{{$}}
int z __attribute__((aligned((1 = 2) ? 8 : 8)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: expression is not assignable{{$}}
_Static_assert(_Alignof(x) == 77, "c");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
_Static_assert(_Alignof(__extension__ x) == 77, "e");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
_Static_assert(_Alignof(y) == 77, "c");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
_Static_assert(_Alignof(__extension__ y) == 77, "e");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
_Static_assert(_Alignof(_Generic(1, int: y)) == 77, "e");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
_Static_assert(_Alignof(z) == 77, "c");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
_Static_assert(_Alignof(__extension__ z) == 77, "e");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
_Static_assert(_Alignof(sizeof(y)) == 77, "f");
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: '_Alignof' applied to an expression is a GNU extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: error: static assertion failed due to requirement '_Alignof (sizeof (y)) == 77': f{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: note: expression evaluates to '8 == 77'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
