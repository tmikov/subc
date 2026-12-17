// RUN: { echo BEGIN; %subc -E -v --target=x86_64-linux-gnu --sysroot=%S/Inputs/sysroot -iquote %S/Inputs/vdirs/q -I %S/Inputs/vdirs/i -isystem %S/Inputs/vdirs/s -idirafter %S/Inputs/vdirs/a %S/Inputs/default-dirs/one.c -D'HEADER="q.h"' 2>&1 >/dev/null; echo "status=$?"; echo NOSOURCE; %subc -E -v -nostdinc %S/Inputs/no-such-file.c 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// -v prints the search list to stderr before the source is read, in the form of GCC and Clang:
// the quote directories, then the others in search order (the -I directories, the -isystem
// directories, subc's own, the directories of the C library that exist under the sysroot, the
// -idirafter directories), each after one space.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/vdirs/q{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/vdirs/i{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/vdirs/s{{$}}
// CHECK-NEXT: {{^}} {{.*}}/lib/subc/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/sysroot/usr/local/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/sysroot/usr/include/x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/sysroot/usr/include{{$}}
// CHECK-NEXT: {{^}} {{.*}}/Inputs/vdirs/a{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// With -nostdinc and no directory option the lists are empty; they are printed although the
// source file cannot be read.
// CHECK-NEXT: {{^}}NOSOURCE{{$}}
// CHECK-NEXT: {{^}}#include "..." search starts here:{{$}}
// CHECK-NEXT: {{^}}#include <...> search starts here:{{$}}
// CHECK-NEXT: {{^}}End of search list.{{$}}
// CHECK-NEXT: {{^}}Error: cannot read file '{{.*}}/no-such-file.c': No such file or directory{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}END{{$}}
