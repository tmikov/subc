// RUN: { echo BEGIN; %subc -E --target=x86_64-linux-gnu -nostdlibinc %s 2>&1 | grep -v -e '^# [0-9]' -e '^ *$'; echo DEFINES; %subc -E -dM -undef -nostdlibinc %s 2>&1; echo END; } | %filecheck %s

// subc's stdbool.h, stdalign.h, stdnoreturn.h and iso646.h: the keyword macros of C11. Each
// header can be included more than once.

#include <stdbool.h>
#include <stdalign.h>
#include <stdnoreturn.h>
#include <iso646.h>
#include <stdbool.h>
#include <stdalign.h>
#include <stdnoreturn.h>
#include <iso646.h>

"bool" bool
"true" true
"false" false
"__bool_true_false_are_defined" __bool_true_false_are_defined
"alignas" alignas
"alignof" alignof
"__alignas_is_defined" __alignas_is_defined
"__alignof_is_defined" __alignof_is_defined
"noreturn" noreturn
"and" and
"and_eq" and_eq
"bitand" bitand
"bitor" bitor
"compl" compl
"not" not
"not_eq" not_eq
"or" or
"or_eq" or_eq
"xor" xor
"xor_eq" xor_eq

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}"bool" _Bool{{$}}
// CHECK-NEXT: {{^}}"true" 1{{$}}
// CHECK-NEXT: {{^}}"false" 0{{$}}
// CHECK-NEXT: {{^}}"__bool_true_false_are_defined" 1{{$}}
// CHECK-NEXT: {{^}}"alignas" _Alignas{{$}}
// CHECK-NEXT: {{^}}"alignof" _Alignof{{$}}
// CHECK-NEXT: {{^}}"__alignas_is_defined" 1{{$}}
// CHECK-NEXT: {{^}}"__alignof_is_defined" 1{{$}}
// CHECK-NEXT: {{^}}"noreturn" _Noreturn{{$}}
// CHECK-NEXT: {{^}}"and" &&{{$}}
// CHECK-NEXT: {{^}}"and_eq" &={{$}}
// CHECK-NEXT: {{^}}"bitand" &{{$}}
// CHECK-NEXT: {{^}}"bitor" |{{$}}
// CHECK-NEXT: {{^}}"compl" ~{{$}}
// CHECK-NEXT: {{^}}"not" !{{$}}
// CHECK-NEXT: {{^}}"not_eq" !={{$}}
// CHECK-NEXT: {{^}}"or" ||{{$}}
// CHECK-NEXT: {{^}}"or_eq" |={{$}}
// CHECK-NEXT: {{^}}"xor" ^{{$}}
// CHECK-NEXT: {{^}}"xor_eq" ^={{$}}
// CHECK-NEXT: {{^}}DEFINES{{$}}
// CHECK-NEXT: {{^}}#define _ISO646_H {{$}}
// CHECK-NEXT: {{^}}#define _STDALIGN_H {{$}}
// CHECK-NEXT: {{^}}#define _STDBOOL_H {{$}}
// CHECK-NEXT: {{^}}#define _STDNORETURN_H {{$}}
// CHECK-NEXT: {{^}}#define __STDC_HOSTED__ 1{{$}}
// CHECK-NEXT: {{^}}#define __STDC_NO_ATOMICS__ 1{{$}}
// CHECK-NEXT: {{^}}#define __STDC_UTF_16__ 1{{$}}
// CHECK-NEXT: {{^}}#define __STDC_UTF_32__ 1{{$}}
// CHECK-NEXT: {{^}}#define __STDC_VERSION__ 201112L{{$}}
// CHECK-NEXT: {{^}}#define __STDC__ 1{{$}}
// CHECK-NEXT: {{^}}#define __alignas_is_defined 1{{$}}
// CHECK-NEXT: {{^}}#define __alignof_is_defined 1{{$}}
// CHECK-NEXT: {{^}}#define __bool_true_false_are_defined 1{{$}}
// CHECK-NEXT: {{^}}#define alignas _Alignas{{$}}
// CHECK-NEXT: {{^}}#define alignof _Alignof{{$}}
// CHECK-NEXT: {{^}}#define and &&{{$}}
// CHECK-NEXT: {{^}}#define and_eq &={{$}}
// CHECK-NEXT: {{^}}#define bitand &{{$}}
// CHECK-NEXT: {{^}}#define bitor |{{$}}
// CHECK-NEXT: {{^}}#define bool _Bool{{$}}
// CHECK-NEXT: {{^}}#define compl ~{{$}}
// CHECK-NEXT: {{^}}#define false 0{{$}}
// CHECK-NEXT: {{^}}#define noreturn _Noreturn{{$}}
// CHECK-NEXT: {{^}}#define not !{{$}}
// CHECK-NEXT: {{^}}#define not_eq !={{$}}
// CHECK-NEXT: {{^}}#define or ||{{$}}
// CHECK-NEXT: {{^}}#define or_eq |={{$}}
// CHECK-NEXT: {{^}}#define true 1{{$}}
// CHECK-NEXT: {{^}}#define xor ^{{$}}
// CHECK-NEXT: {{^}}#define xor_eq ^={{$}}
// CHECK-NEXT: {{^}}END{{$}}
