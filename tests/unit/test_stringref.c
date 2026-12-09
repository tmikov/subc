/// \file test_stringref.c
/// Unit tests for StringRef implementation.

#include "test_common.h"

#include "StringRef.h"

#include <string.h>

/// Test StringRef creation and basic properties
static void testStringRefCreation(void) {
  // Test creation from C string
  const char *str = "Hello, World!";
  StringRef ref = StringRef_fromCString(str);
  TEST_ASSERT(ref.data == str, "StringRef should point to original string");
  TEST_ASSERT(ref.length == 13, "StringRef should have correct length");
  TEST_ASSERT(!StringRef_isEmpty(ref), "StringRef should not be empty");

  // Test creation from data
  StringRef ref2 = StringRef_fromData(str + 7, 5);
  TEST_ASSERT(ref2.data == str + 7, "StringRef should point to correct offset");
  TEST_ASSERT(ref2.length == 5, "StringRef should have specified length");

  // Test empty StringRef
  StringRef empty = StringRef_empty();
  TEST_ASSERT(empty.data == NULL, "Empty StringRef should have NULL data");
  TEST_ASSERT(empty.length == 0, "Empty StringRef should have zero length");
  TEST_ASSERT(StringRef_isEmpty(empty), "Empty StringRef should report as empty");

  // Test creation with zero length but non-NULL data
  StringRef zero = StringRef_fromData(str, 0);
  TEST_ASSERT(zero.data == str, "Zero-length StringRef can have non-NULL data");
  TEST_ASSERT(zero.length == 0, "Zero-length StringRef should have zero length");
  TEST_ASSERT(StringRef_isEmpty(zero), "Zero-length StringRef should report as empty");
}

/// Test character access
static void testCharacterAccess(void) {
  StringRef ref = StringRef_fromCString("Hello");

  // Test at()
  TEST_ASSERT(StringRef_at(ref, 0) == 'H', "First character should be 'H'");
  TEST_ASSERT(StringRef_at(ref, 4) == 'o', "Last character should be 'o'");

  // Test front() and back()
  TEST_ASSERT(*StringRef_front(ref) == 'H', "Front should be 'H'");
  TEST_ASSERT(*StringRef_back(ref) == 'o', "Back should be 'o'");
}

/// Test substring operations
static void testSubstringOperations(void) {
  StringRef ref = StringRef_fromCString("Hello, World!");

  // Test substr
  StringRef sub1 = StringRef_substr(ref, 7, 5);
  TEST_ASSERT(sub1.length == 5, "Substring should have correct length");
  TEST_ASSERT(memcmp(sub1.data, "World", 5) == 0, "Substring should contain 'World'");

  // Test substr with clamping
  StringRef sub2 = StringRef_substr(ref, 7, 100);
  TEST_ASSERT(sub2.length == 6, "Substring length should be clamped");
  TEST_ASSERT(memcmp(sub2.data, "World!", 6) == 0, "Substring should contain 'World!'");

  // Test dropFront
  StringRef drop1 = StringRef_dropFront(ref, 7);
  TEST_ASSERT(drop1.length == 6, "Should have 6 characters after dropping 7");
  TEST_ASSERT(memcmp(drop1.data, "World!", 6) == 0, "Should contain 'World!'");

  // Test dropBack
  StringRef drop2 = StringRef_dropBack(ref, 8);
  TEST_ASSERT(drop2.length == 5, "Should have 5 characters after dropping 8 from back");
  TEST_ASSERT(memcmp(drop2.data, "Hello", 5) == 0, "Should contain 'Hello'");

  // Test takeFront
  StringRef take1 = StringRef_takeFront(ref, 5);
  TEST_ASSERT(take1.length == 5, "Should take first 5 characters");
  TEST_ASSERT(memcmp(take1.data, "Hello", 5) == 0, "Should contain 'Hello'");

  // Test takeBack
  StringRef take2 = StringRef_takeBack(ref, 6);
  TEST_ASSERT(take2.length == 6, "Should take last 6 characters");
  TEST_ASSERT(memcmp(take2.data, "World!", 6) == 0, "Should contain 'World!'");

  // Test edge cases
  StringRef edge1 = StringRef_dropFront(ref, 100);
  TEST_ASSERT(StringRef_isEmpty(edge1), "Dropping more than length should give empty");

  StringRef edge2 = StringRef_takeFront(ref, 100);
  TEST_ASSERT(edge2.length == ref.length, "Taking more than length should give whole string");

  // A SIZE_MAX length must not overflow start + length.
  StringRef rest = StringRef_substr(ref, 7, SIZE_MAX);
  TEST_ASSERT(rest.length == 6, "substr with SIZE_MAX length should take the rest");
  TEST_ASSERT(rest.data == ref.data + 7, "substr with SIZE_MAX length should start at start");
  rest = StringRef_substr(ref, ref.length, SIZE_MAX);
  TEST_ASSERT(rest.length == 0, "substr at the end with SIZE_MAX length should be empty");
  rest = StringRef_substr(ref, 2, SIZE_MAX - 1);
  TEST_ASSERT(rest.length == ref.length - 2, "substr with huge length should take the rest");
}

/// Test comparison operations
static void testComparison(void) {
  StringRef hello = StringRef_fromCString("Hello");
  StringRef hello2 = StringRef_fromCString("Hello");
  StringRef world = StringRef_fromCString("World");
  StringRef helloUpper = StringRef_fromCString("HELLO");
  StringRef helloShort = StringRef_fromData("Hello", 4); // "Hell"

  // Test equals
  TEST_ASSERT(StringRef_equals(hello, hello2), "Equal strings should be equal");
  TEST_ASSERT(!StringRef_equals(hello, world), "Different strings should not be equal");
  TEST_ASSERT(!StringRef_equals(hello, helloShort), "Different lengths should not be equal");

  // Test equalsIgnoreCase
  TEST_ASSERT(StringRef_equalsIgnoreCase(hello, helloUpper), "Should be equal ignoring case");
  TEST_ASSERT(
      !StringRef_equalsIgnoreCase(hello, world), "Different strings not equal even ignoring case");

  // Test compare
  TEST_ASSERT(StringRef_compare(hello, hello2) == 0, "Equal strings should compare as 0");
  TEST_ASSERT(StringRef_compare(hello, world) < 0, "Hello should be less than World");
  TEST_ASSERT(StringRef_compare(world, hello) > 0, "World should be greater than Hello");
  TEST_ASSERT(StringRef_compare(hello, helloShort) > 0, "Hello should be greater than Hell");

  // Test empty strings
  StringRef empty1 = StringRef_empty();
  StringRef empty2 = StringRef_empty();
  TEST_ASSERT(StringRef_equals(empty1, empty2), "Empty strings should be equal");
  TEST_ASSERT(StringRef_compare(empty1, hello) < 0, "Empty string should be less than non-empty");
}

/// Test starts/ends with operations
static void testStartsEndsWith(void) {
  StringRef ref = StringRef_fromCString("Hello, World!");

  // Test startsWith
  TEST_ASSERT(
      StringRef_startsWith(ref, StringRef_fromCString("Hello")), "Should start with 'Hello'");
  TEST_ASSERT(
      !StringRef_startsWith(ref, StringRef_fromCString("World")), "Should not start with 'World'");
  TEST_ASSERT(StringRef_startsWith(ref, StringRef_empty()), "Should start with empty string");
  TEST_ASSERT(StringRef_startsWithCString(ref, "Hello,"), "Should start with 'Hello,'");

  // Test endsWith
  TEST_ASSERT(StringRef_endsWith(ref, StringRef_fromCString("World!")), "Should end with 'World!'");
  TEST_ASSERT(
      !StringRef_endsWith(ref, StringRef_fromCString("Hello")), "Should not end with 'Hello'");
  TEST_ASSERT(StringRef_endsWith(ref, StringRef_empty()), "Should end with empty string");
  TEST_ASSERT(StringRef_endsWithCString(ref, "!"), "Should end with '!'");

  // Test with longer strings
  TEST_ASSERT(
      !StringRef_startsWith(ref, StringRef_fromCString("Hello, World! and more")),
      "Should not start with longer string");
  TEST_ASSERT(
      !StringRef_endsWith(ref, StringRef_fromCString("Hello, World! and more")),
      "Should not end with longer string");
}

/// Test find operations
static void testFindOperations(void) {
  StringRef ref = StringRef_fromCString("Hello, World! Hello");

  // Test find character
  TEST_ASSERT(StringRef_find(ref, 'H', 0) == 0, "Should find first 'H' at index 0");
  TEST_ASSERT(StringRef_find(ref, 'H', 1) == 14, "Should find second 'H' at index 14");
  TEST_ASSERT(StringRef_find(ref, 'o', 0) == 4, "Should find first 'o' at index 4");
  TEST_ASSERT(StringRef_find(ref, 'z', 0) == SIZE_MAX, "Should not find 'z'");
  TEST_ASSERT(StringRef_find(ref, 'H', 20) == SIZE_MAX, "Should not find from out-of-bounds index");

  // Test rfind character
  TEST_ASSERT(StringRef_rfind(ref, 'H') == 14, "Should find last 'H' at index 14");
  TEST_ASSERT(StringRef_rfind(ref, 'o') == 18, "Should find last 'o' at index 18");
  TEST_ASSERT(StringRef_rfind(ref, 'z') == SIZE_MAX, "Should not find 'z'");

  // Test find string
  TEST_ASSERT(
      StringRef_findString(ref, StringRef_fromCString("Hello"), 0) == 0,
      "Should find first 'Hello' at index 0");
  TEST_ASSERT(
      StringRef_findString(ref, StringRef_fromCString("Hello"), 1) == 14,
      "Should find second 'Hello' at index 14");
  TEST_ASSERT(
      StringRef_findString(ref, StringRef_fromCString("World"), 0) == 7,
      "Should find 'World' at index 7");
  TEST_ASSERT(
      StringRef_findString(ref, StringRef_fromCString("xyz"), 0) == SIZE_MAX,
      "Should not find 'xyz'");

  // Test find empty string
  TEST_ASSERT(
      StringRef_findString(ref, StringRef_empty(), 0) == 0,
      "Finding empty string should return start position");
  TEST_ASSERT(
      StringRef_findString(ref, StringRef_empty(), 5) == 5,
      "Finding empty string should return from position");

  // Test contains
  TEST_ASSERT(StringRef_contains(ref, 'H'), "Should contain 'H'");
  TEST_ASSERT(!StringRef_contains(ref, 'z'), "Should not contain 'z'");
  TEST_ASSERT(
      StringRef_containsString(ref, StringRef_fromCString("World")), "Should contain 'World'");
  TEST_ASSERT(
      !StringRef_containsString(ref, StringRef_fromCString("xyz")), "Should not contain 'xyz'");
}

/// Test count and split operations
static void testCountAndSplit(void) {
  StringRef ref = StringRef_fromCString("a,b,c,d");

  // Test count
  TEST_ASSERT(StringRef_count(ref, ',') == 3, "Should count 3 commas");
  TEST_ASSERT(StringRef_count(ref, 'a') == 1, "Should count 1 'a'");
  TEST_ASSERT(StringRef_count(ref, 'z') == 0, "Should count 0 'z'");

  // Test split
  StringRef first, second;
  bool found = StringRef_split(ref, ',', &first, &second);
  TEST_ASSERT(found, "Should find separator");
  TEST_ASSERT(first.length == 1 && memcmp(first.data, "a", 1) == 0, "First part should be 'a'");
  TEST_ASSERT(
      second.length == 5 && memcmp(second.data, "b,c,d", 5) == 0, "Second part should be 'b,c,d'");

  // Test split with no separator
  StringRef ref2 = StringRef_fromCString("hello");
  found = StringRef_split(ref2, ',', &first, &second);
  TEST_ASSERT(!found, "Should not find separator");
  TEST_ASSERT(StringRef_equals(first, ref2), "First part should be whole string");
  TEST_ASSERT(StringRef_isEmpty(second), "Second part should be empty");

  // Separators at either end
  StringRef leading = StringRef_fromCString(",abc");
  TEST_ASSERT(StringRef_split(leading, ',', &first, &second), "Should find leading separator");
  TEST_ASSERT(first.length == 0 && first.data == leading.data, "First part should be empty");
  TEST_ASSERT(StringRef_equals(second, StringRef_fromCString("abc")), "Second part is 'abc'");
  StringRef trailing = StringRef_fromCString("abc,");
  TEST_ASSERT(StringRef_split(trailing, ',', &first, &second), "Should find trailing separator");
  TEST_ASSERT(StringRef_equals(first, StringRef_fromCString("abc")), "First part is 'abc'");
  TEST_ASSERT(
      second.length == 0 && second.data == trailing.data + 4, "Second part is empty at the end");

  // Test split empty string
  StringRef empty = StringRef_empty();
  found = StringRef_split(empty, ',', &first, &second);
  TEST_ASSERT(!found, "Should not find separator in empty string");
  TEST_ASSERT(StringRef_isEmpty(first), "First part should be empty");
  TEST_ASSERT(StringRef_isEmpty(second), "Second part should be empty");
}

/// Test trim operation
static void testTrim(void) {
  // Test basic trim
  StringRef ref1 = StringRef_fromCString("  Hello, World!  ");
  StringRef trimmed1 = StringRef_trim(ref1);
  TEST_ASSERT(trimmed1.length == 13, "Trimmed length should be 13");
  TEST_ASSERT(memcmp(trimmed1.data, "Hello, World!", 13) == 0, "Should trim spaces");

  // Test trim with tabs and newlines
  StringRef ref2 = StringRef_fromCString("\t\nHello\r\n");
  StringRef trimmed2 = StringRef_trim(ref2);
  TEST_ASSERT(trimmed2.length == 5, "Trimmed length should be 5");
  TEST_ASSERT(memcmp(trimmed2.data, "Hello", 5) == 0, "Should trim whitespace");

  // Test trim all whitespace
  StringRef ref3 = StringRef_fromCString("   \t\n  ");
  StringRef trimmed3 = StringRef_trim(ref3);
  TEST_ASSERT(StringRef_isEmpty(trimmed3), "Should be empty after trimming all whitespace");
  TEST_ASSERT(trimmed3.data == ref3.data + ref3.length, "All whitespace keeps the position");

  // Test trim empty string
  StringRef empty = StringRef_empty();
  StringRef trimmedEmpty = StringRef_trim(empty);
  TEST_ASSERT(StringRef_isEmpty(trimmedEmpty), "Trimming empty should give empty");

  // Test no trim needed
  StringRef ref4 = StringRef_fromCString("Hello");
  StringRef trimmed4 = StringRef_trim(ref4);
  TEST_ASSERT(StringRef_equals(trimmed4, ref4), "Should be unchanged if no whitespace");
}

/// Test copy and conversion operations
static void testCopyAndConversion(void) {
  StringRef ref = StringRef_fromCString("Hello, World!");

  // Test copy to buffer
  char buffer[10];
  size_t copied = StringRef_copy(ref, buffer, sizeof(buffer));
  TEST_ASSERT(copied == 9, "Should copy 9 characters");
  TEST_ASSERT(strcmp(buffer, "Hello, Wo") == 0, "Should copy and null-terminate");

  // Test copy to exact size buffer
  char buffer2[14];
  copied = StringRef_copy(ref, buffer2, sizeof(buffer2));
  TEST_ASSERT(copied == 13, "Should copy all 13 characters");
  TEST_ASSERT(strcmp(buffer2, "Hello, World!") == 0, "Should copy entire string");

  // Test copy to small buffer
  char buffer3[1];
  copied = StringRef_copy(ref, buffer3, sizeof(buffer3));
  TEST_ASSERT(copied == 0, "Should copy 0 characters to size-1 buffer");
  TEST_ASSERT(buffer3[0] == '\0', "Should null-terminate");

  // A zero-size buffer is not written
  char untouched = 'X';
  TEST_ASSERT(StringRef_copy(ref, &untouched, 0) == 0, "Should copy nothing to a 0-size buffer");
  TEST_ASSERT(untouched == 'X', "Should not write to a 0-size buffer");

  // The buffer may overlap the source, in either direction
  char overlap[8] = "abcdef";
  copied = StringRef_copy(StringRef_fromData(overlap + 1, 5), overlap, sizeof(overlap));
  TEST_ASSERT(copied == 5 && strcmp(overlap, "bcdef") == 0, "Copy to an overlapping lower buffer");
  memcpy(overlap, "abcdef", 7);
  copied = StringRef_copy(StringRef_fromData(overlap, 5), overlap + 1, sizeof(overlap) - 1);
  TEST_ASSERT(
      copied == 5 && strcmp(overlap, "aabcde") == 0, "Copy to an overlapping higher buffer");

  // Test toCString
  char *cstr = StringRef_toCString(ref);
  TEST_ASSERT(strcmp(cstr, "Hello, World!") == 0, "Should create correct C string");
  free(cstr);

  // Test toCString with empty
  StringRef empty = StringRef_empty();
  char *emptyStr = StringRef_toCString(empty);
  TEST_ASSERT(strcmp(emptyStr, "") == 0, "Should create empty C string");
  free(emptyStr);
}

/// Test edge cases
static void testEdgeCases(void) {
  // Test operations on empty StringRef
  StringRef empty = StringRef_empty();

  TEST_ASSERT(StringRef_find(empty, 'a', 0) == SIZE_MAX, "Find in empty should return SIZE_MAX");
  TEST_ASSERT(StringRef_rfind(empty, 'a') == SIZE_MAX, "Rfind in empty should return SIZE_MAX");
  TEST_ASSERT(StringRef_count(empty, 'a') == 0, "Count in empty should return 0");
  TEST_ASSERT(StringRef_substr(empty, 0, 10).length == 0, "Substr of empty should be empty");

  // Slicing an empty StringRef with NULL data must not compute NULL + 0.
  TEST_ASSERT(StringRef_substr(empty, 0, SIZE_MAX).data == NULL, "Substr of NULL is NULL");
  TEST_ASSERT(StringRef_dropFront(empty, 0).data == NULL, "dropFront of NULL is NULL");
  TEST_ASSERT(StringRef_dropFront(empty, 5).length == 0, "dropFront of empty is empty");
  TEST_ASSERT(StringRef_dropBack(empty, 5).length == 0, "dropBack of empty is empty");
  TEST_ASSERT(StringRef_takeFront(empty, 5).length == 0, "takeFront of empty is empty");
  TEST_ASSERT(StringRef_takeBack(empty, 5).data == NULL, "takeBack of NULL is NULL");
  TEST_ASSERT(StringRef_isEmpty(StringRef_trim(empty)), "trim of empty is empty");
  TEST_ASSERT(StringRef_equals(empty, StringRef_fromData("x", 0)), "Empty refs are equal");
  TEST_ASSERT(StringRef_equalsIgnoreCase(empty, empty), "Empty refs are equal ignoring case");
  TEST_ASSERT(StringRef_compare(empty, empty) == 0, "Empty refs compare equal");
  TEST_ASSERT(StringRef_startsWith(empty, empty), "Empty starts with empty");
  TEST_ASSERT(StringRef_endsWith(empty, empty), "Empty ends with empty");
  TEST_ASSERT(StringRef_findString(empty, empty, 0) == 0, "Empty is found in empty at 0");
  StringRef first, second;
  TEST_ASSERT(!StringRef_split(empty, ',', &first, &second), "Split of empty finds nothing");
  char buf[4];
  TEST_ASSERT(StringRef_copy(empty, buf, sizeof(buf)) == 0 && buf[0] == 0, "Copy of empty");

  // A huge from must not overflow from + needle.length.
  StringRef abc = StringRef_fromCString("abc");
  TEST_ASSERT(
      StringRef_findString(abc, StringRef_fromCString("a"), SIZE_MAX) == SIZE_MAX,
      "findString from SIZE_MAX finds nothing");
  TEST_ASSERT(
      StringRef_findString(abc, StringRef_empty(), SIZE_MAX) == SIZE_MAX,
      "findString of empty from SIZE_MAX finds nothing");

  // Test non-null-terminated strings
  const char *data = "Hello, World!";
  StringRef partial = StringRef_fromData(data + 7, 5); // "World" without null terminator

  TEST_ASSERT(partial.length == 5, "Partial should have correct length");
  TEST_ASSERT(StringRef_find(partial, 'r', 0) == 2, "Should find 'r' in partial");

  // Test overlapping comparisons
  StringRef full = StringRef_fromCString(data);
  StringRef sub = StringRef_substr(full, 7, 5);
  TEST_ASSERT(StringRef_equals(sub, partial), "Substring should equal partial");
}

/// Test embedded NUL bytes and bytes >= 0x80, which must be ordinary unsigned characters.
static void testBinaryData(void) {
  StringRef anb = StringRef_fromData("a\0b", 3);
  StringRef anc = StringRef_fromData("a\0c", 3);
  StringRef high = StringRef_fromData("\x80", 1);
  StringRef lowA = StringRef_fromData("a", 1);

  TEST_ASSERT(!StringRef_equals(anb, anc), "Bytes after a NUL are compared");
  TEST_ASSERT(!StringRef_equalsIgnoreCase(anb, anc), "Bytes after a NUL are compared, any case");
  TEST_ASSERT(StringRef_compare(anb, anc) < 0, "Comparison continues past a NUL");
  TEST_ASSERT(StringRef_compare(StringRef_fromData("a", 1), anb) < 0, "A prefix ending at NUL");
  TEST_ASSERT(StringRef_compare(high, lowA) > 0, "0x80 compares above 'a' (unsigned)");
  TEST_ASSERT(StringRef_compare(lowA, high) < 0, "'a' compares below 0x80 (unsigned)");
  TEST_ASSERT(
      !StringRef_equalsIgnoreCase(StringRef_fromData("\xC0", 1), StringRef_fromData("\xE0", 1)),
      "Bytes >= 0x80 are not case-folded");

  TEST_ASSERT(StringRef_find(anb, '\0', 0) == 1, "Find a NUL");
  TEST_ASSERT(StringRef_find(anb, 'b', 0) == 2, "Find past a NUL");
  TEST_ASSERT(StringRef_rfind(anb, '\0') == 1, "Rfind a NUL");
  TEST_ASSERT(StringRef_count(StringRef_fromData("\0x\0", 3), '\0') == 2, "Count NULs");
  TEST_ASSERT(
      StringRef_findString(anb, StringRef_fromData("\0b", 2), 0) == 1, "Find a needle with NUL");
  StringRef highs = StringRef_fromData("x\xff\xfey\xff", 5);
  TEST_ASSERT(StringRef_find(highs, (char)0xff, 0) == 1, "Find a high byte");
  TEST_ASSERT(StringRef_rfind(highs, (char)0xff) == 4, "Rfind a high byte");
  TEST_ASSERT(
      StringRef_findString(highs, StringRef_fromData("\xfey", 2), 0) == 2, "Find high bytes");
  TEST_ASSERT(StringRef_startsWith(anb, StringRef_fromData("a\0", 2)), "Prefix with a NUL");
  TEST_ASSERT(StringRef_endsWith(anb, StringRef_fromData("\0b", 2)), "Suffix with a NUL");
  TEST_ASSERT(!StringRef_endsWith(anb, StringRef_fromData("\0c", 2)), "Suffix differs past NUL");
}

/// Test that the asserted preconditions abort.
static void testPreconditions(void) {
#ifndef NDEBUG
  StringRef abc = StringRef_fromCString("abc");
  StringRef empty = StringRef_empty();
  StringRef first, second;
  TEST_ASSERT_ABORTS((void)StringRef_at(abc, 3), "at() out of range");
  TEST_ASSERT_ABORTS((void)StringRef_front(empty), "front() of empty");
  TEST_ASSERT_ABORTS((void)StringRef_back(empty), "back() of empty");
  TEST_ASSERT_ABORTS((void)StringRef_substr(abc, 4, 0), "substr() start > length");
  TEST_ASSERT_ABORTS((void)StringRef_fromData(NULL, 1), "fromData(NULL, n > 0)");
  TEST_ASSERT_ABORTS((void)StringRef_fromCString(NULL), "fromCString(NULL)");
  TEST_ASSERT_ABORTS((void)StringRef_split(abc, 'b', NULL, &second), "split() NULL first");
  TEST_ASSERT_ABORTS((void)StringRef_split(abc, 'b', &first, NULL), "split() NULL second");
  TEST_ASSERT_ABORTS((void)StringRef_copy(abc, NULL, 4), "copy() NULL buffer");
#endif
}

/// Main test runner
int test_stringref_main(void) {
  testStringRefCreation();
  testCharacterAccess();
  testSubstringOperations();
  testComparison();
  testStartsEndsWith();
  testFindOperations();
  testCountAndSplit();
  testTrim();
  testCopyAndConversion();
  testEdgeCases();
  testBinaryData();
  testPreconditions();

  printf("All StringRef tests passed!\n");
  return 0;
}