typedef int *Pointer;
struct Point { int x, y : 5; Pointer p; struct { int in; }; union { int i; float f; } u; };
int counter;
struct Point initializers(void) {
  static const int table[4] = {1, [2] = 3}, *register_ = &table[1];
  struct Point point = {.x = 1, .u.f = 2.5f}, twice[2] = {[0] = point, [0].x = 7};
  union { int i; double d; } either = {.d = 1.5};
  struct Local { int n; } local = {counter};
  char text[] = "ab\n", *wide = (char *)L"w";
  point.u = (struct Point){1}.u;
  return point;
}
