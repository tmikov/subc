/* As glibc's: __attribute__ is nothing but for GCC and Clang. */
#ifndef _SYS_CDEFS_H
#define _SYS_CDEFS_H 1
#ifndef _FEATURES_H
#include <features.h>
#endif
#if !(defined __GNUC__ || defined __clang__)
# define __attribute__(xyz)	/* Ignore */
#endif
#define __THROW
extern int library_cdefs;
#endif
