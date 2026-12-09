/// \file Terminal.c
/// Implementation of terminal size queries and ANSI text attributes.

#include "Terminal.h"

#include <assert.h>
#include <sys/ioctl.h>
#include <unistd.h>

/// ANSI escape sequences for terminal control
#define ANSI_RESET "\033[0m"
#define ANSI_RED "\033[31m"
#define ANSI_GREEN "\033[32m"
#define ANSI_BOLD "\033[1m"

bool Terminal_isTerminal(FILE *stream) {
  assert(stream != NULL && "stream cannot be NULL");

  int fd = fileno(stream);
  return fd >= 0 && isatty(fd);
}

bool Terminal_getSize(FILE *stream, TerminalSize *size) {
  assert(stream != NULL && "stream cannot be NULL");
  assert(size != NULL && "size cannot be NULL");

  size->rows = TERMINAL_DEFAULT_ROWS;
  size->columns = TERMINAL_DEFAULT_COLUMNS;

#ifdef TIOCGWINSZ
  int fd = fileno(stream);
  struct winsize ws;
  if (fd < 0 || !isatty(fd) || ioctl(fd, TIOCGWINSZ, &ws) != 0)
    return false;

  if (ws.ws_row > 0)
    size->rows = ws.ws_row;
  if (ws.ws_col == 0)
    return false;
  size->columns = ws.ws_col;
  return true;
#else
  return false;
#endif
}

/// Writes an escape sequence to a stream.
///
/// \param stream Output stream to write to (must not be NULL)
/// \param sequence ANSI escape sequence to write (must not be NULL)
static void writeSequence(FILE *stream, const char *sequence) {
  assert(stream != NULL && "stream cannot be NULL");
  assert(sequence != NULL && "sequence cannot be NULL");

  fputs(sequence, stream);
}

void Terminal_setNormal(FILE *stream) {
  writeSequence(stream, ANSI_RESET);
}

void Terminal_setRed(FILE *stream) {
  writeSequence(stream, ANSI_RED);
}

void Terminal_setGreen(FILE *stream) {
  writeSequence(stream, ANSI_GREEN);
}

void Terminal_setBold(FILE *stream) {
  writeSequence(stream, ANSI_BOLD);
}
