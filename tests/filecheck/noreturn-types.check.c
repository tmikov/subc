// RUN: { echo BEGIN; ! %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu %s 2>&1 && echo END; } | grep -E '^(BEGIN|END)|^[^ ]+:[0-9]+:[0-9]+: ' | %filecheck %s

// The attribute `noreturn` is part of a function type, with Clang 18's diagnostics: which function
// type it is given to where it is written, the spelling, the types of a function declared again, of
// `?:` and of a builtin, `_Generic`, and the error where a pointer to a function that does not
// return is given one that may. `_Noreturn` is no part of the type. An object of `struct S`
// initialized with an expression has an error with the type of the expression.
// clang-format off
struct S { int m; };
typedef void Fn(void);
typedef void (*Ptr)(void);
typedef Ptr Pair[2];
typedef void NoFn(void) __attribute__((noreturn));
typedef void (*NoPtr)(void) __attribute__((noreturn));
void die(void) __attribute__((noreturn));
void plain(void);
_Noreturn void keyword(void);
Ptr ptr;
NoPtr no_ptr;

// CHECK: BEGIN
// The spelling, and what does not have it.
struct S s1 = die;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'void (void) __attribute__((noreturn))'
struct S s2 = &die;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
struct S s3 = keyword;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'void (void)'
struct S s4 = &keyword;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void)'
struct S s5 = no_ptr;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'NoPtr' (aka 'void (*)(void) __attribute__((noreturn))')
struct S s6 = (NoFn *)0;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'NoFn *' (aka 'void (*)(void) __attribute__((noreturn))')
__typeof__(die) die_too; struct S s7 = die_too;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:35: error: initializing 'struct S' with an expression of incompatible type 'typeof (die)' (aka 'void (void) __attribute__((noreturn))')
__typeof__(keyword) not_keyword; struct S s8 = not_keyword;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: initializing 'struct S' with an expression of incompatible type 'typeof (keyword)' (aka 'void (void)')
void variadic(int, ...) __attribute__((noreturn)); struct S s9 = variadic;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:61: error: initializing 'struct S' with an expression of incompatible type 'void (int, ...) __attribute__((noreturn))'
void unprototyped() __attribute__((noreturn)); struct S s10 = unprototyped;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:57: error: initializing 'struct S' with an expression of incompatible type 'void () __attribute__((noreturn))'
void twice(void) __attribute__((noreturn, noreturn)); struct S s11 = twice;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:64: error: initializing 'struct S' with an expression of incompatible type 'void (void) __attribute__((noreturn))'

// On a pointer: after it, before it, in its parentheses.
void (*p1)(void) __attribute__((noreturn)); struct S p11 = p1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:54: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
void (*__attribute__((noreturn)) p2)(void); struct S p12 = p2;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:54: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
void (__attribute__((noreturn)) *p3)(void); struct S p13 = p3;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:54: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
__attribute__((noreturn)) void (*p4)(void); struct S p14 = p4;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:54: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
void __attribute__((noreturn)) (*p5)(void); struct S p15 = p5;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:54: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
void (**p6)(void) __attribute__((noreturn)); struct S p16 = p6;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:55: error: initializing 'struct S' with an expression of incompatible type 'void (**)(void) __attribute__((noreturn))'
void (*p7[3])(void) __attribute__((noreturn)); struct S p17 = p7[0];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:57: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
void (*const __attribute__((noreturn)) p8)(void); struct S p18 = &p8;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:60: error: initializing 'struct S' with an expression of incompatible type 'void (*const *)(void) __attribute__((noreturn))'
void (*p9)(void), __attribute__((noreturn)) (*p10)(void); struct S p19 = p9; struct S p20 = p10;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:68: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void)'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:87: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
int *__attribute__((noreturn)) p21, (*p22)(void); struct S p23 = p22;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:21: warning: 'noreturn' only applies to function types; type here is 'int *'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:60: error: initializing 'struct S' with an expression of incompatible type 'int (*)(void)'
void (*_Atomic __attribute__((noreturn)) p24)(void); struct S p25 = p24;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:31: warning: 'noreturn' only applies to function types; type here is '_Atomic(void (*)(void))'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:63: error: initializing 'struct S' with an expression of incompatible type '_Atomic(void (*)(void))'
void old_style(a, b) void (*a)(void) __attribute__((noreturn)), (*b)(void); { struct S c = a; struct S d = b; }
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:88: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:104: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void)'
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:6: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23

// On a name of a type: the names above the function type are gone.
Fn t1 __attribute__((noreturn)); struct S t11 = t1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:43: error: initializing 'struct S' with an expression of incompatible type 'void (void) __attribute__((noreturn))'
Fn *t2 __attribute__((noreturn)); struct S t12 = t2;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
Ptr t3 __attribute__((noreturn)); struct S t13 = t3;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:44: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
Pair t4 __attribute__((noreturn)); struct S t14 = t4;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:45: error: initializing 'struct S' with an expression of incompatible type 'void (*[2])(void) __attribute__((noreturn))'
Ptr __attribute__((noreturn)) t5, t6; struct S t15 = t5; struct S t16 = t6;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:48: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:67: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
typedef Fn T7 __attribute__((noreturn)); T7 *t7; struct S t17 = t7;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:59: error: initializing 'struct S' with an expression of incompatible type 'T7 *' (aka 'void (*)(void) __attribute__((noreturn))')

// On a function that returns a pointer to another: on itself, or among its derivations.
void (*r1(void))(void) __attribute__((noreturn)); struct S r11 = r1; struct S r21 = r1();
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:60: error: initializing 'struct S' with an expression of incompatible type 'void (*(void) __attribute__((noreturn)))(void)'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:79: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void)'
__attribute__((noreturn)) void (*r2(void))(void); struct S r12 = r2; struct S r22 = r2();
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:60: error: initializing 'struct S' with an expression of incompatible type 'void (*(void) __attribute__((noreturn)))(void)'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:79: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void)'
void (*__attribute__((noreturn)) r3(void))(void); struct S r13 = r3; struct S r23 = r3();
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:60: error: initializing 'struct S' with an expression of incompatible type 'void (*(void))(void) __attribute__((noreturn))'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:79: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
Ptr __attribute__((noreturn)) r4(void); struct S r14 = r4; struct S r24 = r4();
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:50: error: initializing 'struct S' with an expression of incompatible type 'Ptr (void) __attribute__((noreturn))' (aka 'void (*(void) __attribute__((noreturn)))(void)')
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:69: error: initializing 'struct S' with an expression of incompatible type 'Ptr' (aka 'void (*)(void)')
Ptr *__attribute__((noreturn)) r5(void); struct S r15 = r5; struct S r25 = r5();
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:51: error: initializing 'struct S' with an expression of incompatible type 'void (**(void))(void) __attribute__((noreturn))'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:70: error: initializing 'struct S' with an expression of incompatible type 'void (**)(void) __attribute__((noreturn))'
void *__attribute__((noreturn)) r6(void); struct S r16 = r6;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:52: error: initializing 'struct S' with an expression of incompatible type 'void *(void) __attribute__((noreturn))'
void (*(*__attribute__((noreturn)) r7)(void))(void); struct S r17 = r7;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:63: error: initializing 'struct S' with an expression of incompatible type 'void (*(*)(void) __attribute__((noreturn)))(void)'
void (*__attribute__((noreturn)) (*r8)(void))(void); struct S r18 = r8;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:63: error: initializing 'struct S' with an expression of incompatible type 'void (*(*)(void))(void) __attribute__((noreturn))'
int *__attribute__((noreturn)) (*r9)(void); struct S r19 = r9;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:54: error: initializing 'struct S' with an expression of incompatible type 'int *(*)(void) __attribute__((noreturn))'
void (*__attribute__((noreturn)) r30(void (*)(void)))(void); struct S r31 = r30;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:71: error: initializing 'struct S' with an expression of incompatible type 'void (*(void (*)(void)))(void) __attribute__((noreturn))'
// Not through an atomic pointer or type: the function derivation closer to the name has it then.
Ptr *_Atomic __attribute__((noreturn)) r36(void); struct S r37 = r36;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:60: error: initializing 'struct S' with an expression of incompatible type '_Atomic(Ptr *) (void) __attribute__((noreturn))'
int *__attribute__((noreturn)) (*(*r38)(void))(void); struct S r39 = r38;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:64: error: initializing 'struct S' with an expression of incompatible type 'int *(*(*)(void))(void) __attribute__((noreturn))'
int *__attribute__((noreturn)) *_Atomic r32(void); struct S r33 = r32;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:61: error: initializing 'struct S' with an expression of incompatible type '_Atomic(int **) (void) __attribute__((noreturn))'
_Atomic(Ptr) *__attribute__((noreturn)) r34(void); struct S r35 = r34;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:61: error: initializing 'struct S' with an expression of incompatible type '_Atomic(Ptr) *(void) __attribute__((noreturn))'

// On members, parameters and the type of a cast.
struct Members {
  void (*m)(void) __attribute__((noreturn));
  Ptr n __attribute__((noreturn));
  Fn *o, *p __attribute__((noreturn));
} mem;
struct S m1 = mem.m; struct S m2 = mem.n; struct S m3 = mem.o; struct S m4 = mem.p;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:31: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:52: error: initializing 'struct S' with an expression of incompatible type 'Fn *' (aka 'void (*)(void)')
// CHECK-NEXT: {{.*}}.c:[[@LINE-4]]:73: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
void params(void (*a)(void) __attribute__((noreturn)), void b(void) __attribute__((noreturn)),
            Fn c __attribute__((noreturn))) {
  struct S a1 = a; struct S b1 = b; struct S c1 = c; struct S d1 = params;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:12: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:29: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:46: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
// CHECK-NEXT: {{.*}}.c:[[@LINE-4]]:63: error: initializing 'struct S' with an expression of incompatible type 'void (void (*)(void) __attribute__((noreturn)), void (*)(void) __attribute__((noreturn)), void (*)(void) __attribute__((noreturn)))'
}
struct S c1 = (void (*__attribute__((noreturn)))(void))plain;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
struct S c2 = (__attribute__((noreturn)) void (*)(void))plain;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
struct S c3 = (Ptr __attribute__((noreturn)))plain;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'

// On no function type, and with an argument.
int *__attribute__((noreturn)) n1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:21: warning: 'noreturn' only applies to function types; type here is 'int *'
void n2(void) __attribute__((noreturn(1))); struct S n12 = n2;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:30: error: 'noreturn' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:54: error: initializing 'struct S' with an expression of incompatible type 'void (void)'

// A pointer to a function that may return is none to one that does not; the other way is fine.
void (*i1)(void) __attribute__((noreturn)) = plain;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: incompatible function pointer types initializing 'void (*)(void) __attribute__((noreturn))' with an expression of type 'void (void)'
void (*i2)(void) __attribute__((noreturn)) = &plain;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: incompatible function pointer types initializing 'void (*)(void) __attribute__((noreturn))' with an expression of type 'void (*)(void)'
void (*i3)(void) __attribute__((noreturn)) = keyword;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: incompatible function pointer types initializing 'void (*)(void) __attribute__((noreturn))' with an expression of type 'void (void)'
void (*i4)(void) __attribute__((noreturn)) = die;
void (*i5)(void) = die;
struct Members i6 = {plain, .o = die};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: error: incompatible function pointer types initializing 'void (*)(void) __attribute__((noreturn))' with an expression of type 'void (void)'
NoPtr i7[] = {die, plain};
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: error: incompatible function pointer types initializing 'NoPtr' (aka 'void (*)(void) __attribute__((noreturn))') with an expression of type 'void (void)'
void takes(NoPtr), takes_any(Ptr);
NoPtr assignments(void) {
  takes(plain);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:9: error: incompatible function pointer types passing 'void (void)' to parameter of type 'NoPtr' (aka 'void (*)(void) __attribute__((noreturn))')
// CHECK-NEXT: {{.*}}.c:[[@LINE-4]]:17: note: passing argument to parameter here
  takes(ptr);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:9: error: incompatible function pointer types passing 'Ptr' (aka 'void (*)(void)') to parameter of type 'NoPtr' (aka 'void (*)(void) __attribute__((noreturn))')
// CHECK-NEXT: {{.*}}.c:[[@LINE-7]]:17: note: passing argument to parameter here
  takes(die);
  takes_any(die);
  takes_any(no_ptr);
  no_ptr = plain;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: incompatible function pointer types assigning to 'NoPtr' (aka 'void (*)(void) __attribute__((noreturn))') from 'void (void)'
  no_ptr = ptr;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: incompatible function pointer types assigning to 'NoPtr' (aka 'void (*)(void) __attribute__((noreturn))') from 'Ptr' (aka 'void (*)(void)')
  no_ptr = die;
  ptr = no_ptr;
  ptr = die;
  if (ptr == no_ptr)
    return ptr;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:12: error: incompatible function pointer types returning 'Ptr' (aka 'void (*)(void)') from a function with result type 'NoPtr' (aka 'void (*)(void) __attribute__((noreturn))')
  if (die == plain)
    return plain;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:12: error: incompatible function pointer types returning 'void (void)' from a function with result type 'NoPtr' (aka 'void (*)(void) __attribute__((noreturn))')
  return no_ptr;
}
Ptr returns_any(void) { return no_ptr; }

// Through one more pointer too, before qualifiers that are lost, but no deeper; not where the types
// differ in more, or have it in a parameter.
void deeper(NoPtr *np, Ptr *p, const Ptr *cp, NoPtr **npp, Ptr **pp) {
  np = p;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:6: error: incompatible function pointer types assigning to 'NoPtr *' (aka 'void (**)(void) __attribute__((noreturn))') from 'Ptr *' (aka 'void (**)(void)')
  np = cp;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:6: error: incompatible function pointer types assigning to 'NoPtr *' (aka 'void (**)(void) __attribute__((noreturn))') from 'const Ptr *' (aka 'void (*const *)(void)')
  p = np;
  npp = pp;
  void (*prototyped)(int) __attribute__((noreturn)) = unprototyped;
  void old();
  void (*a)(int) __attribute__((noreturn)) = old;
  void (*b)() __attribute__((noreturn)) = old;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: incompatible function pointer types initializing 'void (*)() __attribute__((noreturn))' with an expression of type 'void ()'
  void (*c)(Ptr) = takes;
  void (*d)(NoPtr) = takes_any;
}

// The typedef name is lost with the alignment it has.
typedef void (*Aligned)(void) __attribute__((aligned(16)));
Aligned al1 __attribute__((noreturn)); struct S al2 = al1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:49: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
_Static_assert(__alignof__(al1) == 8 && _Alignof(__typeof__(al1)) == 8, "");
typedef Aligned AlignedNever __attribute__((noreturn)); AlignedNever al3[2];
Aligned al4[2];
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:12: error: size of array element of type 'Aligned' (aka 'void (*)(void)') (8 bytes) isn't a multiple of its alignment (16 bytes)

// Declared again: with it if either has it. An object must have the same type.
void die(void); struct S g1 = die;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:26: error: initializing 'struct S' with an expression of incompatible type 'void (void) __attribute__((noreturn))'
void again(void); void again(void) __attribute__((noreturn)); struct S g2 = again;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:72: error: initializing 'struct S' with an expression of incompatible type 'void (void) __attribute__((noreturn))'
void g3(int) __attribute__((noreturn)); void g3(); struct S g13 = g3;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:46: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:6: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:61: error: initializing 'struct S' with an expression of incompatible type 'void (int) __attribute__((noreturn))'
void g4(NoPtr); void g4(Ptr); struct S g14 = g4;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:40: error: initializing 'struct S' with an expression of incompatible type 'void (NoPtr)' (aka 'void (void (*)(void) __attribute__((noreturn)))')
void g5(void) __attribute__((noreturn)); void g5() { for (;;); } struct S g15 = g5;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:75: error: initializing 'struct S' with an expression of incompatible type 'void (void) __attribute__((noreturn))'
// One without a prototype takes the type of one before it that has it.
void h1(int); void h1() __attribute__((noreturn)); struct S h11 = h1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:20: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:6: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:61: error: initializing 'struct S' with an expression of incompatible type 'void (int)'
typedef void IntFn(int); IntFn h2; void h2() __attribute__((noreturn)); struct S h12 = h2;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:41: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:32: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:82: error: initializing 'struct S' with an expression of incompatible type 'IntFn' (aka 'void (int)')
void h3(); void h3(int) __attribute__((noreturn)); struct S h13 = h3;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:6: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:17: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:61: error: initializing 'struct S' with an expression of incompatible type 'void (int) __attribute__((noreturn))'
void in_block(void) { void g6(void) __attribute__((noreturn)); struct S g = g6; }
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:73: error: initializing 'struct S' with an expression of incompatible type 'void (void) __attribute__((noreturn))'
void g6(void); struct S g16 = g6;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:25: error: initializing 'struct S' with an expression of incompatible type 'void (void) __attribute__((noreturn))'
extern Ptr g7; extern NoPtr g7;
typedef Ptr G8; typedef NoPtr G8;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:31: error: typedef redefinition with different types ('NoPtr' (aka 'void (*)(void) __attribute__((noreturn))') vs 'Ptr' (aka 'void (*)(void)'))
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:13: note: previous definition is here
void g10(short) __attribute__((noreturn)); void g10(a) short a; { for (;;); }
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:49: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:62: warning: promoted type 'int' of K&R function parameter is not compatible with the parameter type 'short' declared in a previous prototype
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:15: note: previous declaration is here
void (*g11(void))(short) __attribute__((noreturn)); struct S g12 = g11;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:62: error: initializing 'struct S' with an expression of incompatible type 'void (*(void) __attribute__((noreturn)))(short)'
void g9(int) __attribute__((noreturn)); void g9(long);
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:46: error: conflicting types for 'g9'
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:6: note: previous declaration is here

// `?:`: with it if both have it; in what the function type is made of, if either has.
void has_param(NoPtr), has_none(Ptr);
struct S e1 = 1 ? die : plain;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void)'
struct S e2 = 1 ? plain : die;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void)'
struct S e3 = 1 ? die : again;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'
struct S e4 = 1 ? ptr : no_ptr;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void)'
struct S e5 = 1 ? &ptr : &no_ptr;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'NoPtr *' (aka 'void (**)(void) __attribute__((noreturn))')
struct S e6 = 1 ? has_param : has_none;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'void (*)(NoPtr)' (aka 'void (*)(void (*)(void) __attribute__((noreturn)))')
struct S e7 = 1 ? (void *)0 : die;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:10: error: initializing 'struct S' with an expression of incompatible type 'void (*)(void) __attribute__((noreturn))'

// For `_Generic` and `__builtin_types_compatible_p` the types are compatible.
_Static_assert(_Generic(die, Ptr: 1, default: 2) == 1, "");
_Static_assert(_Generic(plain, NoPtr: 1, default: 2) == 1, "");
_Static_assert(_Generic(plain, NoPtr: 1, Ptr: 2) == 1, "");
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:42: error: type 'Ptr' (aka 'void (*)(void)') in generic association compatible with previously specified type 'NoPtr' (aka 'void (*)(void) __attribute__((noreturn))')
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:32: note: compatible type 'NoPtr' (aka 'void (*)(void) __attribute__((noreturn))') specified here
_Static_assert(__builtin_types_compatible_p(Fn, NoFn), "");
_Static_assert(__builtin_types_compatible_p(Ptr *, NoPtr *), "");

// The functions of the library that do not return have it, however they are declared.
void library(void) { exit(1); struct S l = exit; }
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:22: error: call to undeclared library function 'exit' with type 'void (int) __attribute__((noreturn))'; ISO C99 and later do not support implicit function declarations
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:22: note: include the header <stdlib.h> or explicitly provide a declaration for 'exit'
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:40: error: initializing 'struct S' with an expression of incompatible type 'void (int) __attribute__((noreturn))'
void exit(int); struct S l1 = exit;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:26: error: initializing 'struct S' with an expression of incompatible type 'void (int) __attribute__((noreturn))'
_Noreturn void abort(void); struct S l2 = abort;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:38: error: initializing 'struct S' with an expression of incompatible type 'void (void) __attribute__((noreturn))'
void _exit(long); struct S l3 = _exit;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:28: error: initializing 'struct S' with an expression of incompatible type 'void (long)'
static void _Exit(int); struct S l6 = _Exit;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:34: error: initializing 'struct S' with an expression of incompatible type 'void (int)'
struct S l4 = __builtin_trap; struct S l5 = __builtin_unreachable;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:15: error: builtin functions must be directly called
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:45: error: builtin functions must be directly called

// Overloaded functions: a function that does not return is chosen for a pointer to one that may.
void over(int) __attribute__((overloadable, noreturn)); void over(char *) __attribute__((overloadable));
void (*o1)(int) = over;
void (*o2)(int) __attribute__((noreturn)) = over;
void (*o3)(char *) __attribute__((noreturn)) = over;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:8: error: initializing 'void (*)(char *) __attribute__((noreturn))' with an expression of incompatible type '<overloaded function type>'
// CHECK-NEXT: {{.*}}.c:[[@LINE-5]]:62: note: candidate function
// CHECK-NEXT: {{.*}}.c:[[@LINE-6]]:6: note: candidate function has type mismatch at 1st parameter (expected 'char *' but has 'int')
void by_type(NoPtr) __attribute__((overloadable)); void by_type(int) __attribute__((overloadable));
void overloads(void) { by_type(die); by_type(no_ptr); by_type(plain); by_type(ptr); }
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:55: error: no matching function for call to 'by_type'
// CHECK-NEXT: {{.*}}.c:[[@LINE-3]]:6: note: candidate function not viable: no known conversion from 'void (void)' to 'NoPtr' (aka 'void (*)(void) __attribute__((noreturn))') for 1st argument
// CHECK-NEXT: {{.*}}.c:[[@LINE-4]]:57: note: candidate function not viable: no known conversion from 'void (void)' to 'int' for 1st argument
// CHECK-NEXT: {{.*}}.c:[[@LINE-4]]:79: error: incompatible function pointer types passing 'Ptr' (aka 'void (*)(void)') to parameter of type 'NoPtr' (aka 'void (*)(void) __attribute__((noreturn))')
// CHECK-NEXT: {{.*}}.c:[[@LINE-6]]:19: note: passing argument to parameter here

// A block pointer.
void (^k1)(void) __attribute__((noreturn)); struct S k11 = k1;
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:[[@LINE-2]]:54: error: initializing 'struct S' with an expression of incompatible type 'void (^)(void) __attribute__((noreturn))'
void blocks(void (^b)(void)) { b = k1; k1 = b; }
// CHECK-NEXT: {{.*}}.c:[[@LINE-1]]:19: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: END
