// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-dump-decls %s 2>/dev/null | %filecheck %s

// The initializers in the dump: a range is one line, a node several places hold is written once.

int range[100000] = {[0 ... 99999] = 1};
// CHECK: var range 'int[100000]' external definition [[@LINE-1]]:5 size=400000 align=4
// CHECK-NEXT:   init-list 'int[100000]'
// CHECK-NEXT:     [0...99999] init 1 #1
int sparse[] = {[100000] = 1, [5] = 2};
// CHECK-NEXT: var sparse 'int[100001]' external definition [[@LINE-1]]:5 size=400004 align=4
// CHECK-NEXT:   init-list 'int[100001]'
// CHECK-NEXT:     [5] init 2
// CHECK-NEXT:     [6...99999] zero
// CHECK-NEXT:     [100000] init 1
char text[2][4] = {[0 ... 1] = "ab"};
// CHECK-NEXT: var text 'char[2][4]' external definition [[@LINE-1]]:6 size=8 align=1
// CHECK-NEXT:   init-list 'char[2][4]'
// CHECK-NEXT:     [0...1] string "ab" length=3 #2
char *str = "a" "b\n";
// CHECK-NEXT: var str 'char *' external definition [[@LINE-1]]:7 size=8 align=8
// CHECK-NEXT:   init "ab\n"
_Complex double z = {1.0};
// CHECK-NEXT: var z '_Complex double' external definition [[@LINE-1]]:17 size=16 align=8
// CHECK-NEXT:   init-list '_Complex double'
// CHECK-NEXT:     [0] init 1.
struct R { int a, b, c; int : 3; int d; struct { int e; }; };
// CHECK-NEXT: struct R
// CHECK: struct (unnamed)
// CHECK-NEXT:   member e 'int' offset=0
struct R r = {.a = 1, .e = 2};
// CHECK-NEXT: var r 'struct R' external definition [[@LINE-1]]:10 size=24 align=4
// CHECK-NEXT:   init-list 'struct R'
// CHECK-NEXT:     .a init 1
// CHECK-NEXT:     .b...d zero
// CHECK-NEXT:     .(anonymous) init-list 'struct (unnamed struct at {{.*}})'
// CHECK-NEXT:       .e init 2
struct T { int a, b; } t[1000] = {[0 ... 999] = {1, 2}, [5].a = 3, [7].b = 4};
// CHECK-NEXT: struct T
// CHECK-NEXT:   member a 'int' offset=0
// CHECK-NEXT:   member b 'int' offset=4
// CHECK-NEXT: var t 'struct T[1000]' external definition [[@LINE-4]]:24 size=8000 align=4
// CHECK-NEXT:   init-list 'struct T[1000]'
// CHECK-NEXT:     [0...4] init-list 'struct T' #3
// CHECK-NEXT:       .a init 1 #4
// CHECK-NEXT:       .b init 2 #5
// CHECK-NEXT:     [5] init-list 'struct T'
// CHECK-NEXT:       .a init 3
// CHECK-NEXT:       .b -> #5
// CHECK-NEXT:     [6] -> #3
// CHECK-NEXT:     [7] init-list 'struct T'
// CHECK-NEXT:       .a -> #4
// CHECK-NEXT:       .b init 4
// CHECK-NEXT:     [8...999] -> #3
struct U { struct T t; } u = {.t = (struct T){1, 2}, .t.b = 9};
// CHECK-NEXT: struct U
// CHECK-NEXT:   member t 'struct T' offset=0
// CHECK-NEXT: var u 'struct U' external definition [[@LINE-3]]:26 size=8 align=4
// CHECK-NEXT:   init-list 'struct U'
// CHECK-NEXT:     .t update
// CHECK-NEXT:       init (struct T){1, 2}
// CHECK-NEXT:       init-list 'struct T'
// CHECK-NEXT:         .b init 9
// CHECK-NOT: {{.}}
