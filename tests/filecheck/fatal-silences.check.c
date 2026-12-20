// RUN: { ! %subc -fsyntax-only %s 2>&1; echo END; } | %filecheck %s

// Nothing is reported after a fatal error, as in Clang: the #include is read before the string
// literal is converted (to look for another piece), so the error of the escape sequence comes
// after the fatal error and is silenced.
// clang-format off
const char *s = "\q"
#include "fatal-silences-missing.h"
;

// CHECK: {{.*}}fatal-silences.check.c:8:10: fatal error: 'fatal-silences-missing.h' file not found{{$}}
// CHECK-NEXT: {{^}}#include "fatal-silences-missing.h"{{$}}
// CHECK-NEXT: {{^}}         ^~~~~~~~~~~~~~~~~~~~~~~~~~{{$}}
// CHECK-NEXT: {{^}}END{{$}}
