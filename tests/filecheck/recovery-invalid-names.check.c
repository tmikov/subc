// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A name reported where it is declared is not suggested for another, and says nothing more where
// it is used. The diagnostics are Clang 18's.

struct S { int a; } s;
struct Bad { nope badmember; int goodmembre; int other; } bs, *pbs;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nope'{{$}}
struct Tie { int abcx, abcy; } tie;
struct Far { nope abcd; int abzz; } far;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: unknown type name 'nope'{{$}}
struct Anon { struct { nope hidden; }; } an;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: unknown type name 'nope'{{$}}
int f1(int);

// No suggestion: the object, the function and the parameter near it are invalid.
int undecl_arr[nope];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
int a1 = undecl_ar;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: use of undeclared identifier 'undecl_ar'{{$}}
void undecl_var;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:6: error: variable has incomplete type 'void'{{$}}
int a2 = undecl_va + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: use of undeclared identifier 'undecl_va'{{$}}
nope undecl_fun(int);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: error: unknown type name 'nope'{{$}}
int a3 = undecl_fub;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: use of undeclared identifier 'undecl_fub'{{$}}
int a4(nope undecl_par, int b[undecl_pat]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: unknown type name 'nope'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:31: error: use of undeclared identifier 'undecl_pat'{{$}}
int a5[undecl_ar];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:8: error: use of undeclared identifier 'undecl_ar'{{$}}
int a6 = sizeof(undecl_ar) + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: use of undeclared identifier 'undecl_ar'{{$}}

// The valid one, as near as the invalid one, or less.
int undecl_arx;
int b1 = undecl_ary;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: use of undeclared identifier 'undecl_ary'; did you mean 'undecl_arx'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: 'undecl_arx' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:10: error: initializer element is not a compile-time constant{{$}}
int near_valid;
int near_valad[nope];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: use of undeclared identifier 'nope'{{$}}
int b2 = near_valadd;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: use of undeclared identifier 'near_valadd'; did you mean 'near_valid'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:5: note: 'near_valid' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:10: error: initializer element is not a compile-time constant{{$}}
int b3 = near_valadd + 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: use of undeclared identifier 'near_valadd'; did you mean 'near_valid'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:5: note: 'near_valid' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:22: error: initializer element is not a compile-time constant{{$}}

// Members.
int c1 = bs.badmembe;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: no member named 'badmembe' in 'struct Bad'{{$}}
int c2 = pbs->badmembe + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: no member named 'badmembe' in 'struct Bad'{{$}}
int c3 = bs->badmembe;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: member reference type 'struct Bad' is not a pointer; did you mean to use '.'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: error: no member named 'badmembe' in 'struct Bad'{{$}}
int c4 = bs.goodmembr;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: no member named 'goodmembr' in 'struct Bad'; did you mean 'goodmembre'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-58]]:34: note: 'goodmembre' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:13: error: initializer element is not a compile-time constant{{$}}
int c5 = far.abce;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: no member named 'abce' in 'struct Far'; did you mean 'abzz'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-59]]:29: note: 'abzz' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:14: error: initializer element is not a compile-time constant{{$}}
// The name of an invalid member is near all the same: nothing is left of the parentheses, as of
// those of a name as near to two members.
int c6 = (bs.badmembe; int c7 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: no member named 'badmembe' in 'struct Bad'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:37: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int c8 = (tie.abcz; int c9 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: no member named 'abcz' in 'struct Tie'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:34: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int d1 = (bs.nothing; int d2 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: no member named 'nothing' in 'struct Bad'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:21: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:10: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:36: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int d3 = (an.hiddem; int d4 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: no member named 'hiddem' in 'struct Anon'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:20: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:10: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:35: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int d5[] = {[tie.abcz] = 1};
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: no member named 'abcz' in 'struct Tie'{{$}}
int d6 = d5 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:13: error: invalid operands to binary expression ('int[]' and 'struct S'){{$}}

// An invalid function is suggested for one that is called.
int e1 = undecl_fum(1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: call to undeclared function 'undecl_fum'; ISO C99 and later do not support implicit function declarations{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:10: note: did you mean 'undecl_fun'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-73]]:6: note: 'undecl_fun' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:10: error: initializer element is not a compile-time constant{{$}}

// An invalid typedef name.
typedef int v[s];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:15: error: size of array has non-integer type 'struct S'{{$}}
typedef nope w;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:9: error: unknown type name 'nope'{{$}}
int y1[v];
int y2 = v + 1;
int y3 = sizeof v;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: error: expected parentheses around type name in sizeof expression{{$}}
int y4 = (v)1;
int y5 = sizeof(v);
int y6 = (v){1};
int y7 = f1(v);
int y8 = f1(v, 1);
int y9 = v; int y9 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:17: error: redefinition of 'y9'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:5: note: previous definition is here{{$}}
int z1 = {v};
int z2 = v 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:11: error: expected ';' after top level declarator{{$}}
int z3 = -v + s;
int z4 = &v;
int z5 = v.a;
int z6 = (v; int z7 = 1.0 + "";
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:12: error: expected ')'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:10: note: to match this '('{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:12: error: expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:27: error: invalid operands to binary expression ('double' and 'char[1]'){{$}}
int z8 = 1 ? v : s;
int z9 = _Generic(v, default: 1);
int x1 = __builtin_offsetof(v, a);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: offsetof requires struct, union, or class type, 'v' (aka 'int') invalid{{$}}
int x2 = v();
int x3 = v[1];
int x4[] = {[v] = 1};
_Static_assert(v, "");
enum { x5 = v };
struct { int m : v; } x6;
_Alignas(v) int x7;
v x8;
w x9;
int x0 = x8 + x9 + s;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:18: error: invalid operands to binary expression ('int' and 'struct S'){{$}}
int t1(v, int, w q);
int t2 = t1(1);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:14: error: too few arguments to function call, expected 3, have 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: 't1' declared here{{$}}

// A valid one.
typedef int g;
int u1 = g + 1;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: unexpected type name 'g': expected expression{{$}}
int u2 = g; int u2 = 3;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:10: error: unexpected type name 'g': expected expression{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: error: redefinition of 'u2'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:5: note: previous definition is here{{$}}
// CHECK-NEXT: {{^}}END{{$}}
