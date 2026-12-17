// RUN: { echo BEGIN; %subc -nostdinc -E -isystem %S/Inputs/include/sysroot/include %S/Inputs/include/sysroot/m.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// An imitation of the headers of a C library, found through -isystem: guarded headers that
// include each other, assert.h included twice with NDEBUG defined in between, a macro
// redefined and extra tokens after #endif (warnings that system headers do not report).
// Every marker while the output is in a header ends with 3; headers that print no tokens
// (bits/config.h, the second inclusions) get no markers.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/sysroot/m.c"{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/sysroot/include/stdio.h" 1 3{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/sysroot/include/stddef.h" 1 3{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}typedef unsigned long size_t;{{$}}
// CHECK-NEXT: {{^}}typedef long ptrdiff_t;{{$}}
// CHECK-NEXT: {{^}}# 5 "{{.*}}/sysroot/include/stdio.h" 2 3{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/sysroot/include/bits/types.h" 1 3{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}typedef signed char __int8_t;{{$}}
// CHECK-NEXT: {{^}}typedef unsigned char __uint8_t;{{$}}
// CHECK-NEXT: {{^}}typedef int __int32_t;{{$}}
// CHECK-NEXT: {{^}}typedef unsigned int __uint32_t;{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}typedef long __int64_t;{{$}}
// CHECK-NEXT: {{^}}typedef unsigned long __uint64_t;{{$}}
// CHECK-NEXT: {{^}}# 10 "{{.*}}/sysroot/include/stdio.h" 2 3{{$}}
// CHECK-NEXT: {{^}}typedef struct _IO_FILE FILE;{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}extern FILE *stdin;{{$}}
// CHECK-NEXT: {{^}}extern FILE *stdout;{{$}}
// CHECK-NEXT: {{^}}extern FILE *stderr;{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}int fprintf(FILE *stream, const char *format, ...);{{$}}
// CHECK-NEXT: {{^}}int putc(int c, FILE *stream);{{$}}
// CHECK-NEXT: {{^}}# 2 "{{.*}}/sysroot/m.c" 2{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/sysroot/include/stdint.h" 1 3{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}typedef __int8_t int8_t;{{$}}
// CHECK-NEXT: {{^}}typedef __uint8_t uint8_t;{{$}}
// CHECK-NEXT: {{^}}typedef __int32_t int32_t;{{$}}
// CHECK-NEXT: {{^}}typedef __uint32_t uint32_t;{{$}}
// CHECK-NEXT: {{^}}typedef __int64_t int64_t;{{$}}
// CHECK-NEXT: {{^}}typedef __uint64_t uint64_t;{{$}}
// CHECK-NEXT: {{^}}# 3 "{{.*}}/sysroot/m.c" 2{{$}}
// CHECK-NEXT: {{^}}# 1 "{{.*}}/sysroot/include/assert.h" 1 3{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}void __assert_fail(const char *expr, const char *file, unsigned line);{{$}}
// CHECK-NEXT: {{^}}# 7 "{{.*}}/sysroot/m.c" 2{{$}}
// CHECK-NEXT: {{^}}struct pos {{{$}}
// CHECK-NEXT: {{^}}  int32_t line;{{$}}
// CHECK-NEXT: {{^}}  uint64_t offset;{{$}}
// CHECK-NEXT: {{^}}};{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}int main(void) {{{$}}
// CHECK-NEXT: {{^}}  int32_t x = 2147483647;{{$}}
// CHECK-NEXT: {{^}}  uint64_t big = 1UL << 40;{{$}}
// CHECK-NEXT: {{^}}  int64_t neg = -5L;{{$}}
// CHECK-NEXT: {{^}}  char buf[8192];{{$}}
// CHECK-NEXT: {{^}}  size_t at = ((size_t)&((struct pos *)0)->offset);{{$}}
// CHECK-NEXT: {{^}}  ((x > 0) ? (void)0 : __assert_fail("x > 0", "{{.*}}/sysroot/m.c", 18));{{$}}
// CHECK-NEXT: {{^}}  putc(('a'), stdout);{{$}}
// CHECK-NEXT: {{^}}  return x == (-1) ? 1 : (int)(big + (uint64_t)neg + at);{{$}}
// CHECK-NEXT: {{^}}}{{$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^$}}
// CHECK-NEXT: {{^}}void check(int8_t y) {{{$}}
// CHECK-NEXT: {{^}}  ((void)0);{{$}}
// CHECK-NEXT: {{^}}  _Static_assert(sizeof(int8_t) == 1, "int8_t");{{$}}
// CHECK-NEXT: {{^}}  if (stdin == ((void *)0)){{$}}
// CHECK-NEXT: {{^}}    return;{{$}}
// CHECK-NEXT: {{^}}  fprintf(stderr, "%d %u\n", y, 4294967295U);{{$}}
// CHECK-NEXT: {{^}}}{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
