// Uses of deprecated and unavailable declarations of system headers, and in them: as in Clang the
// warning is not given for what a system header uses of its own, in its text or in its macros,
// whatever -Wsystem-headers says; the error is always given.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/availability-system %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { ! %subc --target=x86_64-linux-gnu -Wsystem-headers -fsyntax-only -isystem %S/Inputs/availability-system %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -isystem %S/Inputs/availability-system %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | grep -v 'expanded from macro' | %filecheck %s

typedef int userOld __attribute__((deprecated));
typedef int userGone __attribute__((unavailable));
extern int userObject __attribute__((deprecated("of the user")));
struct userMember { int old __attribute__((deprecated)); };

#include "own.h"
// CHECK: {{^}}{{.*}}own.h:8:46: error: 'sysGone' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:4:12: note: 'sysGone' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:9:1: warning: 'userOld' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-9]]:36: note: 'userOld' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:10:34: warning: 'userOld' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-11]]:36: note: 'userOld' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:11:47: warning: 'userObject' is deprecated: of the user{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-11]]:38: note: 'userObject' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:12:81: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-12]]:44: note: 'old' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:12:81: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-14]]:44: note: 'old' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:12:81: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-16]]:44: note: 'old' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:12:81: warning: 'old' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-18]]:44: note: 'old' has been explicitly marked deprecated here{{$}}

sysOld a1;
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-1]]:1: warning: 'sysOld' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:3:35: note: 'sysOld' has been explicitly marked deprecated here{{$}}
SYS_OLD a2;
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-1]]:1: warning: 'sysOld' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:3:35: note: 'sysOld' has been explicitly marked deprecated here{{$}}
SYS_USER_OLD a3;
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-1]]:1: warning: 'userOld' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-31]]:36: note: 'userOld' has been explicitly marked deprecated here{{$}}
SYS_PASS(sysOld) a4;
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-1]]:10: warning: 'sysOld' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:3:35: note: 'sysOld' has been explicitly marked deprecated here{{$}}
SYS_PASS(userOld) a5;
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-1]]:10: warning: 'userOld' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-37]]:36: note: 'userOld' has been explicitly marked deprecated here{{$}}
SYS_PASS(userGone) a6;
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-1]]:10: error: 'userGone' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-39]]:13: note: 'userGone' has been explicitly marked unavailable here{{$}}
SYS_DECLARE(a7);
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-1]]:1: warning: 'sysOld' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:3:35: note: 'sysOld' has been explicitly marked deprecated here{{$}}
int a8(void) {
  return SYS_GONE() + sysGone + sysCall() + SYS_PASS(sysCall)();
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-1]]:10: error: 'sysGone' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:4:12: note: 'sysGone' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-3]]:23: error: 'sysGone' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:4:12: note: 'sysGone' has been explicitly marked unavailable here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-5]]:33: warning: 'sysCall' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:5:34: note: 'sysCall' has been explicitly marked deprecated here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-system.check.c:[[@LINE-7]]:54: warning: 'sysCall' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}own.h:5:34: note: 'sysCall' has been explicitly marked deprecated here{{$}}
}
// CHECK-NEXT: END
