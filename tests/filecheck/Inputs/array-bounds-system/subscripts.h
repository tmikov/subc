// The system header of array-bounds-system-header.check.c.
extern int a[4];
static inline int inHeader(void) { return a[7]; }
static inline int beforeInHeader(void) { return a[-1]; }
#define SEVENTH(x) (x)[7]
#define SEVENTH_IN(x) (x)[(7)]
#define BEFORE(x) (x)[-1]
#define AT(x, i) (x)[i]
#define AT_PLUS(x, i) (x)[3 + i]
#define PLUS_AT(x, i) (x)[i + 3]
#define PASTED(x, i) (x)[i##0]
#define SEVEN 7
#define OPEN(x) (x)[7
#define CLOSE ]
