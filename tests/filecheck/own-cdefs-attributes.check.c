// RUN: { f() { %subc -fsyntax-only --target=x86_64-linux-gnu --sysroot=%S/Inputs/attribute-away "-DHEADER=$1" %s 2>&1; echo "status=$?"; }; echo BEGIN; A=$(f '<sys/epoll.h>'); echo "$A"; for h in '<sys/cdefs.h>' '"sys/cdefs.h"' '<features.h>'; do [ "$(f "$h")" = "$A" ] && echo "same: $h"; done; echo END; } | %filecheck %s

// The C library of Inputs/attribute-away, as glibc, defines __attribute__ as nothing for a compiler
// that says it is neither GCC nor Clang. subc's own sys/cdefs.h takes the definition back: the
// attributes in the library's headers, and in the program after them, are there, whichever header
// comes first.

#include HEADER
#include <sys/epoll.h>

_Static_assert(sizeof(struct epoll_event) == 12, "packed, in the header");

struct packed {
  char c;
  int i;
} __attribute__((packed));
_Static_assert(sizeof(struct packed) == 5, "packed");

struct aligned {
  char c;
} __attribute__((aligned(64)));
_Static_assert(_Alignof(struct aligned) == 64, "aligned");

typedef int word __attribute__((mode(DI)));
_Static_assert(sizeof(word) == 8, "mode");

// The use of an alias is no use of a static function that is not defined.
extern int target(void);
static int alias(void) __attribute__((weakref("target")));
int use(void) {
  return alias();
}

// `cleanup` is a use of its function.
static void release(int *p);
void probe(void) {
  int x __attribute__((cleanup(release))) = 0;
}

int nonsense __attribute__((nonsense));

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^.*}}.c:40:29: warning: unknown attribute 'nonsense' ignored{{$}}
// CHECK-NEXT: {{^}}int nonsense __attribute__((nonsense));{{$}}
// CHECK-NEXT: {{^}}                            ^{{$}}
// CHECK-NEXT: {{^.*}}.c:35:13: warning: function 'release' has internal linkage but is not defined{{$}}
// CHECK-NEXT: {{^}}static void release(int *p);{{$}}
// CHECK-NEXT: {{^}}            ^{{$}}
// CHECK-NEXT: {{^.*}}.c:37:32: note: used here{{$}}
// CHECK-NEXT: {{^}}  int x __attribute__((cleanup(release))) = 0;{{$}}
// CHECK-NEXT: {{^}}                               ^{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}same: <sys/cdefs.h>{{$}}
// CHECK-NEXT: {{^}}same: "sys/cdefs.h"{{$}}
// CHECK-NEXT: {{^}}same: <features.h>{{$}}
// CHECK-NEXT: {{^}}END{{$}}
