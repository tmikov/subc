// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Initializers of objects whose structure has a member of an invalid type, an error at its
// declaration. An array of the structure is still a valid object, so designators and the values
// of a list reach the member: it has no members of its own, whatever its type.
// clang-format off
struct In; union Un; enum En; extern struct In in; extern int n;
struct C { int a; struct In i; }; extern struct C c;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:29: error: field has incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:8: note: forward declaration of 'struct In'{{$}}
struct C field1[2] = {[1].i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: field designator 'b' does not refer to any field in type 'struct In'{{$}}
struct C field2[2] = {[1].i.b.c = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: field designator 'b' does not refer to any field in type 'struct In'{{$}}
struct C field3[2] = {[1].i.b = 1, 2, 3};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: field designator 'b' does not refer to any field in type 'struct In'{{$}}
struct C field4[2] = {[0 ... 1].i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: error: field designator 'b' does not refer to any field in type 'struct In'{{$}}
struct C value1[2] = {[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: initializer for aggregate with no elements requires explicit braces{{$}}
struct C value2[2] = {[0].i = 1, [1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: initializer for aggregate with no elements requires explicit braces{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:42: error: initializer for aggregate with no elements requires explicit braces{{$}}
struct C value3[2] = {[1].i = "abc"};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: initializer for aggregate with no elements requires explicit braces{{$}}
struct C value4[2] = {[1].i = in};
struct C value5[2] = {[0 ... 1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: initializer for aggregate with no elements requires explicit braces{{$}}
struct C value6[] = {[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initializer for aggregate with no elements requires explicit braces{{$}}
struct C list1[2] = {[1].i = {1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initialization of incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:8: note: forward declaration of 'struct In'{{$}}
struct C list2[2] = {[1].i = {}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initialization of incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:8: note: forward declaration of 'struct In'{{$}}
struct C list3[2] = {[1].i = {{1}}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initialization of incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-32]]:8: note: forward declaration of 'struct In'{{$}}
struct C list4[2] = {[1].i = {.b = 1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initialization of incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:8: note: forward declaration of 'struct In'{{$}}
struct C list5[2] = {[1].i = {[1] = 1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initialization of incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-38]]:8: note: forward declaration of 'struct In'{{$}}
struct C list6[2] = {[1].i = {in}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initialization of incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-41]]:8: note: forward declaration of 'struct In'{{$}}
struct C list7[2][2] = {[1][1].i = {1, 2}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: initialization of incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-44]]:8: note: forward declaration of 'struct In'{{$}}
struct C element1[2] = {[1].i[1] = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: array designator cannot initialize non-array type 'struct In'{{$}}
struct C *literal1 = (struct C[2]){[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:44: error: initializer for aggregate with no elements requires explicit braces{{$}}
int literal2 = sizeof((struct C[2]){[1].i = 1});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: initializer for aggregate with no elements requires explicit braces{{$}}
int literal3 = sizeof((struct C[2]){[1].i.b = 1});
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:43: error: field designator 'b' does not refer to any field in type 'struct In'{{$}}
// Without a designator that names the member.
struct C order1[2] = {1, 2, 3};
struct C order2[2] = {{1, 2}};
struct C order3[2] = {{1, {2}}};
struct C order4[2] = {[1].a = 1, 2, 3};
struct C order5[2] = {c, c};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: initializer element is not a compile-time constant{{$}}
struct C order6[2] = {[1] = c};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: initializer element is not a compile-time constant{{$}}
struct C order7[2] = {{1}, {2}};
// A union.
union U { int a; union Un i; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: field has incomplete type 'union Un'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-66]]:18: note: forward declaration of 'union Un'{{$}}
union U union1[2] = {[1].i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: field designator 'b' does not refer to any field in type 'union Un'{{$}}
union U union2[2] = {[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initializer for aggregate with no elements requires explicit braces{{$}}
union U union3[2] = {[1].i = {1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initialization of incomplete type 'union Un'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-73]]:18: note: forward declaration of 'union Un'{{$}}
union U union4[2] = {[1].a = 1, [1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: warning: initializer overrides prior initialization of this subobject{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: note: previous initialization is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:41: error: initializer for aggregate with no elements requires explicit braces{{$}}
// Arrays of the incomplete type.
struct A { int a; struct In i[2]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: array has incomplete element type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-81]]:8: note: forward declaration of 'struct In'{{$}}
struct A array1[2] = {[1].i = 1};
struct A array2[2] = {[1].i = {1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: braces around scalar initializer{{$}}
struct A array3[2] = {[1].i[1] = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: array designator cannot initialize non-array type 'int'{{$}}
struct A array4[2] = {[1].i[1] = {1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: array designator cannot initialize non-array type 'int'{{$}}
struct A array5[2] = {[1].i[1].b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: array designator cannot initialize non-array type 'int'{{$}}
struct F { int a; struct In i[]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: array has incomplete element type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-93]]:8: note: forward declaration of 'struct In'{{$}}
struct F flexible1[2] = {[1].i = 1};
struct F flexible2[2] = {[1].i = {1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: braces around scalar initializer{{$}}
struct F flexible3[2] = {[1].i[1] = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: array designator cannot initialize non-array type 'int'{{$}}
// An incomplete enumeration, void, a function and an array of variable length.
struct E { int a; enum En i; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: field has incomplete type 'enum En'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-102]]:27: note: forward declaration of 'enum En'{{$}}
struct E enum1[2] = {[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initializing 'enum En' with an expression of incompatible type 'int'{{$}}
struct E enum2[2] = {[1].i = {1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: illegal initializer type 'enum En'{{$}}
struct E enum3[2] = {[1].i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: field designator cannot initialize a non-struct, non-union type 'enum En'{{$}}
struct E enum4[2] = {[1].i[0] = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: array designator cannot initialize non-array type 'enum En'{{$}}
struct V { int a; void i; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: field has incomplete type 'void'{{$}}
struct V void1[2] = {[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: initializing 'void' with an expression of incompatible type 'int'{{$}}
struct V void2[2] = {[1].i = {1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: illegal initializer type 'void'{{$}}
struct V void3[2] = {[1].i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: field designator cannot initialize a non-struct, non-union type 'void'{{$}}
struct G { int a; int i(void); };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: field 'i' declared as a function{{$}}
struct G function1[2] = {[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: initializing 'int (void)' with an expression of incompatible type 'int'{{$}}
struct G function2[2] = {[1].i = {1}};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: illegal initializer type 'int (void)'{{$}}
struct G function3[2] = {[1].i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: field designator cannot initialize a non-struct, non-union type 'int (void)'{{$}}
struct L { int a; int i[n]; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: error: variable-sized object may not be initialized{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:25: error: variable-sized object may not be initialized{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:25: error: variable-sized object may not be initialized{{$}}
struct L length1[2] = {[1].i = 1};
struct L length2[2] = {[1].i = {1}};
struct L length3[2] = {[1].i[0] = 1};
// Nested structures and anonymous members.
struct N { int a; struct { int c; struct In i; } n; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:45: error: field has incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-138]]:8: note: forward declaration of 'struct In'{{$}}
struct N nested1[2] = {[1].n.i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: initializer for aggregate with no elements requires explicit braces{{$}}
struct N nested2[2] = {[1].n.i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: field designator 'b' does not refer to any field in type 'struct In'{{$}}
struct N nested3[2] = {[1].n = {.i = 1}};
struct N nested4[2] = {[1].n.c = 1, 2, 3};
struct An { int a; struct In; union { struct In i; int q; }; };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:20: warning: declaration does not declare anything{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:49: error: field has incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-148]]:8: note: forward declaration of 'struct In'{{$}}
struct An anonymous1[2] = {[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: field designator 'i' does not refer to any field in type 'struct An'{{$}}
struct An anonymous2[2] = {[1].i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: field designator 'i' does not refer to any field in type 'struct An'{{$}}
struct An anonymous3[2] = {[1].q = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: field designator 'q' does not refer to any field in type 'struct An'{{$}}
struct An anonymous4[2] = {[1].aa = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: error: field designator 'aa' does not refer to any field in type 'struct An'{{$}}
struct { int z; struct C c[2]; } outer1[2] = {[1].c[1].i = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: error: initializer for aggregate with no elements requires explicit braces{{$}}
struct { int z; struct C c[2]; } outer2[2] = {[1].c[1].i.b = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:58: error: field designator 'b' does not refer to any field in type 'struct In'{{$}}
struct { int z; struct C c[2]; } outer3[2] = {{0, {{1, 2}}}};
// CHECK-NEXT: END
