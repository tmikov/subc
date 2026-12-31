// `$` and characters that are not ASCII in names, and the escape `\e`. subc
// does not support them yet: no list has this file.

int with$dollar, caf\u00e9, über;
struct Été {
  int été;
} summer;
void uses(void) {
  with$dollar;
  caf\u00e9;
  über;
  summer.été;
  goto finé;
finé:;
  "\e";
}
