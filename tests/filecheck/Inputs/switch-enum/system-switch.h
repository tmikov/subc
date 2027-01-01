/* A system header: nothing is said of the statements in it. */
enum Sys { SYS_A, SYS_B } sys;
#define SYS_SWITCH(x) switch (x) { case 99: ; }
#define SYS_VAR sys
#define SYS_NUM 98
static inline int systemSwitch(enum Sys x) {
  switch (x) { case 7: return 1; }
  switch (3) { }
  return 0;
}
