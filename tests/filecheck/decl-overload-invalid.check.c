// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; r=1; while [ $r -le 19 ]; do o --target=x86_64-linux-gnu -DROW=$r; r=$((r+1)); done; echo END; } | %filecheck %s

// Functions after an invalid one, as Clang 18's lookup finds them: an entity whose first
// declaration is invalid (an illegal storage class, an incomplete result type found once it is
// declared) is ignored unless it is the only one, so it neither redeclares a later function nor
// makes the name an overload set; only the latest declaration of each function takes part in
// matching an overload (`f0()` behind `f0(int)` does not). Each row alone, selected by ROW.
// clang-format off
#if ROW == 1
struct S;
struct S f(int x) __attribute__((overloadable)) {}
void f(float);
void f(double);
#endif
#if ROW == 2
struct S; struct S f(int x) {}
void f(float);
void f(double);
#endif
#if ROW == 3
register void g(int);
void g(float);
void g(double);
#endif
#if ROW == 4
register void h(int) __attribute__((overloadable));
void h(float);
void h(double);
#endif
#if ROW == 5
struct S; struct S k(int x) __attribute__((overloadable)) {}
void k(float) __attribute__((overloadable));
void k(double);
void k(char);
#endif
#if ROW == 6
struct S; struct S m(int x) __attribute__((overloadable)) {}
void m(int x) __attribute__((overloadable));
#endif
#if ROW == 7
register void h(int) __attribute__((overloadable));
void h(float);
void h(float);
void h(char);
#endif
#if ROW == 8
register void h(int) __attribute__((overloadable));
void h(float) __attribute__((overloadable));
void h(double);
void h(char);
#endif
#if ROW == 9
register void h(int) __attribute__((overloadable));
void h(int);
void h(char);
#endif
#if ROW == 10
register void h(int) __attribute__((overloadable));
void h(int) __attribute__((overloadable));
void h(float) __attribute__((overloadable));
void h(char);
void h(long);
#endif
#if ROW == 11
void h(int) __attribute__((overloadable));
register void h(float) __attribute__((overloadable));
void h(double);
void h(char);
#endif
#if ROW == 12
void h(int);
register void h(float) __attribute__((overloadable));
void h(double);
#endif
#if ROW == 13
register void h(int);
void h(float) __attribute__((overloadable));
void h(double);
#endif
#if ROW == 14
void f0();
void f0(int) __attribute__((overloadable));
void f0(float) __attribute__((overloadable));
void f0(char);
#endif
#if ROW == 15
void g(int);
void g(int) __attribute__((overloadable));
void g(float);
void g(char);
#endif
#if ROW == 16
void h(int) __attribute__((overloadable));
void h(int);
void h(float);
void h(char);
#endif
#if ROW == 17
void k(int) __attribute__((overloadable));
void k(int);
void k(float) __attribute__((overloadable));
void k(char);
#endif
#if ROW == 18
void f(void) {}
void f(void) {}
void f(void);
int f(void);
#endif
#if ROW == 19
struct S;
void f(int x) {}
struct S f(float x) __attribute__((overloadable)) {}
void f(int x) {}
#endif

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=1{{$}}
// CHECK-NEXT: {{.*}}.c:11:10: error: incomplete result type 'struct S' in function definition
// CHECK-NEXT: {{.*}}.c:10:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:13:6: error: conflicting types for 'f'
// CHECK-NEXT: {{.*}}.c:12:6: note: previous declaration is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=2{{$}}
// CHECK-NEXT: {{.*}}.c:16:20: error: incomplete result type 'struct S' in function definition
// CHECK-NEXT: {{.*}}.c:16:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=3{{$}}
// CHECK-NEXT: {{.*}}.c:21:1: error: illegal storage class on function
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=4{{$}}
// CHECK-NEXT: {{.*}}.c:26:1: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:28:6: error: conflicting types for 'h'
// CHECK-NEXT: {{.*}}.c:27:6: note: previous declaration is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=5{{$}}
// CHECK-NEXT: {{.*}}.c:31:20: error: incomplete result type 'struct S' in function definition
// CHECK-NEXT: {{.*}}.c:31:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:34:6: error: at most one overload for a given name may lack the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:33:6: note: previous unmarked overload of function is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=6{{$}}
// CHECK-NEXT: {{.*}}.c:37:20: error: incomplete result type 'struct S' in function definition
// CHECK-NEXT: {{.*}}.c:37:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=7{{$}}
// CHECK-NEXT: {{.*}}.c:41:1: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:44:6: error: conflicting types for 'h'
// CHECK-NEXT: {{.*}}.c:43:6: note: previous declaration is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=8{{$}}
// CHECK-NEXT: {{.*}}.c:47:1: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:50:6: error: at most one overload for a given name may lack the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:49:6: note: previous unmarked overload of function is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=9{{$}}
// CHECK-NEXT: {{.*}}.c:53:1: error: illegal storage class on function
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=10{{$}}
// CHECK-NEXT: {{.*}}.c:58:1: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:62:6: error: at most one overload for a given name may lack the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:61:6: note: previous unmarked overload of function is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=11{{$}}
// CHECK-NEXT: {{.*}}.c:66:1: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:68:6: error: at most one overload for a given name may lack the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:67:6: note: previous unmarked overload of function is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=12{{$}}
// CHECK-NEXT: {{.*}}.c:72:1: error: illegal storage class on function
// CHECK-NEXT: {{.*}}.c:73:6: error: conflicting types for 'h'
// CHECK-NEXT: {{.*}}.c:71:6: note: previous declaration is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=13{{$}}
// CHECK-NEXT: {{.*}}.c:76:1: error: illegal storage class on function
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=14{{$}}
// CHECK-NEXT: {{.*}}.c:82:6: error: redeclaration of 'f0' must not have the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:81:6: note: previous unmarked overload of function is here
// CHECK-NEXT: {{.*}}.c:81:6: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:82:6: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:84:6: error: at most one overload for a given name may lack the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:82:6: note: previous unmarked overload of function is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=15{{$}}
// CHECK-NEXT: {{.*}}.c:88:6: error: redeclaration of 'g' must not have the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:87:6: note: previous unmarked overload of function is here
// CHECK-NEXT: {{.*}}.c:89:6: error: conflicting types for 'g'
// CHECK-NEXT: {{.*}}.c:88:6: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:90:6: error: conflicting types for 'g'
// CHECK-NEXT: {{.*}}.c:88:6: note: previous declaration is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=16{{$}}
// CHECK-NEXT: {{.*}}.c:94:6: error: redeclaration of 'h' must have the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:93:6: note: previous overload of function is here
// CHECK-NEXT: {{.*}}.c:96:6: error: at most one overload for a given name may lack the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:95:6: note: previous unmarked overload of function is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=17{{$}}
// CHECK-NEXT: {{.*}}.c:100:6: error: redeclaration of 'k' must have the 'overloadable' attribute
// CHECK-NEXT: {{.*}}.c:99:6: note: previous overload of function is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=18{{$}}
// CHECK-NEXT: {{.*}}.c:106:6: error: redefinition of 'f'
// CHECK-NEXT: {{.*}}.c:105:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=19{{$}}
// CHECK-NEXT: {{.*}}.c:113:10: error: incomplete result type 'struct S' in function definition
// CHECK-NEXT: {{.*}}.c:111:8: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:114:6: error: redefinition of 'f'
// CHECK-NEXT: {{.*}}.c:112:6: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
