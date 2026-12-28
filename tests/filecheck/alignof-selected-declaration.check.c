// RUN: %subc --target=x86_64-linux-gnu -fsyntax-only %s

// The declaration `_Alignof` takes the alignment of, seen through `__extension__`, `_Generic` and
// `__builtin_choose_expr`.

struct P { char c; int i; } __attribute__((packed));
extern struct P p;
extern int i;
extern int x __attribute__((aligned(64)));
struct F { int n; int fl[]; };
extern struct F *pf;
_Static_assert(_Alignof(p.i) == 1, "a");
_Static_assert(_Alignof(__extension__ p.i) == 1, "b");
_Static_assert(_Alignof(_Generic(1, int: p.i)) == 1, "c");
_Static_assert(_Alignof(__builtin_choose_expr(1, x, 2)) == 64, "d");
_Static_assert(_Alignof(pf->fl) == 4, "e");
_Static_assert(_Alignof(__extension__ pf->fl) == 4, "f");
_Static_assert(_Alignof(+p.i) == 4, "g");
