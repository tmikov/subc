// Every warning of the constraints and conversions in a system header, the errors by default
// (-Wint-conversion, -Wincompatible-function-pointer-types, -Wimplicit-function-declaration)
// included: all dropped; the errors remain.
int sys_g; int *sys_p; long *sys_lp; const int *sys_cp; void (*sys_fp)(void);
void (*sys_gp)(int); struct sys_S { int m; } sys_s; int sys_a[4];
int *sys1 = 1;
long sys2 = sizeof(sys_p = sys_lp);
long sys3 = sizeof(sys_p = sys_cp);
long sys4 = sizeof(sys_fp = sys_gp);
long sys5 = sizeof(sys_p == sys_lp);
long sys6 = sizeof(sys_p == 1);
long sys7 = sizeof(1 ? sys_p : sys_lp);
long sys8 = sizeof((int)sys_p);
long sys9 = sizeof(sys_undeclared(1));
char sys10 = 300;
int sys11 = 1 ? 1 : 1 / 0;
int sys12 = 1 ? 1 : sys_a[5];
long sys13 = sizeof(sys_g++);
long sys14 = sizeof(sys_s = 1);
long sys15 = sizeof(sys_undecl);
long sys16 = sizeof(sys_s.mm);
