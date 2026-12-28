// The macros of a system header, for expr-conversions-system-macros.check.c.
#define LITERAL(e) (char){e}
#define LITERAL_SUM(e) (char){(e) + 1}
#define LITERAL_300 (char){300}
#define ENUM_LITERAL(e) (enum E){e}
#define BOOL_LITERAL(e) (_Bool){e}
#define FLOAT_LITERAL(e) (float){e}
#define ITSELF(e) (e)
#define BRACED(e) {e}
#define SUM(a, b) ((a) + (b))
#define NOT(e) (!(e))
#define SELECT(a, b) (i ? a : b)
#define CALL_F(e) f1(e)
#define CALL(f, e) f(e)
#define ASSIGN(e) (c = e)
#define ASSIGN_OP(o, e) (c o e)
#define ASSIGN_ENUM(e) (en = e)
#define ASSIGN_BITS(e) (s.b = e)
#define PASTE(a, b) a##b
