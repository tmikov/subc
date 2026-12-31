/// \file test_sema_flow.c
/// Unit tests of the walk that finds what control comes to in a function: the order of evaluation,
/// the ways out of conditions, loops, `switch` and jumps, what the walk does not come to,
/// the end of the function, and the warnings that wait for it; and bodies of any size in linear
/// time.

#include "BodyReader.h"
#include "SemaFlow.h"
#include "Tree.h"

#include "test_common.h"

#include <string.h>
#include <time.h>

/// The most seconds a source of 100,000 parts may take: with a step for each two of them it takes
/// 5,000,000,000 steps.
#define MAX_SECONDS TEST_MAX_SECONDS(3)

/// What the bodies are about.
#define CONTEXT                                                                         \
  "typedef void NR(void) __attribute__((noreturn));\n"                                  \
  "typedef int NRI(int) __attribute__((noreturn));\n"                                   \
  "void die(void) __attribute__((noreturn)); int dii(int) __attribute__((noreturn));\n" \
  "_Noreturn void dn(void); extern NR dt, *nrp; extern NRI *tab[2];\n"                  \
  "void plain(void); int g(int), g2(int, int); void abort(void), exit(int);\n"          \
  "void out(void) { } void out(void) __attribute__((noreturn));\n"                      \
  "enum E { A, B, C }; enum Z { Z0 };\n"                                                \
  "enum U { U0, U1 __attribute__((unused)), U2 __attribute__((deprecated)),\n"          \
  "  U3 __attribute__((unavailable)) };\n"                                              \
  "enum __attribute__((packed)) P { P0, P1 = 200 };\n"                                  \
  "enum __attribute__((packed)) Q { Q0, Q1 = -1 };\n"                                   \
  "struct S { int m, k; NR *fp; struct { int an; }; };\n"

/// The parameters of the functions.
#define PARAMS                                                                \
  "int n, int m, enum E e, enum Z z, enum U u, _Bool b, int *p, struct S s, " \
  "_Atomic int *at, __builtin_va_list ap, enum P pk, enum Q qk"

/// Whether control comes to the end of a function, as Clang's warning about a missing `return` has
/// it.
typedef enum FlowEnd {
  /// It does not.
  END_DEAD,
  /// It does on every way that is reached: no `return` is, nor a call that does not return.
  END_ALL,
  /// It does on some.
  END_SOME,
} FlowEnd;

/// A body and what control comes to in it.
typedef struct FlowRow {
  /// The body, with the markers `@0`, `@1` ... for `n << 40`, `n << 41` ...
  const char *body;
  /// For each marker: `R` reached, `D` dead, `N` not met. Clang warns of the shift but for `D`.
  const char *marks;
  /// The end of the function.
  FlowEnd end;
} FlowRow;

// clang-format off
static const FlowRow kRows[] = {
    // In a row, and after what ends control.
    {"{ @0; }", "R", END_ALL},
    {"{ @0; return 1; @1; }", "RD", END_DEAD},
    {"{ return @0; @1; }", "RD", END_DEAD},
    {"{ die(); @0; }", "D", END_DEAD},
    {"{ @0; dn(); @1; }", "RD", END_DEAD},
    {"{ dt(); @0; }", "D", END_DEAD},
    {"{ nrp(); @0; }", "D", END_DEAD},
    {"{ (*nrp)(); @0; }", "D", END_DEAD},
    {"{ s.fp(); @0; }", "D", END_DEAD},
    {"{ tab[@0](1); @1; }", "RD", END_DEAD},
    {"{ ((NR *)plain)(); @0; }", "D", END_DEAD},
    {"{ ((void (*)(void))die)(); @0; }", "R", END_ALL},
    {"{ (n ? die : die)(); @0; }", "D", END_DEAD},
    {"{ plain(); @0; }", "R", END_ALL},
    {"{ out(); @0; }", "D", END_DEAD},
    {"{ abort(); @0; }", "D", END_DEAD},
    {"{ exit(@0); @1; }", "RD", END_DEAD},
    {"{ __builtin_abort(); @0; }", "D", END_DEAD},
    {"{ __builtin_unreachable(); @0; }", "D", END_DEAD},
    {"{ __builtin_trap(); @0; }", "D", END_DEAD},
    {"{ __builtin_assume(0); @0; }", "D", END_DEAD},
    {"{ __builtin_assume(0 && n); @0; }", "D", END_DEAD},
    {"{ __builtin_assume(n > 0); @0; }", "R", END_ALL},
    {"{ __builtin_assume(1); @0; }", "R", END_ALL},
    {"{ ; { { return 1; } } @0; }", "D", END_DEAD},
    {"{ (void)sizeof(dii(1)); @0; }", "R", END_ALL},
    {"{ (void)sizeof(die(), 1); @0; }", "R", END_ALL},
    {"{ void (*q)(void) = die; q(); @0; }", "R", END_ALL},
    // The order of evaluation.
    {"{ n = (@0) + dii(1); }", "R", END_DEAD},
    {"{ n = dii(1) + (@0); }", "D", END_DEAD},
    {"{ g2(@0, dii(1)); }", "R", END_DEAD},
    {"{ g2(dii(1), @0); }", "D", END_DEAD},
    {"{ g2(@0, dii(@1)); @2; }", "RRD", END_DEAD},
    {"{ p[@0] = dii(1); }", "D", END_DEAD},
    {"{ p[dii(1)] = @0; }", "R", END_DEAD},
    {"{ p[@0] += dii(1); }", "R", END_DEAD},
    {"{ p[dii(1)] += @0; }", "D", END_DEAD},
    {"{ p[dii(1)]; @0; }", "D", END_DEAD},
    {"{ (dii(1), p)[@0]; }", "D", END_DEAD},
    {"{ (dii(1))[p + (@0)]; }", "D", END_DEAD},
    {"{ (@0, die()); @1; }", "RD", END_DEAD},
    {"{ (die(), @0); }", "D", END_DEAD},
    {"{ (die(), g)(@0); }", "D", END_DEAD},
    {"{ int a[2] = {dii(1), @0}; }", "D", END_DEAD},
    {"{ int a[2] = {@0, dii(1)}; @1; }", "RD", END_DEAD},
    {"{ int a[2] = {[1] = dii(1), [0] = @0}; }", "R", END_DEAD},
    {"{ struct S t = {.k = dii(1), .m = @0}; }", "R", END_DEAD},
    {"{ int a = @0, c = dii(1), d = @1; }", "RD", END_DEAD},
    {"{ static int a = 1; @0; }", "R", END_ALL},
    {"{ int a[dii(1)]; @0; }", "D", END_DEAD},
    {"{ int a[2][dii(1)]; @0; }", "D", END_DEAD},
    {"{ int (*a)[dii(1)]; @0; }", "R", END_ALL},
    {"{ typedef int T[dii(1)]; @0; }", "D", END_DEAD},
    {"{ typedef int (*T)[dii(1)]; @0; }", "R", END_ALL},
    {"{ (void)sizeof(int[dii(1)]); @0; }", "D", END_DEAD},
    {"{ (void)sizeof(int[n][dii(1)]); @0; }", "D", END_DEAD},
    {"{ (void)sizeof(int (*)[dii(1)]); @0; }", "R", END_ALL},
    // A bound that is no array's own is evaluated, but not in the graph.
    {"{ return 1; (void)sizeof(int[@0]); }", "D", END_DEAD},
    {"{ return 1; (void)sizeof(int[n][@0]); }", "D", END_DEAD},
    {"{ return 1; (void)sizeof(int (*)[@0]); }", "N", END_DEAD},
    {"{ return 1; (void)sizeof(*(int (*)[@0])p); }", "N", END_DEAD},
    {"{ (void)_Alignof(int[dii(1)]); @0; }", "R", END_ALL},
    {"{ (void)(int (*)[dii(1)])p; @0; }", "R", END_ALL},
    {"{ (int[]){dii(1)}; @0; }", "D", END_DEAD},
    {"{ (struct S){.m = dii(1)}.k; @0; }", "D", END_DEAD},
    {"{ (void)__builtin_va_arg(ap, int); @0; }", "R", END_ALL},
    {"{ -dii(1); @0; }", "D", END_DEAD},
    {"{ (char)dii(@0); @1; }", "RD", END_DEAD},
    {"{ (void)__c11_atomic_exchange(at, @0, dii(1)); }", "D", END_DEAD},
    {"{ (void)__c11_atomic_exchange(at, dii(1), @0); }", "R", END_DEAD},
    {"{ (void)__atomic_store_n(p, @0, dii(1)); }", "D", END_DEAD},
    {"{ (void)__atomic_load_n(dii(1) ? p : p, @0); }", "D", END_DEAD},
    {"{ (void)__c11_atomic_compare_exchange_strong(at, p, @0, dii(1), @1); }", "DD", END_DEAD},
    {"{ (void)__c11_atomic_compare_exchange_strong(at, p, @0, @1, dii(1)); }", "DR", END_DEAD},
    {"{ (void)__atomic_compare_exchange_n(p, p, @0, @1, dii(1), @2); }", "DDD", END_DEAD},
    {"{ (void)__atomic_compare_exchange_n(p, p, @0, dii(1), @1, @2); }", "RRR", END_DEAD},
    {"{ (void)__sync_fetch_and_add(dii(1) ? p : p, @0); }", "D", END_DEAD},
    {"{ (void)__builtin_offsetof(struct { int a[3]; }, a[dii(1)]); @0; }", "D", END_DEAD},
    // What Clang's graph does not have.
    {"{ return 1; (void)__builtin_object_size(p + (@0), 0); }", "N", END_DEAD},
    {"{ (void)__builtin_object_size(p + dii(1), 0); @0; }", "R", END_ALL},
    {"{ return 1; (void)_Generic(1, int: @0, default: 0); }", "D", END_DEAD},
    {"{ return 1; (void)__builtin_choose_expr(1, @0, 0); }", "D", END_DEAD},
    {"{ (void)_Generic(1, int: 1, default: dii(1)); @0; }", "R", END_ALL},
    {"{ (void)_Generic(1, int: dii(1), default: 1); @0; }", "D", END_DEAD},
    {"{ (void)_Generic(dii(1), int: 1); @0; }", "R", END_ALL},
    {"{ (void)__builtin_choose_expr(1, 1, dii(1)); @0; }", "R", END_ALL},
    {"{ (void)__builtin_choose_expr(1, dii(1), 1); @0; }", "D", END_DEAD},
    {"{ (void)__builtin_constant_p(dii(1)); @0; }", "D", END_DEAD},
    {"{ __typeof__(dii(1)) a; @0; }", "R", END_ALL},
    {"{ _Static_assert(sizeof(dii(1)), \"\"); @0; }", "R", END_ALL},
    {"{ int h(int [dii(1)]); @0; }", "R", END_ALL},
    // `&&` and `||`, with two ways out of a condition.
    {"{ if (n && dii(1)) @0; @1; }", "DR", END_SOME},
    {"{ if (!(n && dii(1))) @0; }", "R", END_SOME},
    {"{ if ((_Bool)(n && dii(1))) @0; }", "R", END_SOME},
    {"{ if ((n && dii(1)) == 0) @0; }", "R", END_SOME},
    {"{ if ((n && dii(1))) @0; @1; }", "DR", END_SOME},
    {"{ while (n || dii(1)) { } @0; }", "D", END_DEAD},
    {"{ while (n && dii(1)) @0; @1; }", "DR", END_SOME},
    {"{ if ((n && dii(1)) ? 1 : 0) @0; }", "R", END_SOME},
    {"{ if (n ? (m && dii(1)) : 0) @0; }", "R", END_SOME},
    {"{ n = (n && dii(1)) ? @0 : 0; }", "D", END_SOME},
    {"{ n = (n || dii(1)) ? 0 : @0; }", "D", END_SOME},
    {"{ n = n && dii(1); if (n) @0; }", "R", END_SOME},
    {"{ int a[] = {n && dii(1), @0}; }", "R", END_SOME},
    {"{ int a[] = {(n && dii(1)) && @0}; }", "D", END_SOME},
    {"{ int a[] = {(n || dii(1)) || @0}; }", "D", END_SOME},
    {"{ int a[] = {(n || dii(1)) && @0}; }", "R", END_SOME},
    {"{ if ((1, n && dii(1))) @0; }", "R", END_SOME},
    {"{ if (n ?: dii(1)) @0; }", "R", END_SOME},
    {"{ for (; n && dii(1);) @0; @1; }", "DR", END_SOME},
    {"{ switch (n && dii(1)) { case 1: @0; } }", "R", END_SOME},
    {"{ do { } while (n && dii(1)); @0; }", "R", END_SOME},
    {"{ do { } while (n || dii(1)); @0; }", "R", END_SOME},
    {"{ if (n && (m || dii(1))) @0; else @1; }", "RR", END_SOME},
    {"{ if (n && (m && dii(1))) @0; else @1; }", "DR", END_SOME},
    {"{ if (n && m && dii(1)) @0; else @1; }", "DR", END_SOME},
    {"{ if ((n || m) && dii(1)) @0; else @1; }", "DR", END_SOME},
    {"{ if ((n || dii(1)) && m) @0; else @1; }", "RR", END_SOME},
    {"{ if (n || (m && dii(1))) @0; else @1; }", "RR", END_SOME},
    {"{ if (!n || dii(1)) @0; else @1; }", "RD", END_SOME},
    {"{ if (n && !dii(1)) @0; else @1; }", "DR", END_SOME},
    {"{ (void)(n && dii(1)); @0; }", "R", END_SOME},
    {"{ (void)(dii(1) && n); @0; }", "D", END_DEAD},
    {"{ (void)(1 && dii(1)); @0; }", "D", END_DEAD},
    {"{ (void)(0 || dii(1)); @0; }", "D", END_DEAD},
    {"{ (void)(0 && dii(1)); @0; }", "R", END_ALL},
    {"{ if (1 && dii(1)) @0; else @1; }", "DD", END_DEAD},
    {"{ (void)(0 && (@0)); }", "D", END_ALL},
    {"{ (void)(1 || (@0)); }", "D", END_ALL},
    {"{ (void)(n && (@0)); }", "R", END_ALL},
    {"{ if (n && 0) @0; else @1; }", "DR", END_ALL},
    {"{ if (n && !n) @0; else @1; }", "DR", END_ALL},
    {"{ if (n == 1 && n == 2) @0; else @1; }", "DR", END_ALL},
    {"{ if (m && (n && !n)) @0; else @1; }", "DR", END_ALL},
    {"{ if (m && n == 1 && n == 2) @0; else @1; }", "RR", END_ALL},
    {"{ if (n == 1 && n == 2 && (@0)) @1; }", "DD", END_ALL},
    {"{ if (((n && !n))) @0; else @1; }", "DR", END_ALL},
    {"{ if (!(n && !n)) @0; else @1; }", "RR", END_ALL},
    {"{ n = (n && !n) ? @0 : @1; }", "DR", END_ALL},
    {"{ (void)(n && !n && (@0)); }", "D", END_ALL},
    // `if` and `?:`.
    {"{ if (0) @0; else @1; @2; }", "DRR", END_ALL},
    {"{ if (1) @0; else @1; @2; }", "RDR", END_ALL},
    {"{ if (1) return 1; @0; }", "D", END_DEAD},
    {"{ if (n) return 1; else return 2; @0; }", "D", END_DEAD},
    {"{ if (n) return 1; else if (m) return 2; @0; }", "R", END_SOME},
    {"{ if (n) return 1; @0; }", "R", END_SOME},
    {"{ if (sizeof(int) == 4) @0; else @1; }", "RD", END_ALL},
    {"{ if (die(), 1) @0; }", "D", END_DEAD},
    {"{ if ((n * 0)) @0; else @1; }", "RR", END_ALL},
    {"{ if (n * 0) @0; else @1; }", "DR", END_ALL},
    {"{ n = 0 ? @0 : @1; }", "DR", END_ALL},
    {"{ n = 1 ? @0 : @1; }", "RD", END_ALL},
    {"{ n = n ? dii(1) : dii(2); @0; }", "D", END_DEAD},
    {"{ n = n ? dii(1) : 2; @0; }", "R", END_SOME},
    {"{ n = (@0) ?: dii(1); @1; }", "RR", END_SOME},
    {"{ n = 1 ?: (@0); }", "D", END_ALL},
    {"{ n = 0 ?: (@0); }", "R", END_ALL},
    {"{ n = (n && !n) ?: (@0); }", "R", END_ALL},
    {"{ n = (n || 1) ?: (@0); }", "D", END_ALL},
    {"{ n = n | 1 ? n : (@0); }", "D", END_ALL},
    {"{ n = n | 1 ?: (@0); }", "R", END_ALL},
    {"{ ((n) ? die() : (void)0); @0; }", "R", END_SOME},
    {"{ ((0) ? (void)0 : die()); @0; }", "D", END_DEAD},
    // Loops.
    {"{ while (1) { @0; } @1; }", "RD", END_DEAD},
    {"{ while (0) { @0; } @1; }", "DR", END_ALL},
    {"{ while (n) { @0; } @1; }", "RR", END_ALL},
    {"{ while (1) if (n) break; @0; }", "R", END_ALL},
    {"{ while (1) { break; @0; } @1; }", "DR", END_ALL},
    {"{ while (n) { continue; @0; } @1; }", "DR", END_ALL},
    {"{ while (1) { while (1) break; } @0; }", "D", END_DEAD},
    {"{ while (die(), n) { @0; } @1; }", "DD", END_DEAD},
    {"{ while (n) { return 1; } @0; }", "R", END_SOME},
    {"{ do { @0; } while (1); @1; }", "RD", END_DEAD},
    {"{ do { @0; } while (0); @1; }", "RR", END_ALL},
    {"{ do { return 1; } while (@0); @1; }", "DD", END_DEAD},
    {"{ do { continue; } while (@0); @1; }", "RR", END_ALL},
    {"{ do { if (n) continue; return 1; } while (0); @0; }", "R", END_SOME},
    {"{ do { if (n) break; return 1; } while (@0); @1; }", "DR", END_SOME},
    {"{ do { if (n) continue; return 1; } while (1); @0; }", "D", END_DEAD},
    {"{ do { } while (n || !n); @0; }", "D", END_DEAD},
    {"{ do { } while (m || (n || !n)); @0; }", "R", END_ALL},
    {"{ for (;;) { @0; } @1; }", "RD", END_DEAD},
    {"{ for (;;) { if (n) break; } @0; }", "R", END_ALL},
    {"{ for (; 1; @0) { return 1; } @1; }", "DD", END_DEAD},
    {"{ for (; n; @0) { return 1; } @1; }", "DR", END_SOME},
    {"{ for (; n; @0) { if (m) continue; return 1; } @1; }", "RR", END_SOME},
    {"{ for (; n; @0) { break; } @1; }", "DR", END_ALL},
    {"{ for (@0; 0; @1) { @2; } @3; }", "RDDR", END_ALL},
    {"{ for (int i = dii(1); n; ) { @0; } @1; }", "DD", END_DEAD},
    {"{ for (die();;) { @0; } }", "D", END_DEAD},
    {"{ for (; @0;) return 1; }", "R", END_SOME},
    {"{ return 1; while (n) { @0; } @1; }", "DD", END_DEAD},
    {"{ return 1; for (@0; @1; @2) @3; }", "DDDD", END_DEAD},
    // `switch`.
    {"{ switch (n) { @0; case 1: @1; break; @2; default: @3; } @4; }", "DRDRR", END_ALL},
    {"{ switch (n) { case 1: return 1; } @0; }", "R", END_SOME},
    {"{ switch (n) { case 1: return 1; default: return 2; } @0; }", "D", END_DEAD},
    {"{ switch (n) { case 1: break; default: return 2; } @0; }", "R", END_SOME},
    {"{ switch (n) { default: return 2; case 1: ; } @0; }", "R", END_SOME},
    {"{ switch (1) { case 1: @0; break; case 2: @1; break; default: @2; } @3; }", "RDDR", END_ALL},
    {"{ switch (3) { case 1: @0; break; case 2: @1; break; default: @2; } @3; }", "DDRR", END_ALL},
    {"{ switch (3) { case 1: @0; return 1; } @1; }", "DR", END_ALL},
    {"{ switch (1) { case 1: @0; return 1; } @1; }", "RD", END_DEAD},
    {"{ switch (1) { default: @0; return 1; case 1: @1; return 1; } @2; }", "DRD", END_DEAD},
    {"{ switch (1) { case 0: @0; case 1: @1; case 2: @2; } }", "DRR", END_ALL},
    {"{ switch (n++, 1) { case 1: @0; return 1; default: @1; } @2; }", "RDD", END_DEAD},
    {"{ switch (-1) { case -1: @0; return 1; case 1: @1; } @2; }", "RDD", END_DEAD},
    {"{ switch (1LL << 40) { case 1LL << 40: @0; return 1; case 0: @1; } @2; }", "RDD", END_DEAD},
    {"{ switch (e) { case A: case B: case C: return 1; default: @0; } @1; }", "DD", END_DEAD},
    {"{ switch (e) { case A: case B: return 1; default: @0; return 1; } @1; }", "RD", END_DEAD},
    {"{ switch (e) { case A: case B: return 1; } @0; }", "R", END_SOME},
    {"{ switch (e) { case A: case B: case C: return 1; } @0; }", "D", END_DEAD},
    {"{ switch (z) { case Z0: return 1; } @0; }", "D", END_DEAD},
    {"{ switch (z) { case 0: return 1; } @0; }", "D", END_DEAD},
    {"{ switch (z) { default: @0; } }", "R", END_ALL},
    {"{ switch (z) { } @0; }", "R", END_ALL},
    {"{ switch (u) { case U0: return 1; } @0; }", "D", END_DEAD},
    {"{ switch (u) { case U1: return 1; } @0; }", "R", END_SOME},
    {"{ switch ((e)) { case A: case B: case C: return 1; } @0; }", "D", END_DEAD},
    {"{ switch ((int)e) { case A: case B: case C: return 1; } @0; }", "R", END_SOME},
    {"{ switch (+e) { case A: case B: case C: return 1; } @0; }", "R", END_SOME},
    // The values are compared in the promoted type, not in that of a packed enumeration.
    {"{ switch (pk) { case P0: case 200: return 1; } @0; }", "D", END_DEAD},
    {"{ switch (pk) { case P0: case 456: return 1; } @0; }", "R", END_SOME},
    {"{ switch (qk) { case Q0: case -1: return 1; } @0; }", "D", END_DEAD},
    {"{ switch (qk) { case Q0: case 255: return 1; } @0; }", "R", END_SOME},
    {"{ switch ((enum Z)0) { case Z0: @0; return 1; } @1; }", "RD", END_DEAD},
    {"{ switch ((enum Z)1) { case Z0: @0; return 1; } @1; }", "DR", END_ALL},
    {"{ switch ((enum Z)1) { case Z0: @0; return 1; default: @1; } @2; }", "DDD", END_DEAD},
    {"{ switch (b) { case 0: case 1: return 1; } @0; }", "R", END_SOME},
    {"{ return 1; switch (n) { case 1: @0; } }", "D", END_DEAD},
    {"{ switch (dii(1)) { case 1: @0; } @1; }", "DD", END_DEAD},
    {"{ switch (n) { while (1) { default: ; } } @0; }", "D", END_DEAD},
    {"{ switch (n) while (n) { @0; case 1: @1; break; } @2; }", "DRR", END_ALL},
    {"{ switch (n) { case 1: switch (m) { case 2: break; default: return 1; } @0; } }",
     "R", END_SOME},
    {"{ switch (n) { case 1: while (m) { break; } return 1; default: return 1; } @0; }",
     "D", END_DEAD},
    {"{ switch (n) { do { @0; case 1: continue; } while (@1); } }", "RR", END_ALL},
    {"{ switch (n) case 1: @0; @1; }", "RR", END_ALL},
    {"{ switch (n) @0; @1; }", "DR", END_ALL},
    {"{ switch (n) { if (0) { case 1: @0; } else @1; @2; } }", "RDR", END_ALL},
    // Labels.
    {"{ goto L; @0; L: @1; }", "DR", END_ALL},
    {"{ goto L; return 1; L: ; @0; }", "R", END_ALL},
    {"{ return 1; L: @0; }", "D", END_DEAD},
    {"{ return 1; goto L; L: @0; }", "D", END_DEAD},
    {"{ L: @0; goto L; @1; }", "RD", END_DEAD},
    {"{ L: goto L; }", "", END_DEAD},
    {"{ goto M; L: @0; return 1; M: @1; if (n) goto L; }", "RR", END_SOME},
    {"{ goto M; L: @0; return 1; M: @1; return 1; goto L; }", "DR", END_DEAD},
    {"{ goto C; A: @0; return 1; B: @1; goto A; C: @2; goto B; }", "RRR", END_DEAD},
    {"{ goto D; { A: @0; return 1; } { B: goto A; } { C: goto B; } D: @1; goto C; @2; }",
     "RRD", END_DEAD},
    {"{ goto L; while (n) { @0; L: @1; } @2; }", "RRR", END_ALL},
    {"{ goto L; while (n) { @0; L: @1; return 1; } @2; }", "DRD", END_DEAD},
    {"{ goto L; while (1) { @0; L: @1; if (n) break; } @2; }", "RRR", END_ALL},
    {"{ goto L; do { @0; L: @1; } while (n); @2; }", "RRR", END_ALL},
    {"{ goto L; for (@0; n; @1) { @2; L: ; } @3; }", "DRRR", END_ALL},
    {"{ goto L; for (@0; n; @1) { @2; L: break; } @3; }", "DDDR", END_ALL},
    {"{ goto L; while (n) { while (m) { @0; L: ; } @1; } @2; }", "RRR", END_ALL},
    {"{ goto L; if (0) { L: @0; } else @1; @2; }", "RDR", END_ALL},
    {"{ if (n) goto L; return 1; { L: @0; } }", "R", END_SOME},
    {"{ switch (n) { case 1: goto L; default: return 1; } L: @0; }", "R", END_SOME},
    {"{ goto L; while (n) { @0; { @1; L: continue; } @2; } @3; }", "RRDR", END_ALL},
    {"{ int i = 0; L: if (i) return 1; i = 1; goto L; @0; }", "D", END_DEAD},
    {"{ __attribute__((nomerge)) die(); @0; }", "D", END_DEAD},
};

/// A constant for Clang whose value subc does not know (it is not 0).
#define U "__builtin_bitreverse8(1)"

/// Conditions that are such a constant. Control takes one of the two ways out of them, and what is
/// behind the one or the other counts as dead: Clang warns of some of it. What is behind both is
/// reached.
static const FlowRow kUnknownRows[] = {
    {"{ if (" U ") @0; else @1; @2; }", "DDR", END_ALL},
    {"{ if (!" U ") @0; else @1; @2; }", "DDR", END_ALL},
    {"{ if (" U ") return 1; @0; }", "D", END_DEAD},
    {"{ if (" U ") ; else return 1; @0; }", "D", END_DEAD},
    {"{ if (" U ") return 1; else return 2; @0; }", "D", END_DEAD},
    {"{ if (" U ") die(); else dn(); @0; }", "D", END_DEAD},
    {"{ if (" U ") { if (n) return 1; } @0; }", "R", END_SOME},
    {"{ if (" U ") { if (n) return 1; return 2; } @0; }", "D", END_DEAD},
    {"{ if (" U ") { if (!" U ") ; else @0; @1; } @2; }", "DDR", END_ALL},
    {"{ if (" U ") n = 1; else n = 2; if (m) return 1; @0; }", "R", END_SOME},
    {"{ if (n) { if (" U ") return 1; @0; } @1; }", "DR", END_SOME},
    {"{ if (" U ") ; if (" U ") return 1; @0; }", "D", END_DEAD},
    {"{ return 1; if (" U ") @0; @1; }", "DD", END_DEAD},
    {"{ if (dii(1), " U ") @0; @1; }", "DD", END_DEAD},
    // An operand that decides, whatever the other one is.
    {"{ if (" U " && 0) @0; else @1; @2; }", "DRR", END_ALL},
    {"{ if (0 && " U ") @0; else @1; @2; }", "DRR", END_ALL},
    {"{ if (" U " || 1) @0; else @1; @2; }", "RDR", END_ALL},
    {"{ if (1 || " U ") @0; else @1; @2; }", "RDR", END_ALL},
    {"{ if (1 && " U ") @0; else @1; @2; }", "DDR", END_ALL},
    {"{ if (0 || " U ") @0; else @1; @2; }", "DDR", END_ALL},
    // With a value of the run: one of the two ways is there for certain.
    {"{ if (" U " && n) @0; else @1; @2; }", "DRR", END_ALL},
    {"{ if (" U " || n) @0; else @1; @2; }", "RDR", END_ALL},
    {"{ if (n && " U ") @0; else @1; @2; }", "DRR", END_ALL},
    {"{ if (n || " U ") @0; else @1; @2; }", "RDR", END_ALL},
    {"{ if (" U " && n) return 1; @0; }", "R", END_SOME},
    {"{ if (" U " || n) return 1; @0; }", "D", END_DEAD},
    {"{ if (" U ") { if (" U " && n) return 1; } @0; }", "R", END_SOME},
    {"{ if (n && (" U " || dii(1))) @0; else @1; @2; }", "DRR", END_SOME},
    {"{ if ((" U " && n) || !n) return 1; @0; }", "R", END_SOME},
    {"{ if (n && (" U " || m)) @0; else @1; @2; }", "RRR", END_ALL},
    {"{ if ((" U " || n) && m) @0; else @1; @2; }", "RRR", END_ALL},
    // One operand decides, and the whole is one of another operator: a way leads to where the walk is.
    {"{ if ((" U " && 0) || n) return 1; @0; }", "R", END_SOME},
    {"{ if ((" U " || 1) && n) return 1; @0; }", "R", END_SOME},
    {"{ if ((" U " && 0) || n) @0; else @1; @2; }", "RRR", END_ALL},
    {"{ if ((" U " && 0) && n) @0; else @1; @2; }", "DRR", END_ALL},
    {"{ if ((" U " || 1) || n) @0; else @1; @2; }", "RDR", END_ALL},
    {"{ if ((" U " && 0) || (" U " || 1)) @0; else @1; @2; }", "RDR", END_ALL},
    {"{ if (n && (" U " && 0)) @0; else @1; @2; }", "DRR", END_ALL},
    {"{ if (((" U " && 0) || (" U " && 0)) || n) @0; else @1; @2; }", "RRR", END_ALL},
    {"{ if ((((" U " && 0) || 0) || m) && n) @0; else @1; @2; }", "RRR", END_ALL},
    {"{ if ((((" U " || 1) && 1) && m) || n) @0; else @1; @2; }", "RRR", END_ALL},
    {"{ if ((" U " && ((" U " && 0) || n)) || m) @0; else @1; @2; }", "RRR", END_ALL},
    {"{ if (!((" U " && 0) || n)) @0; else @1; @2; }", "RRR", END_ALL},
    {"{ if (((" U " && 0) || n) ? m : n) @0; else @1; @2; }", "RRR", END_ALL},
    {"{ if ((((" U " && 0) || n), m)) @0; else @1; @2; }", "RRR", END_ALL},
    {"{ if (" U ") { if ((" U " && 0) || n) return 1; } @0; }", "R", END_SOME},
    {"{ n = ((" U " && 0) || n) ? (@0) : (@1); @2; }", "RRR", END_ALL},
    {"{ (void)(((" U " && 0) || (@0)) && (@1)); @2; }", "RRR", END_ALL},
    {"{ while ((" U " && 0) || n) { @0; } @1; }", "RR", END_ALL},
    {"{ while ((" U " || 1) && n) { @0; } @1; }", "RR", END_ALL},
    {"{ do { @0; } while ((" U " && 0) || n); @1; }", "RR", END_ALL},
    {"{ for (; (" U " || 1) && n; @0) { @1; } @2; }", "RRR", END_ALL},
    {"{ if (" U " && dii(1)) @0; else @1; @2; }", "DDD", END_DEAD},
    {"{ if (" U " && (@0)) @1; @2; }", "DDR", END_ALL},
    {"{ (void)(" U " && (@0)); @1; }", "DR", END_ALL},
    {"{ (void)(" U " || (@0)); @1; }", "DR", END_ALL},
    {"{ (void)(1 && (0 || " U ")); @0; }", "R", END_ALL},
    {"{ (void)(" U " && dii(1)); @0; }", "D", END_DEAD},
    // A `*` or `&` is false if the constant is 0.
    {"{ if (n & " U ") @0; else @1; @2; }", "DDR", END_ALL},
    {"{ if (" U " * n) @0; else @1; @2; }", "DDR", END_ALL},
    {"{ if (n + " U ") @0; else @1; @2; }", "RRR", END_ALL},
    {"{ n = " U " ? (@0) : (@1); @2; }", "DDR", END_ALL},
    {"{ n = " U " ?: (@0); @1; }", "DR", END_ALL},
    {"{ n = " U " ? dii(1) : 2; @0; }", "D", END_DEAD},
    {"{ n = " U " ? dii(1) : dii(2); @0; }", "D", END_DEAD},
    {"{ n = (" U " ? n : m) ? (@0) : (@1); @2; }", "DDR", END_ALL},
    {"{ __builtin_assume(" U "); @0; }", "D", END_DEAD},
    // A round of a loop may be the only one, or the last thing that is done.
    {"{ while (" U ") { @0; } @1; }", "DD", END_DEAD},
    {"{ do { @0; } while (" U "); @1; }", "RD", END_DEAD},
    {"{ for (; " U "; @0) { @1; } @2; }", "DDD", END_DEAD},
    {"{ while (n) { if (" U ") break; @0; } @1; }", "DR", END_ALL},
    {"{ while (1) { if (" U ") break; @0; } @1; }", "DD", END_DEAD},
    {"{ L: if (" U ") goto L; @0; }", "D", END_DEAD},
    {"{ switch (n) { case 1: if (" U ") return 1; @0; default: @1; } @2; }", "DRR", END_SOME},
    {"{ if (" U ") { L: @0; return 1; } goto L; }", "D", END_DEAD},
};
// clang-format on

/// The rows of the table being tested.
static const FlowRow *gRows;
/// The fixture that parses them.
static ParserFixture gFixture;
/// The number of bodies read: the first is of CONTEXT, that of `out`, each other one of a row.
static size_t gRead;
/// Whether each `case` is reached.
static bool gCasesLive;
/// Whether each row was as expected.
static bool gSame;

/// \param e An expression.
/// \return the number of the marker it is, or -1.
static int markerOf(const Expr *e) {
  if (e->kind != EXPR_BINARY || e->u.binary.op != EXPR_OP_SHL ||
      e->u.binary.rhs->kind != EXPR_INT_LITERAL)
    return -1;
  int count = (int)e->u.binary.rhs->u.intLiteral.value.lo;
  return count >= 40 && count < 50 ? count - 40 : -1;
}

/// Add an expression to the nodes of interest if it is a marker.
///
/// \param markers The markers of the body by their numbers, NULL for one not met yet.
/// \param marks The table for the analysis.
/// \param e The expression.
static void addMarker(const Expr **markers, UintptrVoidTable *marks, const Expr *e) {
  int marker = markerOf(e);
  if (marker < 0)
    return;
  markers[marker] = e;
  UintptrVoidTable_insertKey(marks, (uintptr_t)e, NULL);
}

/// \param marks The table of an analysis.
/// \param e An expression in it.
/// \return the FlowMark of \p e.
static uintptr_t markOf(UintptrVoidTable *marks, const Expr *e) {
  return (uintptr_t)UintptrVoidTable_find(marks, (uintptr_t)e)->value;
}

/// Take the diagnostics since the last body.
///
/// \return what they say of the end of the function.
static FlowEnd warnedOf(void) {
  TestSourceMgr *tsm = &gFixture.pp.tsm;
  FlowEnd end = END_DEAD;
  if (TestSourceMgr_hasWarningContaining(tsm, "does not return a value in all control paths"))
    end = END_SOME;
  else if (TestSourceMgr_hasWarningContaining(tsm, "does not return a value"))
    end = END_ALL;
  TestSourceMgr_clearDiagnostics(tsm);
  return end;
}

/// Analyse a body and compare what control comes to with its row (a BodyReader::read).
static void checkRow(BodyReader *r, Stmt *body) {
  FlowEnd warned = warnedOf();
  if (gRead++ == 0)
    return;
  const FlowRow *row = &gRows[gRead - 2];
  const Expr *markers[10] = {NULL};
  UintptrVoidTable marks;
  UintptrVoidTable_init(&marks);
  TreeWalk w;
  TreeWalk_init(&w, (TreeRef){TREE_STMT, TREE_PART, body, 0, 0});
  TreeStep step;
  while (TreeWalk_next(&w, &step)) {
    if (!step.entering || step.ref.sort != TREE_EXPR || !step.ref.node)
      continue;
    const Expr *e = step.ref.node;
    addMarker(markers, &marks, e);
    if (e->kind == EXPR_SIZEOF && e->u.trait.isType) {
      QualType type = e->u.trait.argType;
      for (const Expr *bound; (bound = Tree_nextBound(&type));)
        addMarker(markers, &marks, Expr_ignoreParens(bound));
    }
  }
  TreeWalk_done(&w);
  FlowResult result;
  Sema_analyzeFlow(r->sema, body, gCasesLive, &marks, &result);
  char found[11] = "";
  size_t count = strlen(row->marks);
  for (size_t i = 0; i < count; ++i)
    // One in a type that no node of a body has is not in the tree at all.
    found[i] = markers[i] ? "NDR"[markOf(&marks, markers[i])] : 'N';
  UintptrVoidTable_done(&marks);
  FlowEnd end = !result.reachesEnd ? END_DEAD : result.leavesElsewhere ? END_SOME : END_ALL;
  if (strcmp(found, row->marks) != 0 || end != row->end) {
    printf("  %s: %s %d, expected %s %d\n", row->body, found, (int)end, row->marks, (int)row->end);
    gSame = false;
  }
  // The walk that sema made has each `case` as it is.
  if (!gCasesLive && warned != row->end) {
    printf("  %s: warned of %d, expected %d\n", row->body, (int)warned, (int)row->end);
    gSame = false;
  }
}

/// Check the rows of a table.
///
/// \param rows The rows.
/// \param count Their number.
/// \param casesLive Whether each `case` is reached.
static void checkRows(const FlowRow *rows, size_t count, bool casesLive) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, CONTEXT);
  for (size_t i = 0; i < count; ++i) {
    StringBuffer_appendSprintf(&src, "int f%d(" PARAMS ") ", (int)i);
    for (const char *c = rows[i].body; *c; ++c) {
      if (*c == '@')
        StringBuffer_append(&src, "n << 4");
      else
        StringBuffer_appendSequence(&src, c, c + 1);
    }
    StringBuffer_append(&src, "\n");
  }
  gRows = rows;
  gRead = 0;
  gCasesLive = casesLive;
  gSame = true;
  BodyReader r;
  BodyReader_parse(&gFixture, src.data, &r, checkRow);
  TEST_ASSERT(!SourceMgr_hasErrors(&gFixture.pp.tsm.sm), "no errors");
  TEST_ASSERT(gRead == count + 1, "every row");
  TEST_ASSERT(gSame, "control comes to what it comes to in Clang's graph");
  BodyReader_expectClosed(&gFixture);
  StringBuffer_done(&r.text);
  ParserFixture_done(&gFixture);
  StringBuffer_done(&src);
}

/// Each statement and expression.
static void testRows(void) {
  checkRows(kRows, sizeof(kRows) / sizeof(kRows[0]), false);
  TEST_PASS();
}

/// Conditions that are constants whose value is not known.
static void testUnknownConstants(void) {
  checkRows(kUnknownRows, sizeof(kUnknownRows) / sizeof(kUnknownRows[0]), false);
  TEST_PASS();
}

/// With every `case` reached, wherever its `switch` stands and whatever it selects by.
static void testCasesLive(void) {
  static const FlowRow kLive[] = {
      {"{ return 1; switch (n) { case 1: @0; } @1; }", "RR", END_SOME},
      {"{ return 1; switch (n) { case 1: @0; return 1; @1; default: @2; return 1; } @3; }",
       "RDRD",
       END_DEAD},
      {"{ return 1; switch (n) { @0; default: @1; } }", "DR", END_SOME},
      {"{ switch (1) { case 1: @0; break; case 2: @1; } @2; }", "RRR", END_ALL},
      {"{ switch (1) { case 1: return 1; default: @0; return 1; } @1; }", "RD", END_DEAD},
      {"{ switch (e) { case A: case B: case C: return 1; default: @0; } @1; }", "RR", END_SOME},
      // Not a label, nor the end of the `switch` by itself.
      {"{ return 1; L: @0; switch (n) { case 1: return 1; } @1; }", "DD", END_DEAD},
      {"{ return 1; while (n) { switch (n) { case 1: continue; } @0; } @1; }", "RR", END_SOME},
  };
  checkRows(kLive, sizeof(kLive) / sizeof(kLive[0]), true);
  TEST_PASS();
}

/// Print what control comes to of the statements in a body, a letter for each in the order of the
/// source, to BodyReader::text (a BodyReader::read).
static void readStmtMarks(BodyReader *r, Stmt *body) {
  UintptrVoidTable marks;
  UintptrVoidTable_init(&marks);
  FlowResult result;
  // The first walk over the tree collects the statements, the second one prints them.
  for (int pass = 0; pass < 2; ++pass) {
    TreeWalk w;
    TreeWalk_init(&w, (TreeRef){TREE_STMT, TREE_PART, body, 0, 0});
    TreeStep step;
    while (TreeWalk_next(&w, &step)) {
      if (!step.entering || step.ref.sort != TREE_STMT || !step.ref.node)
        continue;
      if (pass == 0) {
        UintptrVoidTable_insertKey(&marks, (uintptr_t)step.ref.node, NULL);
      } else {
        const void *mark = UintptrVoidTable_find(&marks, (uintptr_t)step.ref.node)->value;
        StringBuffer_appendSprintf(&r->text, "%c", "NDR"[(uintptr_t)mark]);
      }
    }
    TreeWalk_done(&w);
    if (pass == 0)
      Sema_analyzeFlow(r->sema, body, false, &marks, &result);
  }
  UintptrVoidTable_done(&marks);
  StringBuffer_append(&r->text, " ");
}

/// Statements as nodes of interest.
static void testStatements(void) {
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(
      &f,
      // Each statement before those in it. Control jumps over the brace of a `switch`.
      "void f(int n) { n = 1; { n = 2; } return; n = 3; { ; } }"
      "void g(int n) { while (n) { continue; n = 1; } do { return; } while (n); n = 2; }"
      "void h(int n) { goto L; if (n) n = 1; else L: n = 2; for (;;) ; int i = 0; }"
      "void i(int n) { switch (n) { n = 1; case 1: n = 2; break; default: n = 3; } int i; }",
      &r,
      readStmtMarks);
  ParserFixture_expectDiags(
      &f,
      "warning 1:200 for loop has empty body / note 1:200 put the semicolon on a separate line to "
      "silence this warning");
  printf("  %s\n", r.text.data);
  TEST_ASSERT(
      strcmp(r.text.data, "RRRRRDDD RRRRDRRRD RRDDRRRRD RRDDRRRRRR ") == 0,
      "what control comes to of the statements");
  BodyReader_expectClosed(&f);
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  TEST_PASS();
}

/// Parse a source and check its diagnostics.
///
/// \param src The source.
/// \param diags The expected diagnostics, Clang's.
static void checkGiven(const char *src, const char *diags) {
  ParserFixture f;
  BodyReader r;
  BodyReader_parse(&f, src, &r, NULL);
  printf("  row: %s\n", src);
  ParserFixture_expectDiags(&f, diags);
  BodyReader_expectClosed(&f);
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
}

/// The warning about a shift by too much, at "line:column".
#define SHIFT(at) "warning " at " shift count >= width of type"
/// The separator of two diagnostics in an expectation.
#define SEP " / "

/// Which of the warnings that wait are given.
static void testWaiting(void) {
  // A shared node of an initializer, reached if one of its places is; Clang warns once.
  checkGiven(
      "void f(int n) { int a[4] = {[0 ... 2] = n << 40}; return; "
      "int b[4] = {[0 ... 2] = n << 41}; }",
      SHIFT("1:43"));
  checkGiven("void f(int n) { int a[4] = {[0 ... 2] = 1 ? n << 40 : n << 41}; }", SHIFT("1:47"));
  checkGiven("void f(int n) { int a[4] = {[0 ... 2] = 0 ? n << 40 : n << 41}; }", SHIFT("1:57"));
  // Each element has the conversion for itself; the warnings of one are judged one by one.
#define CONVERSION "implicit conversion from 'int' to 'signed char' changes value from "
#define TO44 "warning 1:53 " CONVERSION "300 to 44"
#define TO45 "warning 1:59 " CONVERSION "301 to 45"
  checkGiven(
      "void f(int n) { signed char a[4] = {[0 ... 2] = 1 ? 300 : 301}; }", TO44 SEP TO44 SEP TO44);
  checkGiven(
      "void f(int n) { signed char a[4] = {[0 ... 2] = 0 ? 300 : 301}; }", TO45 SEP TO45 SEP TO45);
  // An operand that is built again: the tree that is there at the end has the last one alone.
  checkGiven(
      "void f(int n) { return; n = sizeof(int[(n, 2)]); }",
      "warning 1:41 left operand of comma operator has no effect");
  checkGiven(
      "void f(int n) { return; n = sizeof(int[sizeof(int[n << (33 + 1)])]); }", SHIFT("1:53"));
  checkGiven("void f(int n) { return; n = sizeof(int[sizeof(int[n << 34])]); }", "");
  checkGiven("void f(int n) { return; n = sizeof(int[(3, n)]); }", "");
  // What the graph does not contain counts as reached.
  checkGiven("void f(int n) { return; n = sizeof(int (*)[n << 40]); }", SHIFT("1:46"));
  // What it is about is in the graph without the parentheses.
  checkGiven("void f(int n) { return; n = n << (40); n = n / __extension__(0); }", "");
  // Each function is judged by itself.
  checkGiven(
      "void f(int n) { n = n << 40; return; n = n << 41; } void g(int n) { n = n << 42; }",
      SHIFT("1:23") SEP SHIFT("1:75"));
  // The end of the function comes after what waited, by the same walk.
  checkGiven(
      "int f(int n) { if (n) return n << 40; n = n << 41; }",
      SHIFT("1:32") SEP SHIFT("1:45") SEP
      "warning 1:52 non-void function does not return a value in all control paths");
  checkGiven(
      "int f(int n) { return n; n = n << 41; } int g(int n) { n = 1; }",
      "warning 1:63 non-void function does not return a value");
  checkGiven(
      "_Noreturn void f(int n) { while (n) return; } _Noreturn void g(void) { for (;;) ; }",
      "warning 1:37 function 'f' declared 'noreturn' should not return" SEP
      "warning 1:45 function declared 'noreturn' should not return");
  // After an error each is given; an undeclared label and a jump into a scope are errors too.
  checkGiven(
      "void f(int n) { return; n = n << 40; } int a = b; void g(int n) { return; n = n << 41; }",
      "error 1:48 use of undeclared identifier 'b'" SEP SHIFT("1:81"));
  checkGiven(
      "void f(int n) { return; n = n << 40; goto L; }",
      "error 1:43 use of undeclared label 'L'" SEP SHIFT("1:31"));
  checkGiven(
      "void f(int n) { return; n = n << 40; goto L; { int a[n]; L: ; } }",
      "error 1:38 cannot jump from this goto statement to its label" SEP
      "note 1:52 jump bypasses initialization of variable length array" SEP SHIFT("1:31"));
  TEST_PASS();
}

// ---------------------------------------------------------------------------------------------
// Size

/// Append a text a number of times.
///
/// \param out Receives it.
/// \param text The text, a format for its number and the next one.
/// \param count How many times.
static void repeat(StringBuffer *out, const char *text, int count) {
  for (int i = 0; i < count; ++i)
    StringBuffer_appendSprintf(out, text, i, i + 1);
}

/// Parse a source of any size, and check the number of its warnings and the time it takes.
///
/// \param what What it is, for the messages.
/// \param head What the source starts with.
/// \param part What is repeated, a format for its number.
/// \param count How many times.
/// \param tail What it ends with.
/// \param warnings The number of warnings and notes.
static void checkMany(
    const char *what,
    const char *head,
    const char *part,
    int count,
    const char *tail,
    size_t warnings) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, head);
  repeat(&src, part, count);
  StringBuffer_append(&src, tail);
  ParserFixture f;
  BodyReader r;
  clock_t before = clock();
  BodyReader_parse(&f, src.data, &r, NULL);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  printf("  %s: %.3f s\n", what, seconds);
  TEST_ASSERT(!SourceMgr_hasErrors(&f.pp.tsm.sm), "no errors");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f.pp.tsm) == warnings, "the warnings of Clang");
  TEST_ASSERT(seconds < MAX_SECONDS, "the time is linear");
  StringBuffer_done(&r.text);
  ParserFixture_done(&f);
  StringBuffer_done(&src);
}

/// Nested ranges of elements: each node of the initializer is in two places of the one around it.
static void testNestedRanges(void) {
  StringBuffer src;
  StringBuffer_init(&src);
  StringBuffer_append(&src, "void f(int n) { return; int a");
  repeat(&src, "[2]", 40);
  StringBuffer_append(&src, " = ");
  repeat(&src, "{[0 ... 1] = ", 40);
  StringBuffer_append(&src, "n << 40");
  repeat(&src, "}", 40);
  StringBuffer_append(&src, "; }");
  checkGiven(src.data, "");
  StringBuffer_done(&src);
  TEST_PASS();
}

/// Bodies of any size. Each keeps a warning, without which nothing is walked.
static void testMany(void) {
  const char *head = "void f(int n, int m) { ";
  const char *last = "; n = n << 40; return; n = n << 41; }";
  checkMany(
      "100,000 cases",
      "void f(int n, int m) { switch (n) { ",
      "case %d: m = m + 1; break;\n",
      100000,
      "} n = n << 40; }",
      1);
  // The other warning, with a note: the innermost one has an empty body.
  checkMany("100,000 `if`s in each other", head, "if (n) ", 100000, last, 3);
  checkMany("100,000 `else if`s", head, "if (n) ; else ", 100000, last, 1);
  checkMany("100,000 loops in each other", head, "while (n) ", 100000, last, 1);
  checkMany(
      "100,000 terms of `&&`",
      "void f(int n, int m) { if (",
      "n && ",
      100000,
      "m) n = n << 40; }",
      1);
  // The ways out of a condition that is not known are followed apart.
  checkMany("100,000 unknown `if`s", head, "if (" U ") m = 1;\n", 100000, last, 1);
  checkMany("50,000 unknown `if`s in each other", head, "if (" U ") ", 50000, last, 3);
  checkMany("50,000 unknown `else if`s", head, "if (" U ") ; else ", 50000, last, 1);
  checkMany("50,000 unknown loops in each other", head, "while (" U ") ", 50000, last, 0);
  checkMany(
      "50,000 unknown terms of `&&`",
      "void f(int n, int m) { if (",
      U " && ",
      50000,
      "m) ; n = n << 40; }",
      3);
  checkMany(
      "50,000 unknown `?:`s in each other",
      "void f(int n, int m) { n = ",
      U " ? m : ",
      50000,
      "m; n = n << 40; }",
      1);
  checkMany(
      "100,000 terms of a sum", "void f(int n, int m) { n = ", "n + ", 100000, "(n << 40); }", 1);
  checkMany(
      "100,000 `?:`s in each other",
      "void f(int n, int m) { n = ",
      "n ? m : ",
      100000,
      "(n << 40); }",
      1);
  checkMany("100,000 labels and jumps", head, "goto L%1$d; L%1$d: ;\n", 100000, last, 1);
  // Control comes to each label from the next one, so that a walk in the order of the source learns
  // of one at a time.
  checkMany(
      "100,000 labels and jumps back",
      "void f(int n, int m) { goto L100000; L0: n = n << 40; return; n = n << 41;",
      "L%2$d: goto L%1$d;\n",
      100000,
      "}",
      1);
  checkMany("50,000 warnings given", head, "n = n << 40;\n", 50000, "}", 50000);
  checkMany(
      "50,000 warnings withheld",
      "void f(int n, int m) { return; ",
      "n = n << 40;\n",
      50000,
      "}",
      0);
  checkMany("50,000 functions", "", "int f%d(int n) { return n; n = n << 40; }\n", 50000, "", 0);
  TEST_PASS();
}

int test_sema_flow_main(void) {
  testRows();
  testUnknownConstants();
  testCasesLive();
  testStatements();
  testWaiting();
  testNestedRanges();
  testMany();
  return 0;
}
