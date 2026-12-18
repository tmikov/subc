/* stddef.h: common definitions (C11 7.19). */

#ifndef __SIZE_TYPE__
#error "stddef.h needs the predefined macros of a target: use --target=<name> and no -undef"
#endif

/* The C library asks for single definitions by defining __need_NAME before the include. Without
   a request everything is defined. */
#if !defined(__need_size_t) && !defined(__need_ptrdiff_t) && !defined(__need_wchar_t) && \
    !defined(__need_NULL) && !defined(__need_wint_t)
#ifndef _STDDEF_H
#define _STDDEF_H
#define __need_size_t
#define __need_ptrdiff_t
#define __need_wchar_t
#define __need_NULL
#define __subc_need_rest
#endif
#endif

#ifdef __need_size_t
#undef __need_size_t
#ifndef _SIZE_T
#define _SIZE_T
typedef __SIZE_TYPE__ size_t;
#endif
#endif

#ifdef __need_ptrdiff_t
#undef __need_ptrdiff_t
#ifndef _PTRDIFF_T
#define _PTRDIFF_T
typedef __PTRDIFF_TYPE__ ptrdiff_t;
#endif
#endif

#ifdef __need_wchar_t
#undef __need_wchar_t
#ifndef _WCHAR_T
#define _WCHAR_T
typedef __WCHAR_TYPE__ wchar_t;
#endif
#endif

/* wint_t is not part of stddef.h; it is defined only on request. */
#ifdef __need_wint_t
#undef __need_wint_t
#ifndef _WINT_T
#define _WINT_T
typedef __WINT_TYPE__ wint_t;
#endif
#endif

#ifdef __need_NULL
#undef __need_NULL
#undef NULL
#define NULL ((void *)0)
#endif

#ifdef __subc_need_rest
#undef __subc_need_rest
#ifdef __APPLE__
/* Clang's max_align_t on macOS is long double. */
typedef long double max_align_t;
#else
typedef struct {
  long long __max_align_ll;
  long double __max_align_ld;
} max_align_t;
#endif
#define offsetof(type, member) __builtin_offsetof(type, member)
#endif
