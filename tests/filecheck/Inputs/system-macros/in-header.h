// For expr-conversions-in-system-header.check.c.
static char in_header = 300;
#define IN_MACRO(e) (in_header = (e))
