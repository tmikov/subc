struct Inner { int a, b[2]; };
struct Outer { struct Inner inner; int z; };
void elided_update(struct Inner x) { struct Outer y[2] = {[0].inner = x, [0] = 1, 2}; }
struct Outer make(void);
int struct_value_member(void) { return make().z + make().inner.b[1]; }
void ranges(void) { struct Inner x[3] = {[0 ... 1] = {1, {2}}, {3}}; }
