// The attributes that say which values an enumeration has: after the keyword, after the brace, in
// both places, on one without a tag and one in a body.
enum __attribute__((flag_enum)) Bits { BIT_0 = 1, BIT_1 = 2, BITS = BIT_0 | BIT_1 };
enum After { AFTER_0 = 1, AFTER_1 = 4 } __attribute__((flag_enum));
enum __attribute__((enum_extensibility(open))) Open { OPEN };
enum Closed { CLOSED } __attribute__((enum_extensibility(closed)));
enum __attribute__((flag_enum, enum_extensibility(open))) Both { BOTH = 8 };
enum __attribute__((flag_enum)) Apart { APART = 2 } __attribute__((enum_extensibility(closed)));
typedef enum __attribute__((__enum_extensibility__(open))) { TYPED } Typed;

int select(enum Bits bits, enum Open open) {
  enum __attribute__((__flag_enum__)) Block { BLOCK = 1 } block = BLOCK;
  switch (open) {
  case OPEN:
  case (enum Open)3:
    return block;
  }
  return bits == BITS;
}
