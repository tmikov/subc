struct Inner { int a, b[2]; };
struct Outer { struct Inner inner; int z; };
void elided_update(struct Inner x) { struct Outer y[2] = {[0].inner = x, [0] = 1, 2}; }
struct Outer make(void);
int struct_value_member(void) { return make().z + make().inner.b[1]; }
void ranges(void) { struct Inner x[3] = {[0 ... 1] = {1, {2}}, {3}}; }
void struct_value_unused(void) { make().inner.b; (make().inner.b); (make().z); }
union Either { struct Inner inner; int other; };
struct Holder { union Either either; };
struct Holder union_update = {.either = (union Either){.inner = {1, {2}}}, .either.other = 3};
void struct_value_used(void) {
  make().inner.b[1];
  *make().inner.b;
  int *p = make().inner.b;
  make().inner.b + 1;
}
void struct_value_left(int x) {
  (void)make().inner.b;
  make().inner.b, x;
  for (make().inner.b; x; make().inner.b)
    make().inner.b;
  if (x)
    make().inner.b;
}
struct Outer struct_update = {.inner = (struct Inner){1, {2}}, .inner.a = 3};
int literal_holes[4] = (int[4]){[1 ... 2] = 2};
struct Inner literal_range[4] = (struct Inner[4]){[0 ... 2] = {1}, {3}};
struct Inner literal_elements[4] = {[0 ... 2] = (struct Inner){1, {2}}};
struct Inner empty_lists[2] = {{}, {}};
int two_holes[6] = {[2] = 1, 2};
struct Inner no_holes_after[3] = {[2] = {1, {2}}};
void range_copies(struct Inner x) {
  struct Outer inside[4] = {[0 ... 2].inner.a = make().z}, nested[2][3] = {[0 ... 1] = {[0 ... 2] = {x, 1}}};
  struct Inner same[3] = {[0 ... 2] = x}, updated[4] = {[0 ... 3] = x, [0 ... 3].a = 1};
}
