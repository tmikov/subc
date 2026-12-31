struct S { int a; };
int shadowed_tag(void) {
  struct S { int a; };
  struct S y = {2};
  return y.a;
}
int parameter_tag(struct P { int a, b; } *p) { return p->b - p->b; }
int listed_tag(p) struct Listed { int a, b; } *p; { return p->b; }
union Union { int i; float f; struct { int in, inner; }; };
float union_member(void) {
  union Union u = {.f = 1}, v = {.inner = 2};
  return u.f + v.inner;
}
#line 20
struct { int m; } one;
#line 20
struct { int n; } other;
int unnamed_tags(void) { return one.m + other.n; }
