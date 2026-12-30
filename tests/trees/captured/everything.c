typedef int Number;
typedef Number *Pointer;
struct Point { int x, y : 5; Pointer p; struct { int in; }; union { int i; float f; } u; };
struct Point;
enum Color { RED, GREEN = 5, BLUE };
extern int counter, counter;
static _Thread_local int threaded __attribute__((aligned(16)));
_Static_assert(sizeof(int) == 4, "size");
int shadowed;
int variadic(const char *text, ...) __attribute__((format(printf, 1, 2)));
inline _Noreturn void stop(void);
void clean(int *);

int everything(int shadowed, Pointer q, struct Point *s, __builtin_va_list list) {
  static const int table[4] = {1, [2] = 3}, *register_ = &table[1];
  int cleaned __attribute__((cleanup(clean))) = 'a', bound[shadowed];
  typedef int Row[shadowed];
  struct Point point = {.x = 1, .u.f = 2.5f}, twice[2] = {[0] = point, [0].x = 7};
  union { int i; double d; } either = {.d = 1.5};
  extern int counter;
  struct Local { Number n; } local = {counter};
  char text[] = "ab\n", *wide = (char *)L"w";
  if (shadowed > 1 && q)
    goto end;
  else
    ;
  while (cleaned--)
    break;
  do
    continue;
  while (0);
  for (int i = 0; i < 4; i++)
    text[i] = (char)i;
  for (;;)
    break;
  switch (shadowed) {
  case 1:
    q = &s->x;
    __attribute__((fallthrough));
  case 'c':
    cleaned += 2.0;
  default:
    variadic("%s", __func__, -1L, local.n, wide);
  }
  shadowed = (cleaned ? shadowed : (int)sizeof(int[shadowed])) + (shadowed + 1 ?: BLUE);
  shadowed = _Generic(q, int *: s->in, default: 2) + __builtin_choose_expr(1, point.y, "no");
  shadowed = __builtin_offsetof(struct Point, u.i) + _Alignof(Number) + sizeof bound;
  shadowed = __builtin_types_compatible_p(int, Number) + __builtin_va_arg(list, int);
  s->u = (struct Point){1}.u, stop();
end:
  return shadowed;
}
