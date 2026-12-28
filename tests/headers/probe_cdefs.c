/* A check of subc's own sys/cdefs.h with the headers of the host's C library: they, and what
   follows them, keep their attributes. It is for subc, and for the compiler that builds subc told
   not to say that it is GCC or Clang, so that glibc defines __attribute__ away. */

#include <sys/cdefs.h>
#ifdef __linux__
#include <sys/epoll.h>
#endif

#ifndef __SUBC_SYS_CDEFS_H
#error "the C library's sys/cdefs.h was found first"
#endif
#ifdef __attribute__
#error "__attribute__ is a macro"
#endif

/* An attribute in a header: the structure is packed on x86-64 only. */
#ifdef __linux__
#ifdef __x86_64__
_Static_assert(sizeof(struct epoll_event) == 12, "struct epoll_event size");
#else
_Static_assert(sizeof(struct epoll_event) == 16, "struct epoll_event size");
#endif
#endif

/* The attributes after them. A static function that `weakref` does not make an alias, or that
   `cleanup` does not call, is one that is not defined, or not used: a warning. */
struct packed {
  char c;
  int i;
} __attribute__((packed));
_Static_assert(sizeof(struct packed) == 5, "packed");
struct aligned {
  char c;
} __attribute__((aligned(32)));
_Static_assert(_Alignof(struct aligned) == 32, "aligned");

#ifdef __linux__
extern int target(void);
static int alias(void) __attribute__((weakref("target")));
#else
static int alias(void) {
  return 0;
}
#endif

static void release(int *p) {
  *p = 0;
}

int probe(void) {
  int x __attribute__((cleanup(release))) = alias();
  return x;
}
