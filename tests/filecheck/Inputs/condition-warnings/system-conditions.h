// Macros and a function of a system header, for the warnings about conditions and empty bodies.
#define SYS_ASSIGN(x, y) ((x) = (y))
#define SYS_ASSIGNED(x, y) (x) = (y)
#define SYS_PAREN(x) (x)
#define SYS_IF(x) if (x)
#define SYS_IF_ASSIGNED(x, y) if (x = y) { }
#define SYS_IF_EMPTY(x) if (x);
#define SYS_ELSE else
#define SYS_SEMI ;
#define SYS_NOTHING
static inline void sysConditions(int i) {
  if (i = 1) ;
  if ((i == 1)) { }
  while (i) ; { }
  switch (i == 1) { }
  if (i) if (i == 2) { } else { }
}
