// RUN: { for f in empty include-macros pragma-decl pragma-diagnostic pragma-pack pragma-pack-bad semi static-assert; do echo "== $f"; %subc -fsyntax-only -pedantic %S/Inputs/empty-unit/$f.c 2>&1; echo "status=$?"; done; o() { echo "== $*"; %subc -fsyntax-only "$@" %S/Inputs/empty-unit/include-macros.c 2>&1; echo "status=$?"; }; o; o -pedantic-errors; o -w -pedantic; echo END; } | %filecheck %s

// A translation unit without any external declaration (C11 6.9p1), as Clang 18 has it: an
// extension, located at the end of the main file (its last new-line). A `;`, a `_Static_assert`,
// a well-formed `#pragma pack` and the pragmas Clang takes at file scope (`GCC visibility`,
// `STDC FP_CONTRACT`) count as declarations; a malformed `#pragma pack` and a pragma the
// preprocessor handles do not.
// clang-format off

// CHECK: {{^}}== empty{{$}}
// CHECK-NEXT: {{.*}}empty.c:1:1: warning: ISO C requires a translation unit to contain at least one declaration{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== include-macros{{$}}
// CHECK-NEXT: {{.*}}include-macros.c:1:20: warning: ISO C requires a translation unit to contain at least one declaration{{$}}
// CHECK-NEXT: {{^}}#include "macros.h"{{$}}
// CHECK-NEXT: {{^}}                   ^{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== pragma-decl{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== pragma-diagnostic{{$}}
// CHECK-NEXT: {{.*}}pragma-diagnostic.c:1:39: warning: ISO C requires a translation unit to contain at least one declaration{{$}}
// CHECK-NEXT: {{^}}#pragma GCC diagnostic ignored "-Wall"{{$}}
// CHECK-NEXT: {{^}}                                      ^{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== pragma-pack{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== pragma-pack-bad{{$}}
// CHECK-NEXT: {{.*}}pragma-pack-bad.c:1:14: warning: missing '(' after '#pragma pack' - ignoring{{$}}
// CHECK-NEXT: {{^}}#pragma pack 1{{$}}
// CHECK-NEXT: {{^}}             ^{{$}}
// CHECK-NEXT: {{.*}}pragma-pack-bad.c:1:15: warning: ISO C requires a translation unit to contain at least one declaration{{$}}
// CHECK-NEXT: {{^}}#pragma pack 1{{$}}
// CHECK-NEXT: {{^}}              ^{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== semi{{$}}
// CHECK-NEXT: {{.*}}semi.c:1:1: warning: extra ';' outside of a function{{$}}
// CHECK-NEXT: {{^}};{{$}}
// CHECK-NEXT: {{^}}^{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== static-assert{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// Off by default, an error under -pedantic-errors, dropped by -w.
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}include-macros.c:1:20: error: ISO C requires a translation unit to contain at least one declaration{{$}}
// CHECK-NEXT: {{^}}#include "macros.h"{{$}}
// CHECK-NEXT: {{^}}                   ^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== -w -pedantic{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
