#pragma GCC system_header
#define SYS_ADD(a) ((a) + 1)
#define SYS_ID(a) a
#define SYS_ID_ADD(a) SYS_ID(a + 1)
#define SYS_CALL() must()
#define SYS_PURE() pure()
#define UNREFERENCED_PARAMETER(P) (P)
static inline void sysUnused(int i) {
  i;
  i == 1;
  i + 1, i = 1;
  must();
  pure();
}
