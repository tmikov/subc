// RUN: { echo BEGIN; %subc -nostdinc -E %s 2>&1; echo "status=$?"; echo DM; %subc -nostdinc -E -dM %s 2>&1 | grep -e __has_ -e '#define __STDC__ 1'; echo UNDEF; %subc -nostdinc -E -undef %s 2>&1; echo "status=$?"; echo REDEF; %subc -nostdinc -E '-D__has_feature(x)=1' %s 2>&1; echo "status=$?"; echo TEXT; %subc -nostdinc -E %S/Inputs/feature-tests/in-text.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// __has_feature and __has_extension are 0 for every name, anywhere in the text; the three names
// are defined, are not listed by -dM, and may be redefined by the user after a warning.
// __has_include in the text, outside #if and #elif, is an error.
int a = __has_feature(c_alignas) + __has_extension(c_alignas);
#ifdef __has_feature
int d_feature;
#endif
#ifdef __has_extension
int d_extension;
#endif
#ifdef __has_include
int d_include;
#endif
int q = __has_feature(q);

// Diagnostics come out before the output: none comes before the first line of a run that
// expects none.
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NOT: {{warning:|error:}}
// CHECK: {{^}}int a = 0 + 0;{{$}}
// CHECK: {{^}}int d_feature;{{$}}
// CHECK: {{^}}int d_extension;{{$}}
// CHECK: {{^}}int d_include;{{$}}
// CHECK: {{^}}int q = 0;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}DM{{$}}
// CHECK-NOT: __has_
// CHECK-NEXT: {{^}}#define __STDC__ 1{{$}}
// CHECK-NEXT: {{^}}UNDEF{{$}}
// CHECK-NOT: {{warning:|error:}}
// CHECK: {{^}}int d_feature;{{$}}
// CHECK: {{^}}int d_extension;{{$}}
// CHECK: {{^}}int d_include;{{$}}
// CHECK: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}REDEF{{$}}
// CHECK-NEXT: {{^}}<command-line>:1:9: warning: redefining builtin macro{{$}}
// CHECK: {{^}}int q = 1;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}TEXT{{$}}
// CHECK-NEXT: {{^}}{{.*}}/Inputs/feature-tests/in-text.c:1:9: error: '__has_include' must be used within a preprocessing directive{{$}}
// CHECK: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}END{{$}}
