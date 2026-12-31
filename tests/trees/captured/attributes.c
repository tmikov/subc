void label_attribute(void) { goto end; end: __attribute__((unused)); }
struct dropped_attribute { int member __attribute__((annotate("text"), packed)); };
int dropped_and_kept(int x) __attribute__((hot, pure));
int kept_object __attribute__((annotate("text")));
void dropped_parameter(int p __attribute__((annotate("text")))) {
  int kept_local __attribute__((annotate("text")));
  __attribute__((suppress)) p = 1;
}
void loop_hint(int n) {
#pragma clang loop unroll_count(4) vectorize(disable)
  while (n--)
    ;
}
;
int __attribute__((overloadable)) overloaded(int);
int __attribute__((overloadable)) overloaded(float);
int unresolved(void) { return __builtin_choose_expr(1, 1, overloaded); }
int kept_arguments __attribute__((section("text"), aligned(8), deprecated("text")));
struct __attribute__((unavailable("text"))) kept_on_tag;
enum __attribute__((deprecated("text"), unavailable)) kept_on_definition { KEPT };
