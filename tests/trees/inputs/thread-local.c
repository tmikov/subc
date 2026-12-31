// Objects of threads: a target of macOS has them only from a version on, which these names of
// targets do not say.

extern _Thread_local int outside;
static _Thread_local int inside = 1;
_Thread_local int everywhere __attribute__((tls_model("initial-exec")));
int uses(void) {
  _Thread_local static int d;
  static _Thread_local int e = 1;
  extern _Thread_local int f;
  return d + e + f + outside + inside + everywhere;
}
