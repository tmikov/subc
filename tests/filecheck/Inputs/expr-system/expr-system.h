// Expressions whose warnings, the errors by default among them, are dropped in a system header;
// the errors remain.
int sys1 = sizeof(sys_undeclared(1));
int sys2 = sizeof(__builtin_sys_unknown(1));
const char *sys3 = __func__;
union SysU { int i; float f; };
int sys4 = sizeof((union SysU)1);
int sys5 = sizeof(1 = 2);
int sys6[sizeof(strlen("x"))];
int sys7 = sizeof(abs);
