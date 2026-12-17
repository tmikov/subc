// RUN: { e() { echo "== $1 $2"; %subc -E --target=$2 -nostdlibinc -DSEQ_$1 %s 2>&1 | grep -v -e '^# [0-9]' -e '^ *$'; }; echo BEGIN; e full x86_64-linux-gnu; e full aarch64-linux-gnu; e size_t x86_64-linux-gnu; e ptrdiff_t x86_64-linux-gnu; e wchar_t x86_64-linux-gnu; e wchar_t aarch64-linux-gnu; e NULL x86_64-linux-gnu; e wint_t x86_64-linux-gnu; e two x86_64-linux-gnu; e twice x86_64-linux-gnu; e req_full x86_64-linux-gnu; e full_req x86_64-linux-gnu; e full_full x86_64-linux-gnu; e full_wint x86_64-linux-gnu; echo '== undef'; %subc -E -undef -nostdlibinc -DSEQ_full %s 2>&1 | grep -e 'error' -e '^In file'; echo "status=${PIPESTATUS[0]}"; echo END; } | %filecheck %s

// subc's stddef.h. Without a request it defines size_t, ptrdiff_t, wchar_t, max_align_t, NULL and
// offsetof. The C library asks for single definitions by defining __need_NAME first: such an
// include defines only what was asked for, once, and undefines the request.

#ifdef SEQ_full
#include <stddef.h>
#endif

#ifdef SEQ_size_t
#define __need_size_t
#include <stddef.h>
#endif

#ifdef SEQ_ptrdiff_t
#define __need_ptrdiff_t
#include <stddef.h>
#endif

#ifdef SEQ_wchar_t
#define __need_wchar_t
#include <stddef.h>
#endif

#ifdef SEQ_NULL
#define __need_NULL
#include <stddef.h>
#endif

#ifdef SEQ_wint_t
#define __need_wint_t
#include <stddef.h>
#endif

#ifdef SEQ_two
#define __need_size_t
#define __need_NULL
#include <stddef.h>
#endif

#ifdef SEQ_twice
#define __need_size_t
#include <stddef.h>
#define __need_size_t
#include <stddef.h>
#endif

#ifdef SEQ_req_full
#define __need_ptrdiff_t
#include <stddef.h>
#include <stddef.h>
#endif

#ifdef SEQ_full_req
#include <stddef.h>
#define __need_size_t
#include <stddef.h>
#define __need_NULL
#include <stddef.h>
#endif

#ifdef SEQ_full_full
#include <stddef.h>
#include <stddef.h>
#endif

#ifdef SEQ_full_wint
#include <stddef.h>
#define __need_wint_t
#include <stddef.h>
#endif

probe NULL offsetof(struct s, m)
#if defined(__need_size_t) || defined(__need_ptrdiff_t) || defined(__need_wchar_t) || \
    defined(__need_NULL) || defined(__need_wint_t) || defined(__subc_need_rest)
request still defined
#endif

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== full x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef long unsigned int size_t;{{$}}
// CHECK-NEXT: {{^}}typedef long int ptrdiff_t;{{$}}
// CHECK-NEXT: {{^}}typedef int wchar_t;{{$}}
// CHECK-NEXT: {{^}}typedef struct {{[{]$}}
// CHECK-NEXT: {{^}}  long long __max_align_ll;{{$}}
// CHECK-NEXT: {{^}}  long double __max_align_ld;{{$}}
// CHECK-NEXT: {{^}}} max_align_t;{{$}}
// CHECK-NEXT: {{^}}probe ((void *)0) __builtin_offsetof(struct s, m){{$}}
// CHECK-NEXT: {{^}}== full aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef long unsigned int size_t;{{$}}
// CHECK-NEXT: {{^}}typedef long int ptrdiff_t;{{$}}
// CHECK-NEXT: {{^}}typedef unsigned int wchar_t;{{$}}
// CHECK-NEXT: {{^}}typedef struct {{[{]$}}
// CHECK-NEXT: {{^}}  long long __max_align_ll;{{$}}
// CHECK-NEXT: {{^}}  long double __max_align_ld;{{$}}
// CHECK-NEXT: {{^}}} max_align_t;{{$}}
// CHECK-NEXT: {{^}}probe ((void *)0) __builtin_offsetof(struct s, m){{$}}
// CHECK-NEXT: {{^}}== size_t x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef long unsigned int size_t;{{$}}
// CHECK-NEXT: {{^}}probe NULL offsetof(struct s, m){{$}}
// CHECK-NEXT: {{^}}== ptrdiff_t x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef long int ptrdiff_t;{{$}}
// CHECK-NEXT: {{^}}probe NULL offsetof(struct s, m){{$}}
// CHECK-NEXT: {{^}}== wchar_t x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef int wchar_t;{{$}}
// CHECK-NEXT: {{^}}probe NULL offsetof(struct s, m){{$}}
// CHECK-NEXT: {{^}}== wchar_t aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef unsigned int wchar_t;{{$}}
// CHECK-NEXT: {{^}}probe NULL offsetof(struct s, m){{$}}
// CHECK-NEXT: {{^}}== NULL x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}probe ((void *)0) offsetof(struct s, m){{$}}
// CHECK-NEXT: {{^}}== wint_t x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef unsigned int wint_t;{{$}}
// CHECK-NEXT: {{^}}probe NULL offsetof(struct s, m){{$}}
// CHECK-NEXT: {{^}}== two x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef long unsigned int size_t;{{$}}
// CHECK-NEXT: {{^}}probe ((void *)0) offsetof(struct s, m){{$}}
// CHECK-NEXT: {{^}}== twice x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef long unsigned int size_t;{{$}}
// CHECK-NEXT: {{^}}probe NULL offsetof(struct s, m){{$}}
// CHECK-NEXT: {{^}}== req_full x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef long int ptrdiff_t;{{$}}
// CHECK-NEXT: {{^}}typedef long unsigned int size_t;{{$}}
// CHECK-NEXT: {{^}}typedef int wchar_t;{{$}}
// CHECK-NEXT: {{^}}typedef struct {{[{]$}}
// CHECK-NEXT: {{^}}  long long __max_align_ll;{{$}}
// CHECK-NEXT: {{^}}  long double __max_align_ld;{{$}}
// CHECK-NEXT: {{^}}} max_align_t;{{$}}
// CHECK-NEXT: {{^}}probe ((void *)0) __builtin_offsetof(struct s, m){{$}}
// CHECK-NEXT: {{^}}== full_req x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef long unsigned int size_t;{{$}}
// CHECK-NEXT: {{^}}typedef long int ptrdiff_t;{{$}}
// CHECK-NEXT: {{^}}typedef int wchar_t;{{$}}
// CHECK-NEXT: {{^}}typedef struct {{[{]$}}
// CHECK-NEXT: {{^}}  long long __max_align_ll;{{$}}
// CHECK-NEXT: {{^}}  long double __max_align_ld;{{$}}
// CHECK-NEXT: {{^}}} max_align_t;{{$}}
// CHECK-NEXT: {{^}}probe ((void *)0) __builtin_offsetof(struct s, m){{$}}
// CHECK-NEXT: {{^}}== full_full x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef long unsigned int size_t;{{$}}
// CHECK-NEXT: {{^}}typedef long int ptrdiff_t;{{$}}
// CHECK-NEXT: {{^}}typedef int wchar_t;{{$}}
// CHECK-NEXT: {{^}}typedef struct {{[{]$}}
// CHECK-NEXT: {{^}}  long long __max_align_ll;{{$}}
// CHECK-NEXT: {{^}}  long double __max_align_ld;{{$}}
// CHECK-NEXT: {{^}}} max_align_t;{{$}}
// CHECK-NEXT: {{^}}probe ((void *)0) __builtin_offsetof(struct s, m){{$}}
// CHECK-NEXT: {{^}}== full_wint x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef long unsigned int size_t;{{$}}
// CHECK-NEXT: {{^}}typedef long int ptrdiff_t;{{$}}
// CHECK-NEXT: {{^}}typedef int wchar_t;{{$}}
// CHECK-NEXT: {{^}}typedef struct {{[{]$}}
// CHECK-NEXT: {{^}}  long long __max_align_ll;{{$}}
// CHECK-NEXT: {{^}}  long double __max_align_ld;{{$}}
// CHECK-NEXT: {{^}}} max_align_t;{{$}}
// CHECK-NEXT: {{^}}typedef unsigned int wint_t;{{$}}
// CHECK-NEXT: {{^}}probe ((void *)0) __builtin_offsetof(struct s, m){{$}}
// Without the macros of a target (-undef) the header stops with an error.
// CHECK-NEXT: {{^}}== undef{{$}}
// CHECK-NEXT: {{^}}In file included from {{.*}}own-stddef.check.c:8:{{$}}
// The text, whose end is checked in the line that shows the directive.
// CHECK-NEXT: {{^.*}}/subc/include/stddef.h:4:2: error: "stddef.h needs the predefined macros of
// CHECK-NEXT: {{^}}#error "{{.*}}a target: use --target=<name> and no -undef"{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}END{{$}}
