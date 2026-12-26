// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-dump-decls %s 2>/dev/null | %filecheck %s

// The initializers of atomic objects in the dump: an expression is a line like any other, a list
// or an update of the type held is under the line of the atomic object.

struct S { int a, b; };
// CHECK: struct S 'struct S' none definition [[@LINE-1]]:8 size=8 align=4{{$}}
// CHECK-NEXT:   member a 'int' offset=0{{$}}
// CHECK-NEXT:   member b 'int' offset=4{{$}}
_Atomic int i = 1;
// CHECK-NEXT: var i '_Atomic(int)' external definition [[@LINE-1]]:13 size=4 align=4{{$}}
// CHECK-NEXT:   init 1{{$}}
_Atomic int braces = {1};
// CHECK-NEXT: var braces '_Atomic(int)' external definition [[@LINE-1]]:13 size=4 align=4{{$}}
// CHECK-NEXT:   atomic '_Atomic(int)'{{$}}
// CHECK-NEXT:     init-list 'int'{{$}}
// CHECK-NEXT:       init 1{{$}}
_Atomic struct S whole = (struct S){1, 2};
// CHECK-NEXT: var whole '_Atomic(struct S)' external definition [[@LINE-1]]:18 size=8 align=8{{$}}
// CHECK-NEXT:   init (struct S){1, 2}{{$}}
_Atomic struct S list = {1};
// CHECK-NEXT: var list '_Atomic(struct S)' external definition [[@LINE-1]]:18 size=8 align=8{{$}}
// CHECK-NEXT:   atomic '_Atomic(struct S)'{{$}}
// CHECK-NEXT:     init-list 'struct S'{{$}}
// CHECK-NEXT:       .a init 1{{$}}
_Atomic struct S nothing = {};
// CHECK-NEXT: var nothing '_Atomic(struct S)' external definition [[@LINE-1]]:18 size=8 align=8{{$}}
// CHECK-NEXT:   atomic '_Atomic(struct S)'{{$}}
// CHECK-NEXT:     init-list 'struct S'{{$}}
_Atomic struct S array[4] = {1, 2, [2].b = 3, {4, 5}};
// CHECK-NEXT: var array '_Atomic(struct S)[4]' external definition [[@LINE-1]]:18 size=32 align=8{{$}}
// CHECK-NEXT:   init-list '_Atomic(struct S)[4]'{{$}}
// CHECK-NEXT:     [0] atomic '_Atomic(struct S)'{{$}}
// CHECK-NEXT:       init-list 'struct S'{{$}}
// CHECK-NEXT:         .a init 1{{$}}
// CHECK-NEXT:         .b init 2{{$}}
// CHECK-NEXT:     [1] zero{{$}}
// CHECK-NEXT:     [2] atomic '_Atomic(struct S)'{{$}}
// CHECK-NEXT:       init-list 'struct S'{{$}}
// CHECK-NEXT:         .b init 3{{$}}
// CHECK-NEXT:     [3] atomic '_Atomic(struct S)'{{$}}
// CHECK-NEXT:       init-list 'struct S'{{$}}
// CHECK-NEXT:         .a init 4{{$}}
// CHECK-NEXT:         .b init 5{{$}}
_Atomic struct S update[2] = {[1] = (struct S){1, 2}, [1].b = 3};
// CHECK-NEXT: var update '_Atomic(struct S)[2]' external definition [[@LINE-1]]:18 size=16 align=8{{$}}
// CHECK-NEXT:   init-list '_Atomic(struct S)[2]'{{$}}
// CHECK-NEXT:     [1] atomic '_Atomic(struct S)'{{$}}
// CHECK-NEXT:       update{{$}}
// CHECK-NEXT:         init (struct S){1, 2}{{$}}
// CHECK-NEXT:         init-list 'struct S'{{$}}
// CHECK-NEXT:           .b init 3{{$}}
struct M { char c; _Atomic struct S m; } member = {1, {2, 3}};
// CHECK-NEXT: struct M 'struct M' none definition [[@LINE-1]]:8 size=16 align=8{{$}}
// CHECK-NEXT:   member c 'char' offset=0{{$}}
// CHECK-NEXT:   member m '_Atomic(struct S)' offset=8{{$}}
// CHECK-NEXT: var member 'struct M' external definition [[@LINE-4]]:42 size=16 align=8{{$}}
// CHECK-NEXT:   init-list 'struct M'{{$}}
// CHECK-NEXT:     .c init 1{{$}}
// CHECK-NEXT:     .m atomic '_Atomic(struct S)'{{$}}
// CHECK-NEXT:       init-list 'struct S'{{$}}
// CHECK-NEXT:         .a init 2{{$}}
// CHECK-NEXT:         .b init 3{{$}}
struct N { int n; _Atomic struct S m; };
// CHECK-NEXT: struct N 'struct N' none definition [[@LINE-1]]:8 size=16 align=8{{$}}
// CHECK-NEXT:   member n 'int' offset=0{{$}}
// CHECK-NEXT:   member m '_Atomic(struct S)' offset=8{{$}}
_Atomic struct N nested = {1, 2, 3};
// CHECK-NEXT: var nested '_Atomic(struct N)' external definition [[@LINE-1]]:18 size=16 align=16{{$}}
// CHECK-NEXT:   atomic '_Atomic(struct N)'{{$}}
// CHECK-NEXT:     init-list 'struct N'{{$}}
// CHECK-NEXT:       .n init 1{{$}}
// CHECK-NEXT:       .m atomic '_Atomic(struct S)'{{$}}
// CHECK-NEXT:         init-list 'struct S'{{$}}
// CHECK-NEXT:           .a init 2{{$}}
// CHECK-NEXT:           .b init 3{{$}}
_Atomic struct S range[100] = {[0 ... 99] = {1, 2}, [5].a = 3, [7] = (struct S){4}, [8].b = 5};
// CHECK-NEXT: var range '_Atomic(struct S)[100]' external definition [[@LINE-1]]:18 size=800 align=8{{$}}
// CHECK-NEXT:   init-list '_Atomic(struct S)[100]'{{$}}
// CHECK-NEXT:     [0...4] atomic '_Atomic(struct S)' #1{{$}}
// CHECK-NEXT:       init-list 'struct S' #2{{$}}
// CHECK-NEXT:         .a init 1 #3{{$}}
// CHECK-NEXT:         .b init 2 #4{{$}}
// CHECK-NEXT:     [5] atomic '_Atomic(struct S)'{{$}}
// CHECK-NEXT:       init-list 'struct S' #5{{$}}
// CHECK-NEXT:         .a init 3{{$}}
// CHECK-NEXT:         .b -> #4{{$}}
// CHECK-NEXT:     [6] -> #1{{$}}
// CHECK-NEXT:     [7] init (struct S){4}{{$}}
// CHECK-NEXT:     [8] atomic '_Atomic(struct S)'{{$}}
// CHECK-NEXT:       init-list 'struct S' #6{{$}}
// CHECK-NEXT:         .a -> #3{{$}}
// CHECK-NEXT:         .b init 5{{$}}
// CHECK-NEXT:     [9...99] -> #1{{$}}
_Atomic struct S based[3] = {[0 ... 2] = (struct S){1, 2}, [1].b = 3};
// CHECK-NEXT: var based '_Atomic(struct S)[3]' external definition [[@LINE-1]]:18 size=24 align=8{{$}}
// CHECK-NEXT:   init-list '_Atomic(struct S)[3]'{{$}}
// CHECK-NEXT:     [0] init (struct S){1, 2} #7{{$}}
// CHECK-NEXT:     [1] atomic '_Atomic(struct S)'{{$}}
// CHECK-NEXT:       update{{$}}
// CHECK-NEXT:         -> #7{{$}}
// CHECK-NEXT:         init-list 'struct S'{{$}}
// CHECK-NEXT:           .b init 3{{$}}
// CHECK-NEXT:     [2] -> #7{{$}}
struct Q { int a, b, c, d; };
// CHECK-NEXT: struct Q 'struct Q' none definition [[@LINE-1]]:8 size=16 align=4{{$}}
// CHECK-NEXT:   member a 'int' offset=0{{$}}
// CHECK-NEXT:   member b 'int' offset=4{{$}}
// CHECK-NEXT:   member c 'int' offset=8{{$}}
// CHECK-NEXT:   member d 'int' offset=12{{$}}
_Atomic struct Q alike[2][3] = {[0 ... 1] = {{1, 2, 3, 4}, {1, 2, 3, 4}}, [1][1].d = 5};
// CHECK-NEXT: var alike '_Atomic(struct Q)[2][3]' external definition [[@LINE-1]]:18 size=96 align=16{{$}}
// CHECK-NEXT:   init-list '_Atomic(struct Q)[2][3]'{{$}}
// CHECK-NEXT:     [0] init-list '_Atomic(struct Q)[3]' #8{{$}}
// CHECK-NEXT:       [0] atomic '_Atomic(struct Q)' #9{{$}}
// CHECK-NEXT:         init-list 'struct Q'{{$}}
// CHECK-NEXT:           .a init 1{{$}}
// CHECK-NEXT:           .b init 2{{$}}
// CHECK-NEXT:           .c init 3{{$}}
// CHECK-NEXT:           .d init 4{{$}}
// CHECK-NEXT:       [1] atomic '_Atomic(struct Q)'{{$}}
// CHECK-NEXT:         init-list 'struct Q' #10{{$}}
// CHECK-NEXT:           .a init 1 #11{{$}}
// CHECK-NEXT:           .b init 2 #12{{$}}
// CHECK-NEXT:           .c init 3 #13{{$}}
// CHECK-NEXT:           .d init 4{{$}}
// CHECK-NEXT:     [1] init-list '_Atomic(struct Q)[3]' #14{{$}}
// CHECK-NEXT:       [0] -> #9{{$}}
// CHECK-NEXT:       [1] atomic '_Atomic(struct Q)'{{$}}
// CHECK-NEXT:         init-list 'struct Q' #15{{$}}
// CHECK-NEXT:           .a...c as in #10{{$}}
// CHECK-NEXT:           .d init 5{{$}}
_Atomic int *literal = &(_Atomic int){1};
// CHECK-NEXT: var literal '_Atomic(int) *' external definition [[@LINE-1]]:14 size=8 align=8{{$}}
// CHECK-NEXT:   init &(_Atomic(int)){1}{{$}}
