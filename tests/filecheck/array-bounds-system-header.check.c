// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -isystem %S/Inputs/array-bounds-system %s 2>&1; } | grep 'warning:' | %filecheck %s
// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -Wsystem-headers -isystem %S/Inputs/array-bounds-system %s 2>&1; } | grep 'subscripts.h.*warning:' > %t; grep -c . %t | grep -x 1; grep ':4:49: warning: array index -1 is before the beginning of the array' %t

// An index past the end is not warned of if the `]` was written in a system header and the index in
// the same file; a negative one is.

#include <subscripts.h>

int seventh(void) { return SEVENTH(a); }
int seventhIn(void) { return SEVENTH_IN(a); }
int before(void) { return BEFORE(a); }
// CHECK: :[[@LINE-1]]:34: warning: array index -1 is before the beginning of the array
int at(void) { return AT(a, 7); }
// CHECK-NEXT: :[[@LINE-1]]:26: warning: array index 7 is past the end of the array (that has type 'int[4]')
int atPlus(void) { return AT_PLUS(a, 4); }
int plusAt(void) { return PLUS_AT(a, 4); }
// CHECK-NEXT: :[[@LINE-1]]:35: warning: array index 7 is past the end of the array (that has type 'int[4]')
int pasted(void) { return PASTED(a, 7); }
// CHECK-NEXT: :[[@LINE-1]]:34: warning: array index 70 is past the end of the array (that has type 'int[4]')
int seven(void) { return a[SEVEN]; }
// CHECK-NEXT: :[[@LINE-1]]:26: warning: array index 7 is past the end of the array (that has type 'int[4]')
int sevenInMacro(void) { return AT(a, SEVEN); }
int opened(void) { return OPEN(a)]; }
// CHECK-NEXT: :[[@LINE-1]]:32: warning: array index 7 is past the end of the array (that has type 'int[4]')
int closed(void) { return a[7 CLOSE; }
// CHECK-NEXT: :[[@LINE-1]]:27: warning: array index 7 is past the end of the array (that has type 'int[4]')
int swapped(void) { return 7[a]; }
// CHECK-NEXT: :[[@LINE-1]]:30: warning: array index 7 is past the end of the array (that has type 'int[4]')
#define MINE(x) (x)[7]
int mine(void) { return MINE(a); }
// CHECK-NEXT: :[[@LINE-1]]:30: warning: array index 7 is past the end of the array (that has type 'int[4]')
// CHECK-NOT: {{.}}
