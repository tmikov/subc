#ifndef FROM_HEADER
#define FROM_HEADER(name) static inline int name(void) { return 1; }
int in_header;
#else
int in_header_again;
#endif
