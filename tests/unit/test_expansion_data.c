/// \file test_expansion_data.c
/// Tests for the data a SourceBuffer records for macro expansions: the expansion lines with their
/// origin entries, and the operator locations of lines.

#include "test_common.h"

#include "BufferZ.h"
#include "BumpAlloc.h"
#include "CompilerSupport.h"
#include "SourceBuffer.h"
#include "StringRef.h"
#include "StringTable.h"

#include <stdio.h>
#include <string.h>

/// Build the expansion data used by the expansion tests on \p sb, a view of
/// "ab cd\nx z\n    ".
static void buildExpansions(
    SourceBuffer *sb,
    const char *text,
    const char *src,
    UniqString *nameM,
    UniqString *nameN) {
  SourceBuffer_enableExpansions(sb);
  SourceBuffer_addExpansion(sb, nameM, src + 9, src + 9);
  SourceBuffer_addOriginEntry(sb, text + 0, 2, src + 0, false); // "ab", then unmapped " "
  SourceBuffer_addOriginEntry(sb, text + 3, 2, src + 5, true); // "cd"
  SourceBuffer_addExpansion(sb, nameN, src + 8, src + 8);
  SourceBuffer_addOriginEntry(sb, text + 6, 3, src + 2, false); // white space inside the length
}

/// Check one result of SourceBuffer_getExpansionInfo(), including the bounds \p line of the
/// expansion line.
static void checkExpansion(
    const SourceBuffer *sb,
    SMLoc loc,
    UniqString *name,
    SMLoc invocation,
    SMLoc origin,
    bool isArgument,
    SMRange line,
    const char *message) {
  SourceExpansionInfo info;
  TEST_ASSERT(SourceBuffer_getExpansionInfo(sb, loc, &info), message);
  TEST_ASSERT(info.line.start == line.start && info.line.end == line.end, message);
  TEST_ASSERT(info.macroName == name, message);
  TEST_ASSERT(info.invocationLoc == invocation, message);
  TEST_ASSERT(info.originLoc == origin, message);
  TEST_ASSERT(info.isArgument == isArgument, message);
}

/// Test recording expansions and mapping locations in them back to their origins.
static void test_expansion_data(void) {
  printf("Testing expansion data...\n");

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *nameM = StringTable_getString(&st, StringRef_fromCString("M"));
  UniqString *nameN = StringTable_getString(&st, StringRef_fromCString("N"));

  char text[] = "ab cd\nx z\n    ";
  const char src[] = "0123456789";
  BufferZ buffer;
  BufferZ_init(&buffer, text, text + sizeof(text) - 1, NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 3, "Three lines, the last unused");

  SourceExpansionInfo info;
  TEST_ASSERT(!SourceBuffer_hasExpansions(&sb), "No expansion data at first");
  TEST_ASSERT(!SourceBuffer_getExpansionInfo(&sb, text, &info), "No data, no info");
  TEST_ASSERT(SourceBuffer_getOriginEntryCount(&sb) == 0, "No data, no entries");

  char emptyText[] = "e\n";
  BufferZ emptyBuffer;
  BufferZ_init(&emptyBuffer, emptyText, emptyText + sizeof(emptyText) - 1, NULL, NULL);
  SourceBuffer empty;
  SourceBuffer_init(&empty, &emptyBuffer, NULL, NULL);
  SourceBuffer_enableExpansions(&empty);
  TEST_ASSERT(SourceBuffer_getOriginEntryCount(&empty) == 0, "Expansion data without entries");
  SourceBuffer_done(&empty);

  buildExpansions(&sb, text, src, nameM, nameN);
  TEST_ASSERT(SourceBuffer_hasExpansions(&sb), "Expansion data after enabling");
  TEST_ASSERT(SourceBuffer_getOriginEntryCount(&sb) == 3, "Three entries");

  const char *inv0 = src + 9;
  const char *inv1 = src + 8;
  SMRange line0 = {text, text + 5}; // "ab cd"
  SMRange line1 = {text + 6, text + 9}; // "x z"
  checkExpansion(&sb, text + 0, nameM, inv0, src + 0, false, line0, "text + 0");
  checkExpansion(&sb, text + 1, nameM, inv0, src + 1, false, line0, "text + 1");
  checkExpansion(&sb, text + 2, nameM, inv0, src + 2, false, line0, "text + 2: end of ab");
  checkExpansion(&sb, text + 3, nameM, inv0, src + 5, true, line0, "text + 3");
  checkExpansion(&sb, text + 4, nameM, inv0, src + 6, true, line0, "text + 4");
  checkExpansion(&sb, text + 5, nameM, inv0, src + 7, true, line0, "text + 5: the new-line");
  checkExpansion(&sb, text + 6, nameN, inv1, src + 2, false, line1, "text + 6");
  checkExpansion(&sb, text + 7, nameN, inv1, src + 3, false, line1, "text + 7: white space");
  checkExpansion(&sb, text + 8, nameN, inv1, src + 4, false, line1, "text + 8");
  checkExpansion(&sb, text + 9, nameN, inv1, src + 5, false, line1, "text + 9: the new-line");
  TEST_ASSERT(!SourceBuffer_getExpansionInfo(&sb, text + 10, &info), "Unused line");
  TEST_ASSERT(!SourceBuffer_getExpansionInfo(&sb, text + sizeof(text) - 1, &info), "End of buffer");
  TEST_ASSERT(!SourceBuffer_getExpansionInfo(&sb, NULL, &info), "NULL location");
  TEST_ASSERT(!SourceBuffer_getExpansionInfo(&sb, src + 1, &info), "Foreign location");

#ifndef NDEBUG
  TEST_ASSERT_ABORTS_WITH(
      SourceBuffer_addOriginEntry(&sb, text + 6, 1, src, false),
      "must start after the previous entry",
      "An entry cannot start at or before the previous one");
  TEST_ASSERT_ABORTS_WITH(
      SourceBuffer_addOriginEntry(&sb, text + 3, 1, src, false),
      "must be in the line of the last expansion",
      "An entry must be in the line of the last expansion");
  SourceBuffer_addExpansion(&sb, nameM, inv0, inv0); // Line 2: the last one.
  TEST_ASSERT_ABORTS_WITH(
      SourceBuffer_addExpansion(&sb, nameM, inv0, inv0),
      "every line already has an expansion",
      "Every line already has an expansion");
#endif

  SourceBuffer_done(&sb);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Expansion data\n");
}

/// Test that expansion data moves with the buffer.
static void test_expansion_data_move(void) {
  printf("Testing moving expansion data...\n");

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *nameM = StringTable_getString(&st, StringRef_fromCString("M"));
  UniqString *nameN = StringTable_getString(&st, StringRef_fromCString("N"));

  char text[] = "ab cd\nx z\n    ";
  const char src[] = "0123456789";
  BufferZ buffer;
  BufferZ_init(&buffer, text, text + sizeof(text) - 1, NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  buildExpansions(&sb, text, src, nameM, nameN);

  SourceBuffer dest;
  SourceBuffer_moveInit(&dest, &sb);
  SMRange line0 = {text, text + 5};
  TEST_ASSERT(SourceBuffer_hasExpansions(&dest), "The destination has the data");
  TEST_ASSERT(!SourceBuffer_hasExpansions(&sb), "The source has none");
  checkExpansion(&dest, text + 3, nameM, src + 9, src + 5, true, line0, "Mapping after the move");

  SourceBuffer_done(&sb);
  SourceBuffer_done(&sb);
  SourceBuffer_done(&dest);
  SourceBuffer_done(&dest);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Moving expansion data\n");
}

/// Test that a buffer keeps its data after SourceBuffer_shrinkToFit(), and can still grow.
static void test_expansion_shrink(void) {
  printf("Testing shrinking expansion data...\n");

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *nameM = StringTable_getString(&st, StringRef_fromCString("M"));
  UniqString *nameN = StringTable_getString(&st, StringRef_fromCString("N"));

  char text[] = "ab cd\nx z\n    ";
  const char src[] = "0123456789";
  BufferZ buffer;
  BufferZ_init(&buffer, text, text + sizeof(text) - 1, NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  buildExpansions(&sb, text, src, nameM, nameN);

  SourceBuffer_shrinkToFit(&sb);
  TEST_ASSERT(
      sb.physicalLines_.capacity == sb.physicalLines_.size ||
          sb.physicalLines_.data == sb.physicalLinesInlineStorage_,
      "No spare line pointers on the heap");
  SMRange line0 = {text, text + 5};
  SMRange line1 = {text + 6, text + 9};
  checkExpansion(&sb, text + 3, nameM, src + 9, src + 5, true, line0, "Line 0 after shrinking");
  checkExpansion(&sb, text + 7, nameN, src + 8, src + 3, false, line1, "Line 1 after shrinking");

  // The last line can still be added.
  SourceBuffer_addExpansion(&sb, nameM, src + 1, src + 1);
  SourceBuffer_addOriginEntry(&sb, text + 10, 2, src + 7, false);
  SMRange line2 = {text + 10, text + 14};
  checkExpansion(&sb, text + 11, nameM, src + 1, src + 8, false, line2, "A line added after");

  SourceBuffer_done(&sb);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Shrinking expansion data\n");
}

/// Test the limit on the offset into an entry, and a line that has no origin entry.
static void test_expansion_limits(void) {
  printf("Testing expansion limits...\n");

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *nameM = StringTable_getString(&st, StringRef_fromCString("M"));

  char text[] = "abcd\nef\n  ";
  const char src[] = "0123456789";
  BufferZ buffer;
  BufferZ_init(&buffer, text, text + sizeof(text) - 1, NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  SourceBuffer_enableExpansions(&sb);
  SourceBuffer_addExpansion(&sb, nameM, src, src);
  SourceBuffer_addOriginEntry(&sb, text, 1, src + 4, false);
  SourceBuffer_addExpansion(&sb, nameM, src, src); // No entries on this line.

  SMRange line0 = {text, text + 4}; // "abcd"

  // The offset into the entry stops at its length: "bcd" and the new-line all map to the end.
  checkExpansion(&sb, text + 1, nameM, src, src + 5, false, line0, "text + 1");
  checkExpansion(&sb, text + 3, nameM, src, src + 5, false, line0, "text + 3");
  checkExpansion(&sb, text + 4, nameM, src, src + 5, false, line0, "text + 4");

  // The entry of line 0 does not apply to line 1.
  SourceExpansionInfo info;
  TEST_ASSERT(!SourceBuffer_getExpansionInfo(&sb, text + 5, &info), "Line without entries");

  SourceBuffer_done(&sb);
  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Expansion limits\n");
}

/// Test the bounds of an expansion line that is the last physical line of its buffer, with and
/// without a new-line at the end of the buffer.
static void test_expansion_last_line(void) {
  printf("Testing the bounds of the last expansion line...\n");

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *nameM = StringTable_getString(&st, StringRef_fromCString("M"));
  const char src[] = "0123456789";

  char full[] = "ab\ncd\n";
  char partial[] = "ab\ncd";
  char *texts[] = {full, partial};
  size_t sizes[] = {sizeof(full) - 1, sizeof(partial) - 1};
  for (unsigned i = 0; i < 2; ++i) {
    char *text = texts[i];
    BufferZ buffer;
    BufferZ_init(&buffer, text, text + sizes[i], NULL, NULL);
    SourceBuffer sb;
    SourceBuffer_init(&sb, &buffer, NULL, NULL);
    TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 2, "Two lines");
    SourceBuffer_enableExpansions(&sb);
    SourceBuffer_addExpansion(&sb, nameM, src, src);
    SourceBuffer_addOriginEntry(&sb, text, 2, src, false);
    SourceBuffer_addExpansion(&sb, nameM, src, src);
    SourceBuffer_addOriginEntry(&sb, text + 3, 2, src + 3, false);

    SMRange line0 = {text, text + 2};
    SMRange line1 = {text + 3, text + 5}; // Without the new-line, if there is one.
    checkExpansion(&sb, text + 1, nameM, src, src + 1, false, line0, "First line");
    checkExpansion(&sb, text + 4, nameM, src, src + 4, false, line1, "Last line");
    SourceBuffer_done(&sb);
  }

  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Bounds of the last expansion line\n");
}

/// The most expansion lines of a buffer of test_expansion_ends().
#define END_TEST_MAX_LINES 10

/// What test_expansion_ends() records for each line of a buffer, and expects back.
typedef struct EndTestLines {
  /// The number of lines with an expansion; the lines after them have none.
  size_t count;
  /// The invocation location of each line.
  SMLoc inv[END_TEST_MAX_LINES];
  /// The invocation end of each line.
  SMLoc end[END_TEST_MAX_LINES];
  /// The origin of the single entry of each line.
  SMLoc origin[END_TEST_MAX_LINES];
} EndTestLines;

/// Make \p sb an expansion buffer and record the expansions of \p lines in it, each line with one
/// origin entry of length 1 at its start.
static void addEndTestLines(SourceBuffer *sb, UniqString *name, const EndTestLines *lines) {
  SourceBuffer_enableExpansions(sb);
  for (size_t i = 0; i < lines->count; ++i) {
    SourceBuffer_addExpansion(sb, name, lines->inv[i], lines->end[i]);
    SourceBuffer_addOriginEntry(
        sb, SourceBuffer_getPhysicalLineStart(sb, i), 1, lines->origin[i], false);
  }
}

/// Check the invocation end of the lines \p order (0-based line numbers, \p n of them) of \p sb,
/// each looked up from the second byte of its line, and that SourceBuffer_getExpansionInfo() still
/// gives the invocation and the origin there.
static void checkEnds(
    const SourceBuffer *sb,
    UniqString *name,
    const EndTestLines *lines,
    const size_t *order,
    size_t n,
    const char *message) {
  for (size_t k = 0; k < n; ++k) {
    size_t i = order[k];
    SMLoc loc = SourceBuffer_getPhysicalLineStart(sb, i) + 1;
    if (SourceBuffer_getExpansionEnd(sb, loc) != lines->end[i]) {
      printf("  %s: line %zu\n", message, i);
      TEST_FAIL("unexpected invocation end");
    }
    SourceExpansionInfo info;
    TEST_ASSERT(SourceBuffer_getExpansionInfo(sb, loc, &info), message);
    TEST_ASSERT(info.macroName == name, message);
    TEST_ASSERT(info.invocationLoc == lines->inv[i], message);
    TEST_ASSERT(info.originLoc == lines->origin[i] + 1, message);
    TEST_ASSERT(!info.isArgument, message);
  }
}

/// Check the lines \p order of \p sb with checkEnds(), then again after shrinking the buffer and
/// after moving it. Finalizes \p sb.
static void checkEndsShrinkMove(
    SourceBuffer *sb,
    UniqString *name,
    const EndTestLines *lines,
    const size_t *order,
    size_t n) {
  checkEnds(sb, name, lines, order, n, "as recorded");
  SourceBuffer_shrinkToFit(sb);
  checkEnds(sb, name, lines, order, n, "after shrinking");
  SourceBuffer dest;
  SourceBuffer_moveInit(&dest, sb);
  checkEnds(&dest, name, lines, order, n, "after moving");
  TEST_ASSERT(SourceBuffer_getExpansionEnd(sb, BufferZ_getStart(&dest.buffer)) == NULL, "moved");
  SourceBuffer_done(&dest);
  SourceBuffer_done(sb);
}

/// A location made from an integer, far from any object. Such locations are only stored in the
/// expansion data and returned by it, never dereferenced: two locations 4 GiB apart cannot both
/// point into one test buffer.
#define FAR_LOC(n) ((SMLoc)((uintptr_t)0x1000 + (uintptr_t)(n)))

/// Test recording the end of each invocation and looking it up.
static void test_expansion_ends(void) {
  printf("Testing invocation ends...\n");

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable st;
  StringTable_init(&st, &alloc);
  UniqString *name = StringTable_getString(&st, StringRef_fromCString("M"));
  const char src[] = "0123456789";
  const char other[] = "abcdefghij";
  // The two buffers in address order, for an end in another buffer after and before.
  const char *lo = (uintptr_t)src < (uintptr_t)other ? src : other;
  const char *hi = lo == src ? other : src;

  char text[] = "a1\nb2\nc3\nd4\ne5\nf6\ng7\nh8\n  ";
  BufferZ buffer;
  BufferZ_init(&buffer, text, text + sizeof(text) - 1, NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 9, "Nine lines");
  TEST_ASSERT(SourceBuffer_getExpansionEnd(&sb, text) == NULL, "Not an expansion buffer");

  EndTestLines lines = {.count = 8};
  // 0: the end is the invocation itself (an object-like macro).
  lines.inv[0] = src + 1;
  lines.end[0] = src + 1;
  // 1: 5 bytes after it.
  lines.inv[1] = src + 1;
  lines.end[1] = src + 6;
  // 2: the largest difference stored inline.
  lines.inv[2] = FAR_LOC(0);
  lines.end[2] = FAR_LOC(0xFFFFFFFEu);
  // 3: the smallest difference that goes to the side table.
  lines.inv[3] = FAR_LOC(0);
  lines.end[3] = FAR_LOC(0xFFFFFFFFu);
  // 4: one byte before the invocation: the side table.
  lines.inv[4] = src + 5;
  lines.end[4] = src + 4;
  // 5 and 6: in another buffer, after and before the invocation.
  lines.inv[5] = lo + 1;
  lines.end[5] = hi + 3;
  lines.inv[6] = hi + 3;
  lines.end[6] = lo + 1;
  // 7: the same as 1, after the lines that use the side table.
  lines.inv[7] = src + 1;
  lines.end[7] = src + 6;
  for (size_t i = 0; i < lines.count; ++i)
    lines.origin[i] = src + i;
  addEndTestLines(&sb, name, &lines);

  TEST_ASSERT(SourceBuffer_getExpansionEnd(&sb, text + 24) == NULL, "A line without an expansion");
  TEST_ASSERT(SourceBuffer_getExpansionEnd(&sb, src + 1) == NULL, "A location outside the buffer");
  TEST_ASSERT(SourceBuffer_getExpansionEnd(&sb, NULL) == NULL, "NULL");
  // The new-line belongs to the line.
  TEST_ASSERT(SourceBuffer_getExpansionEnd(&sb, text + 5) == src + 6, "The new-line of line 1");
  static const size_t kAll[] = {0, 1, 2, 3, 4, 5, 6, 7};
  checkEndsShrinkMove(&sb, name, &lines, kAll, COUNT_OF(kAll));

  // Ten lines, of which the third, fourth and ninth use the side table, looked up in any order.
  char text10[] = "a1\nb2\nc3\nd4\ne5\nf6\ng7\nh8\ni9\nj0\n";
  BufferZ_init(&buffer, text10, text10 + sizeof(text10) - 1, NULL, NULL);
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 10, "Ten lines");
  EndTestLines lines10 = {.count = 10};
  for (size_t i = 0; i < lines10.count; ++i) {
    lines10.inv[i] = src + i;
    lines10.end[i] = src + i + 1;
    lines10.origin[i] = other + i;
  }
  lines10.end[2] = src; // Before the invocation.
  // Before it: in the side table whatever the width of a pointer.
  lines10.inv[3] = FAR_LOC(5);
  lines10.end[3] = FAR_LOC(2);
  lines10.end[8] = src; // Before the invocation.
  addEndTestLines(&sb, name, &lines10);
  static const size_t kOrder[] = {8, 2, 3, 0, 9};
  checkEndsShrinkMove(&sb, name, &lines10, kOrder, COUNT_OF(kOrder));

  StringTable_done(&st);
  BumpAlloc_done(&alloc);

  printf("  ✓ Invocation ends\n");
}

/// Check the operator locations of the three lines of the buffer of test_operator_locs().
///
/// \param op0 The operator location expected for the first line
/// \param op2 The operator location expected for the third line
static void checkOperatorLocs(
    const SourceBuffer *sb,
    const char *text,
    const char *src,
    SMLoc op0,
    SMLoc op2,
    const char *message) {
  TEST_ASSERT(SourceBuffer_getOperatorLoc(sb, text + 0) == op0, message);
  TEST_ASSERT(SourceBuffer_getOperatorLoc(sb, text + 3) == op0, message);
  TEST_ASSERT(SourceBuffer_getOperatorLoc(sb, text + 4) == op0, message); // The new-line.
  TEST_ASSERT(SourceBuffer_getOperatorLoc(sb, text + 5) == NULL, message); // Recorded as NULL.
  TEST_ASSERT(SourceBuffer_getOperatorLoc(sb, text + 7) == NULL, message);
  TEST_ASSERT(SourceBuffer_getOperatorLoc(sb, text + 8) == op2, message);
  TEST_ASSERT(SourceBuffer_getOperatorLoc(sb, text + 10) == op2, message);
  TEST_ASSERT(SourceBuffer_getOperatorLoc(sb, NULL) == NULL, message);
  TEST_ASSERT(SourceBuffer_getOperatorLoc(sb, src + 1) == NULL, message);
}

/// Test recording the operator locations of lines, and moving and freeing them.
static void test_operator_locs(void) {
  printf("Testing operator locations...\n");

  char text[] = "12zz\nab\ncd\n";
  const char src[] = "0123456789";
  BufferZ buffer;
  BufferZ_init(&buffer, text, text + sizeof(text) - 1, NULL, NULL);
  SourceBuffer sb;
  SourceBuffer_init(&sb, &buffer, NULL, NULL);
  TEST_ASSERT(SourceBuffer_getPhysicalLineCount(&sb) == 3, "Three lines");

  TEST_ASSERT(SourceBuffer_getOperatorLoc(&sb, text) == NULL, "Nothing added yet");
  SourceBuffer_addOperatorLoc(&sb, src + 3);
  SourceBuffer_addOperatorLoc(&sb, NULL);
  checkOperatorLocs(&sb, text, src, src + 3, NULL, "Two lines recorded");
  SourceBuffer_shrinkToFit(&sb);
  checkOperatorLocs(&sb, text, src, src + 3, NULL, "After shrinking");

#ifndef NDEBUG
  SourceBuffer_addOperatorLoc(&sb, src + 4);
  checkOperatorLocs(&sb, text, src, src + 3, src + 4, "Three lines recorded");
  TEST_ASSERT_ABORTS_WITH(
      SourceBuffer_addOperatorLoc(&sb, src + 5),
      "every line already has an operator location",
      "Every line already has an operator location");
  SMLoc op2 = src + 4;
#else
  SMLoc op2 = NULL;
#endif

  SourceBuffer dest;
  SourceBuffer_moveInit(&dest, &sb);
  checkOperatorLocs(&dest, text, src, src + 3, op2, "The destination after the move");
  checkOperatorLocs(&sb, text, src, NULL, NULL, "The source after the move");

  SourceBuffer_done(&sb);
  SourceBuffer_done(&sb);
  SourceBuffer_done(&dest);
  SourceBuffer_done(&dest);

  printf("  ✓ Operator locations\n");
}

int test_expansion_data_main(void) {
  printf("Running SourceBuffer expansion tests...\n");

  test_expansion_data();
  test_expansion_data_move();
  test_expansion_shrink();
  test_expansion_limits();
  test_expansion_last_line();
  test_expansion_ends();
  test_operator_locs();

  printf("All SourceBuffer expansion tests passed!\n");
  return 0;
}
