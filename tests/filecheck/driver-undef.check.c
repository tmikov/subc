// RUN: { echo UNDEF; %subc -E -undef --target=x86_64-linux-gnu %s; echo UNDEF-AARCH64; %subc -E --target=aarch64-linux-gnu -undef %s; echo U; %subc -E --target=x86_64-linux-gnu -U__linux__ %s; echo D-U; %subc -E --target=x86_64-linux-gnu -DX=1 -UX %s; echo U-D; %subc -E --target=x86_64-linux-gnu -UX -DX=1 %s; echo U-SEPARATE; %subc -E --target=x86_64-linux-gnu -DX=1 -U X %s; echo D-SEPARATE; %subc -E --target=x86_64-linux-gnu -D X=7 %s; %subc -E --target=x86_64-linux-gnu -D X %s; echo D-BUILTIN; %subc -E --target=x86_64-linux-gnu -D__linux__=5 %s 2>/dev/null; echo "status=$?"; %subc -E --target=x86_64-linux-gnu -D__linux__=5 %s 2>&1 >/dev/null; echo END; } | %filecheck %s

__x86_64__ __linux__ __subc__ __STDC__ __STDC_VERSION__ X
#if 'a' - 'b' < 0
signed_char
#else
unsigned_char
#endif

// -undef: none of the macros of <built-in>, not even __subc__; the macros of the standard stay,
// and the target still decides whether char is signed.
// CHECK: {{^}}UNDEF{{$}}
// CHECK: {{^}}__x86_64__ __linux__ __subc__ 1 201112L X{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}signed_char{{$}}
// CHECK: {{^}}UNDEF-AARCH64{{$}}
// CHECK: {{^}}__x86_64__ __linux__ __subc__ 1 201112L X{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}unsigned_char{{$}}

// -U undefines one macro; -D and -U take effect in the order of the command line.
// CHECK: {{^}}U{{$}}
// CHECK: {{^}}1 __linux__ 1 1 201112L X{{$}}
// CHECK: {{^}}D-U{{$}}
// CHECK: {{^}}1 1 1 1 201112L X{{$}}
// CHECK: {{^}}U-D{{$}}
// CHECK: {{^}}1 1 1 1 201112L 1{{$}}
// CHECK: {{^}}U-SEPARATE{{$}}
// CHECK: {{^}}1 1 1 1 201112L X{{$}}

// -D takes its argument also as the next one.
// CHECK: {{^}}D-SEPARATE{{$}}
// CHECK: {{^}}1 1 1 1 201112L 7{{$}}
// CHECK: {{^}}1 1 1 1 201112L 1{{$}}

// A -D of a macro of <built-in> redefines it, with the warning.
// CHECK: {{^}}D-BUILTIN{{$}}
// CHECK: {{^}}1 5 1 1 201112L X{{$}}
// CHECK: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}<command-line>:1:9: warning: '__linux__' macro redefined{{$}}
// CHECK-NEXT: {{^}}#define __linux__ 5 {{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
// CHECK-NEXT: {{^}}<built-in>:{{[0-9]+}}:9: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}#define __linux__ 1{{$}}
// CHECK-NEXT: {{^}}        ^{{$}}
// CHECK-NEXT: {{^}}END{{$}}
