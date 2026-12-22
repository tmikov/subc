// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; echo END; } | %filecheck %s

// Overload sets, argument lists, const members and anonymous members of any size: an
// overloadable function of 20 declarations, a call of 20 arguments and of 17 for 20
// parameters, a target type matching none of 20 candidates, a structure of many const
// members, a chain of 70 nested structures with a const member at its end, a member
// misspelled 40 anonymous structures deep.
// clang-format off
#define O __attribute__((overloadable))
struct s0; int f(struct s0 *) O; struct s1; int f(struct s1 *) O; struct s2; int f(struct s2 *) O;
struct s3; int f(struct s3 *) O; struct s4; int f(struct s4 *) O; struct s5; int f(struct s5 *) O;
struct s6; int f(struct s6 *) O; struct s7; int f(struct s7 *) O; struct s8; int f(struct s8 *) O;
struct s9; int f(struct s9 *) O; struct s10; int f(struct s10 *) O;
struct s11; int f(struct s11 *) O; struct s12; int f(struct s12 *) O;
struct s13; int f(struct s13 *) O; struct s14; int f(struct s14 *) O;
struct s15; int f(struct s15 *) O; struct s16; int f(struct s16 *) O;
struct s17; int f(struct s17 *) O; struct s18; int f(struct s18 *) O;
struct s19; int f(struct s19 *) O;
void *p; int a1 = sizeof(f((struct s0 *)p)); int a2 = sizeof(f(1)); int a3 = sizeof(f(0));
int g(int) O;
int g(int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int,
      int, int) O;
int a4 = sizeof(g(1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1));
int a5 = sizeof(g(1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1));
int a6 = sizeof(g(1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1));
int (*fp)(struct s3 *) = f; long (*fq)(int) = f;
struct In { const int x; };
struct C { const int a, b, c, d, e, f, g; struct In i1, i2; } c1, c2;
int a7 = sizeof(c1 = c2);
struct N0 { const int x; }; struct N1 { struct N0 m; }; struct N2 { struct N1 m; };
struct N3 { struct N2 m; }; struct N4 { struct N3 m; }; struct N5 { struct N4 m; };
struct N6 { struct N5 m; }; struct N7 { struct N6 m; }; struct N8 { struct N7 m; };
struct N9 { struct N8 m; }; struct N10 { struct N9 m; }; struct N11 { struct N10 m; };
struct N12 { struct N11 m; }; struct N13 { struct N12 m; }; struct N14 { struct N13 m; };
struct N15 { struct N14 m; }; struct N16 { struct N15 m; }; struct N17 { struct N16 m; };
struct N18 { struct N17 m; }; struct N19 { struct N18 m; }; struct N20 { struct N19 m; };
struct N21 { struct N20 m; }; struct N22 { struct N21 m; }; struct N23 { struct N22 m; };
struct N24 { struct N23 m; }; struct N25 { struct N24 m; }; struct N26 { struct N25 m; };
struct N27 { struct N26 m; }; struct N28 { struct N27 m; }; struct N29 { struct N28 m; };
struct N30 { struct N29 m; }; struct N31 { struct N30 m; }; struct N32 { struct N31 m; };
struct N33 { struct N32 m; }; struct N34 { struct N33 m; }; struct N35 { struct N34 m; };
struct N36 { struct N35 m; }; struct N37 { struct N36 m; }; struct N38 { struct N37 m; };
struct N39 { struct N38 m; }; struct N40 { struct N39 m; }; struct N41 { struct N40 m; };
struct N42 { struct N41 m; }; struct N43 { struct N42 m; }; struct N44 { struct N43 m; };
struct N45 { struct N44 m; }; struct N46 { struct N45 m; }; struct N47 { struct N46 m; };
struct N48 { struct N47 m; }; struct N49 { struct N48 m; }; struct N50 { struct N49 m; };
struct N51 { struct N50 m; }; struct N52 { struct N51 m; }; struct N53 { struct N52 m; };
struct N54 { struct N53 m; }; struct N55 { struct N54 m; }; struct N56 { struct N55 m; };
struct N57 { struct N56 m; }; struct N58 { struct N57 m; }; struct N59 { struct N58 m; };
struct N60 { struct N59 m; }; struct N61 { struct N60 m; }; struct N62 { struct N61 m; };
struct N63 { struct N62 m; }; struct N64 { struct N63 m; }; struct N65 { struct N64 m; };
struct N66 { struct N65 m; }; struct N67 { struct N66 m; }; struct N68 { struct N67 m; };
struct N69 { struct N68 m; };
struct N69 n1, n2; int a8 = sizeof(n1 = n2);
struct A { struct { struct { struct { struct { struct { struct { struct { struct { struct { struct { 
  struct { struct { struct { struct { struct { struct { struct { struct { struct { struct { 
  struct { struct { struct { struct { struct { struct { struct { struct { struct { struct { 
  struct { struct { struct { struct { struct { struct { struct { struct { struct { struct { int deepMember;
  }; }; }; }; }; }; }; }; }; }; }; }; }; }; }; }; }; }; }; }; 
  }; }; }; }; }; }; }; }; }; }; }; }; }; }; }; }; }; }; }; }; 
} an;
int a9 = sizeof(an.deepMembr);
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:19:62: error: no matching function for call to 'f'
// CHECK-NEXT: {{.*}}.c:10:16: note: candidate function not viable: no known conversion from 'int' to 'struct s0 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:10:49: note: candidate function not viable: no known conversion from 'int' to 'struct s1 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:10:82: note: candidate function not viable: no known conversion from 'int' to 'struct s2 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:11:16: note: candidate function not viable: no known conversion from 'int' to 'struct s3 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:11:49: note: candidate function not viable: no known conversion from 'int' to 'struct s4 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:11:82: note: candidate function not viable: no known conversion from 'int' to 'struct s5 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:12:16: note: candidate function not viable: no known conversion from 'int' to 'struct s6 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:12:49: note: candidate function not viable: no known conversion from 'int' to 'struct s7 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:12:82: note: candidate function not viable: no known conversion from 'int' to 'struct s8 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:13:16: note: candidate function not viable: no known conversion from 'int' to 'struct s9 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:13:50: note: candidate function not viable: no known conversion from 'int' to 'struct s10 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:14:17: note: candidate function not viable: no known conversion from 'int' to 'struct s11 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:14:52: note: candidate function not viable: no known conversion from 'int' to 'struct s12 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:15:17: note: candidate function not viable: no known conversion from 'int' to 'struct s13 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:15:52: note: candidate function not viable: no known conversion from 'int' to 'struct s14 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:16:17: note: candidate function not viable: no known conversion from 'int' to 'struct s15 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:16:52: note: candidate function not viable: no known conversion from 'int' to 'struct s16 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:17:17: note: candidate function not viable: no known conversion from 'int' to 'struct s17 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:17:52: note: candidate function not viable: no known conversion from 'int' to 'struct s18 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:18:17: note: candidate function not viable: no known conversion from 'int' to 'struct s19 *' for 1st argument
// CHECK-NEXT: {{.*}}.c:19:85: error: call to 'f' is ambiguous
// CHECK-NEXT: {{.*}}.c:10:16: note: candidate function
// CHECK-NEXT: {{.*}}.c:10:49: note: candidate function
// CHECK-NEXT: {{.*}}.c:10:82: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:16: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:49: note: candidate function
// CHECK-NEXT: {{.*}}.c:11:82: note: candidate function
// CHECK-NEXT: {{.*}}.c:12:16: note: candidate function
// CHECK-NEXT: {{.*}}.c:12:49: note: candidate function
// CHECK-NEXT: {{.*}}.c:12:82: note: candidate function
// CHECK-NEXT: {{.*}}.c:13:16: note: candidate function
// CHECK-NEXT: {{.*}}.c:13:50: note: candidate function
// CHECK-NEXT: {{.*}}.c:14:17: note: candidate function
// CHECK-NEXT: {{.*}}.c:14:52: note: candidate function
// CHECK-NEXT: {{.*}}.c:15:17: note: candidate function
// CHECK-NEXT: {{.*}}.c:15:52: note: candidate function
// CHECK-NEXT: {{.*}}.c:16:17: note: candidate function
// CHECK-NEXT: {{.*}}.c:16:52: note: candidate function
// CHECK-NEXT: {{.*}}.c:17:17: note: candidate function
// CHECK-NEXT: {{.*}}.c:17:52: note: candidate function
// CHECK-NEXT: {{.*}}.c:18:17: note: candidate function
// CHECK-NEXT: {{.*}}.c:24:17: error: no matching function for call to 'g'
// CHECK-NEXT: {{.*}}.c:21:5: note: candidate function not viable: requires 20 arguments, but 17 were provided
// CHECK-NEXT: {{.*}}.c:20:5: note: candidate function not viable: requires 1 argument, but 17 were provided
// CHECK-NEXT: {{.*}}.c:25:17: error: no matching function for call to 'g'
// CHECK-NEXT: {{.*}}.c:21:5: note: candidate function not viable: requires 20 arguments, but 21 were provided
// CHECK-NEXT: {{.*}}.c:20:5: note: candidate function not viable: requires 1 argument, but 21 were provided
// CHECK-NEXT: {{.*}}.c:26:36: error: initializing 'long (*)(int)' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:18:17: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s19 *')
// CHECK-NEXT: {{.*}}.c:17:52: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s18 *')
// CHECK-NEXT: {{.*}}.c:17:17: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s17 *')
// CHECK-NEXT: {{.*}}.c:16:52: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s16 *')
// CHECK-NEXT: {{.*}}.c:16:17: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s15 *')
// CHECK-NEXT: {{.*}}.c:15:52: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s14 *')
// CHECK-NEXT: {{.*}}.c:15:17: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s13 *')
// CHECK-NEXT: {{.*}}.c:14:52: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s12 *')
// CHECK-NEXT: {{.*}}.c:14:17: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s11 *')
// CHECK-NEXT: {{.*}}.c:13:50: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s10 *')
// CHECK-NEXT: {{.*}}.c:13:16: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s9 *')
// CHECK-NEXT: {{.*}}.c:12:82: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s8 *')
// CHECK-NEXT: {{.*}}.c:12:49: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s7 *')
// CHECK-NEXT: {{.*}}.c:12:16: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s6 *')
// CHECK-NEXT: {{.*}}.c:11:82: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s5 *')
// CHECK-NEXT: {{.*}}.c:11:49: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s4 *')
// CHECK-NEXT: {{.*}}.c:11:16: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s3 *')
// CHECK-NEXT: {{.*}}.c:10:82: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s2 *')
// CHECK-NEXT: {{.*}}.c:10:49: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s1 *')
// CHECK-NEXT: {{.*}}.c:10:16: note: candidate function has type mismatch at 1st parameter (expected 'int' but has 'struct s0 *')
// CHECK-NEXT: {{.*}}.c:29:20: error: cannot assign to variable 'c1' with const-qualified data member 'a'
// CHECK-NEXT: {{.*}}.c:28:22: note: data member 'a' declared const here
// CHECK-NEXT: {{.*}}.c:28:25: note: data member 'b' declared const here
// CHECK-NEXT: {{.*}}.c:28:28: note: data member 'c' declared const here
// CHECK-NEXT: {{.*}}.c:28:31: note: data member 'd' declared const here
// CHECK-NEXT: {{.*}}.c:28:34: note: data member 'e' declared const here
// CHECK-NEXT: {{.*}}.c:28:37: note: data member 'f' declared const here
// CHECK-NEXT: {{.*}}.c:28:40: note: data member 'g' declared const here
// CHECK-NEXT: {{.*}}.c:27:23: note: nested data member 'x' declared const here
// CHECK-NEXT: {{.*}}.c:54:39: error: cannot assign to variable 'n1' with nested const-qualified data member 'x'
// CHECK-NEXT: {{.*}}.c:30:23: note: nested data member 'x' declared const here
// CHECK-NEXT: {{.*}}.c:62:20: error: no member named 'deepMembr' in 'struct A'; did you mean 'deepMember'?
// CHECK-NEXT: {{.*}}.c:58:97: note: 'deepMember' declared here
// CHECK-NEXT: {{^}}END{{$}}
