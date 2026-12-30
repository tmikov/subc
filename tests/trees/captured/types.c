extern void stop(void) __attribute__((noreturn));
void noreturn_type(void) { stop(); }
struct { struct { int a; }; } unnamed_tag;
int *const pointer_bracket[2];
unsigned long size_names = sizeof(int);
void atomic_cast(int x) { (_Atomic(int))x; }
typedef int Callback(int);
Callback *old_style(a) int a; { return 0; }
void knr_typedef(void) { old_style(1); }
typedef struct { int member; } Tagged;
int typedef_tag(Tagged tagged) { return tagged.member; }
extern void go_on(void);
void (*noreturn_conversion)(void) = stop;
void (*noreturn_address)(void) = &(stop);
void (*no_conversion)(void) = go_on;
void noreturn_cast(void) { (void (*)(void))(stop); }
typedef int Function(int, char *, ...);
Function implicit_parameter;
typedef long Offset;
int implicit_parameter_again(Offset);
int implicit_parameter_again();
void (*signal(int, void (*)(int)))(int);
__typeof__(signal) implicit_parameter_signal;
typedef int (*Rows(long, ...))[3];
Rows implicit_parameter_rows;
long prototyped(int, Offset);
long prototyped(a, b) int a; Offset b; { return 0; }
void knr_prototype(void) { prototyped(1, 2); }
typedef int *Pointer;
typedef int *volatile Qualified;
void compute_qualifiers(int *volatile p) { p += 1; }
void compute_qualifiers_inside(int (*volatile p)[3], volatile Pointer q, Qualified r) {
  p += 1;
  q -= 1;
  r += 1;
}
