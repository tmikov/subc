// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Initializers of objects whose structure has a member of an atomic type of an invalid type, an
// error at its declaration, and of atomic structures with a member of an invalid type: designators
// and the values of a list reach the member in an element of an array; it has no members.
// clang-format off
struct In; union Un; enum En; extern struct In in; extern int n;
struct C { int a; _Atomic struct In i; }; extern struct C c;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:37: error: field has incomplete type '_Atomic(struct In)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: forward declaration of 'struct In'{{$}}
struct C field1[2] = {[1].i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: field designator 'b' does not refer to any field in type 'struct In'{{$}}
struct C value1[2] = {[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: initializer for aggregate with no elements requires explicit braces{{$}}
struct C value2[2] = {[1].i = in};
struct C value3[2] = {[0 ... 1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: initializer for aggregate with no elements requires explicit braces{{$}}
struct C value4[] = {[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initializer for aggregate with no elements requires explicit braces{{$}}
struct C list1[2] = {[1].i = {1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initialization of incomplete type '_Atomic(struct In)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:8: note: forward declaration of 'struct In'{{$}}
struct C list2[2] = {[1].i = {}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initialization of incomplete type '_Atomic(struct In)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:8: note: forward declaration of 'struct In'{{$}}
struct C list3[2] = {[1].i = {.b = 1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initialization of incomplete type '_Atomic(struct In)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:8: note: forward declaration of 'struct In'{{$}}
struct C element1[2] = {[1].i[1] = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: array designator cannot initialize non-array type 'struct In'{{$}}
struct C *literal1 = (struct C[2]){[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: initializer for aggregate with no elements requires explicit braces{{$}}
int literal2 = sizeof((struct C[2]){[1].i.b = 1});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: field designator 'b' does not refer to any field in type 'struct In'{{$}}
struct C order1[2] = {1, 2, 3};
struct C order2[2] = {{1, {2}}};
struct C order3[2] = {c, c};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: initializer element is not a compile-time constant{{$}}
// A union, an incomplete enumeration, void, and arrays.
union U { int a; _Atomic(union Un) i; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: field has incomplete type '_Atomic(union Un)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:18: note: forward declaration of 'union Un'{{$}}
union U union1[2] = {[1].i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: field designator 'b' does not refer to any field in type 'union Un'{{$}}
union U union2[2] = {[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initializer for aggregate with no elements requires explicit braces{{$}}
union U union3[2] = {[1].i = {1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initialization of incomplete type '_Atomic(union Un)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-42]]:18: note: forward declaration of 'union Un'{{$}}
struct E { int a; _Atomic(enum En) i; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: field has incomplete type '_Atomic(enum En)'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-45]]:27: note: forward declaration of 'enum En'{{$}}
struct E enum1[2] = {[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initializing '_Atomic(enum En)' with an expression of incompatible type 'int'{{$}}
struct E enum2[2] = {[1].i = {1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: illegal initializer type 'enum En'{{$}}
struct E enum3[2] = {[1].i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: field designator cannot initialize a non-struct, non-union type '_Atomic(enum En)'{{$}}
struct V { int a; _Atomic(void) i; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:33: error: field has incomplete type '_Atomic(void)'{{$}}
struct V void1[2] = {[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initializing '_Atomic(void)' with an expression of incompatible type 'int'{{$}}
struct V void2[2] = {[1].i = {1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: illegal initializer type 'void'{{$}}
struct V void3[2] = {[1].i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: field designator cannot initialize a non-struct, non-union type '_Atomic(void)'{{$}}
struct L { int a; _Atomic(int) i[n]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: variable-sized object may not be initialized{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:34: error: variable-sized object may not be initialized{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:34: error: variable-sized object may not be initialized{{$}}
struct L length1[2] = {[1].i = 1};
struct L length2[2] = {[1].i = {1}};
struct L length3[2] = {[1].i[0] = 1};
// An atomic structure with a member of an incomplete type, as an element and as a member.
struct P { int a; struct In i; }; extern _Atomic struct P p;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: field has incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-71]]:8: note: forward declaration of 'struct In'{{$}}
_Atomic struct P atomic1[2] = {[1].i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: field designator 'b' does not refer to any field in type 'struct In'{{$}}
_Atomic struct P atomic2[2] = {[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: initializer for aggregate with no elements requires explicit braces{{$}}
_Atomic struct P atomic3[2] = {[1].i = {1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:40: error: initialization of incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-78]]:8: note: forward declaration of 'struct In'{{$}}
_Atomic struct P atomic4[2] = {{1, 2}};
struct N { int a; _Atomic struct { int c; struct In i; } n; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:53: error: field has incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-82]]:8: note: forward declaration of 'struct In'{{$}}
struct N nested1[2] = {[1].n.i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: initializer for aggregate with no elements requires explicit braces{{$}}
struct N nested2[2] = {[1].n.i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: field designator 'b' does not refer to any field in type 'struct In'{{$}}
struct N nested3[2] = {[1].n = {.i = 1}};
// CHECK-NEXT: END
