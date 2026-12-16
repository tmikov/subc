#ifndef _STDINT_H
#define _STDINT_H

#include <bits/types.h>

typedef __int8_t int8_t;
typedef __uint8_t uint8_t;
typedef __int32_t int32_t;
typedef __uint32_t uint32_t;
typedef __int64_t int64_t;
typedef __uint64_t uint64_t;

#define INT8_MAX 127
#define INT32_MAX 2147483647
#define UINT32_MAX 4294967295U

#define INT64_C(c) c##L
#define UINT64_C(c) c##UL

#endif
