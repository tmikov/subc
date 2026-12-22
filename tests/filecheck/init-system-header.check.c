// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o -isystem %S/Inputs/init-system; o -isystem %S/Inputs/init-system -pedantic; o -isystem %S/Inputs/init-system -pedantic-errors; o -isystem %S/Inputs/init-system -w; o -isystem %S/Inputs/init-system -Wsystem-headers; echo END; } | %filecheck %s

// Initializers in a system header: every warning dropped (the default errors, excess elements,
// overrides, GNU forms, extensions), the errors kept; and the modes that change the kinds of the
// warnings: -pedantic, -pedantic-errors, -w, -Wsystem-headers.
// clang-format off
#include <init.h>
typedef int T = {1};
int fn(void) = {1};
extern int e1 = {1};
int t1; int t1 = {2}; int t1;
int t2 = {1}; int t2 = {2};
int t3[] = {1}; int t3[];
int t4[]; int t4[2] = {1};
struct I iv = {1};
void v = {};
int va = sizeof((char){300});
int vb = (char){300};
int vc[sizeof((char[2]){300, 2.5})];
__typeof__((char){300}) vd = 1;
static int st = {}; 
int vla_n; int vle = sizeof((int[vla_n]){});
int vlf = sizeof((int[vla_n]){1});

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== -isystem {{.*}}/Inputs/init-system{{$}}
// CHECK-NEXT: {{.*}}.c:8:13: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:9:5: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:10:12: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:12:19: error: redefinition of 't2'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:10: error: variable has incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:15:8: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:16:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:18:17: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:22:22: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:23:18: error: variable-sized object may not be initialized
// CHECK-NEXT: {{^}}== -isystem {{.*}}/Inputs/init-system -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:8:13: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:9:5: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:10:12: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:12:19: error: redefinition of 't2'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:10: error: variable has incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:15:8: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:16:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:16:10: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:18:17: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:21:17: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:22:41: warning: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:22:22: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:23:18: error: variable-sized object may not be initialized
// CHECK-NEXT: {{^}}== -isystem {{.*}}/Inputs/init-system -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:8:13: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:9:5: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:10:12: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:12:19: error: redefinition of 't2'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:10: error: variable has incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:15:8: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:16:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:16:10: error: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:18:17: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:21:17: error: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:22:41: error: use of an empty initializer is a C23 extension
// CHECK-NEXT: {{.*}}.c:22:22: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:23:18: error: variable-sized object may not be initialized
// CHECK-NEXT: {{^}}== -isystem {{.*}}/Inputs/init-system -w{{$}}
// CHECK-NEXT: {{.*}}.c:8:13: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:9:5: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:12:19: error: redefinition of 't2'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:10: error: variable has incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:15:8: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:16:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:22:22: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:23:18: error: variable-sized object may not be initialized
// CHECK-NEXT: {{^}}== -isystem {{.*}}/Inputs/init-system -Wsystem-headers{{$}}
// CHECK-NEXT: {{.*}}/Inputs/init-system/init.h:2:23: warning: excess elements in struct initializer
// CHECK-NEXT: {{.*}}/Inputs/init-system/init.h:3:29: warning: initializer overrides prior initialization of this subobject
// CHECK-NEXT: {{.*}}/Inputs/init-system/init.h:3:20: note: previous initialization is here
// CHECK-NEXT: {{.*}}/Inputs/init-system/init.h:4:12: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int'
// CHECK-NEXT: {{.*}}/Inputs/init-system/init.h:5:11: warning: too many braces around scalar initializer
// CHECK-NEXT: {{.*}}/Inputs/init-system/init.h:6:18: warning: use of GNU old-style field designator extension
// CHECK-NEXT: {{.*}}/Inputs/init-system/init.h:8:19: warning: excess elements in scalar initializer
// CHECK-NEXT: {{.*}}.c:8:13: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:9:5: error: illegal initializer (only variables can be initialized)
// CHECK-NEXT: {{.*}}.c:10:12: warning: 'extern' variable has an initializer
// CHECK-NEXT: {{.*}}.c:12:19: error: redefinition of 't2'
// CHECK-NEXT: {{.*}}.c:12:5: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:10: error: variable has incomplete type 'struct I'
// CHECK-NEXT: {{.*}}.c:15:8: note: forward declaration of 'struct I'
// CHECK-NEXT: {{.*}}.c:16:6: error: variable has incomplete type 'void'
// CHECK-NEXT: {{.*}}.c:18:17: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44
// CHECK-NEXT: {{.*}}.c:22:22: error: initializer element is not a compile-time constant
// CHECK-NEXT: {{.*}}.c:23:18: error: variable-sized object may not be initialized
// CHECK-NEXT: {{^}}END{{$}}
