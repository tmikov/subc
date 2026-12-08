/// \file test_terminal.c
/// Tests for the Terminal module.

// glibc only declares posix_openpt() and friends with _XOPEN_SOURCE (implied by _GNU_SOURCE). It
// must be defined before the first system header.
#if !defined(__APPLE__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "test_common.h"

#include "Terminal.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

/// Test that a regular file and a pipe report no size, and get the defaults.
static void testGetSizeNonTTY(void) {
  FILE *fp = tmpfile();
  TEST_ASSERT(fp != NULL, "Failed to create temporary file");
  TerminalSize size = {0, 0};
  TEST_ASSERT(!Terminal_getSize(fp, &size), "a regular file should report no size");
  TEST_ASSERT(size.rows == TERMINAL_DEFAULT_ROWS, "a regular file should get the default rows");
  TEST_ASSERT(
      size.columns == TERMINAL_DEFAULT_COLUMNS, "a regular file should get the default columns");
  fclose(fp);

  int fds[2];
  TEST_ASSERT(pipe(fds) == 0, "Failed to create a pipe");
  FILE *wp = fdopen(fds[1], "w");
  TEST_ASSERT(wp != NULL, "Failed to open the pipe as a stream");
  size = (TerminalSize){0, 0};
  TEST_ASSERT(!Terminal_getSize(wp, &size), "a pipe should report no size");
  TEST_ASSERT(
      size.rows == TERMINAL_DEFAULT_ROWS && size.columns == TERMINAL_DEFAULT_COLUMNS,
      "a pipe should get the default size");
  fclose(wp);
  close(fds[0]);
}

/// Test the size of a pseudo-terminal: the stream that is passed is queried (not stdout), and a
/// row count of 0 does not discard a valid column count. Skipped if no pseudo-terminal can be
/// opened.
static void testGetSizePty(void) {
  int master = posix_openpt(O_RDWR | O_NOCTTY);
  if (master < 0 || grantpt(master) != 0 || unlockpt(master) != 0) {
    printf("Cannot open a pseudo-terminal, skipping the TTY size test\n");
    if (master >= 0)
      close(master);
    return;
  }
  const char *slaveName = ptsname(master);
  TEST_ASSERT(slaveName != NULL, "ptsname failed");
  int slave = open(slaveName, O_RDWR | O_NOCTTY);
  TEST_ASSERT(slave >= 0, "Failed to open the pseudo-terminal slave");
  FILE *tty = fdopen(slave, "w");
  TEST_ASSERT(tty != NULL, "Failed to open the pseudo-terminal as a stream");

  struct winsize ws;
  memset(&ws, 0, sizeof(ws));
  ws.ws_row = 33;
  ws.ws_col = 123;
  TEST_ASSERT(ioctl(slave, TIOCSWINSZ, &ws) == 0, "Failed to set the window size");
  TerminalSize size = {0, 0};
  TEST_ASSERT(Terminal_getSize(tty, &size), "a terminal should report its size");
  TEST_ASSERT(size.rows == 33 && size.columns == 123, "the terminal's own size");

  // A terminal that reports 0 rows still has a valid column count.
  ws.ws_row = 0;
  ws.ws_col = 100;
  TEST_ASSERT(ioctl(slave, TIOCSWINSZ, &ws) == 0, "Failed to set the window size");
  size = (TerminalSize){0, 0};
  TEST_ASSERT(Terminal_getSize(tty, &size), "0 rows should not discard the columns");
  TEST_ASSERT(size.columns == 100, "the columns should be kept when rows == 0");
  TEST_ASSERT(size.rows == TERMINAL_DEFAULT_ROWS, "0 rows should become the default");

  // A terminal that reports 0 columns has no usable size.
  ws.ws_row = 10;
  ws.ws_col = 0;
  TEST_ASSERT(ioctl(slave, TIOCSWINSZ, &ws) == 0, "Failed to set the window size");
  size = (TerminalSize){0, 0};
  TEST_ASSERT(!Terminal_getSize(tty, &size), "0 columns should report no size");
  TEST_ASSERT(
      size.rows == 10 && size.columns == TERMINAL_DEFAULT_COLUMNS, "0 columns get the default");

  fclose(tty);
  close(master);
}

/// Test color functions with a TTY stream
static void testColorFunctionsTTY(void) {
  // Test with stdout if it's a TTY
  if (isatty(fileno(stdout))) {
    printf("Testing color functions on TTY:\n");

    Terminal_setRed(stdout);
    printf("This text should be red\n");

    Terminal_setGreen(stdout);
    printf("This text should be green\n");

    Terminal_setBold(stdout);
    printf("This text should be bold green\n");

    Terminal_setNormal(stdout);
    printf("This text should be normal\n");
  } else {
    printf("Stdout is not a TTY, skipping visual test\n");
  }
}

/// Test color functions with a non-TTY stream (file)
static void testColorFunctionsNonTTY(void) {
  // Create a temporary file
  FILE *fp = tmpfile();
  TEST_ASSERT(fp != NULL, "Failed to create temporary file");

  // Write with color functions - should not emit escape codes
  Terminal_setRed(fp);
  fprintf(fp, "Red text");
  Terminal_setNormal(fp);

  // Rewind and read the content
  rewind(fp);
  char buffer[100];
  TEST_ASSERT(fgets(buffer, sizeof(buffer), fp) != NULL, "Failed to read the file back");
  TEST_ASSERT(strstr(buffer, "\033") == NULL, "Non-TTY stream should not contain escape sequences");
  TEST_ASSERT(strcmp(buffer, "Red text") == 0, "Non-TTY stream should contain only the text");

  fclose(fp);
}

/// Test that the functions assert on a NULL stream.
static void testNullStream(void) {
#ifndef NDEBUG
  TerminalSize size;
  TEST_ASSERT_ABORTS(Terminal_getSize(NULL, &size), "getSize should assert on a NULL stream");
  TEST_ASSERT_ABORTS(Terminal_getSize(stdout, NULL), "getSize should assert on a NULL size");
  TEST_ASSERT_ABORTS(Terminal_setRed(NULL), "setRed should assert on a NULL stream");
#endif
}

/// Test sequential color changes
static void testSequentialColors(void) {
  // Create a temporary file to capture output
  FILE *fp = tmpfile();
  TEST_ASSERT(fp != NULL, "Failed to create temporary file");

  // Test that multiple calls work correctly
  Terminal_setRed(fp);
  Terminal_setGreen(fp);
  Terminal_setBold(fp);
  Terminal_setNormal(fp);

  // For a non-TTY, nothing should be written
  fseek(fp, 0, SEEK_END);
  long size = ftell(fp);
  TEST_ASSERT(size == 0, "Non-TTY stream should have no escape sequences");

  fclose(fp);
}

int test_terminal_main(void) {
  printf("Running Terminal module tests...\n\n");

  testGetSizeNonTTY();
  testGetSizePty();
  testColorFunctionsTTY();
  testColorFunctionsNonTTY();
  testNullStream();
  testSequentialColors();

  printf("\nAll Terminal tests passed!\n");
  TEST_PASS();
  return 0;
}
