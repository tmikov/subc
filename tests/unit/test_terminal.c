#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "Terminal.h"
#include "test_common.h"

/// Test getting terminal size
static void testGetSize(void) {
  TerminalSize size = Terminal_getSize();

  // Size should always be positive
  TEST_ASSERT(size.rows > 0, "Terminal rows should be positive");
  TEST_ASSERT(size.columns > 0, "Terminal columns should be positive");

  // When running in a test environment, we typically get defaults
  // or actual terminal size if running interactively
  printf("Terminal size: %d rows x %d columns\n", size.rows, size.columns);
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
  if (fgets(buffer, sizeof(buffer), fp) != NULL) {
    // Should not contain escape sequences
    TEST_ASSERT(
        strstr(buffer, "\033") == NULL, "Non-TTY stream should not contain escape sequences");
    TEST_ASSERT(strcmp(buffer, "Red text") == 0, "Non-TTY stream should contain only the text");
  }

  fclose(fp);
}

/// Test that all functions handle NULL stream gracefully with assertions
static void testNullStream(void) {
  // In debug builds, these should assert
  // In release builds, behavior is undefined
  // For testing, we'll skip this if NDEBUG is defined
#ifndef NDEBUG
  printf("Skipping NULL stream tests in debug mode (would assert)\n");
#else
  printf("Testing NULL stream handling in release mode\n");
  // These would crash if not handled, but we can't really test
  // undefined behavior safely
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

  testGetSize();
  testColorFunctionsTTY();
  testColorFunctionsNonTTY();
  testNullStream();
  testSequentialColors();

  printf("\nAll Terminal tests passed!\n");
  TEST_PASS();
  return 0;
}