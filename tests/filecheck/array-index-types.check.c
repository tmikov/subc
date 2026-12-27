// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -pedantic -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The types in Clang's warnings about an index out of bounds, and the bound of an array that is
// cast to a pointer to another type. The expectations are what Clang 18 says.
// clang-format off
typedef int I;
typedef I A[2];
typedef A AA[2];
typedef char *CP;
struct Z {};
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:1: warning: empty struct is a GNU extension{{$}}
I ia[2];
A ab[3];
const A cab[3];
AA aa;
int a[4], z[0], zz[0][4];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: warning: zero size arrays are an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: warning: zero size arrays are an extension{{$}}
struct {
  int z[0];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: warning: zero size arrays are an extension{{$}}
  int k;
} s;
// The type of the array, with the names of its elements but without its own.
void x01(void) { ia[5] = 1; ia[-1] = 1; ab[5][0] = 1; ab[1][5] = 1; aa[5][0] = 1; aa[1][5] = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: warning: array index 5 is past the end of the array (that has type 'I[2]' (aka 'int[2]')){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:1: note: array 'ia' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:29: warning: array index -1 is before the beginning of the array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-17]]:1: note: array 'ia' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:41: warning: array index 5 is past the end of the array (that has type 'A[3]' (aka 'int[3][2]')){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:1: note: array 'ab' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:55: warning: array index 5 is past the end of the array (that has type 'I[2]' (aka 'int[2]')){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:1: note: array 'ab' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:69: warning: array index 5 is past the end of the array (that has type 'A[2]' (aka 'int[2][2]')){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-20]]:1: note: array 'aa' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-11]]:83: warning: array index 5 is past the end of the array (that has type 'I[2]' (aka 'int[2]')){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-22]]:1: note: array 'aa' declared here{{$}}
int x02(void) { return cab[5][0] + cab[1][3]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: array index 5 is past the end of the array (that has type 'const A[3]' (aka 'const int[3][2]')){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-26]]:1: note: array 'cab' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:36: warning: array index 3 is past the end of the array (that has type 'const I[2]' (aka 'const int[2]')){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:1: note: array 'cab' declared here{{$}}
// Under a cast to a pointer to another type: in elements of that type.
char x03(void) { return ((char *)a)[17] + ((CP)a)[17] + ((char *)a)[15] + 17[(char *)a]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: array index 17 is past the end of the array (that has type 'int[4]', cast to 'char *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:1: note: array 'a' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: warning: array index 17 is past the end of the array (that has type 'int[4]', cast to 'CP' (aka 'char *')){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-32]]:1: note: array 'a' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:86: warning: array index 17 is past the end of the array (that has type 'int[4]', cast to 'int'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-34]]:1: note: array 'a' declared here{{$}}
int x04(void) { return ((const int *)a)[17] + ((unsigned *)a)[17] + ((unsigned *)a)[3]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: warning: array index 17 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-37]]:1: note: array 'a' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:60: warning: array index 17 is past the end of the array (that has type 'int[4]', cast to 'unsigned int *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-39]]:1: note: array 'a' declared here{{$}}
int x05(void) { return ((int (*)[2])a)[2][0] + ((double *)a)[4] + ((char *)a)[-1]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: warning: array index 4 is past the end of the array (that has type 'int[4]', cast to 'double *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-42]]:1: note: array 'a' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:76: warning: array index -1 is before the beginning of the array{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-44]]:1: note: array 'a' declared here{{$}}
void x06(void) { (void)((struct Z *)a)[15]; (void)((struct Z *)a)[16]; (void)((int (*)[0])a)[16]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:88: warning: zero size arrays are an extension{{$}}
void x07(int n) { ((int (*)[n])a)[15][0] = 1; ((int (*)[n])a)[16][0] = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: warning: array index 16 is past the end of the array (that has type 'int[4]', cast to 'int (*)[n]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-49]]:1: note: array 'a' declared here{{$}}
// Of no elements: nothing is known of its size.
int x08(void) { return z[0] + z[1] + z[-1] + zz[3][1] + s.z[2]; }
// The same type with a size of zero.
void x09(int (*v)[0]) { (void)v[5]; } int e09[2][0]; int *f09(void) { return &e09[1][0]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:19: warning: zero size arrays are an extension{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: warning: zero size arrays are an extension{{$}}
// A type of another name is another type, its qualifiers aside.
int x10(void) { return ((I *)a)[5] + ((int *)ia)[5] + ((const I *)ia)[5] + ((I *)ia)[5]; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: array index 5 is past the end of the array (that has type 'int[4]', cast to 'I *' (aka 'int *')){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-59]]:1: note: array 'a' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:46: warning: array index 5 is past the end of the array (that has type 'I[2]' (aka 'int[2]'), cast to 'int *'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-65]]:1: note: array 'ia' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:67: warning: array index 5 is past the end of the array (that has type 'I[2]' (aka 'int[2]')){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-67]]:1: note: array 'ia' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:82: warning: array index 5 is past the end of the array (that has type 'I[2]' (aka 'int[2]')){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-69]]:1: note: array 'ia' declared here{{$}}
void x11(void) { ((int (*)[2])ab)[3][0] = 1; ((A *)ab)[3][0] = 1; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:31: warning: array index 3 is past the end of the array (that has type 'A[3]' (aka 'int[3][2]'), cast to 'int (*)[2]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-71]]:1: note: array 'ab' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:52: warning: array index 3 is past the end of the array (that has type 'A[3]' (aka 'int[3][2]')){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-73]]:1: note: array 'ab' declared here{{$}}
void x12(void) { (void)((__typeof__(a[0]) *)a)[5]; }
// CHECK-NEXT: {{^}}END{{$}}
