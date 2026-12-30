#line 1 "own/files.c"
int first;
#include "files.h"
int second;
FROM_HEADER(made_by_macro)
#include "files.h"
int third(void) { return second; }
