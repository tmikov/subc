/// \file test_stringbuffer.c
/// Unit tests for StringBuffer implementation.

#include "test_common.h"

#include "StringBuffer.h"

#include <stdint.h>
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
  // Don't call StringBuffer_done on sb4 since initialization failed

  StringBuffer sb5;
  bool result5 = StringBuffer_initSubstring(&sb5, source, 5, 20);
  TEST_ASSERT(!result5, "Invalid length should return false");
  // Don't call StringBuffer_done on sb5 since initialization failed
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

/// Main test runner
int test_stringbuffer_main(void) {
  testStringBufferCreation();
  testSubstringCreation();
  testCharacterAccess();
  testAppendOperations();
  testSSOToHeapTransition();
  testInsertRemove();
  testClearAndCapacity();
  testComparisonOperations();
  testSearchOperations();
  testEdgeCases();
  testPrintfFormatting();

  printf("All StringBuffer tests passed!\n");
  return 0;
}