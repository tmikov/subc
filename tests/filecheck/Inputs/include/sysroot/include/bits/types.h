#ifndef _BITS_TYPES_H
#define _BITS_TYPES_H

#include <bits/config.h>

typedef signed char __int8_t;
typedef unsigned char __uint8_t;
typedef int __int32_t;
typedef unsigned int __uint32_t;
#if __WORDSIZE == 64
typedef long __int64_t;
typedef unsigned long __uint64_t;
#else
typedef long long __int64_t;
typedef unsigned long long __uint64_t;
#endif

#endif
