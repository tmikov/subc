// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s
// RUN: { ! %subc --target=arm64-apple-macos -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// `transparent_union` on unions with a member that has no constant size: Clang takes the size of a
// function or of an array of variable length, errors at their declarations, for 0; a union with a
// member of an incomplete type is silently not transparent. The size in bits of a type that is too
// large wraps around in Clang; subc gives all of them the one that `struct Big` has there.
// clang-format off
extern int n; struct In; enum En; struct Big { char a[0x1fffffffffffffff]; char b[0x1fffffffffffffff]; };
typedef union A { int a; int i[n]; } TA __attribute__((transparent_union)); int fa(TA); int va = sizeof(fa(1));
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:30: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: warning: size of field 'i' (0 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: note: size of first field is 32 bits{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:108: error: passing 'int' to parameter of incompatible type 'TA' (aka 'union A'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:86: note: passing argument to parameter here{{$}}
typedef union B { int i[n]; int a; } TB __attribute__((transparent_union)); int fb(TB); int vb = sizeof(fb(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: warning: size of field 'a' (32 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: note: size of first field is 0 bits{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:108: error: passing 'int' to parameter of incompatible type 'TB' (aka 'union B'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:86: note: passing argument to parameter here{{$}}
typedef union C { int i[n]; short a[0]; } TC __attribute__((transparent_union)); int fc(TC); int vc = sizeof(fc(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:113: error: passing 'int' to parameter of incompatible type 'TC' (aka 'union C'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:91: note: passing argument to parameter here{{$}}
typedef union D { int i[n]; } TD __attribute__((transparent_union)); int fd(TD); int vd = sizeof(fd(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:101: error: passing 'int' to parameter of incompatible type 'TD' (aka 'union D'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:79: note: passing argument to parameter here{{$}}
typedef union E { char a[0]; int i[2][n]; } TE __attribute__((transparent_union)); int fe(TE); int ve = sizeof(fe(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: warning: alignment of field 'i' (32 bits) does not match the alignment of the first field in transparent union; transparent_union attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:24: note: alignment of first field is 8 bits{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:115: error: passing 'int' to parameter of incompatible type 'TE' (aka 'union E'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:93: note: passing argument to parameter here{{$}}
union F { int a; int i[n]; } __attribute__((transparent_union)); int ff(union F); int vf = sizeof(ff(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:22: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:22: warning: size of field 'i' (0 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: note: size of first field is 32 bits{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:102: error: passing 'int' to parameter of incompatible type 'union F'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:80: note: passing argument to parameter here{{$}}
union G { int i[n]; int a; } __attribute__((transparent_union)); int fg(union G); int vg = sizeof(fg(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:25: warning: size of field 'a' (32 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:15: note: size of first field is 0 bits{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:102: error: passing 'int' to parameter of incompatible type 'union G'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:80: note: passing argument to parameter here{{$}}
union __attribute__((transparent_union)) H { int i[n][2]; int a; }; int fh(union H); int vh = sizeof(fh(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:50: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:63: warning: size of field 'a' (32 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:50: note: size of first field is 0 bits{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:105: error: passing 'int' to parameter of incompatible type 'union H'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:83: note: passing argument to parameter here{{$}}
typedef union K { int a; struct { int b[n]; } i; } TK __attribute__((transparent_union)); int fk(TK); int vk = sizeof(fk(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:39: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:47: warning: size of field 'i' (8 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: note: size of first field is 32 bits{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:122: error: passing 'int' to parameter of incompatible type 'TK' (aka 'union K'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:100: note: passing argument to parameter here{{$}}
typedef union Q { int i[n]; int f(void); } TQ __attribute__((transparent_union)); int fq(TQ); int vq = sizeof(fq(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:33: error: field 'f' declared as a function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:114: error: passing 'int' to parameter of incompatible type 'TQ' (aka 'union Q'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:92: note: passing argument to parameter here{{$}}
typedef union R { int a; int i[n]; } TR; typedef TR TR2 __attribute__((transparent_union)); int fr(TR2); int vr = sizeof(fr(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: warning: size of field 'i' (0 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: note: size of first field is 32 bits{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:125: error: passing 'int' to parameter of incompatible type 'TR2' (aka 'union R'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:103: note: passing argument to parameter here{{$}}
typedef union L { int a; int i(void); } TL __attribute__((transparent_union)); int fl(TL); int vl = sizeof(fl(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: field 'i' declared as a function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:30: warning: size of field 'i' (0 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: note: size of first field is 32 bits{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:111: error: passing 'int' to parameter of incompatible type 'TL' (aka 'union L'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:89: note: passing argument to parameter here{{$}}
typedef union N { int i(void); int a; } TN __attribute__((transparent_union)); int fn(TN); int vn = sizeof(fn(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:23: error: field 'i' declared as a function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:36: warning: size of field 'a' (32 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:23: note: size of first field is 0 bits{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:111: error: passing 'int' to parameter of incompatible type 'TN' (aka 'union N'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:89: note: passing argument to parameter here{{$}}
typedef union NA { int i(void); long a[n]; } TNA __attribute__((transparent_union)); int fna(TNA); int vna = sizeof(fna(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: field 'i' declared as a function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: warning: alignment of field 'a' (64 bits) does not match the alignment of the first field in transparent union; transparent_union attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:24: note: alignment of first field is 32 bits{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:121: error: passing 'int' to parameter of incompatible type 'TNA' (aka 'union NA'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:97: note: passing argument to parameter here{{$}}
typedef union NB { int i(void); int a[n]; } TNB __attribute__((transparent_union)); int fnb(TNB); int vnb = sizeof(fnb(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: error: fields must have a constant size: 'variable length array in structure' extension will never be supported{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: error: field 'i' declared as a function{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:120: error: passing 'int' to parameter of incompatible type 'TNB' (aka 'union NB'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:96: note: passing argument to parameter here{{$}}
typedef union I { int a; struct In i; } TI __attribute__((transparent_union)); int fi(TI); int vi = sizeof(fi(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:36: error: field has incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-88]]:22: note: forward declaration of 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:111: error: passing 'int' to parameter of incompatible type 'TI' (aka 'union I'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:89: note: passing argument to parameter here{{$}}
typedef union J { struct In i; int a; } TJ __attribute__((transparent_union)); int fj(TJ); int vj = sizeof(fj(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: field has incomplete type 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-93]]:22: note: forward declaration of 'struct In'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:111: error: passing 'int' to parameter of incompatible type 'TJ' (aka 'union J'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:89: note: passing argument to parameter here{{$}}
typedef union M { int a; void i; } TM __attribute__((transparent_union)); int fm(TM); int vm = sizeof(fm(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: error: field has incomplete type 'void'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:106: error: passing 'int' to parameter of incompatible type 'TM' (aka 'union M'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:84: note: passing argument to parameter here{{$}}
typedef union S { int a; enum En i; } TS __attribute__((transparent_union)); int fs(TS); int vs = sizeof(fs(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: field has incomplete type 'enum En'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-102]]:31: note: forward declaration of 'enum En'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:109: error: passing 'int' to parameter of incompatible type 'TS' (aka 'union S'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:87: note: passing argument to parameter here{{$}}
typedef union O { int a; int i[]; } TO __attribute__((transparent_union)); int fo(TO); int vo = sizeof(fo(1));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: flexible array member 'i' in a union is not allowed{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:107: error: passing 'int' to parameter of incompatible type 'TO' (aka 'union O'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:85: note: passing argument to parameter here{{$}}
typedef union BA { int a; struct Big i; } TBA __attribute__((transparent_union));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: size of field 'i' (4294967288 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: note: size of first field is 32 bits{{$}}
typedef union BB { struct Big i; int a; } TBB __attribute__((transparent_union));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: size of field 'a' (32 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: note: size of first field is 4294967288 bits{{$}}
union BC { int a; struct Big i; } __attribute__((transparent_union));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: size of field 'i' (4294967288 bits) does not match the size of the first field in transparent union; transparent_union attribute ignored{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: size of first field is 32 bits{{$}}
typedef union BD { int a; char i[0x3ffffffffffffff1]; } TBD __attribute__((transparent_union));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: array is too large (4611686018427387889 elements){{$}}
// CHECK-NEXT: END
