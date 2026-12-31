enum Wide { W0, W1 = 0x80000000 };
long wide_enumeration(int x) { return x ? W0 : W1; }
enum Enumerator_tag { SIZE = sizeof(struct Hidden { int m; }), NEXT };
void constant_expr(int x) { switch (x) { case 1 + 2: return; } }
int opaque_value(int x) { return x ?: 2; }
_Complex double complex_operand(_Complex double x, int y) { return x * y; }
void complex_assignment(_Complex double x, int y) { x -= y; }
int type_trait_types(void) { return __builtin_types_compatible_p(int, long); }
enum Fixed : unsigned char { FIXED = 1 };
enum Wrapped { WRAPPED_MAX = 0xffffffffffffffff, WRAPPED } __attribute__((packed));
enum Cut { CUT = 0xffffffff } __attribute__((mode(SI)));
