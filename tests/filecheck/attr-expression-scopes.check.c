// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// What the arguments of the thread safety attributes and `enable_if` name, use and declare. The
// expectations are Clang 18's.

struct M { int a; int *b; } m, *pm;
static int once(void); static int used(int);
int o1 __attribute__((guarded_by(once())));
void s1(struct M *q) __attribute__((exclusive_lock_function(s1)));
void s2(struct M *q) __attribute__((exclusive_lock_function(&s2, q)));
int s3 __attribute__((guarded_by(s3)));
void s4(struct M *s4) __attribute__((exclusive_lock_function(s4->b)));
void s5(struct M *s4) __attribute__((exclusive_lock_function(s4->c)));
int one, s6(int k) __attribute__((exclusive_lock_function(k)));
int two, s7(int k) __attribute__((enable_if(k, "")));
void s8(int k) __attribute__((exclusive_lock_function(k),
    exclusive_lock_function((int (*(*)[3])(int))0, k)));
int (*s9(int k))[3]
    __attribute__((exclusive_lock_function((int (*(*(*(*(*)[3])[3])[3])[3])(int))0, k)));
int (*(*(*(*sa(int k))[3])[3])[4])[5]
    __attribute__((exclusive_lock_function((int (*(*(*(*(*)[3])[3])[3])[3])(int))0, k),
        aligned(sizeof(int(*(*(*(*)[3])[3])[3])[3]))));
void sb(k) int k; __attribute__((exclusive_lock_function(k))) { }
void sc(int k) __attribute__((exclusive_lock_function(k))) { int j __attribute__((unused)) = k; }
void sd(int k) __attribute__((assume_aligned(k)));
void se(struct M *q) __attribute__((exclusive_lock_function(sizeof(struct New { int z; }))));
struct New *sf;
void sg(enum { QQ } z, struct TT { int f; } *y) __attribute__((exclusive_lock_function(QQ, y->f)));
int sh(int k, int k) __attribute__((exclusive_lock_function(k)));
int sj __attribute__((guarded_by(({ 1; }))));
int sk __attribute__((guarded_by(m.a = 1)));
int sl __attribute__((guarded_by(1/0)));
int sm __attribute__((guarded_by("mu")));
int sn(int k) __attribute__((locks_excluded(k))) __attribute__((exclusive_lock_function(k)));
int so(int k) __asm__("so") __attribute__((enable_if(k, "")));
struct F { int g(int k) __attribute__((exclusive_lock_function(k))); };
void loc(void) { int lx __attribute__((guarded_by(ly)));
  void lf(int k) __attribute__((exclusive_lock_function(k, lf))); }
_Noreturn void sp(int k) __attribute__((exclusive_lock_function(k)));
void sq(int k) _Noreturn __attribute__((exclusive_lock_function(k)));
int st(int k) __attribute__((lock_returned(k))), su(int k) __attribute__((lock_returned(k)));

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:11:34: error: use of undeclared identifier 's3'
// CHECK-NEXT: {{.*}}.c:13:66: error: no member named 'c' in 'struct M'
// CHECK-NEXT: {{.*}}.c:14:59: error: use of undeclared identifier 'k'
// CHECK-NEXT: {{.*}}.c:23:63: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:23:63: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:23:34: warning: 'exclusive_lock_function' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:23:62: error: expected ';' at end of declaration
// CHECK-NEXT: {{.*}}.c:23:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23
// CHECK-NEXT: {{.*}}.c:25:46: error: use of undeclared identifier 'k'
// CHECK-NEXT: {{.*}}.c:28:9: warning: declaration of 'enum (unnamed at tests/filecheck/attr-expression-scopes.check.c:28:9)' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:28:31: warning: declaration of 'struct TT' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:28:88: error: use of undeclared identifier 'QQ'
// CHECK-NEXT: {{.*}}.c:29:19: error: redefinition of parameter 'k'
// CHECK-NEXT: {{.*}}.c:29:12: note: previous declaration is here
// CHECK-NEXT: {{.*}}.c:30:34: error: statement expression not allowed at file scope
// CHECK-NEXT: {{.*}}.c:36:64: error: use of undeclared identifier 'k'
// CHECK-NEXT: {{.*}}.c:36:16: error: field 'g' declared as a function
// CHECK-NEXT: {{.*}}.c:37:51: error: use of undeclared identifier 'ly'
// CHECK-NEXT: {{.*}}.c:40:16: error: '_Noreturn' keyword must precede function declarator
// CHECK-NEXT: {{.*}}.c:41:89: error: use of undeclared identifier 'k'
// CHECK-NEXT: {{^}}END{{$}}
