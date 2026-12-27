// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The value of `return`: converted as if assigned to an object of the result type.
// clang-format off
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; _Complex double cd;
struct S { int a, b; } s, s2, *ps; union U { int a; double d; } un; enum E { EA, EB, EC = 5 } e;
struct I; extern struct I inc; struct I *pi;
int f0(void); int f1(int); void fv(void); struct S fs(void); int (*fp)(int);
int a001(int a) { return; }
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:19: error: non-void function 'a001' should return a value{{$}}
int a002(int a) { return 1; }
int a003(int a) { return s; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: returning 'struct S' from a function with incompatible result type 'int'{{$}}
int a004(int a) { return p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: incompatible pointer to integer conversion returning 'int *' from a function with result type 'int'; dereference with *{{$}}
int a005(int a) { return 1.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1{{$}}
int a006(int a) { return fv(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: returning 'void' from a function with incompatible result type 'int'{{$}}
int a007(int a) { return (void)0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: returning 'void' from a function with incompatible result type 'int'{{$}}
int a008(int a) { return "x"; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: incompatible pointer to integer conversion returning 'char[2]' from a function with result type 'int'{{$}}
int a009(int a) { return vp; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: incompatible pointer to integer conversion returning 'void *' from a function with result type 'int'{{$}}
int a010(int a) { return f0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: incompatible pointer to integer conversion returning 'int (void)' from a function with result type 'int'{{$}}
int a011(int a) { return arr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: incompatible pointer to integer conversion returning 'int[3]' from a function with result type 'int'{{$}}
int a012(int a) { return cd; }
int a013(int a) { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'nope'{{$}}
int a014(int a) { return { 1 }; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: expected expression{{$}}
int a015(int a) { return (int){1}; }
int a016(int a) { return 1 }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected ';' after return statement{{$}}
int a017(int a) { return 1 2; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected ';' after return statement{{$}}
int a018(int a) { return 300000000000; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: implicit conversion from 'long' to 'int' changes value from 300000000000 to -647710720{{$}}
int a019(int a) { return i = 1; }
int a020(int a) { return i == 1; }
int a021(int a) { return;; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: non-void function 'a021' should return a value{{$}}
int a022(int a) { return ai; }
int a023(int a) { return e; }
int a024(int a) { return (i == j); }
int a025(int a) { return undefd(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: call to undeclared function 'undefd'; ISO C99 and later do not support implicit function declarations{{$}}
int a026(int a) { return 5000000000; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704{{$}}
int a027(int a) { return d; }
int a028(int a) { return inc; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: returning 'struct I' from a function with incompatible result type 'int'{{$}}
int a029(int a) { return -1u; }
_Bool b001(void) { return 2; }
_Bool b002(void) { return p; }
_Bool b003(void) { return d; }
_Bool b004(void) { return s; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: returning 'struct S' from a function with incompatible result type '_Bool'{{$}}
_Bool b005(void) { return arr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: address of array 'arr' will always evaluate to 'true'{{$}}
_Bool b006(void) { return i == 1; }
_Bool b007(void) { return 0.5; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true{{$}}
char b008(void) { return 300; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
char b009(void) { return 'a'; }
char b010(void) { return i; }
char b011(void) { return p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: incompatible pointer to integer conversion returning 'int *' from a function with result type 'char'{{$}}
unsigned b012(void) { return -1; }
unsigned b013(void) { return -1.0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: implicit conversion of out of range value from 'double' to 'unsigned int' is undefined{{$}}
double b014(void) { return 1; }
double b015(void) { return p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: returning 'int *' from a function with incompatible result type 'double'{{$}}
double b016(void) { return i; }
double b017(void) { return cd; }
int * b018(void) { return 0; }
int * b019(void) { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: incompatible integer to pointer conversion returning 'int' from a function with result type 'int *'{{$}}
int * b020(void) { return vp; }
int * b021(void) { return cp; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: incompatible pointer types returning 'char *' from a function with result type 'int *'{{$}}
int * b022(void) { return &ci; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: returning 'const int *' from a function with result type 'int *' discards qualifiers{{$}}
int * b023(void) { return arr; }
int * b024(void) { return &arr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: incompatible pointer types returning 'int (*)[3]' from a function with result type 'int *'{{$}}
int * b025(void) { return f0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: incompatible pointer types returning 'int (void)' from a function with result type 'int *'{{$}}
int * b026(void) { return (void *)0; }
int * b027(void) { return (const int *)p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: returning 'const int *' from a function with result type 'int *' discards qualifiers{{$}}
int * b028(void) { return &s; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: incompatible pointer types returning 'struct S *' from a function with result type 'int *'{{$}}
int * b029(void) { return (unsigned *)p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: returning 'unsigned int *' from a function with result type 'int *' converts between pointers to integer types with different sign{{$}}
void * b030(void) { return p; }
void * b031(void) { return &ci; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: returning 'const int *' from a function with result type 'void *' discards qualifiers{{$}}
void * b032(void) { return f0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: returning 'int (void)' from a function with result type 'void *' converts between void pointer and function pointer{{$}}
void * b033(void) { return 0; }
void * b034(void) { return i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: error: incompatible integer to pointer conversion returning 'int' from a function with result type 'void *'{{$}}
const int * b035(void) { return p; }
const int * b036(void) { return &ci; }
struct S b037(void) { return s; }
struct S b038(void) { return s2; }
struct S b039(void) { return un; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: returning 'union U' from a function with incompatible result type 'struct S'{{$}}
struct S b040(void) { return 0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: returning 'int' from a function with incompatible result type 'struct S'{{$}}
struct S b041(void) { return fs(); }
struct S b042(void) { return (struct S){1, 2}; }
struct S b043(void) { return ps; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: error: returning 'struct S *' from a function with incompatible result type 'struct S'; dereference with *{{$}}
struct S b044(void) { return *ps; }
const int b045(void) { return 1; }
const int b046(void) { return ci; }
enum E b047(void) { return 1; }
enum E b048(void) { return EA; }
enum E b049(void) { return 7; }
enum E b050(void) { return i; }
enum E b051(void) { return d; }
_Complex double b052(void) { return 1; }
_Complex double b053(void) { return cd; }
int (*b054(void))(void) { return f0; }
int (*b055(void))(void) { return &f0; }
int (*b056(void))(void) { return fv; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: error: incompatible function pointer types returning 'void (void)' from a function with result type 'int (*)(void)'{{$}}
int (*b057(void))(void) { return p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: incompatible pointer types returning 'int *' from a function with result type 'int (*)(void)'{{$}}
char * b058(void) { return "x"; }
char * b059(void) { return cp; }
char * b060(void) { return L"x"; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: incompatible pointer types returning 'int[2]' from a function with result type 'char *'{{$}}
char * b061(void) { return p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:28: warning: incompatible pointer types returning 'int *' from a function with result type 'char *'{{$}}
unsigned char * b062(void) { return cp; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: returning 'char *' from a function with result type 'unsigned char *' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not{{$}}
unsigned char * b063(void) { return "x"; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:37: warning: returning 'char[2]' from a function with result type 'unsigned char *' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not{{$}}
union U b064(void) { return un; }
union U b065(void) { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: returning 'int' from a function with incompatible result type 'union U'{{$}}
union U b066(void) { return d; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: returning 'double' from a function with incompatible result type 'union U'{{$}}
const char * b067(void) { return "x"; }
_Atomic int b068(void) { return 1; }
_Atomic(int) b069(void) { return ai; }
const void b070(void) { return; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: function cannot return qualified void type 'const void'{{$}}
struct I b071(void) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: incomplete result type 'struct I' in function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-152]]:8: note: forward declaration of 'struct I'{{$}}
struct I b072(void) { return inc; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: incomplete result type 'struct I' in function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-155]]:8: note: forward declaration of 'struct I'{{$}}
volatile struct S b073(void) { return s; }
void c001(void) { return; }
void c002(void) { return 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: void function 'c002' should not return a value{{$}}
void c003(void) { return i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: void function 'c003' should not return a value{{$}}
void c004(void) { return fv(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: void function 'c004' should not return void expression{{$}}
void c005(void) { return (void)0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: void function 'c005' should not return void expression{{$}}
void c006(void) { return s; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: void function 'c006' should not return a value{{$}}
void c007(void) { return p; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: void function 'c007' should not return a value{{$}}
void c008(void) { return nope; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: use of undeclared identifier 'nope'{{$}}
void c009(void) { return d; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: void function 'c009' should not return a value{{$}}
void c010(void) { return fs(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: void function 'c010' should not return a value{{$}}
void c011(void) { return *vp; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: warning: ISO C does not allow indirection on operand of type 'void *'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: warning: void function 'c011' should not return void expression{{$}}
void c012(void) { return arr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: void function 'c012' should not return a value{{$}}
void c013(void) { return i ? fv() : fv(); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: void function 'c013' should not return void expression{{$}}
void c014(void) { return f0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: error: void function 'c014' should not return a value{{$}}
void c015(void) { return (); }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: error: expected expression{{$}}
// A function that is invalid: a value is checked against what is known of its result type.
struct I d001(int a) { return; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: incomplete result type 'struct I' in function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-190]]:8: note: forward declaration of 'struct I'{{$}}
struct I d002(int a) { return i; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: incomplete result type 'struct I' in function definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-193]]:8: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:31: error: returning 'int' from a function with incompatible result type 'struct I'{{$}}
nope d003(void) { return; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: error: unknown type name 'nope'{{$}}
nope d004(void) { return s; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: error: unknown type name 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:26: error: returning 'struct S' from a function with incompatible result type 'int'{{$}}
// The value of a builtin function, and of an incomplete type.
void d005(void) { return __builtin_abs; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: builtin functions must be directly called{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: error: void function 'd005' should not return a value{{$}}
int d006(void) { return __builtin_abs; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:25: error: builtin functions must be directly called{{$}}
void d007(void) { return inc; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:26: error: incomplete type 'struct I' where a complete type is required{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-208]]:8: note: forward declaration of 'struct I'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:19: error: void function 'd007' should not return a value{{$}}
// The type of the result as it is written.
typedef int T; typedef struct S *const PS; T d008(void) { return s; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:66: error: returning 'struct S' from a function with incompatible result type 'T' (aka 'int'){{$}}
PS d009(void) { return s; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: returning 'struct S' from a function with incompatible result type 'PS' (aka 'struct S *const'); take the address with &{{$}}
// An array as a truth value; nothing is said if it is in a macro, and the `return` too.
_Bool d010(void) { return arr; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: address of array 'arr' will always evaluate to 'true'{{$}}
#define RETURN return
#define ID(x) x
_Bool d011(void) { RETURN ID(arr); }
// CHECK-NEXT: {{^}}END{{$}}
