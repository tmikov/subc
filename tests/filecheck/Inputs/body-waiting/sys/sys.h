// A function whose body warns, and a macro whose text does: silent in a system header.
static inline int sysFunction(int i) { return i / 0; }
#define SYS_SHIFT(x) ((x) << 40)
