typedef int Number;
struct Point { int x, y : 5; struct { int in; }; union { int i; float f; } u; };
enum Color { RED, GREEN = 5, BLUE };
int expressions(int shadowed, struct Point *s, __builtin_va_list list) {
  int cleaned, bound[shadowed], *q = &s->x;
  struct Point point;
  shadowed = (cleaned ? shadowed : (int)sizeof(int[shadowed])) + (shadowed + 1 ?: BLUE);
  shadowed = _Generic(s, struct Point *: s->in, default: 2) + __builtin_choose_expr(1, point.y, "no");
  shadowed = __builtin_offsetof(struct Point, u.i) + _Alignof(Number) + sizeof bound;
  return __builtin_types_compatible_p(int, Number) + __builtin_va_arg(list, int);
}
unsigned characters(void) { return '\377' + U'\xffffffff'; }
