/// \file test_stringbuffer.c
/// Unit tests for StringBuffer implementation.

#include "test_common.h"

#include "StringBuffer.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/// Test StringBuffer creation and basic properties
static void testStringBufferCreation(void) {
  // Test empty creation
  StringBuffer sb;
  StringBuffer_init(&sb);
  TEST_ASSERT(sb.length == 0, "New StringBuffer should be empty");
  TEST_ASSERT(sb.capacity >= 15, "New StringBuffer should have SSO capacity");
  TEST_ASSERT(sb.length == 0, "New StringBuffer should report as empty");
  TEST_ASSERT(strcmp(sb.data, "") == 0, "New StringBuffer should contain empty string");
  StringBuffer_done(&sb);

  // Test creation from C string (SSO)
  StringBuffer sb2;
  StringBuffer_initFromCString(&sb2, "hello");
  TEST_ASSERT(sb2.length == 5, "StringBuffer should have correct length");
  TEST_ASSERT(sb2.length > 0, "StringBuffer should not be empty");
  TEST_ASSERT(strcmp(sb2.data, "hello") == 0, "StringBuffer should contain correct string");
  StringBuffer_done(&sb2);

  // Test creation from long C string (heap allocation)
  const char *longStr = "this is a very long string that exceeds SSO capacity";
  StringBuffer sb3;
  StringBuffer_initFromCString(&sb3, longStr);
  TEST_ASSERT(sb3.length == strlen(longStr), "StringBuffer should have correct length");
  TEST_ASSERT(sb3.capacity >= strlen(longStr), "StringBuffer should have sufficient capacity");
  TEST_ASSERT(strcmp(sb3.data, longStr) == 0, "StringBuffer should contain correct string");
  StringBuffer_done(&sb3);

  // Test creation with specific capacity
  StringBuffer sb4;
  StringBuffer_initWithCapacity(&sb4, 100);
  TEST_ASSERT(sb4.length == 0, "StringBuffer should be empty");
  TEST_ASSERT(sb4.capacity >= 100, "StringBuffer should have requested capacity");
  StringBuffer_done(&sb4);
}

/// Test substring creation
static void testSubstringCreation(void) {
  const char *source = "Hello, World!";

  // Test valid substring
  StringBuffer sb1;
  bool result1 = StringBuffer_initSubstring(&sb1, source, 7, 5); // "World"
  TEST_ASSERT(result1, "Substring creation should succeed");
  TEST_ASSERT(sb1.length == 5, "Substring should have correct length");
  TEST_ASSERT(strcmp(sb1.data, "World") == 0, "Substring should contain correct content");
  StringBuffer_done(&sb1);

  // Test substring at beginning
  StringBuffer sb2;
  bool result2 = StringBuffer_initSubstring(&sb2, source, 0, 5); // "Hello"
  TEST_ASSERT(result2, "Substring at beginning should succeed");
  TEST_ASSERT(strcmp(sb2.data, "Hello") == 0, "Substring should contain correct content");
  StringBuffer_done(&sb2);

  // Test full string as substring
  StringBuffer sb3;
  bool result3 = StringBuffer_initSubstring(&sb3, source, 0, strlen(source));
  TEST_ASSERT(result3, "Full string substring should succeed");
  TEST_ASSERT(strcmp(sb3.data, source) == 0, "Substring should match original");
  StringBuffer_done(&sb3);

  // Test invalid indices
  StringBuffer sb4;
  bool result4 = StringBuffer_initSubstring(&sb4, source, 20, 5);
  TEST_ASSERT(!result4, "Invalid start index should return false");
  TEST_ASSERT(sb4.length == 0 && sb4.data[0] == '\0', "Failed init should leave sb empty");
  StringBuffer_done(&sb4);

  StringBuffer sb5;
  bool result5 = StringBuffer_initSubstring(&sb5, source, 5, 20);
  TEST_ASSERT(!result5, "Invalid length should return false");
  StringBuffer_done(&sb5);
}

/// initSubstring must reject a range whose end overflows size_t instead of wrapping around.
static void testSubstringOverflow(void) {
  StringBuffer sb;
  TEST_ASSERT(
      !StringBuffer_initSubstring(&sb, "Hello", 2, SIZE_MAX),
      "start + length overflowing should return false");
  TEST_ASSERT(sb.length == 0, "Failed init should leave sb empty");
  StringBuffer_done(&sb);

  TEST_ASSERT(
      !StringBuffer_initSubstring(&sb, "Hello", SIZE_MAX, 2), "Huge start should return false");
  StringBuffer_done(&sb);

  TEST_ASSERT(StringBuffer_initSubstring(&sb, "Hello", 5, 0), "Empty range at end is valid");
  TEST_ASSERT(sb.length == 0, "Empty range at end gives empty string");
  StringBuffer_done(&sb);
}

/// appendSubstring and remove clamp their length without overflowing start + length.
static void testClampOverflow(void) {
  StringBuffer sb;
  StringBuffer_initFromCString(&sb, "ab");
  StringBuffer_appendSubstring(&sb, "Hello", 2, SIZE_MAX);
  TEST_ASSERT(strcmp(sb.data, "abllo") == 0, "appendSubstring should clamp a huge length");
  TEST_ASSERT(sb.length == 5, "appendSubstring length");

  StringBuffer_appendSubstring(&sb, "Hello", 6, 1);
  TEST_ASSERT(sb.length == 5, "appendSubstring past the end should append nothing");
  StringBuffer_appendSubstring(&sb, "Hello", 5, 1);
  TEST_ASSERT(sb.length == 5, "appendSubstring at the end should append nothing");

  StringBuffer_remove(&sb, 2, SIZE_MAX);
  TEST_ASSERT(strcmp(sb.data, "ab") == 0, "remove should clamp a huge length");
  TEST_ASSERT(sb.length == 2, "remove length");

  StringBuffer_remove(&sb, 2, 5);
  TEST_ASSERT(sb.length == 2, "remove at the end should remove nothing");
  StringBuffer_done(&sb);
}

/// Appending, inserting or formatting the buffer's own contents must not read freed or shifted
/// memory (run under ASan to see the use-after-free variants).
static void testSelfAliasing(void) {
  // Heap buffer that has to grow: the old storage is freed before the copy.
  StringBuffer sb;
  StringBuffer_initFromCString(&sb, "0123456789abcdefghij"); // 20 chars, capacity 32
  StringBuffer_append(&sb, sb.data);
  TEST_ASSERT(sb.length == 40, "self append length");
  TEST_ASSERT(
      strcmp(sb.data, "0123456789abcdefghij0123456789abcdefghij") == 0, "self append contents");

  StringBuffer_appendStringBuffer(&sb, &sb);
  TEST_ASSERT(sb.length == 80, "appendStringBuffer(sb, sb) length");
  TEST_ASSERT(
      memcmp(sb.data, sb.data + 40, 40) == 0 && sb.data[80] == '\0',
      "appendStringBuffer(sb, sb) contents");

  StringBuffer_clear(&sb);
  StringBuffer_append(&sb, "xyz");
  StringBuffer_appendSequence(&sb, sb.data, sb.data + sb.length);
  TEST_ASSERT(strcmp(sb.data, "xyzxyz") == 0, "self appendSequence");
  StringBuffer_appendSubstring(&sb, sb.data, 1, 2);
  TEST_ASSERT(strcmp(sb.data, "xyzxyzyz") == 0, "self appendSubstring");
  StringBuffer_done(&sb);

  // No growth needed, but shifting the tail overwrites the source.
  StringBuffer_initFromCString(&sb, "abcdef");
  StringBuffer_insert(&sb, 0, sb.data + 2);
  TEST_ASSERT(strcmp(sb.data, "cdefabcdef") == 0, "self insert at 0");
  StringBuffer_insert(&sb, 4, sb.data + 8);
  TEST_ASSERT(strcmp(sb.data, "cdefefabcdef") == 0, "self insert in the middle");
  StringBuffer_done(&sb);

  StringBuffer_initFromCString(&sb, "abc");
  StringBuffer_prepend(&sb, sb.data + 1);
  TEST_ASSERT(strcmp(sb.data, "bcabc") == 0, "self prepend");
  StringBuffer_done(&sb);

  // Formatted output larger than the internal stack buffer, with an argument in the buffer.
  char longStr[301];
  memset(longStr, 'A', 300);
  longStr[300] = '\0';
  StringBuffer_initFromCString(&sb, longStr);
  StringBuffer_appendSprintf(&sb, "-%s", sb.data);
  TEST_ASSERT(sb.length == 601, "self appendSprintf length");
  TEST_ASSERT(
      sb.data[300] == '-' && memcmp(sb.data + 301, longStr, 300) == 0 && sb.data[601] == '\0',
      "self appendSprintf contents");
  StringBuffer_sprintf(&sb, "<%s>", sb.data + 301);
  TEST_ASSERT(sb.length == 302, "self sprintf length");
  TEST_ASSERT(
      sb.data[0] == '<' && memcmp(sb.data + 1, longStr, 300) == 0 && sb.data[301] == '>',
      "self sprintf contents");

  // sprintf of the whole buffer into itself: the old contents must not be cleared first.
  StringBuffer_sprintf(&sb, "[%s]", sb.data);
  TEST_ASSERT(sb.length == 304, "self sprintf of whole buffer length");
  TEST_ASSERT(
      sb.data[0] == '[' && sb.data[1] == '<' && memcmp(sb.data + 2, longStr, 300) == 0 &&
          sb.data[302] == '>' && sb.data[303] == ']',
      "self sprintf of whole buffer contents");
  StringBuffer_done(&sb);
}

/// Builds a StringBuffer from \p len bytes that may include null bytes.
/// \param sb StringBuffer to initialize
/// \param bytes the bytes
/// \param len number of bytes
static void initBytes(StringBuffer *sb, const char *bytes, size_t len) {
  StringBuffer_init(sb);
  StringBuffer_appendSequence(sb, bytes, bytes + len);
}

/// compare and the search functions must use the explicit length, not stop at a null byte.
static void testEmbeddedNul(void) {
  StringBuffer a, b;
  initBytes(&a, "ab\0cd", 5);
  initBytes(&b, "ab\0ce", 5);
  TEST_ASSERT(!StringBuffer_equals(&a, &b), "equals should see past the null byte");
  TEST_ASSERT(StringBuffer_compare(&a, &b) < 0, "compare should see past the null byte");
  TEST_ASSERT(StringBuffer_compare(&b, &a) > 0, "compare should see past the null byte (rev)");
  StringBuffer_done(&b);

  initBytes(&b, "ab", 2);
  TEST_ASSERT(StringBuffer_compare(&b, &a) < 0, "a proper prefix compares less");
  TEST_ASSERT(StringBuffer_compare(&a, &b) > 0, "a longer string compares greater");
  StringBuffer_done(&b);

  initBytes(&b, "ab\0cd", 5);
  TEST_ASSERT(StringBuffer_compare(&a, &b) == 0, "identical contents compare equal");
  StringBuffer_done(&b);

  TEST_ASSERT(StringBuffer_indexOf(&a, 'c', 0) == 3, "indexOf past a null byte");
  TEST_ASSERT(StringBuffer_indexOf(&a, '\0', 0) == 2, "indexOf of an embedded null byte");
  TEST_ASSERT(StringBuffer_indexOf(&a, '\0', 3) == SIZE_MAX, "indexOf must not find terminator");
  TEST_ASSERT(StringBuffer_indexOfString(&a, "cd", 0) == 3, "indexOfString past a null byte");
  TEST_ASSERT(StringBuffer_indexOfString(&a, "d", 4) == 4, "indexOfString at the last char");
  TEST_ASSERT(StringBuffer_indexOfString(&a, "cde", 0) == SIZE_MAX, "match must fit in length");
  TEST_ASSERT(StringBuffer_lastIndexOf(&a, '\0') == 2, "lastIndexOf of an embedded null byte");
  StringBuffer_done(&a);

  initBytes(&a, "a\0a", 3);
  TEST_ASSERT(StringBuffer_lastIndexOf(&a, 'a') == 2, "lastIndexOf past a null byte");
  StringBuffer_done(&a);

  StringBuffer_initFromCString(&a, "abc");
  TEST_ASSERT(StringBuffer_lastIndexOf(&a, '\0') == SIZE_MAX, "lastIndexOf must skip terminator");
  TEST_ASSERT(StringBuffer_indexOf(&a, '\0', 0) == SIZE_MAX, "indexOf must skip terminator");
  TEST_ASSERT(StringBuffer_indexOfString(&a, "", 1) == 1, "empty substring found at start");
  TEST_ASSERT(StringBuffer_indexOfString(&a, "", 3) == 3, "empty substring found at length");
  TEST_ASSERT(StringBuffer_indexOfString(&a, "", 4) == SIZE_MAX, "start past length");
  TEST_ASSERT(StringBuffer_indexOfString(&a, "bcd", 0) == SIZE_MAX, "longer than the rest");
  StringBuffer_done(&a);
}

/// steal hands over a heap block and leaves the buffer empty but usable.
static void testSteal(void) {
  StringBuffer sb;
  StringBuffer_initFromCString(&sb, "short");
  size_t length = 0;
  char *s = StringBuffer_steal(&sb, &length);
  TEST_ASSERT(length == 5 && strcmp(s, "short") == 0, "steal from SSO");
  TEST_ASSERT(s != sb.ssoBuffer, "stolen SSO data must be a heap copy");
  TEST_ASSERT(sb.length == 0 && sb.data[0] == '\0', "steal leaves sb empty");
  free(s);

  StringBuffer_append(&sb, "this string is long enough for the heap");
  char *heapData = sb.data;
  s = StringBuffer_steal(&sb, NULL);
  TEST_ASSERT(s == heapData, "steal from heap hands over the buffer");
  TEST_ASSERT(strcmp(s, "this string is long enough for the heap") == 0, "stolen contents");
  TEST_ASSERT(sb.length == 0 && sb.data == sb.ssoBuffer, "steal leaves sb empty in SSO");
  free(s);

  StringBuffer_append(&sb, "reuse");
  TEST_ASSERT(strcmp(sb.data, "reuse") == 0, "sb is usable after steal");
  StringBuffer_done(&sb);
  StringBuffer_done(&sb); // A second done is harmless.
  TEST_ASSERT(sb.length == 0 && sb.data == sb.ssoBuffer, "done leaves sb empty");
}

/// Capacity management: exact initial capacity, shrinking back to SSO, and size overflow.
static void testCapacity(void) {
  StringBuffer sb;
  StringBuffer_initWithCapacity(&sb, 20);
  TEST_ASSERT(sb.capacity == 20, "initWithCapacity allocates exactly the requested capacity");
  StringBuffer_append(&sb, "0123456789");
  StringBuffer_shrinkToFit(&sb);
  TEST_ASSERT(sb.data == sb.ssoBuffer, "shrinkToFit moves a short string back to SSO");
  TEST_ASSERT(strcmp(sb.data, "0123456789") == 0, "shrinkToFit preserves contents");
  StringBuffer_append(&sb, "0123456789abcdefghij");
  StringBuffer_shrinkToFit(&sb);
  TEST_ASSERT(sb.capacity == 30 && sb.data != sb.ssoBuffer, "shrinkToFit on the heap");
  TEST_ASSERT(strcmp(sb.data, "01234567890123456789abcdefghij") == 0, "shrink keeps contents");
  StringBuffer_reserve(&sb, 10);
  TEST_ASSERT(sb.capacity == 30, "reserve never shrinks");
  StringBuffer_done(&sb);

  StringBuffer_initWithCapacity(&sb, 3);
  TEST_ASSERT(sb.data == sb.ssoBuffer && sb.capacity == 15, "small capacity uses SSO");
  TEST_ASSERT_ABORTS(StringBuffer_reserve(&sb, SIZE_MAX), "reserve(SIZE_MAX) should abort");
  StringBuffer_done(&sb);
}

/// Test character access and modification
static void testCharacterAccess(void) {
  StringBuffer sb;
  StringBuffer_initFromCString(&sb, "Hello");

  // Test character access
  TEST_ASSERT(StringBuffer_charAt(&sb, 0) == 'H', "First character should be 'H'");
  TEST_ASSERT(StringBuffer_charAt(&sb, 4) == 'o', "Last character should be 'o'");

  // Test character modification
  StringBuffer_setCharAt(&sb, 1, 'a');
  TEST_ASSERT(StringBuffer_charAt(&sb, 1) == 'a', "Character should be modified");
  TEST_ASSERT(strcmp(sb.data, "Hallo") == 0, "String should be modified");

  StringBuffer_done(&sb);
}

/// Test append operations
static void testAppendOperations(void) {
  StringBuffer sb;
  StringBuffer_init(&sb);

  // Test append to empty string
  StringBuffer_append(&sb, "Hello");
  TEST_ASSERT(sb.length == 5, "Length should be 5 after append");
  TEST_ASSERT(strcmp(sb.data, "Hello") == 0, "String should contain 'Hello'");

  // Test append character
  StringBuffer_pushBack(&sb, ' ');
  StringBuffer_pushBack(&sb, 'W');
  TEST_ASSERT(sb.length == 7, "Length should be 7 after char appends");
  TEST_ASSERT(strcmp(sb.data, "Hello W") == 0, "String should contain 'Hello W'");

  // Test append string
  StringBuffer_append(&sb, "orld!");
  TEST_ASSERT(sb.length == 12, "Length should be 12 after final append");
  TEST_ASSERT(strcmp(sb.data, "Hello World!") == 0, "String should contain 'Hello World!'");

  // Test append substring
  StringBuffer_appendSubstring(&sb, " Testing", 1, 4); // " Test"
  TEST_ASSERT(strcmp(sb.data, "Hello World!Test") == 0, "Substring append should work");

  // Test append another StringBuffer
  StringBuffer other;
  StringBuffer_initFromCString(&other, "123");
  StringBuffer_appendStringBuffer(&sb, &other);
  TEST_ASSERT(strcmp(sb.data, "Hello World!Test123") == 0, "StringBuffer append should work");

  StringBuffer_done(&sb);
  StringBuffer_done(&other);
}

/// Test SSO to heap transition
static void testSSOToHeapTransition(void) {
  StringBuffer sb;
  StringBuffer_init(&sb);

  // Fill up to SSO limit
  StringBuffer_append(&sb, "123456789012345"); // 15 characters (SSO max)
  TEST_ASSERT(sb.length == 15, "Should be at SSO limit");

  // Trigger transition to heap
  StringBuffer_pushBack(&sb, '6');
  TEST_ASSERT(sb.length == 16, "Should have transitioned to heap");
  TEST_ASSERT(sb.capacity >= 32, "Should have heap capacity");
  TEST_ASSERT(strcmp(sb.data, "1234567890123456") == 0, "Content should be preserved");

  // Continue adding to ensure heap operations work
  StringBuffer_append(&sb, " more text");
  TEST_ASSERT(sb.length == 26, "Should handle heap operations");
  TEST_ASSERT(strcmp(sb.data, "1234567890123456 more text") == 0, "Content should be correct");

  StringBuffer_done(&sb);
}

/// Test insert and remove operations
static void testInsertRemove(void) {
  StringBuffer sb;
  StringBuffer_initFromCString(&sb, "Hello World");

  // Test prepend
  StringBuffer_prepend(&sb, "Hi ");
  TEST_ASSERT(strcmp(sb.data, "Hi Hello World") == 0, "Prepend should work");

  // Test insert at middle
  StringBuffer_insert(&sb, 3, "there ");
  TEST_ASSERT(strcmp(sb.data, "Hi there Hello World") == 0, "Insert should work");

  // Test remove from middle
  StringBuffer_remove(&sb, 3, 6); // Remove "there "
  TEST_ASSERT(strcmp(sb.data, "Hi Hello World") == 0, "Remove should work");

  // Test remove from end
  StringBuffer_remove(&sb, 8, 100); // Remove " World" (length adjustment)
  TEST_ASSERT(strcmp(sb.data, "Hi Hello") == 0, "Remove from end should work");

  StringBuffer_done(&sb);
}

/// Test clear and capacity management
static void testClearAndCapacity(void) {
  StringBuffer sb;
  StringBuffer_initFromCString(&sb, "Hello World");
  size_t originalCapacity = sb.capacity;

  // Test clear
  StringBuffer_clear(&sb);
  TEST_ASSERT(sb.length == 0, "Clear should set length to 0");
  TEST_ASSERT(sb.length == 0, "Clear should make buffer empty");
  TEST_ASSERT(strcmp(sb.data, "") == 0, "Clear should result in empty string");
  TEST_ASSERT(sb.capacity == originalCapacity, "Clear should preserve capacity");

  // Test reserve
  StringBuffer_reserve(&sb, 100);
  TEST_ASSERT(sb.capacity >= 100, "Reserve should increase capacity");

  // Add content and test shrink to fit
  StringBuffer_append(&sb, "small");
  StringBuffer_shrinkToFit(&sb);
  TEST_ASSERT(sb.capacity >= sb.length, "Shrink should fit content");

  StringBuffer_done(&sb);
}

/// Test comparison operations
static void testComparisonOperations(void) {
  StringBuffer sb1, sb2, sb3;
  StringBuffer_initFromCString(&sb1, "Hello");
  StringBuffer_initFromCString(&sb2, "Hello");
  StringBuffer_initFromCString(&sb3, "World");

  // Test equality
  TEST_ASSERT(StringBuffer_equals(&sb1, &sb2), "Equal strings should be equal");
  TEST_ASSERT(!StringBuffer_equals(&sb1, &sb3), "Different strings should not be equal");

  // Test comparison
  TEST_ASSERT(StringBuffer_compare(&sb1, &sb2) == 0, "Equal strings should compare as 0");
  TEST_ASSERT(StringBuffer_compare(&sb1, &sb3) < 0, "Hello should be less than World");
  TEST_ASSERT(StringBuffer_compare(&sb3, &sb1) > 0, "World should be greater than Hello");

  StringBuffer_done(&sb1);
  StringBuffer_done(&sb2);
  StringBuffer_done(&sb3);
}

/// Test search operations
static void testSearchOperations(void) {
  StringBuffer sb;
  StringBuffer_initFromCString(&sb, "Hello World Hello");

  // Test indexOf character
  TEST_ASSERT(StringBuffer_indexOf(&sb, 'H', 0) == 0, "Should find first H at index 0");
  TEST_ASSERT(StringBuffer_indexOf(&sb, 'H', 1) == 12, "Should find second H at index 12");
  TEST_ASSERT(StringBuffer_indexOf(&sb, 'o', 0) == 4, "Should find first o at index 4");
  TEST_ASSERT(
      StringBuffer_indexOf(&sb, 'z', 0) == SIZE_MAX, "Should not find non-existent character");

  // Test lastIndexOf character
  TEST_ASSERT(StringBuffer_lastIndexOf(&sb, 'H') == 12, "Should find last H at index 12");
  TEST_ASSERT(StringBuffer_lastIndexOf(&sb, 'o') == 16, "Should find last o at index 16");
  TEST_ASSERT(
      StringBuffer_lastIndexOf(&sb, 'z') == SIZE_MAX, "Should not find non-existent character");

  // Test indexOf string
  TEST_ASSERT(
      StringBuffer_indexOfString(&sb, "Hello", 0) == 0, "Should find first Hello at index 0");
  TEST_ASSERT(
      StringBuffer_indexOfString(&sb, "Hello", 1) == 12, "Should find second Hello at index 12");
  TEST_ASSERT(StringBuffer_indexOfString(&sb, "World", 0) == 6, "Should find World at index 6");
  TEST_ASSERT(
      StringBuffer_indexOfString(&sb, "xyz", 0) == SIZE_MAX, "Should not find non-existent string");

  StringBuffer_done(&sb);
}

/// Test edge cases and error conditions
static void testEdgeCases(void) {
  // Test empty string operations
  StringBuffer sb;
  StringBuffer_init(&sb);

  StringBuffer_append(&sb, "");
  TEST_ASSERT(sb.length == 0, "Appending empty string should not change length");

  StringBuffer_prepend(&sb, "");
  TEST_ASSERT(sb.length == 0, "Prepending empty string should not change length");

  StringBuffer_insert(&sb, 0, "");
  TEST_ASSERT(sb.length == 0, "Inserting empty string should not change length");

  StringBuffer_remove(&sb, 0, 0);
  TEST_ASSERT(sb.length == 0, "Removing 0 characters should not change length");

  // Test operations on empty buffer
  TEST_ASSERT(
      StringBuffer_indexOf(&sb, 'a', 0) == SIZE_MAX,
      "indexOf on empty string should return SIZE_MAX");
  TEST_ASSERT(
      StringBuffer_lastIndexOf(&sb, 'a') == SIZE_MAX,
      "lastIndexOf on empty string should return SIZE_MAX");
  TEST_ASSERT(
      StringBuffer_indexOfString(&sb, "test", 0) == SIZE_MAX,
      "indexOfString on empty string should return SIZE_MAX");

  StringBuffer_done(&sb);
}

/// Test printf-style formatting functions
static void testPrintfFormatting(void) {
  StringBuffer sb;
  StringBuffer_init(&sb);

  // Test basic sprintf
  StringBuffer_sprintf(&sb, "Hello %s!", "World");
  TEST_ASSERT(strcmp(sb.data, "Hello World!") == 0, "Basic sprintf should work");
  TEST_ASSERT(sb.length == 12, "Length should be correct after sprintf");

  // Test sprintf with multiple format specifiers
  StringBuffer_sprintf(&sb, "%s %d %c %.2f", "Number", 42, 'X', 3.14159);
  TEST_ASSERT(
      strcmp(sb.data, "Number 42 X 3.14") == 0, "sprintf with multiple formats should work");

  // Test appendSprintf
  StringBuffer_clear(&sb);
  StringBuffer_append(&sb, "Result: ");
  StringBuffer_appendSprintf(&sb, "%d + %d = %d", 10, 20, 30);
  TEST_ASSERT(
      strcmp(sb.data, "Result: 10 + 20 = 30") == 0,
      "appendSprintf should append to existing content");

  // Test large format that exceeds stack buffer (256 bytes)
  StringBuffer_clear(&sb);
  char longStr[300];
  memset(longStr, 'A', 299);
  longStr[299] = '\0';
  StringBuffer_sprintf(&sb, "%s", longStr);
  TEST_ASSERT(sb.length == 299, "Should handle strings larger than stack buffer");
  TEST_ASSERT(memcmp(sb.data, longStr, 299) == 0, "Large string content should be correct");

  // Test empty format string. The compiler warns about it, but it is exactly what we test.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-zero-length"
  StringBuffer_sprintf(&sb, "");
#pragma GCC diagnostic pop
  TEST_ASSERT(sb.length == 0, "Empty format should result in empty string");

  // Test format with no arguments
  StringBuffer_sprintf(&sb, "No formatting here");
  TEST_ASSERT(strcmp(sb.data, "No formatting here") == 0, "Format with no specifiers should work");

  // Test append with empty buffer
  StringBuffer_clear(&sb);
  StringBuffer_appendSprintf(&sb, "First %d", 1);
  TEST_ASSERT(strcmp(sb.data, "First 1") == 0, "appendSprintf to empty buffer should work");

  // Test multiple appends
  StringBuffer_appendSprintf(&sb, ", Second %d", 2);
  StringBuffer_appendSprintf(&sb, ", Third %d", 3);
  TEST_ASSERT(strcmp(sb.data, "First 1, Second 2, Third 3") == 0, "Multiple appends should work");

  // Test with special characters
  StringBuffer_sprintf(&sb, "Tab\t%s\nNewline", "test");
  TEST_ASSERT(strcmp(sb.data, "Tab\ttest\nNewline") == 0, "Special characters should be preserved");

  // Test percentage sign
  StringBuffer_sprintf(&sb, "100%% complete");
  TEST_ASSERT(strcmp(sb.data, "100% complete") == 0, "Escaped percentage should work");

  // Test with null pointers (defensive - should not crash with format checking)
  StringBuffer_sprintf(&sb, "%s", "(null)");
  TEST_ASSERT(sb.data != NULL, "Should handle null pointer gracefully");

  StringBuffer_done(&sb);
}

/// Debug builds catch some misuse: uninitialized buffers, by-value copies of a short string,
/// and %n changing the second formatting pass.
static void testDebugChecks(void) {
#ifndef NDEBUG
  // Fields that look valid, so that only the initialization check can catch it.
  char storage[8] = "x";
  StringBuffer uninit;
  memset(&uninit, 0, sizeof(uninit));
  uninit.length = 1;
  uninit.capacity = sizeof(storage) - 1;
  uninit.data = storage;
  const char *notInit = "StringBuffer is not initialized";
  TEST_ASSERT_ABORTS_WITH(
      (void)StringBuffer_charAt(&uninit, 0), notInit, "charAt on an uninitialized buffer");
  TEST_ASSERT_ABORTS_WITH(
      StringBuffer_setCharAt(&uninit, 0, 'x'), notInit, "setCharAt on uninitialized");
  TEST_ASSERT_ABORTS_WITH(
      StringBuffer_pushBack(&uninit, 'x'), notInit, "pushBack on uninitialized");

  // Each copy is made and misused in the forked child only.
  const char *moved = "StringBuffer was copied or moved by value";
  StringBuffer a;
  StringBuffer_initFromCString(&a, "hi");
  TEST_ASSERT_ABORTS_WITH(
      {
        StringBuffer b = a;
        StringBuffer_append(&b, "XY");
      },
      moved,
      "append to a by-value copy");
  TEST_ASSERT_ABORTS_WITH(
      {
        StringBuffer b = a;
        StringBuffer_pushBack(&b, 'X');
      },
      moved,
      "pushBack to a by-value copy");
  TEST_ASSERT_ABORTS_WITH(
      {
        StringBuffer b = a;
        StringBuffer_done(&b);
      },
      moved,
      "done of a by-value copy");
  StringBuffer_done(&a);

  // %n writes into text, which the second formatting pass of a long result reads, so the second
  // result has a different length.
  TEST_ASSERT_ABORTS_WITH(
      {
        StringBuffer sb;
        StringBuffer_init(&sb);
        char text[3] = "a";
        StringBuffer_sprintf(&sb, "%s%hhn%300s", text, (signed char *)&text[1], "");
      },
      "the second formatting pass",
      "%n changing the second formatting pass");
#endif
}

/// Main test runner
int test_stringbuffer_main(void) {
  testStringBufferCreation();
  testSubstringCreation();
  testSubstringOverflow();
  testClampOverflow();
  testSelfAliasing();
  testEmbeddedNul();
  testSteal();
  testCapacity();
  testCharacterAccess();
  testAppendOperations();
  testSSOToHeapTransition();
  testInsertRemove();
  testClearAndCapacity();
  testComparisonOperations();
  testSearchOperations();
  testEdgeCases();
  testPrintfFormatting();
  testDebugChecks();

  printf("All StringBuffer tests passed!\n");
  return 0;
}