// Strings with characters that are no plain text, and `#line` with other names of files.

void uses(void) {
  "€\t\"\\\0\x7f";
  L"€😀";
  u"€😀";
  U"\U0001F600";
  u8"\u00e9";
  "\?\a\b\f\v\r";
}
#line 7 "a \"b\" c.h"
struct {
  int line;
} named_elsewhere;
void elsewhere(void) {
  __typeof__(struct { int inner; }) t;
  t.inner;
}
#line 100 "other-names.c"
int back;
