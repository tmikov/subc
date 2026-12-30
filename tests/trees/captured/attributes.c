void label_attribute(void) { goto end; end: __attribute__((unused)); }
struct dropped_attribute { int member __attribute__((annotate("text"), packed)); };
int dropped_and_kept(int x) __attribute__((hot, pure));
void loop_hint(int n) {
#pragma clang loop unroll_count(4) vectorize(disable)
  while (n--)
    ;
}
;
