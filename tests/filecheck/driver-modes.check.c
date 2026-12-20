// RUN: { o() { echo "== $*"; %subc "$@" %s 2>&1; echo "status=$?"; }; echo BEGIN; o -E; o -c; o -fsyntax-only; o -E -c; o -c -E; o -E -fsyntax-only; o -fsyntax-only -E; o -c -fsyntax-only; o -fsyntax-only -c; o -E -c -fsyntax-only; o -E -fsyntax-only -c; o -c -E -fsyntax-only; o -c -fsyntax-only -E; o -fsyntax-only -E -c; o -fsyntax-only -c -E; echo END; } | %filecheck %s

// The mode options in every order, as Clang takes them: -E wins whenever it is given, warning
// about an -fsyntax-only, and -fsyntax-only wins over -c. The token stream warns about the
// constant; the preprocessor does not.
// clang-format off
#line 100 "mode.c"
enum { E = 'ab' };
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== -E{{$}}
// CHECK-NEXT: {{^}}# 100 "mode.c"{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -c{{$}}
// CHECK-NEXT: {{^}}mode.c:100:12: warning: multi-character character constant{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}           ^~~~{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -fsyntax-only{{$}}
// CHECK-NEXT: {{^}}mode.c:100:12: warning: multi-character character constant{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}           ^~~~{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -E -c{{$}}
// CHECK-NEXT: {{^}}# 100 "mode.c"{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -c -E{{$}}
// CHECK-NEXT: {{^}}# 100 "mode.c"{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -E -fsyntax-only{{$}}
// CHECK-NEXT: {{^}}Warning: argument unused during compilation: '-fsyntax-only'{{$}}
// CHECK-NEXT: {{^}}# 100 "mode.c"{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -fsyntax-only -E{{$}}
// CHECK-NEXT: {{^}}Warning: argument unused during compilation: '-fsyntax-only'{{$}}
// CHECK-NEXT: {{^}}# 100 "mode.c"{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -c -fsyntax-only{{$}}
// CHECK-NEXT: {{^}}mode.c:100:12: warning: multi-character character constant{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}           ^~~~{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -fsyntax-only -c{{$}}
// CHECK-NEXT: {{^}}mode.c:100:12: warning: multi-character character constant{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}           ^~~~{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -E -c -fsyntax-only{{$}}
// CHECK-NEXT: {{^}}Warning: argument unused during compilation: '-fsyntax-only'{{$}}
// CHECK-NEXT: {{^}}# 100 "mode.c"{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -E -fsyntax-only -c{{$}}
// CHECK-NEXT: {{^}}Warning: argument unused during compilation: '-fsyntax-only'{{$}}
// CHECK-NEXT: {{^}}# 100 "mode.c"{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -c -E -fsyntax-only{{$}}
// CHECK-NEXT: {{^}}Warning: argument unused during compilation: '-fsyntax-only'{{$}}
// CHECK-NEXT: {{^}}# 100 "mode.c"{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -c -fsyntax-only -E{{$}}
// CHECK-NEXT: {{^}}Warning: argument unused during compilation: '-fsyntax-only'{{$}}
// CHECK-NEXT: {{^}}# 100 "mode.c"{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -fsyntax-only -E -c{{$}}
// CHECK-NEXT: {{^}}Warning: argument unused during compilation: '-fsyntax-only'{{$}}
// CHECK-NEXT: {{^}}# 100 "mode.c"{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== -fsyntax-only -c -E{{$}}
// CHECK-NEXT: {{^}}Warning: argument unused during compilation: '-fsyntax-only'{{$}}
// CHECK-NEXT: {{^}}# 100 "mode.c"{{$}}
// CHECK-NEXT: {{^}}enum { E = 'ab' };{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
