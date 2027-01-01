// A system header: what it declares, what it uses of its own and of the file that includes it (four
// times over in a GNU range), and macros that use both.
typedef int sysOld __attribute__((deprecated));
extern int sysGone __attribute__((unavailable));
int sysCall(void) __attribute__((deprecated));
struct sysPlain { int size; };
sysOld sysUsesOwn;
static inline int sysUsesGone(void) { return sysGone + sysCall(); }
userOld sysUsesUser;
extern int sysUsesUserToo[sizeof(userOld)];
static inline int sysReadsUser(void) { return userObject; }
static inline void sysRepeats(void) { (void)(struct userMember[]){[0 ... 3] = {.old = 1}}; }
#define SYS_OLD sysOld
#define SYS_USER_OLD userOld
#define SYS_GONE() sysGone
#define SYS_PASS(x) x
#define SYS_DECLARE(name) sysOld name
