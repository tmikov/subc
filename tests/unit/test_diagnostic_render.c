/// \file test_diagnostic_render.c
/// Tests for SourceMgr's default diagnostic rendering, checking the exact output written to a
/// memory stream (and to a pseudo-terminal for truncation).

// glibc only declares posix_openpt() and friends with _XOPEN_SOURCE (implied by _GNU_SOURCE). It
// must be defined before the first system header.
#if !defined(__APPLE__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "test_common.h"

#include "ExpansionWriter.h"
#include "PPLex.h"
#include "SourceMgr.h"
#include "xmalloc.h"

#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <termios.h>
#include <unistd.h>

/// A SourceMgr with default options rendering to a memory stream, with one source buffer named
/// "t.c".
typedef struct RenderFixture {
  /// Allocator of the string table.
  BumpAlloc alloc;
  /// String table for the file name.
  StringTable st;
  /// The SourceMgr under test.
  SourceMgr sm;
  /// The memory stream diagnostics are rendered to.
  FILE *stream;
  /// The contents of \c stream, maintained by open_memstream().
  char *output;
  /// The size of \c output.
  size_t size;
  /// The source text (borrowed); the buffer is a view of it.
  const char *src;
} RenderFixture;

/// Add a buffer viewing \p text, named \p name, to the fixture.
///
/// \param f The fixture
/// \param text The source text (must outlive the fixture)
/// \param name The file name
/// \return the buffer.
static SourceBuffer *Fixture_addFile(RenderFixture *f, const char *text, const char *name) {
  BufferZ bz;
  BufferZ_init(&bz, text, text + strlen(text), NULL, NULL);
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(sb, &bz, StringTable_getString(&f->st, StringRef_fromCString(name)), NULL);
  SourceMgr_addBuffer(&f->sm, sb);
  return sb;
}

/// Initialize a fixture with a buffer viewing \p src, named \p name.
///
/// \param f The fixture
/// \param src The source text (must outlive the fixture)
/// \param name The file name of the buffer
static void Fixture_initNamed(RenderFixture *f, const char *src, const char *name) {
  BumpAlloc_init(&f->alloc, 4096, 65536, 16384);
  StringTable_init(&f->st, &f->alloc);
  SourceMgr_init(&f->sm);
  f->src = src;
  Fixture_addFile(f, src, name);

  f->output = NULL;
  f->size = 0;
  f->stream = open_memstream(&f->output, &f->size);
  TEST_ASSERT(f->stream != NULL, "open_memstream failed");
  SourceMgr_setDiagnosticStream(&f->sm, f->stream);
}

/// Initialize a fixture with a buffer viewing \p src, named "t.c".
///
/// \param f The fixture
/// \param src The source text (must outlive the fixture)
static void Fixture_init(RenderFixture *f, const char *src) {
  Fixture_initNamed(f, src, "t.c");
}

/// \return everything rendered so far.
static const char *Fixture_output(RenderFixture *f) {
  fflush(f->stream);
  return f->output;
}

/// Finalize a fixture.
static void Fixture_done(RenderFixture *f) {
  fclose(f->stream);
  free(f->output);
  SourceMgr_done(&f->sm);
  StringTable_done(&f->st);
  BumpAlloc_done(&f->alloc);
}

/// Check that the fixture rendered exactly \p expected, printing both on a mismatch.
#define EXPECT_OUTPUT(f, expected, message)                            \
  do {                                                                 \
    const char *actual_ = Fixture_output(f);                           \
    if (strcmp(actual_, (expected)) != 0)                              \
      printf("Expected:\n[%s]\nActual:\n[%s]\n", (expected), actual_); \
    TEST_ASSERT(strcmp(actual_, (expected)) == 0, message);            \
  } while (0)

/// Change some of the fixture's diagnostic options.
static void setOptions(RenderFixture *f, bool lineNumbers, bool sourceLine, bool carets) {
  DiagnosticOptions opts = *SourceMgr_getDiagnosticOptions(&f->sm);
  opts.showLineNumbers = lineNumbers;
  opts.showSourceLine = sourceLine;
  opts.showCarets = carets;
  SourceMgr_setDiagnosticOptions(&f->sm, &opts);
}

/// The caret marks the location and tildes the rest of the range, wherever the range starts.
static void testRange(void) {
  RenderFixture f;
  Fixture_init(&f, "int x = a + b;\n");
  const char *s = f.src;

  // The location in the middle of the range.
  SourceMgr_reportDiagnostic(
      &f.sm,
      &(DiagnosticInfo){
          .kind = DIAG_KIND_ERROR,
          .message = "bad",
          .primaryLoc = s + 10,
          .primaryRange = {s + 8, s + 13}});
  // The location at the start of the range.
  SourceMgr_reportErrorWithRange(&f.sm, (SMRange){s + 8, s + 13}, "start");
  // An empty range shows only the caret.
  SourceMgr_reportErrorWithRange(&f.sm, (SMRange){s + 4, s + 4}, "empty");
  EXPECT_OUTPUT(
      &f,
      "t.c:1:11: error: bad\n"
      "int x = a + b;\n"
      "        ~~^~~\n"
      "t.c:1:9: error: start\n"
      "int x = a + b;\n"
      "        ^~~~~\n"
      "t.c:1:5: error: empty\n"
      "int x = a + b;\n"
      "    ^\n",
      "range rendering");
  Fixture_done(&f);
}

/// A range spanning lines is highlighted up to the end of the line of the location; a range
/// starting on an earlier line from its start.
static void testMultiLineRange(void) {
  RenderFixture f;
  Fixture_init(&f, "foo(a,\n    b);\n");
  const char *s = f.src;

  SourceMgr_reportErrorWithRange(&f.sm, (SMRange){s, s + 14}, "first");
  SourceMgr_reportDiagnostic(
      &f.sm,
      &(DiagnosticInfo){
          .kind = DIAG_KIND_ERROR,
          .message = "second",
          .primaryLoc = s + 11,
          .primaryRange = {s, s + 13}});
  EXPECT_OUTPUT(
      &f,
      "t.c:1:1: error: first\n"
      "foo(a,\n"
      "^~~~~~\n"
      "t.c:2:5: error: second\n"
      "    b);\n"
      "~~~~^~\n",
      "multi-line range rendering");
  Fixture_done(&f);
}

/// Tabs are expanded in the line, the caret and the range; the column is in bytes.
static void testTabs(void) {
  RenderFixture f;
  Fixture_init(&f, "\tx\t= 1;\n");
  DiagnosticOptions opts = *SourceMgr_getDiagnosticOptions(&f.sm);
  opts.tabWidth = 4;
  SourceMgr_setDiagnosticOptions(&f.sm, &opts);

  SourceMgr_reportDiagnostic(
      &f.sm,
      &(DiagnosticInfo){
          .kind = DIAG_KIND_WARNING,
          .message = "m",
          .primaryLoc = f.src + 3,
          .primaryRange = {f.src + 1, f.src + 4}});
  EXPECT_OUTPUT(
      &f,
      "t.c:1:4: warning: m\n"
      "    x   = 1;\n"
      "    ~~~~^\n",
      "tab expansion");
  Fixture_done(&f);

#ifndef NDEBUG
  // A tab width of 0 is rejected instead of dividing by zero.
  Fixture_init(&f, "\tx\n");
  opts.tabWidth = 0;
  TEST_ASSERT_ABORTS(
      {
        SourceMgr_setDiagnosticOptions(&f.sm, &opts);
        SourceMgr_reportError(&f.sm, f.src + 1, "m");
      },
      "tabWidth 0 should be rejected");
  Fixture_done(&f);
#endif
}

/// Without line numbers the file name is still printed, and the source line still works.
static void testNoLineNumbers(void) {
  RenderFixture f;
  Fixture_init(&f, "int x = a + b;\n");
  setOptions(&f, false, true, true);
  SourceMgr_reportError(&f.sm, f.src + 4, "m");
  EXPECT_OUTPUT(
      &f,
      "t.c: error: m\n"
      "int x = a + b;\n"
      "    ^\n",
      "no line numbers");
  Fixture_done(&f);
}

/// The source line and the caret line can be turned off.
static void testNoSourceLine(void) {
  RenderFixture f;
  Fixture_init(&f, "int x;\n");
  setOptions(&f, true, true, false);
  SourceMgr_reportError(&f.sm, f.src + 4, "a");
  setOptions(&f, true, false, true);
  SourceMgr_reportError(&f.sm, f.src + 4, "b");
  EXPECT_OUTPUT(
      &f,
      "t.c:1:5: error: a\n"
      "int x;\n"
      "t.c:1:5: error: b\n",
      "no carets / no source line");
  Fixture_done(&f);
}

/// A diagnostic without a known location: only a note has no "<unknown>:" prefix.
static void testNoLocation(void) {
  RenderFixture f;
  Fixture_init(&f, "x\n");
  SourceMgr_reportError(&f.sm, NULL, "none");
  SourceMgr_reportWarning(&f.sm, NULL, WARN_NONE, "unplaced");
  SourceMgr_reportNote(&f.sm, NULL, "nowhere");
  // Last: nothing is reported after a fatal error.
  SourceMgr_reportFatal(&f.sm, "elsewhere", "outside");
  EXPECT_OUTPUT(
      &f,
      "<unknown>: error: none\n"
      "<unknown>: warning: unplaced\n"
      "note: nowhere\n"
      "<unknown>: fatal error: outside\n",
      "no location");
  Fixture_done(&f);
}

/// A location past the end of its line (at the end of the buffer, or on the CR or LF of a CRLF)
/// is shown just past the last character of the line.
static void testLocationPastLineEnd(void) {
  RenderFixture f;
  Fixture_init(&f, "abc\n");
  SourceMgr_reportError(&f.sm, f.src + 4, "eof");
  EXPECT_OUTPUT(
      &f,
      "t.c:1:4: error: eof\n"
      "abc\n"
      "   ^\n",
      "location at the end of the buffer");
  Fixture_done(&f);

  Fixture_init(&f, "ab\r\ncd\r\n");
  SourceMgr_reportError(&f.sm, f.src + 2, "cr");
  SourceMgr_reportError(&f.sm, f.src + 3, "lf");
  EXPECT_OUTPUT(
      &f,
      "t.c:1:3: error: cr\n"
      "ab\n"
      "  ^\n"
      "t.c:1:3: error: lf\n"
      "ab\n"
      "  ^\n",
      "location in a CRLF");
  Fixture_done(&f);
}

/// Secondary locations are printed as notes after the diagnostic, followed by its notes.
static void testSecondaryLocsAndNotes(void) {
  RenderFixture f;
  Fixture_init(&f, "int x = a + b;\n");
  const char *s = f.src;

  DiagnosticInfo note = {.kind = DIAG_KIND_NOTE, .message = "see this", .primaryLoc = s + 4};
  DiagnosticInfo info = {.kind = DIAG_KIND_WARNING, .message = "w", .primaryLoc = s + 10};
  DiagnosticInfo_addSecondaryLoc(&info, s, "first here");
  DiagnosticInfo_addSecondaryLoc(&info, NULL, "nowhere");
  DiagnosticInfo_addNote(&info, &note);
  TEST_ASSERT(info.secondaryCount == 2 && info.noteCount == 1, "add should bump the counts");
  SourceMgr_reportDiagnostic(&f.sm, &info);
  EXPECT_OUTPUT(
      &f,
      "t.c:1:11: warning: w\n"
      "int x = a + b;\n"
      "          ^\n"
      "t.c:1:1: note: first here\n"
      "int x = a + b;\n"
      "^\n"
      "note: nowhere\n"
      "t.c:1:5: note: see this\n"
      "int x = a + b;\n"
      "    ^\n",
      "secondary locations and notes");
  Fixture_done(&f);

#ifndef NDEBUG
  DiagnosticInfo full = {.kind = DIAG_KIND_ERROR, .message = "full"};
  for (unsigned int i = 0; i < DIAG_MAX_SECONDARY_LOCS; ++i)
    DiagnosticInfo_addSecondaryLoc(&full, NULL, "x");
  TEST_ASSERT_ABORTS(
      DiagnosticInfo_addSecondaryLoc(&full, NULL, "x"), "too many secondary locations");
  for (unsigned int i = 0; i < DIAG_MAX_NOTES; ++i)
    DiagnosticInfo_addNote(&full, &note);
  TEST_ASSERT_ABORTS(DiagnosticInfo_addNote(&full, &note), "too many notes");
#endif
}

/// A long line is not truncated when the stream is not a terminal.
static void testNoTruncationWhenNotTTY(void) {
  char line[202];
  memset(line, 'a', 200);
  line[200] = '\n';
  line[201] = '\0';
  RenderFixture f;
  Fixture_init(&f, line);
  SourceMgr_reportError(&f.sm, f.src + 150, "m");

  char expected[512];
  snprintf(expected, sizeof(expected), "t.c:1:151: error: m\n%.200s\n%150s^\n", line, "");
  EXPECT_OUTPUT(&f, expected, "a long line should not be truncated");
  Fixture_done(&f);
}

/// Render an error at \p locOffset in \p src to a pseudo-terminal \p columns wide (without
/// output processing) and check that exactly \p expected is written.
///
/// \param columns The width the terminal reports; 0 means unknown
/// \param colors The showColors option
/// \param src The source text
/// \param locOffset Offset of the error location in \p src
/// \param expected The expected output
/// \return false if no pseudo-terminal could be opened (the check is skipped)
static bool
renderOnPty(int columns, bool colors, const char *src, size_t locOffset, const char *expected) {
  int master = posix_openpt(O_RDWR | O_NOCTTY);
  if (master < 0 || grantpt(master) != 0 || unlockpt(master) != 0) {
    printf("Cannot open a pseudo-terminal, skipping a truncation test\n");
    if (master >= 0)
      close(master);
    return false;
  }
  const char *slaveName = ptsname(master);
  TEST_ASSERT(slaveName != NULL, "ptsname failed");
  int slave = open(slaveName, O_RDWR | O_NOCTTY);
  TEST_ASSERT(slave >= 0, "Failed to open the pseudo-terminal slave");

  // No output processing ("\n" -> "\r\n").
  struct winsize ws;
  memset(&ws, 0, sizeof(ws));
  ws.ws_row = 24;
  ws.ws_col = (unsigned short)columns;
  TEST_ASSERT(ioctl(slave, TIOCSWINSZ, &ws) == 0, "Failed to set the window size");
  struct termios tio;
  TEST_ASSERT(tcgetattr(slave, &tio) == 0, "tcgetattr failed");
  tio.c_oflag &= ~(tcflag_t)OPOST;
  TEST_ASSERT(tcsetattr(slave, TCSANOW, &tio) == 0, "tcsetattr failed");
  FILE *tty = fdopen(slave, "w");
  TEST_ASSERT(tty != NULL, "Failed to open the pseudo-terminal as a stream");

  RenderFixture f;
  Fixture_init(&f, src);
  DiagnosticOptions opts = *SourceMgr_getDiagnosticOptions(&f.sm);
  opts.showColors = colors;
  SourceMgr_setDiagnosticOptions(&f.sm, &opts);
  SourceMgr_setDiagnosticStream(&f.sm, tty);
  SourceMgr_reportError(&f.sm, f.src + locOffset, "m");
  fflush(tty);

  size_t expectedLen = strlen(expected);
  char actual[1024];
  size_t got = 0;
  struct pollfd pfd = {.fd = master, .events = POLLIN};
  while (got < expectedLen && got < sizeof(actual) - 1 && poll(&pfd, 1, 1000) > 0) {
    ssize_t n = read(master, actual + got, sizeof(actual) - 1 - got);
    if (n <= 0)
      break;
    got += (size_t)n;
  }
  actual[got] = '\0';
  if (strcmp(actual, expected) != 0)
    printf("Expected:\n[%s]\nActual:\n[%s]\n", expected, actual);
  TEST_ASSERT(strcmp(actual, expected) == 0, "unexpected output on a terminal");

  Fixture_done(&f);
  fclose(tty);
  close(master);
  return true;
}

/// A long line is cut to a window around the caret that fits the terminal, unless the terminal
/// is too narrow for the window and two ellipses. Skipped if no pseudo-terminal can be opened.
static void testTruncationOnTTY(void) {
  char line[102];
  for (int i = 0; i < 100; ++i)
    line[i] = (char)('0' + i % 10);
  line[100] = '\n';
  line[101] = '\0';

  // 30 columns leave 24 for the text between the ellipses, centered on the caret at column 50.
  if (!renderOnPty(
          30,
          false,
          line,
          50,
          "t.c:1:51: error: m\n"
          "...890123456789012345678901...\n"
          "               ^\n"))
    return;

  // 7 columns is the narrowest width that is truncated: one column between the ellipses.
  renderOnPty(
      7,
      false,
      line,
      50,
      "t.c:1:51: error: m\n"
      "...0...\n"
      "   ^\n");

  // 6 columns is too narrow for both ellipses, so the line is not truncated.
  char expected[512];
  snprintf(expected, sizeof(expected), "t.c:1:51: error: m\n%.100s\n%50s^\n", line, "");
  renderOnPty(6, false, line, 50, expected);

  // A terminal that does not report its width is not truncated to the default width.
  renderOnPty(0, false, line, 50, expected);
}

/// On a terminal, showColors colors the diagnostic. Skipped if no pseudo-terminal can be opened.
static void testColorsOnTTY(void) {
  renderOnPty(
      80,
      true,
      "int x;\n",
      4,
      "\033[1mt.c:1:5: \033[31merror: \033[0m\033[1mm\033[0m\n"
      "int x;\n"
      "\033[32m    ^\033[0m\n");
}

/// A UTF-8 multi-byte character takes one column, and truncation never splits it.
static void testMultiByte(void) {
  RenderFixture f;
  Fixture_init(&f, "\xC3\xA9X = 1;\n");
  SourceMgr_reportErrorWithRange(&f.sm, (SMRange){f.src, f.src + 3}, "m");
  SourceMgr_reportError(&f.sm, f.src + 2, "x");
  EXPECT_OUTPUT(
      &f,
      "t.c:1:1: error: m\n"
      "\xC3\xA9X = 1;\n"
      "^~\n"
      "t.c:1:3: error: x\n"
      "\xC3\xA9X = 1;\n"
      " ^\n",
      "a multi-byte character takes one column");
  Fixture_done(&f);

  // 20 two-byte characters, X, 20 more: 41 columns. 10 columns leave 4 for the text, centered on
  // the X at column 20.
  char line[128];
  size_t n = 0;
  for (int i = 0; i < 41; ++i) {
    if (i == 20) {
      line[n++] = 'X';
      continue;
    }
    line[n++] = '\xC3';
    line[n++] = '\xA9';
  }
  line[n++] = '\n';
  line[n] = '\0';
  renderOnPty(
      10,
      false,
      line,
      40,
      "t.c:1:41: error: m\n"
      "...\xC3\xA9\xC3\xA9X\xC3\xA9...\n"
      "     ^\n");
}

/// A location inside a multi-byte character is shown at the character, and a range ending inside
/// one includes it.
static void testInsideMultiByte(void) {
  RenderFixture f;
  Fixture_init(&f, "\xC3\xA9X \xE2\x82\xAC;\n");
  SourceMgr_reportError(&f.sm, f.src + 1, "a");
  SourceMgr_reportError(&f.sm, f.src + 6, "b");
  SourceMgr_reportErrorWithRange(&f.sm, (SMRange){f.src + 2, f.src + 5}, "c");
  EXPECT_OUTPUT(
      &f,
      "t.c:1:2: error: a\n"
      "\xC3\xA9X \xE2\x82\xAC;\n"
      "^\n"
      "t.c:1:7: error: b\n"
      "\xC3\xA9X \xE2\x82\xAC;\n"
      "   ^\n"
      "t.c:1:3: error: c\n"
      "\xC3\xA9X \xE2\x82\xAC;\n"
      " ^~~\n",
      "locations inside multi-byte characters");
  Fixture_done(&f);
}

/// Bytes 0xF8-0xFF are never valid UTF-8: they are shown as '?' and do not start a sequence, so
/// a continuation byte after one is a column of its own (as PPLex makes it a token of its own).
static void testInvalidLeadBytes(void) {
  RenderFixture f;
  Fixture_init(&f, "x = \xF8\x80;\n");
  SourceMgr_reportError(&f.sm, f.src + 5, "m");
  EXPECT_OUTPUT(
      &f,
      "t.c:1:6: error: m\n"
      "x = ??;\n"
      "     ^\n",
      "0xF8 is not a lead byte");
  Fixture_done(&f);
}

/// Malformed UTF-8: a continuation byte that does not continue a sequence is shown as '?'.
static void testStrayContinuationBytes(void) {
  RenderFixture f;
  Fixture_init(
      &f,
      "\x80\xBF\na\x80"
      "b\n\xC3\xA9\xA9"
      "c\n");
  SourceMgr_reportError(&f.sm, f.src, "alone");
  SourceMgr_reportError(&f.sm, f.src + 5, "after ascii");
  SourceMgr_reportError(&f.sm, f.src + 10, "extra");
  EXPECT_OUTPUT(
      &f,
      "t.c:1:1: error: alone\n"
      "??\n"
      "^\n"
      "t.c:2:3: error: after ascii\n"
      "a?b\n"
      "  ^\n"
      "t.c:3:4: error: extra\n"
      "\xC3\xA9?c\n"
      "  ^\n",
      "stray continuation bytes");
  Fixture_done(&f);
}

/// Control characters are shown as '?', one column each, so they cannot move the cursor.
static void testControlChars(void) {
  RenderFixture f;
  Fixture_init(&f, "a\bb\x1b[2J\x7f\r?c\n");
  SourceMgr_reportError(&f.sm, f.src + 2, "b");
  SourceMgr_reportError(&f.sm, strchr(f.src, 'c'), "c");
  EXPECT_OUTPUT(
      &f,
      "t.c:1:3: error: b\n"
      "a?b?[2J???c\n"
      "  ^\n"
      "t.c:1:11: error: c\n"
      "a?b?[2J???c\n"
      "          ^\n",
      "control characters");
  Fixture_done(&f);
}

/// The source of the macro expansion tests: a macro invoked from an argument of another.
static const char *const kMacroSource =
    "#define ADD(a, b)  (a + b)\n"
    "#define FOO(a)     ADD(a, \"\\xNN\")\n"
    ";FOO(\"\\xTT\")\n";

/// A diagnostic in a macro expansion is shown at the macro name in the source, followed by a note
/// at the definition.
static void testMacroExpansion(void) {
  RenderFixture f;
  Fixture_init(&f, kMacroSource);
  ExpansionWriter w;
  ExpansionWriter_init(&w, &f.sm, &f.st, 4096);
  FooLocs locs;
  ExpansionWriter_writeFoo(&w, &w, f.src, NULL, &locs);
  SMLoc nn2 = locs.nn2;

  SourceMgr_reportErrorWithRange(&f.sm, (SMRange){nn2 + 1, nn2 + 3}, "bad");
  EXPECT_OUTPUT(
      &f,
      "t.c:3:2: error: bad\n"
      ";FOO(\"\\xTT\")\n"
      " ^~~\n"
      "t.c:2:28: note: expanded from macro 'FOO'\n"
      "#define FOO(a)     ADD(a, \"\\xNN\")\n"
      "                           ^~\n",
      "a diagnostic in a macro expansion");
  ExpansionWriter_done(&w);
  Fixture_done(&f);
}

/// Report the error of testMacroExpansion() twice with a diagnostic limit of 1, the second time as
/// a warning promoted to an error if \p warning is true, and check how the second is rendered.
static void checkLimitNoteInMacroExpansion(bool warning) {
  RenderFixture f;
  Fixture_init(&f, kMacroSource);
  ExpansionWriter w;
  ExpansionWriter_init(&w, &f.sm, &f.st, 4096);
  FooLocs locs;
  ExpansionWriter_writeFoo(&w, &w, f.src, NULL, &locs);
  SMLoc nn2 = locs.nn2;
  DiagnosticOptions opts = *SourceMgr_getDiagnosticOptions(&f.sm);
  opts.maxDiagnostics = 1;
  SourceMgr_setDiagnosticOptions(&f.sm, &opts);
  SourceMgr_setWarningState(&f.sm, WARN_NONE, WARN_STATE_ERROR);

  SMRange range = {nn2 + 1, nn2 + 3};
  SourceMgr_reportErrorWithRange(&f.sm, range, "bad");
  size_t firstLength = strlen(Fixture_output(&f));
  if (warning)
    SourceMgr_reportWarningWithRange(&f.sm, range, WARN_NONE, "bad");
  else
    SourceMgr_reportErrorWithRange(&f.sm, range, "bad");
  const char *expected =
      "t.c:3:2: note: diagnostic limit reached\n"
      ";FOO(\"\\xTT\")\n"
      " ^\n";
  const char *second = Fixture_output(&f) + firstLength;
  if (strcmp(second, expected) != 0)
    printf("Expected:\n[%s]\nActual:\n[%s]\n", expected, second);
  TEST_ASSERT(strcmp(second, expected) == 0, "the limit note in a macro expansion");
  ExpansionWriter_done(&w);
  Fixture_done(&f);
}

/// The diagnostic limit note is shown at the macro name in the source, without notes.
static void testLimitNoteInMacroExpansion(void) {
  checkLimitNoteInMacroExpansion(false);
  checkLimitNoteInMacroExpansion(true);
}

/// A backtrace longer than the macro backtrace limit shows the skipping note without a location
/// prefix.
static void testBacktraceOverLimit(void) {
  // Each "#define Mi Mi+1" line is 14 bytes long, "#define M7 @" 13; the invocation is on line
  // 9.
  RenderFixture f;
  Fixture_init(
      &f,
      "#define M0 M1\n"
      "#define M1 M2\n"
      "#define M2 M3\n"
      "#define M3 M4\n"
      "#define M4 M5\n"
      "#define M5 M6\n"
      "#define M6 M7\n"
      "#define M7 @\n"
      "M0\n");
  ExpansionWriter w;
  ExpansionWriter_init(&w, &f.sm, &f.st, 4096);
  SMLoc invocation = f.src + 7 * 14 + 13;
  for (unsigned i = 0; i < 8; ++i) {
    char name[3] = {'M', (char)('0' + i), '\0'};
    char body[3] = {'M', (char)('1' + i), '\0'};
    ExpansionWriter_lineBegin(&w, name, invocation, invocation);
    invocation = ExpansionWriter_lineAdd(&w, i == 7 ? "@" : body, f.src + 14 * i + 11, false);
    ExpansionWriter_lineEnd(&w);
  }
  DiagnosticOptions opts = *SourceMgr_getDiagnosticOptions(&f.sm);
  opts.macroBacktraceLimit = 2;
  SourceMgr_setDiagnosticOptions(&f.sm, &opts);

  SourceMgr_reportError(&f.sm, invocation, "bad");
  EXPECT_OUTPUT(
      &f,
      "t.c:9:1: error: bad\n"
      "M0\n"
      "^~\n"
      "t.c:1:12: note: expanded from macro 'M0'\n"
      "#define M0 M1\n"
      "           ^\n"
      "note: (skipping 6 macro expansions)\n"
      "t.c:8:12: note: expanded from macro 'M7'\n"
      "#define M7 @\n"
      "           ^\n",
      "a backtrace over the limit");
  ExpansionWriter_done(&w);
  Fixture_done(&f);
}

/// A token made by an operator is shown with a note at the operator and one at its text.
static void testMadeToken(void) {
  RenderFixture f;
  Fixture_init(&f, kMacroSource);
  const char *line2 = strchr(f.src, '\n') + 1;
  const char *line3 = strchr(line2, '\n') + 1;
  // The operator of the first line is at line 2, column 20 of t.c.
  SMLoc sc = ExpansionWriter_addScratch(&f.sm, &f.st, line2 + 19);
  ExpansionWriter w;
  ExpansionWriter_init(&w, &f.sm, &f.st, 4096);
  // FOO invoked at line 3, column 2.
  ExpansionWriter_lineBegin(&w, "FOO", line3 + 1, line3 + 1);
  SMLoc m = ExpansionWriter_lineAdd(&w, "12zz", sc, false);
  ExpansionWriter_lineEnd(&w);

  SourceMgr_reportErrorWithRange(&f.sm, (SMRange){m, m + 3}, "bad");
  EXPECT_OUTPUT(
      &f,
      "t.c:3:2: error: bad\n"
      ";FOO(\"\\xTT\")\n"
      " ^~~\n"
      "t.c:2:20: note: expanded from macro 'FOO'\n"
      "#define FOO(a)     ADD(a, \"\\xNN\")\n"
      "                   ^\n"
      "<scratch space>:1:1: note: expanded from here\n"
      "12zz\n"
      "^~~\n",
      "a token made by an operator");
  ExpansionWriter_done(&w);
  Fixture_done(&f);
}

/// The text of a.c, which includes b.h on line 1.
static const char kChainA[] = "#include \"b.h\"\nint a;\n";
/// The text of b.h, which includes c.h on line 3.
static const char kChainB[] = "int b;\n\n#include \"c.h\"\n";
/// The text of c.h.
static const char kChainC[] = "int c;\n";

/// Initialize a fixture with \p a as a.c, b.h included from the header name of its #include, and
/// c.h, without source lines.
static void initChain(RenderFixture *f, const char *a) {
  Fixture_initNamed(f, a, "a.c");
  SourceBuffer *b = Fixture_addFile(f, kChainB, "b.h");
  SourceBuffer_setIncludeLoc(b, strstr(a, "#include") + 9);
  SourceBuffer *c = Fixture_addFile(f, kChainC, "c.h");
  SourceBuffer_setIncludeLoc(c, kChainB + 17);
  setOptions(f, true, false, true);
}

/// The include chain is printed before an error, warning or fatal error when the include
/// location differs from that of the previous one; notes neither print it nor change it.
static void testIncludeChain(void) {
  RenderFixture f;
  initChain(&f, kChainA);
  const char *a = kChainA + 19, *b = kChainB + 4, *c = kChainC + 4;
  SourceMgr_reportError(&f.sm, a, "in a");
  SourceMgr_reportError(&f.sm, b, "in b");
  SourceMgr_reportError(&f.sm, c, "in c");
  SourceMgr_reportError(&f.sm, c, "in c again");
  SourceMgr_reportError(&f.sm, a, "back in a");
  SourceMgr_reportError(&f.sm, c, "c after a");
  SourceMgr_reportNote(&f.sm, a, "a note in a");
  SourceMgr_reportError(&f.sm, c, "c after the note");
  SourceMgr_reportError(&f.sm, b, "back in b");
  SourceMgr_reportWarning(&f.sm, c, WARN_NONE, "warning in c");
  // Last: nothing is reported after a fatal error.
  SourceMgr_reportFatal(&f.sm, b, "fatal in b");
  EXPECT_OUTPUT(
      &f,
      "a.c:2:5: error: in a\n"
      "In file included from a.c:1:\n"
      "b.h:1:5: error: in b\n"
      "In file included from a.c:1:\n"
      "In file included from b.h:3:\n"
      "c.h:1:5: error: in c\n"
      "c.h:1:5: error: in c again\n"
      "a.c:2:5: error: back in a\n"
      "In file included from a.c:1:\n"
      "In file included from b.h:3:\n"
      "c.h:1:5: error: c after a\n"
      "a.c:2:5: note: a note in a\n"
      "c.h:1:5: error: c after the note\n"
      "In file included from a.c:1:\n"
      "b.h:1:5: error: back in b\n"
      "In file included from a.c:1:\n"
      "In file included from b.h:3:\n"
      "c.h:1:5: warning: warning in c\n"
      "In file included from a.c:1:\n"
      "b.h:1:5: fatal error: fatal in b\n",
      "include chain");
  Fixture_done(&f);
}

/// Check that the next write() to the other end of a pair of datagram sockets wrote \p expected, or
/// that there was none if it is empty.
static void expectWrite(int fd, const char *expected, const char *message) {
  char actual[1024];
  ssize_t n = recv(fd, actual, sizeof(actual) - 1, MSG_DONTWAIT);
  actual[n > 0 ? n : 0] = '\0';
  if (strcmp(actual, expected) != 0)
    printf("Expected:\n[%s]\nActual:\n[%s]\n", expected, actual);
  TEST_ASSERT(strcmp(actual, expected) == 0, message);
}

/// A diagnostic is written at once, with its include chain, source line and notes, also to a
/// stream without a buffer, as stderr is; and before the reporting function returns.
static void testOneWritePerDiagnostic(void) {
  int fds[2];
  TEST_ASSERT(socketpair(AF_UNIX, SOCK_DGRAM, 0, fds) == 0, "Failed to create the sockets");
  FILE *stream = fdopen(fds[1], "w");
  TEST_ASSERT(stream != NULL, "Failed to open the socket as a stream");
  setvbuf(stream, NULL, _IONBF, 0);
  RenderFixture f;
  initChain(&f, kChainA);
  SourceMgr_setDiagnosticStream(&f.sm, stream);
  DiagnosticOptions opts = *SourceMgr_getDiagnosticOptions(&f.sm);
  opts.showSourceLine = opts.showCarets = true;
  opts.maxDiagnostics = 2;
  SourceMgr_setDiagnosticOptions(&f.sm, &opts);

  DiagnosticInfo second = {.kind = DIAG_KIND_NOTE, .message = "n2", .primaryLoc = kChainB + 4};
  DiagnosticInfo first = {.kind = DIAG_KIND_NOTE, .message = "n1"};
  DiagnosticInfo_addNote(&first, &second);
  DiagnosticInfo info = {
      .kind = DIAG_KIND_ERROR,
      .message = "e",
      .primaryLoc = kChainC + 4,
      .primaryRange = {kChainC, kChainC + 5}};
  DiagnosticInfo_addSecondaryLoc(&info, kChainA + 19, "s");
  DiagnosticInfo_addNote(&info, &first);

  SourceMgr_reportDiagnostic(&f.sm, &info);
  expectWrite(
      fds[0],
      "In file included from a.c:1:\n"
      "In file included from b.h:3:\n"
      "c.h:1:5: error: e\n"
      "int c;\n"
      "~~~~^\n"
      "a.c:2:5: note: s\n"
      "int a;\n"
      "    ^\n"
      "note: n1\n"
      "b.h:1:5: note: n2\n"
      "int b;\n"
      "    ^\n",
      "the first write");
  SourceMgr_reportWarning(&f.sm, NULL, WARN_NONE, "w");
  expectWrite(fds[0], "<unknown>: warning: w\n", "the second write");
  SourceMgr_reportError(&f.sm, NULL, "over the limit");
  expectWrite(fds[0], "note: diagnostic limit reached\n", "the note about the limit");
  SourceMgr_reportError(&f.sm, NULL, "dropped");
  expectWrite(fds[0], "", "nothing else is written");

  Fixture_done(&f);
  fclose(stream);
  close(fds[0]);
}

/// The include chain shows the presumed file name and line, and no line without line numbers.
static void testIncludeChainPresumed(void) {
  static const char kLineA[] = "#line 100 \"x.c\"\n#include \"b.h\"\n";
  RenderFixture f;
  initChain(&f, kLineA);
  SourceBuffer_appendLogicalLineMapping(
      SourceMgr_getBuffer(&f.sm, 0),
      kLineA + 16,
      100,
      StringTable_getString(&f.st, StringRef_fromCString("x.c")));
  SourceMgr_reportError(&f.sm, kChainC + 4, "in c");
  EXPECT_OUTPUT(
      &f,
      "In file included from x.c:100:\n"
      "In file included from b.h:3:\n"
      "c.h:1:5: error: in c\n",
      "presumed include locations");
  Fixture_done(&f);

  initChain(&f, kChainA);
  setOptions(&f, false, false, true);
  SourceMgr_reportError(&f.sm, kChainC + 4, "in c");
  EXPECT_OUTPUT(
      &f,
      "In file included from a.c:\n"
      "In file included from b.h:\n"
      "c.h: error: in c\n",
      "include chain without line numbers");
  Fixture_done(&f);
}

/// Lex the buffer of \p f from its beginning, with PPLex_startBuffer(), up to the first token
/// that starts with \p ch.
///
/// \param f The fixture
/// \param lex An initialized lexer with no active buffer; the buffer is left active in it
/// \param ch The first character of the token to find
/// \return the location of the token.
static SMLoc lexToToken(RenderFixture *f, PPLex *lex, char ch) {
  PPLex_startBuffer(lex, SourceMgr_getBuffer(&f->sm, 0));
  for (;;) {
    PPLex_next(lex);
    TEST_ASSERT(lex->tok.kind != TOK_EOF, "the token should be found");
    if (*lex->tok.range.start == ch)
      return lex->tok.range.start;
  }
}

/// Report an error with the message "m" at the first token of the buffer of \p f that starts with
/// \p ch, found by lexing the buffer, and check that \p expected is rendered.
///
/// \param f The fixture
/// \param ch The first character of the token
/// \param expected The expected rendering
/// \param message Description of the check
static void checkLexedError(RenderFixture *f, char ch, const char *expected, const char *message) {
  PPLex lex;
  PPLex_init(&lex, &f->alloc, &f->sm, &f->st);
  SourceMgr_reportError(&f->sm, lexToToken(f, &lex, ch), "m");
  EXPECT_OUTPUT(f, expected, message);
  PPLex_stopBuffer(&lex);
  PPLex_done(&lex);
}

/// A byte-order mark at the start of a file is left out of the source line, and takes no display
/// column, also when the line is read from a continuation buffer; the column after "line:" still
/// counts it. Anywhere else, or in a buffer of text made by an operator, it is shown.
static void testByteOrderMark(void) {
  RenderFixture f;
  Fixture_init(&f, BOM "int x = @;\n");
  SourceMgr_reportError(&f.sm, strchr(f.src, '@'), "m");
  EXPECT_OUTPUT(
      &f,
      "t.c:1:12: error: m\n"
      "int x = @;\n"
      "        ^\n",
      "the mark is left out of the first line");
  Fixture_done(&f);

  // A location in the mark is shown at the start of the line.
  Fixture_init(&f, BOM "int x;\n");
  SourceMgr_reportError(&f.sm, f.src + 1, "m");
  EXPECT_OUTPUT(
      &f,
      "t.c:1:2: error: m\n"
      "int x;\n"
      "^\n",
      "a location in the mark");
  Fixture_done(&f);

  // A range on the first line.
  Fixture_init(&f, BOM "int x = @;\n");
  SourceMgr_reportErrorWithRange(&f.sm, (SMRange){f.src + 7, f.src + 12}, "m");
  EXPECT_OUTPUT(
      &f,
      "t.c:1:8: error: m\n"
      "int x = @;\n"
      "    ^~~~~\n",
      "a range on the first line");
  Fixture_done(&f);

  // A range that starts at the first byte of the mark covers the mark and "int".
  Fixture_init(&f, BOM "int x;\n");
  SourceMgr_reportErrorWithRange(&f.sm, (SMRange){f.src, f.src + 6}, "m");
  EXPECT_OUTPUT(
      &f,
      "t.c:1:1: error: m\n"
      "int x;\n"
      "^~~\n",
      "a range that starts in the mark");
  Fixture_done(&f);

  // The @ is in the continuation buffer, on its second line.
  Fixture_init(&f, BOM "int \\\nx = @;\n");
  checkLexedError(
      &f,
      '@',
      "t.c:2:5: error: m\n"
      "x = @;\n"
      "    ^\n",
      "the second line of a continuation buffer");
  Fixture_done(&f);

  // The a is on the first line of the continuation buffer.
  Fixture_init(&f, BOM "a\\\n@\n");
  checkLexedError(
      &f,
      'a',
      "t.c:1:4: error: m\n"
      "a\n"
      "^\n",
      "the mark is left out of the first line of a continuation buffer");
  Fixture_done(&f);

  Fixture_init(&f, "a\n" BOM "@\n");
  SourceMgr_reportError(&f.sm, strchr(f.src, '@'), "m");
  EXPECT_OUTPUT(
      &f,
      "t.c:2:4: error: m\n" BOM
      "@\n"
      " ^\n",
      "a mark after the first line is shown");
  Fixture_done(&f);

  // The b is on the first line of a continuation buffer of the second line.
  Fixture_init(&f, "a\n" BOM "b\\\n@\n");
  checkLexedError(
      &f,
      'b',
      "t.c:2:4: error: m\n" BOM
      "b\n"
      " ^\n",
      "a mark at the start of a later continuation buffer is shown");
  Fixture_done(&f);

  // A mark at the start of the second line is shown, with or without an empty spliced line before
  // it, though the empty first line of the continuation buffer starts where the second one does.
  static const char *const kMarkOnSecondLine[] = {"\n" BOM "\"bad\n", "\\\n" BOM "\"bad\n"};
  for (size_t i = 0; i < sizeof(kMarkOnSecondLine) / sizeof(kMarkOnSecondLine[0]); ++i) {
    Fixture_init(&f, kMarkOnSecondLine[i]);
    PPLex lex;
    PPLex_init(&lex, &f.alloc, &f.sm, &f.st);
    lexToToken(&f, &lex, '"');
    EXPECT_OUTPUT(
        &f,
        "t.c:2:8: error: unterminated string literal\n" BOM
        "\"bad\n"
        "     ^\n",
        "a mark at the start of the second line is shown");
    PPLex_stopBuffer(&lex);
    PPLex_done(&lex);
    Fixture_done(&f);
  }

  // The first mark is skipped and left out of the first line; the second, at the start of the
  // second line of the same continuation buffer, is a token and is shown.
  Fixture_init(&f, BOM "\\\n" BOM "x\n");
  checkLexedError(
      &f,
      '\xEF',
      "t.c:2:1: error: m\n" BOM
      "x\n"
      "^\n",
      "a mark at the start of a spliced second line is shown");
  Fixture_done(&f);

  // A location at the start of the continuation buffer is in the first mark, on the first line.
  Fixture_init(&f, BOM "\\\n" BOM "x\n");
  {
    PPLex lex;
    PPLex_init(&lex, &f.alloc, &f.sm, &f.st);
    SMLoc tok = lexToToken(&f, &lex, '\xEF');
    BufferID id = SourceMgr_findBufferContainingLoc(&f.sm, tok);
    SourceMgr_reportError(&f.sm, BufferZ_getStart(&SourceMgr_getBuffer(&f.sm, id)->buffer), "m");
    EXPECT_OUTPUT(
        &f,
        "t.c:1:1: error: m\n"
        "\n"
        "^\n",
        "the first mark is left out of the first line of a continuation buffer");
    PPLex_stopBuffer(&lex);
    PPLex_done(&lex);
  }
  Fixture_done(&f);

  // A buffer whose first line has an operator location holds text made by an operator, here the
  // text of a predefined macro.
  Fixture_init(&f, BOM "@\n");
  SourceBuffer_addOperatorLoc(SourceMgr_getBuffer(&f.sm, 0), f.src);
  SourceMgr_reportError(&f.sm, f.src + 3, "m");
  EXPECT_OUTPUT(
      &f,
      "t.c:1:4: error: m\n" BOM
      "@\n"
      " ^\n",
      "a mark in text made by an operator is shown");
  Fixture_done(&f);
}

int test_diagnostic_render_main(void) {
  printf("Running diagnostic rendering tests...\n");

  testRange();
  testMultiLineRange();
  testTabs();
  testNoLineNumbers();
  testNoSourceLine();
  testNoLocation();
  testLocationPastLineEnd();
  testSecondaryLocsAndNotes();
  testNoTruncationWhenNotTTY();
  testTruncationOnTTY();
  testColorsOnTTY();
  testMultiByte();
  testControlChars();
  testStrayContinuationBytes();
  testInsideMultiByte();
  testInvalidLeadBytes();
  testMacroExpansion();
  testLimitNoteInMacroExpansion();
  testBacktraceOverLimit();
  testMadeToken();
  testIncludeChain();
  testOneWritePerDiagnostic();
  testIncludeChainPresumed();
  testByteOrderMark();

  TEST_PASS();
  return 0;
}
