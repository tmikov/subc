// Builtins whose value is the place they are at, and one that takes a value of any arithmetic type.
// subc does not support them yet: no list has this file.

int i;
void places(void) {
  __builtin_LINE();
  __builtin_FILE();
  __builtin_FUNCTION();
  __builtin_COLUMN();
  __builtin_elementwise_abs(i);
}
