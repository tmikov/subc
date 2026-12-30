// Operators over the constants of an enumeration with a value outside of `int`: in C11 the others
// are of type `int`, in C23, in Clang 23 and in subc all of them have the type of the enumeration.

enum Wide { WIDE_ONE = 1, WIDE_LARGE = 0x80000000 } w;
enum Long { LONG_NEGATIVE = -1, LONG_LARGE = 0x100000000 };
void operators(int i) {
  WIDE_ONE + 1;
  ~WIDE_ONE;
  -WIDE_LARGE;
  WIDE_ONE == WIDE_LARGE;
  i + LONG_NEGATIVE;
  i ? WIDE_ONE : i;
  w = WIDE_ONE;
  WIDE_ONE << 1;
  !LONG_LARGE;
  switch (w) {
  case WIDE_ONE:;
  case WIDE_LARGE:;
  }
}
