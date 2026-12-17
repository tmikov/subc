// RUN: { e() { echo "== $1 $2"; %subc -E --target=$2 -nostdlibinc -DSEQ_$1 %s 2>&1 | grep -v -e '^# [0-9]' -e '^ *$'; }; echo BEGIN; e full x86_64-linux-gnu; e full aarch64-linux-gnu; e req x86_64-linux-gnu; e req_full x86_64-linux-gnu; e full_req x86_64-linux-gnu; e full_full x86_64-linux-gnu; e err_h x86_64-linux-gnu; e stdio_h x86_64-linux-gnu; echo END; } | %filecheck %s

// subc's stdarg.h. The C library includes it with __need___va_list defined to get only the type
// __gnuc_va_list, and tests __GNUC_VA_LIST to see that it got it.

#ifdef SEQ_full
#include <stdarg.h>
#endif

#ifdef SEQ_req
#define __need___va_list
#include <stdarg.h>
#endif

#ifdef SEQ_req_full
#define __need___va_list
#include <stdarg.h>
#include <stdarg.h>
#endif

#ifdef SEQ_full_req
#include <stdarg.h>
#define __need___va_list
#include <stdarg.h>
#endif

#ifdef SEQ_full_full
#include <stdarg.h>
#include <stdarg.h>
#endif

// What glibc's err.h does.
#ifdef SEQ_err_h
#define __need___va_list
#include <stdarg.h>
#ifndef __GNUC_VA_LIST
# define __gnuc_va_list void *
#endif
__gnuc_va_list x;
#endif

// What glibc's stdio.h does, followed by a full include.
#ifdef SEQ_stdio_h
#define __need___va_list
#include <stdarg.h>
#ifndef _VA_LIST_DEFINED
typedef __gnuc_va_list va_list;
#define _VA_LIST_DEFINED
#endif
#include <stdarg.h>
#endif

probe va_start(ap, last) va_arg(ap, int)
probe va_end(ap) va_copy(d, s)
#ifdef __GNUC_VA_LIST
GNUC_VA_LIST defined
#endif
#ifdef __need___va_list
request still defined
#endif

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== full x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef __builtin_va_list __gnuc_va_list;{{$}}
// CHECK-NEXT: {{^}}typedef __gnuc_va_list va_list;{{$}}
// CHECK-NEXT: {{^}}probe __builtin_va_start(ap, last) __builtin_va_arg(ap, int){{$}}
// CHECK-NEXT: {{^}}probe __builtin_va_end(ap) __builtin_va_copy(d, s){{$}}
// CHECK-NEXT: {{^}}GNUC_VA_LIST defined{{$}}
// CHECK-NEXT: {{^}}== full aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef __builtin_va_list __gnuc_va_list;{{$}}
// CHECK-NEXT: {{^}}typedef __gnuc_va_list va_list;{{$}}
// CHECK-NEXT: {{^}}probe __builtin_va_start(ap, last) __builtin_va_arg(ap, int){{$}}
// CHECK-NEXT: {{^}}probe __builtin_va_end(ap) __builtin_va_copy(d, s){{$}}
// CHECK-NEXT: {{^}}GNUC_VA_LIST defined{{$}}
// CHECK-NEXT: {{^}}== req x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef __builtin_va_list __gnuc_va_list;{{$}}
// CHECK-NEXT: {{^}}probe va_start(ap, last) va_arg(ap, int){{$}}
// CHECK-NEXT: {{^}}probe va_end(ap) va_copy(d, s){{$}}
// CHECK-NEXT: {{^}}GNUC_VA_LIST defined{{$}}
// CHECK-NEXT: {{^}}== req_full x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef __builtin_va_list __gnuc_va_list;{{$}}
// CHECK-NEXT: {{^}}typedef __gnuc_va_list va_list;{{$}}
// CHECK-NEXT: {{^}}probe __builtin_va_start(ap, last) __builtin_va_arg(ap, int){{$}}
// CHECK-NEXT: {{^}}probe __builtin_va_end(ap) __builtin_va_copy(d, s){{$}}
// CHECK-NEXT: {{^}}GNUC_VA_LIST defined{{$}}
// CHECK-NEXT: {{^}}== full_req x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef __builtin_va_list __gnuc_va_list;{{$}}
// CHECK-NEXT: {{^}}typedef __gnuc_va_list va_list;{{$}}
// CHECK-NEXT: {{^}}probe __builtin_va_start(ap, last) __builtin_va_arg(ap, int){{$}}
// CHECK-NEXT: {{^}}probe __builtin_va_end(ap) __builtin_va_copy(d, s){{$}}
// CHECK-NEXT: {{^}}GNUC_VA_LIST defined{{$}}
// CHECK-NEXT: {{^}}== full_full x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef __builtin_va_list __gnuc_va_list;{{$}}
// CHECK-NEXT: {{^}}typedef __gnuc_va_list va_list;{{$}}
// CHECK-NEXT: {{^}}probe __builtin_va_start(ap, last) __builtin_va_arg(ap, int){{$}}
// CHECK-NEXT: {{^}}probe __builtin_va_end(ap) __builtin_va_copy(d, s){{$}}
// CHECK-NEXT: {{^}}GNUC_VA_LIST defined{{$}}
// CHECK-NEXT: {{^}}== err_h x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef __builtin_va_list __gnuc_va_list;{{$}}
// CHECK-NEXT: {{^}}__gnuc_va_list x;{{$}}
// CHECK-NEXT: {{^}}probe va_start(ap, last) va_arg(ap, int){{$}}
// CHECK-NEXT: {{^}}probe va_end(ap) va_copy(d, s){{$}}
// CHECK-NEXT: {{^}}GNUC_VA_LIST defined{{$}}
// CHECK-NEXT: {{^}}== stdio_h x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}typedef __builtin_va_list __gnuc_va_list;{{$}}
// CHECK-NEXT: {{^}}typedef __gnuc_va_list va_list;{{$}}
// CHECK-NEXT: {{^}}probe __builtin_va_start(ap, last) __builtin_va_arg(ap, int){{$}}
// CHECK-NEXT: {{^}}probe __builtin_va_end(ap) __builtin_va_copy(d, s){{$}}
// CHECK-NEXT: {{^}}GNUC_VA_LIST defined{{$}}
// CHECK-NEXT: {{^}}END{{$}}
