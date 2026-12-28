// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only -Xsubc-dump-decls %s | %filecheck %s

// The dump of the declarations: one line each, the layouts under the definitions; the built-in
// typedefs and implicit declarations are not listed.

typedef unsigned long size;
// CHECK: typedef size 'unsigned long' none [[@LINE-1]]:23 size=8 align=8
typedef size count __attribute__((aligned(32)));
// CHECK-NEXT: typedef count 'size' (aka 'unsigned long') none aligned=32 [[@LINE-1]]:14 size=8 align=32
struct S {
// CHECK-NEXT: struct S 'struct S' none definition [[@LINE-1]]:8 size=16 align=4
  char tag;
  struct {
    int x;
    union {
      short s;
      char raw[4];
    };
  };
  unsigned flags : 5;
  int : 0;
  char tail[];
};
// CHECK-NEXT:   member tag 'char' offset=0
// CHECK-NEXT:   member (anonymous) 'struct (unnamed struct at {{.*}})' offset=4
// CHECK-NEXT:     member x 'int' offset=4
// CHECK-NEXT:     member (anonymous) 'union (unnamed union at {{.*}})' offset=8
// CHECK-NEXT:       member s 'short' offset=8
// CHECK-NEXT:       member raw 'char[4]' offset=8
// CHECK-NEXT:   member flags 'unsigned int' bit-offset=96 width=5
// CHECK-NEXT:   member (unnamed bit-field) 'int' bit-offset=128 width=0
// CHECK-NEXT:   member tail 'char[]' offset=16
// CHECK-NEXT: struct (unnamed) 'struct (unnamed struct at {{.*}})' none definition {{.*}} size=8 align=4
// CHECK-NEXT: union (unnamed) 'union (unnamed union at {{.*}})' none definition {{.*}} size=4 align=2
enum E { A, B = -5, C = 0x123456789 };
// CHECK-NEXT: enum E 'enum E' none definition [[@LINE-1]]:6 size=8 align=8
// CHECK-NEXT:   enum-const A 'long' = 0
// CHECK-NEXT:   enum-const B 'long' = -5
// CHECK-NEXT:   enum-const C 'long' = 4886718345
struct Later;
// CHECK-NEXT: struct Later 'struct Later' none [[@LINE-1]]:8 incomplete
union __attribute__((packed)) P { int i; char c; };
// CHECK-NEXT: union P 'union P' none definition packed [[@LINE-1]]:31 size=4 align=1
// CHECK-NEXT:   member i 'int' offset=0
// CHECK-NEXT:   member c 'char' offset=0
extern int later[] __asm__("\"sym\"\n");
// CHECK-NEXT: var later 'int[]' extern external asm="\"sym\"\012" [[@LINE-1]]:12{{$}}
static _Thread_local _Alignas(16) char buffer[3];
// CHECK-NEXT: var buffer 'char[3]' static internal tentative aligned=16 [[@LINE-1]]:40 size=3 align=16
_Static_assert(sizeof(struct S) == 16, "");
// CHECK-NEXT: static-assert (unnamed) 'void' none [[@LINE-1]]:1{{$}}
static int sum(const int *p, int, ...);
// CHECK-NEXT: function sum 'int (const int *, int, ...)' static internal [[@LINE-1]]:12{{$}}
// CHECK-NEXT:   param p 'const int *'
// CHECK-NEXT:   param (unnamed) 'int'
void use(void) { sum(0, __builtin_strlen("")); }
// CHECK-NEXT: function use 'void (void)' external definition [[@LINE-1]]:6{{$}}
// CHECK-NEXT:   compound
// CHECK-NEXT:     expr sum(0, __builtin_strlen("")) 'int'
int after = sizeof(__builtin_alloca(1));
// CHECK-NEXT: var after 'int' external definition [[@LINE-1]]:5 size=4 align=4
// CHECK-NEXT:   init sizeof (__builtin_alloca(1))
// CHECK-NOT: {{.}}
