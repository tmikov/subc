#include "Terminal.h"
#include <assert.h>
#include <sys/ioctl.h>
#include <unistd.h>

/// ANSI escape sequences for terminal control
#define ANSI_RESET "\033[0m"
#define ANSI_RED "\033[31m"
#define ANSI_GREEN "\033[32m"
#define ANSI_BOLD "\033[1m"

TerminalSize Terminal_getSize(void) {
  TerminalSize size = {TERMINAL_DEFAULT_ROWS, TERMINAL_DEFAULT_COLUMNS};

#ifdef TIOCGWINSZ
  struct winsize ws;
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_row > 0 && ws.ws_col > 0) {
    size.rows = ws.ws_row;
    size.columns = ws.ws_col;
  }
#endif

  return size;
}

/// Helper function to write escape sequence if stream is a TTY.
///
/// Checks if the given stream is connected to a terminal and writes
/// the escape sequence if it is. Does nothing for non-TTY streams.
///
/// \param stream Output stream to check and write to
/// \param sequence ANSI escape sequence to write
static void writeIfTTY(FILE *stream, const char *sequence) {
  assert(stream != NULL);
  assert(sequence != NULL);

  if (isatty(fileno(stream))) {
    fputs(sequence, stream);
  }
}

void Terminal_setNormal(FILE *stream) {
  writeIfTTY(stream, ANSI_RESET);
}

void Terminal_setRed(FILE *stream) {
  writeIfTTY(stream, ANSI_RED);
}

void Terminal_setGreen(FILE *stream) {
  writeIfTTY(stream, ANSI_GREEN);
}

void Terminal_setBold(FILE *stream) {
  writeIfTTY(stream, ANSI_BOLD);
}