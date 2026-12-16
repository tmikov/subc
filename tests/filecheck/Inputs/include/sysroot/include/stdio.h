#ifndef _STDIO_H
#define _STDIO_H

#include <stddef.h>
#include <bits/types.h>

#define BUFSIZ __BUFSIZ
#define EOF (-1)

typedef struct _IO_FILE FILE;

extern FILE *stdin;
extern FILE *stdout;
extern FILE *stderr;

int fprintf(FILE *stream, const char *format, ...);
int putc(int c, FILE *stream);

#define putchar(c) putc((c), stdout)

#endif
