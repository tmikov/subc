// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// Bit-fields initialized with values of enumeration type, whose width is that of the integer type
// of the enumeration: Clang's warning where the value does not fit, in Clang 18's words.
// clang-format off
enum E { A = 200 };
enum N { M = -1, P = 200 };
enum __attribute__((packed)) K { KA = 200 };
enum Q { QA = 1 } __attribute__((mode(QI)));
enum L { LA = 0x100000000 };
typedef const volatile enum E CE;
struct S {
  unsigned b : 3; int s : 3; enum E e : 3; enum N n : 3; int one : 1; _Bool bo : 1;
  unsigned w8 : 8; unsigned long w40 : 40;
};
struct { unsigned b : 3; } object = {(enum E)200};
struct S member = {.s = (enum E)200};
struct S enumeration = {.e = (enum E)200};
struct S another = {.n = (enum E)200};
// Values that fit the bits, and an enumeration narrower than the bit-field: nothing.
struct S fits[] = {{(enum E)7}, {.w40 = (enum E)-1}, {.w8 = (enum K)200}, {.w8 = (enum K)-1}};
struct S boolean = {.bo = (enum E)200};
// A negative enumerator makes the type signed.
struct S negative1 = {(enum N)-1};
struct S negative2 = {.s = (enum N)-1};
struct S negative3 = {.n = (enum N)-1};
struct S negative4 = {.w8 = (enum N)-1};
// Types of 8 and of 64 bits.
struct S packed = {(enum K)200};
struct S mode = {(enum Q)1, (enum Q)4};
struct S wide = {(enum L)LA};
struct S oneBit = {.one = (enum E)1};
// Qualified types, constant objects and members, atomic ones, which are not constant.
const enum E ce = 200;
const struct { enum E e; const enum N n; } cm = {200, 200};
const _Atomic enum E atomic = 200;
struct S qualified = {(CE)200};
struct S constant = {ce};
struct S member1 = {cm.e};
struct S member2 = {cm.n};
struct S atomic1 = {atomic};
struct S selected = {1 ? (enum E)200 : (enum E)1};
struct S range[2] = {[0 ... 1] = {(enum E)200}};
// Of `-` and `~` the bits of the result count, taken as signed whatever the type: `~0u` has one.
struct S minus = {-(enum E)200};
struct S not[] = {{~(enum E)0}, {.s = ~(enum E)0}, {~0u}, {.w40 = ~0ul}, {~7u}, {~8u}};
// So a value that is not negative has a bit for its sign: 7 has 4 bits, which 3 cannot hold.
struct T { int b3 : 3; int b4 : 4; unsigned u3 : 3; int one : 1; unsigned uone : 1; };
struct T sign3[] = {{~0xFFFFFFF8u}, {-0xFFFFFFF9u}, {~0xFFFFFFFBu}, {~0xFFFFFFFFFFFFFFF8ul}};
struct T sign1 = {.one = ~0xFFFFFFFEu};
struct T signed3 = {-(-5)};
struct T signFits[] = {{~0xFFFFFFFCu}, {.b4 = ~0xFFFFFFF8u}, {.b4 = -0xFFFFFFF9u},
                       {.u3 = ~0xFFFFFFF8u}, {.uone = ~0xFFFFFFFEu}, {.one = -0u}, {-4}};

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:16:38: warning: implicit truncation from 'enum E' to bit-field changes value from 200 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:17:25: warning: implicit truncation from 'enum E' to bit-field changes value from 200 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:18:30: warning: implicit truncation from 'enum E' to bit-field changes value from 200 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:19:26: warning: implicit truncation from 'enum E' to bit-field changes value from 200 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:19:26: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum N'{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:24:23: warning: implicit truncation from 'enum N' to bit-field changes value from -1 to 7{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:27:29: warning: implicit truncation from 'enum N' to bit-field changes value from -1 to 255{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:29:20: warning: implicit truncation from 'enum K' to bit-field changes value from 200 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:30:29: warning: implicit truncation from 'enum Q' to bit-field changes value from 4 to -4{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:31:18: warning: implicit truncation from 'enum L' to bit-field changes value from 4294967296 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:31:18: warning: implicit conversion from 'enum L' to 'unsigned int' changes value from 4294967296 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:32:27: warning: implicit truncation from 'enum E' to a one-bit wide bit-field changes value from 1 to -1{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:37:23: warning: implicit truncation from 'enum E' to bit-field changes value from 200 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:38:22: warning: implicit truncation from 'const enum E' to bit-field changes value from 200 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:39:21: warning: implicit truncation from 'const enum E' to bit-field changes value from 200 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:40:21: warning: implicit truncation from 'const enum N' to bit-field changes value from 200 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:42:22: warning: implicit truncation from 'unsigned int' to bit-field changes value from 200 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:43:35: warning: implicit truncation from 'enum E' to bit-field changes value from 200 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:43:35: warning: implicit truncation from 'enum E' to bit-field changes value from 200 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:45:19: warning: implicit truncation from 'unsigned int' to bit-field changes value from 4294967096 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:46:75: warning: implicit truncation from 'unsigned int' to bit-field changes value from 4294967288 to 0{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:46:82: warning: implicit truncation from 'unsigned int' to bit-field changes value from 4294967287 to 7{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:49:22: warning: implicit truncation from 'unsigned int' to bit-field changes value from 7 to -1{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:49:38: warning: implicit truncation from 'unsigned int' to bit-field changes value from 7 to -1{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:49:54: warning: implicit truncation from 'unsigned int' to bit-field changes value from 4 to -4{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:49:70: warning: implicit truncation from 'unsigned long' to bit-field changes value from 7 to -1{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:50:26: warning: implicit truncation from 'unsigned int' to a one-bit wide bit-field changes value from 1 to -1{{( .*)?$}}
// CHECK-NEXT: {{.*}}.c:51:21: warning: implicit truncation from 'int' to bit-field changes value from 5 to -3{{( .*)?$}}
// CHECK-NEXT: {{^}}END{{$}}
