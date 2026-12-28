/* sys/cdefs.h: the C library's, without its definition of __attribute__.

   For a compiler that says it is neither GCC nor Clang, as subc on Linux, glibc's sys/cdefs.h
   defines __attribute__(xyz) as nothing. All its headers include it: their structures lose `packed`
   and `aligned`, and with them the layout of the system's ABI, and so does the program that
   includes them. subc knows the attributes, so the definition goes.

   One that the program has made itself stays, as with GCC and Clang. If it was made before the
   first header, glibc's has taken its place, which makes no difference where both are nothing.
   The macOS SDK's sys/cdefs.h defines no __attribute__, and nothing changes there.

   No include guard: with subc's headers in two directories, both files must pass on to the next
   one. The library's has its own. */

#define __SUBC_SYS_CDEFS_H
#ifdef __attribute__
#include_next <sys/cdefs.h>
#else
#include_next <sys/cdefs.h>
#undef __attribute__
#endif
