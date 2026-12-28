// RUN: { f() { %subc --target=x86_64-linux-gnu --sysroot=%S/Inputs/attribute-away "$@" %s 2>&1; }; g() { f -fsyntax-only "$@"; f -E -dM "$@" | grep 'define __attribute__'; }; echo BEGIN; for w in NONE BEFORE BEFORE_OTHER AFTER BETWEEN; do echo "== $w"; one=$(g -D$w); two=$(g -D$w -isystem %S/../../lib/include); if test -n "$one"; then echo "$one"; fi; if test "$one" != "$two"; then echo "TWO COPIES: $two"; fi; done; echo END; } | %filecheck %s

// A program that defines __attribute__ itself keeps its definition, made before its first header or
// after one, as with GCC and Clang: the attributes that follow it are gone, in the C library's
// headers too (an assertion that fails is on a structure that is packed), and no redefinition is
// reported. Only a definition that is not nothing, made before the first header, becomes nothing:
// the C library's takes its place. A second directory with subc's headers makes no difference.

#ifdef BEFORE
#define __attribute__(x)
#endif
#ifdef BEFORE_OTHER
#define __attribute__(x) const
#endif
#ifdef BETWEEN
#include <features.h>
#define __attribute__(y)
#endif
#include <sys/epoll.h>
#ifdef AFTER
#define __attribute__(z)
#endif
#include <features.h>
#include <sys/cdefs.h>

struct __attribute__((packed)) packed {
  char c;
  int i;
};
_Static_assert(sizeof(struct epoll_event) != 12, "packed in the header");
_Static_assert(sizeof(struct packed) != 5, "packed in the program");

// CHECK: {{^}}BEGIN{{$}}

// CHECK-NEXT: {{^}}== NONE{{$}}
// CHECK-NEXT: {{^.*}}/own-cdefs-program-definition.check.c:30:16: error: static assertion failed due to requirement 'sizeof(struct epoll_event) != 12': packed in the header{{$}}
// CHECK-NEXT: {{^}}_Static_assert(sizeof(struct epoll_event) != 12, "packed in the header");{{$}}
// CHECK-NEXT: {{^}}               ^{{$}}
// CHECK-NEXT: {{^.*}}/own-cdefs-program-definition.check.c:30:43: note: expression evaluates to '12 != 12'{{$}}
// CHECK-NEXT: {{^}}_Static_assert(sizeof(struct epoll_event) != 12, "packed in the header");{{$}}
// CHECK-NEXT: {{^}}                                          ^{{$}}
// CHECK-NEXT: {{^.*}}/own-cdefs-program-definition.check.c:31:16: error: static assertion failed due to requirement 'sizeof(struct packed) != 5': packed in the program{{$}}
// CHECK-NEXT: {{^}}_Static_assert(sizeof(struct packed) != 5, "packed in the program");{{$}}
// CHECK-NEXT: {{^}}               ^{{$}}
// CHECK-NEXT: {{^.*}}/own-cdefs-program-definition.check.c:31:38: note: expression evaluates to '5 != 5'{{$}}
// CHECK-NEXT: {{^}}_Static_assert(sizeof(struct packed) != 5, "packed in the program");{{$}}
// CHECK-NEXT: {{^}}                                     ^{{$}}

// CHECK-NEXT: {{^}}== BEFORE{{$}}
// CHECK-NEXT: {{^}}#define __attribute__(xyz) {{$}}

// CHECK-NEXT: {{^}}== BEFORE_OTHER{{$}}
// CHECK-NEXT: {{^}}#define __attribute__(xyz) {{$}}

// CHECK-NEXT: {{^}}== AFTER{{$}}
// CHECK-NEXT: {{^.*}}/own-cdefs-program-definition.check.c:30:16: error: static assertion failed due to requirement 'sizeof(struct epoll_event) != 12': packed in the header{{$}}
// CHECK-NEXT: {{^}}_Static_assert(sizeof(struct epoll_event) != 12, "packed in the header");{{$}}
// CHECK-NEXT: {{^}}               ^{{$}}
// CHECK-NEXT: {{^.*}}/own-cdefs-program-definition.check.c:30:43: note: expression evaluates to '12 != 12'{{$}}
// CHECK-NEXT: {{^}}_Static_assert(sizeof(struct epoll_event) != 12, "packed in the header");{{$}}
// CHECK-NEXT: {{^}}                                          ^{{$}}
// CHECK-NEXT: {{^}}#define __attribute__(z) {{$}}

// CHECK-NEXT: {{^}}== BETWEEN{{$}}
// CHECK-NEXT: {{^}}#define __attribute__(y) {{$}}
// CHECK-NEXT: {{^}}END{{$}}
