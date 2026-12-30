// Attributes that say where in an object file something is, and that it is another name for
// something: macOS has other names of sections, and no aliases.

static int in_data __attribute__((section(".data.x"))) = 1;
__attribute__((section(".text.x"), used)) static int in_text(void) {
  static int inside __attribute__((section(".data.x")));
  return in_data + inside;
}
int other_name(void) __attribute__((alias("known")));
int known(void) {
  return 1;
}
extern int other_object __attribute__((alias("object")));
int object = 1;
