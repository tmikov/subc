/// \file test_string_table.c
/// Unit tests for the string interning table.

#include "StringTable.h"

#include "BumpAlloc.h"
#include "StringRefKey.h"
#include "test_common.h"

#include <string.h>

/// Test basic string interning
static void testBasicInterning(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 64 * 1024, 4096);

  StringTable table;
  StringTable_init(&table, &alloc);

  // Test interning a string
  StringRef hello = StringRef_fromCString("hello");
  const UniqString *str1 = StringTable_getString(&table, hello);

  TEST_ASSERT(str1 != NULL, "getString should return non-NULL");
  TEST_ASSERT(str1->str.length == 5, "String length should be 5");
  TEST_ASSERT(memcmp(str1->str.data, "hello", 5) == 0, "String data should match");
  TEST_ASSERT(str1->data[5] == '\0', "String should be null-terminated");

  // Test that same string returns same pointer
  const UniqString *str2 = StringTable_getString(&table, hello);
  TEST_ASSERT(str1 == str2, "Same string should return same UniqString pointer");

  // Test with a different StringRef to same content
  const char *hello2 = "hello";
  StringRef helloRef2 = StringRef_fromCString(hello2);
  const UniqString *str3 = StringTable_getString(&table, helloRef2);
  TEST_ASSERT(str1 == str3, "Same content should return same UniqString pointer");

  StringTable_done(&table);
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test interning different strings
static void testDifferentStrings(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 64 * 1024, 4096);

  StringTable table;
  StringTable_init(&table, &alloc);

  StringRef str1 = StringRef_fromCString("hello");
  StringRef str2 = StringRef_fromCString("world");
  StringRef str3 = StringRef_fromCString("hello world");

  const UniqString *uniq1 = StringTable_getString(&table, str1);
  const UniqString *uniq2 = StringTable_getString(&table, str2);
  const UniqString *uniq3 = StringTable_getString(&table, str3);

  // All should be different
  TEST_ASSERT(uniq1 != uniq2, "Different strings should have different pointers");
  TEST_ASSERT(uniq1 != uniq3, "Different strings should have different pointers");
  TEST_ASSERT(uniq2 != uniq3, "Different strings should have different pointers");

  // But content should be correct
  TEST_ASSERT(StringRef_equals(uniq1->str, str1), "Content should match");
  TEST_ASSERT(StringRef_equals(uniq2->str, str2), "Content should match");
  TEST_ASSERT(StringRef_equals(uniq3->str, str3), "Content should match");

  StringTable_done(&table);
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test empty string interning
static void testEmptyString(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 64 * 1024, 4096);

  StringTable table;
  StringTable_init(&table, &alloc);

  StringRef empty = StringRef_fromCString("");
  const UniqString *str1 = StringTable_getString(&table, empty);

  TEST_ASSERT(str1 != NULL, "Empty string should be interned");
  TEST_ASSERT(str1->str.length == 0, "Empty string length should be 0");
  TEST_ASSERT(str1->data[0] == '\0', "Empty string should be null-terminated");

  // Should return same pointer for another empty string
  StringRef empty2 = StringRef_fromData("anything", 0);
  const UniqString *str2 = StringTable_getString(&table, empty2);
  TEST_ASSERT(str1 == str2, "Empty strings should return same pointer");

  StringTable_done(&table);
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test substring interning
static void testSubstrings(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 64 * 1024, 4096);

  StringTable table;
  StringTable_init(&table, &alloc);

  const char *fullString = "Hello, World!";

  // Intern substrings
  StringRef hello = StringRef_fromData(fullString, 5); // "Hello"
  StringRef world = StringRef_fromData(fullString + 7, 5); // "World"
  StringRef comma = StringRef_fromData(fullString + 5, 1); // ","

  const UniqString *uniqHello = StringTable_getString(&table, hello);
  const UniqString *uniqWorld = StringTable_getString(&table, world);
  const UniqString *uniqComma = StringTable_getString(&table, comma);

  // Verify they are properly null-terminated
  TEST_ASSERT(strcmp(uniqHello->data, "Hello") == 0, "Hello should be properly terminated");
  TEST_ASSERT(strcmp(uniqWorld->data, "World") == 0, "World should be properly terminated");
  TEST_ASSERT(strcmp(uniqComma->data, ",") == 0, "Comma should be properly terminated");

  // Verify that StringRef points to the interned data
  TEST_ASSERT(uniqHello->str.data == uniqHello->data, "StringRef should point to interned data");
  TEST_ASSERT(uniqWorld->str.data == uniqWorld->data, "StringRef should point to interned data");
  TEST_ASSERT(uniqComma->str.data == uniqComma->data, "StringRef should point to interned data");

  StringTable_done(&table);
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test with many strings to verify table growth and allocator usage
static void testManyStrings(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 64 * 1024, 4096);

  StringTable table;
  StringTable_init(&table, &alloc);

  const size_t numStrings = 1000;
  const UniqString *strings[1000];
  char buffer[32];

  // Intern many unique strings
  for (size_t i = 0; i < numStrings; i++) {
    snprintf(buffer, sizeof(buffer), "string_%zu", i);
    StringRef ref = StringRef_fromCString(buffer);
    strings[i] = StringTable_getString(&table, ref);
    TEST_ASSERT(strings[i] != NULL, "All strings should be interned");
  }

  // Verify all are different
  for (size_t i = 0; i < numStrings; i++) {
    for (size_t j = i + 1; j < numStrings; j++) {
      TEST_ASSERT(strings[i] != strings[j], "Different strings should have different pointers");
    }
  }

  // Verify we can still find them
  for (size_t i = 0; i < numStrings; i++) {
    snprintf(buffer, sizeof(buffer), "string_%zu", i);
    StringRef ref = StringRef_fromCString(buffer);
    const UniqString *found = StringTable_getString(&table, ref);
    TEST_ASSERT(found == strings[i], "Should find the same interned string");
  }

  StringTable_done(&table);
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test very long strings
static void testLongStrings(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 128 * 1024, 8192);

  StringTable table;
  StringTable_init(&table, &alloc);

  // Create a very long string
  char longStr[2048];
  memset(longStr, 'x', sizeof(longStr) - 1);
  longStr[sizeof(longStr) - 1] = '\0';

  StringRef longRef = StringRef_fromCString(longStr);
  const UniqString *uniq1 = StringTable_getString(&table, longRef);

  TEST_ASSERT(uniq1 != NULL, "Long string should be interned");
  TEST_ASSERT(uniq1->str.length == sizeof(longStr) - 1, "Length should match");
  TEST_ASSERT(memcmp(uniq1->str.data, longStr, sizeof(longStr) - 1) == 0, "Content should match");
  TEST_ASSERT(uniq1->data[sizeof(longStr) - 1] == '\0', "Should be null-terminated");

  // Same long string should return same pointer
  const UniqString *uniq2 = StringTable_getString(&table, longRef);
  TEST_ASSERT(uniq1 == uniq2, "Same long string should return same pointer");

  // Slightly different long string
  longStr[1000] = 'y';
  StringRef diffRef = StringRef_fromCString(longStr);
  const UniqString *uniq3 = StringTable_getString(&table, diffRef);
  TEST_ASSERT(uniq1 != uniq3, "Different long strings should have different pointers");

  StringTable_done(&table);
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test case sensitivity
static void testCaseSensitivity(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 64 * 1024, 4096);

  StringTable table;
  StringTable_init(&table, &alloc);

  StringRef lower = StringRef_fromCString("hello");
  StringRef upper = StringRef_fromCString("HELLO");
  StringRef mixed = StringRef_fromCString("HeLLo");

  const UniqString *uniqLower = StringTable_getString(&table, lower);
  const UniqString *uniqUpper = StringTable_getString(&table, upper);
  const UniqString *uniqMixed = StringTable_getString(&table, mixed);

  // All should be different
  TEST_ASSERT(uniqLower != uniqUpper, "Case-different strings should be different");
  TEST_ASSERT(uniqLower != uniqMixed, "Case-different strings should be different");
  TEST_ASSERT(uniqUpper != uniqMixed, "Case-different strings should be different");

  // Verify content
  TEST_ASSERT(strcmp(uniqLower->data, "hello") == 0, "Content should match");
  TEST_ASSERT(strcmp(uniqUpper->data, "HELLO") == 0, "Content should match");
  TEST_ASSERT(strcmp(uniqMixed->data, "HeLLo") == 0, "Content should match");

  StringTable_done(&table);
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test with custom capacity
static void testCustomCapacity(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 64 * 1024, 4096);

  StringTable table;
  StringTable_initWithCapacity(&table, &alloc, 16); // Small initial capacity

  // Add enough strings to force growth
  char buffer[32];
  for (size_t i = 0; i < 50; i++) {
    snprintf(buffer, sizeof(buffer), "str_%zu", i);
    StringRef ref = StringRef_fromCString(buffer);
    const UniqString *uniq = StringTable_getString(&table, ref);
    TEST_ASSERT(uniq != NULL, "Should intern all strings despite small initial capacity");
  }

  // Verify we can still find them after growth
  for (size_t i = 0; i < 50; i++) {
    snprintf(buffer, sizeof(buffer), "str_%zu", i);
    StringRef ref = StringRef_fromCString(buffer);
    const UniqString *found = StringTable_getString(&table, ref);
    TEST_ASSERT(found != NULL, "Should find all strings after growth");
  }

  StringTable_done(&table);
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test Unicode strings (UTF-8)
static void testUnicodeStrings(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 64 * 1024, 4096);

  StringTable table;
  StringTable_init(&table, &alloc);

  // Test with various Unicode strings
  const char *unicode[] = {
      "Hello, 世界", // Chinese
      "Привет мир", // Russian
      "🌍🌎🌏", // Emojis
      "café", // Accented characters
      "𝓗𝓮𝓵𝓵𝓸", // Mathematical bold script
  };

  const UniqString *interned[5];

  // Intern all strings
  for (size_t i = 0; i < 5; i++) {
    StringRef ref = StringRef_fromCString(unicode[i]);
    interned[i] = StringTable_getString(&table, ref);
    TEST_ASSERT(interned[i] != NULL, "Should intern Unicode strings");
    TEST_ASSERT(strcmp(interned[i]->data, unicode[i]) == 0, "Unicode content should match");
  }

  // Verify they return the same pointers
  for (size_t i = 0; i < 5; i++) {
    StringRef ref = StringRef_fromCString(unicode[i]);
    const UniqString *found = StringTable_getString(&table, ref);
    TEST_ASSERT(found == interned[i], "Should return same pointer for Unicode strings");
  }

  StringTable_done(&table);
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test that table doesn't own the allocator
static void testAllocatorOwnership(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 64 * 1024, 4096);

  // Create and destroy multiple tables with same allocator
  for (int i = 0; i < 3; i++) {
    StringTable table;
    StringTable_init(&table, &alloc);

    char buffer[32];
    snprintf(buffer, sizeof(buffer), "iteration_%d", i);
    StringRef ref = StringRef_fromCString(buffer);
    const UniqString *uniq = StringTable_getString(&table, ref);
    TEST_ASSERT(uniq != NULL, "Should intern string");

    StringTable_done(&table);
    // Allocator should still be valid
  }

  // Create another table with the same allocator
  StringTable table;
  StringTable_init(&table, &alloc);

  StringRef ref = StringRef_fromCString("final");
  const UniqString *uniq = StringTable_getString(&table, ref);
  TEST_ASSERT(uniq != NULL, "Allocator should still work after multiple table creations");

  StringTable_done(&table);
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test that done() asserts on NULL and that a second done() is harmless.
static void testDone(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 64 * 1024, 4096);

  StringTable table;
  StringTable_init(&table, &alloc);
  const UniqString *str = StringTable_getString(&table, StringRef_fromCString("kept"));
  StringTable_done(&table);
  StringTable_done(&table);
  TEST_ASSERT(memcmp(str->data, "kept", 5) == 0, "Strings should outlive the table");

#ifndef NDEBUG
  TEST_ASSERT_ABORTS(StringTable_done(NULL), "done(NULL) should assert");
  StringTable_init(&table, &alloc);
  TEST_ASSERT_ABORTS(
      StringTable_getString(&table, StringRef_empty()), "a key with NULL data should assert");
  StringTable_done(&table);
#endif

  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// Test that strings with embedded NUL bytes are compared over their whole length.
static void testEmbeddedNul(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 1024, 64 * 1024, 4096);

  StringTable table;
  StringTable_init(&table, &alloc);

  // Two keys of equal length that differ only after the NUL and share a bucket at the default
  // capacity of 256, so that the table must compare them past the NUL. The second key is
  // searched for: the hash function differs between hosts.
  const char k1[] = {'a', 0, 1, 2};
  char k2[] = {'a', 0, 1, 2};
  StringRef r1 = StringRef_fromData(k1, 4);
  StringRef r2 = StringRef_fromData(k2, 4);
  bool found = false;
  for (int b2 = 0; b2 < 256 && !found; ++b2) {
    for (int b3 = 0; b3 < 256 && !found; ++b3) {
      k2[2] = (char)b2;
      k2[3] = (char)b3;
      found = memcmp(k1, k2, 4) != 0 &&
          (StringRefKey_hashKey(&r1) & 255) == (StringRefKey_hashKey(&r2) & 255);
    }
  }
  TEST_ASSERT(found, "a second key should share a bucket with the first");

  const UniqString *s1 = StringTable_getString(&table, r1);
  const UniqString *s2 = StringTable_getString(&table, r2);
  TEST_ASSERT(s1 != s2, "Strings differing only after a NUL should be distinct");
  TEST_ASSERT(s1->str.length == 4 && memcmp(s1->data, k1, 4) == 0, "All bytes are copied");
  TEST_ASSERT(s2->str.length == 4 && memcmp(s2->data, k2, 4) == 0, "All bytes are copied");
  TEST_ASSERT(s1->data[4] == '\0', "The copy is null-terminated after the length");

  // Separate copies of each key find their own UniqString.
  char k1Copy[] = {'a', 0, 1, 2};
  char k2Copy[4];
  memcpy(k2Copy, k2, 4);
  TEST_ASSERT(
      StringTable_getString(&table, StringRef_fromData(k1Copy, 4)) == s1,
      "A copy of the first key should give its UniqString");
  TEST_ASSERT(
      StringTable_getString(&table, StringRef_fromData(k2Copy, 4)) == s2,
      "A copy of the second key should give its UniqString");

  // A prefix ending before the NUL is a different string.
  const UniqString *s3 = StringTable_getString(&table, StringRef_fromData(k1, 1));
  TEST_ASSERT(s3 != s1 && s3 != s2, "A prefix ending before the NUL should be distinct");

  StringTable_done(&table);
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// A new string has both user slots NULL, and each slot keeps its own value.
static void testUserData(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable table;
  StringTable_init(&table, &alloc);
  // Dirty the memory the strings will take, so that a slot left unset is not NULL by chance.
  memset(alloc.current_, 0xA5, (size_t)(alloc.end_ - alloc.current_));

  int datum0, datum1;
  const UniqString *s1 = StringTable_getString(&table, StringRef_fromCString("data"));
  for (unsigned i = 0; i < STRING_TABLE_USER_SLOTS; ++i)
    TEST_ASSERT(s1->userData[i] == NULL, "A new string should have no user data");
  ((UniqStringM *)s1)->userData[0] = &datum0;
  TEST_ASSERT(s1->userData[1] == NULL, "Writing slot 0 leaves slot 1 alone");
  ((UniqStringM *)s1)->userData[1] = &datum1;
  const UniqString *again = StringTable_getString(&table, StringRef_fromCString("data"));
  TEST_ASSERT(again->userData[0] == &datum0, "Slot 0 should stay with the string");
  TEST_ASSERT(again->userData[1] == &datum1, "Slot 1 should stay with the string");
  const UniqString *s2 = StringTable_getString(&table, StringRef_fromCString("other"));
  for (unsigned i = 0; i < STRING_TABLE_USER_SLOTS; ++i)
    TEST_ASSERT(s2->userData[i] == NULL, "Another new string should have no user data");

  StringTable_done(&table);
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

/// One client at a time claims a slot of a table; the slots are independent; after a release
/// another client may claim the slot. A claim of a claimed slot, or a release by a client that
/// does not hold the claim, is an assertion failure.
static void testUserDataClaim(void) {
  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 1024);
  StringTable table;
  StringTable_init(&table, &alloc);

  int first = 0, second = 0;
  StringTable_claimUserData(&table, 0, &first);
  StringTable_claimUserData(&table, 1, &second);
#ifndef NDEBUG
  TEST_ASSERT_ABORTS_WITH(
      StringTable_claimUserData(&table, 0, &second),
      "the user data of the table is claimed already",
      "A second claim of a claimed slot is rejected");
  TEST_ASSERT_ABORTS_WITH(
      StringTable_claimUserData(&table, 1, &first),
      "the user data of the table is claimed already",
      "A second claim of slot 1 is rejected");
  TEST_ASSERT_ABORTS_WITH(
      StringTable_releaseUserData(&table, 0, &second),
      "the client does not hold the claim",
      "A release by another client is rejected");
#endif
  StringTable_releaseUserData(&table, 0, &first);
  StringTable_claimUserData(&table, 0, &second);
#ifndef NDEBUG
  TEST_ASSERT_ABORTS_WITH(
      StringTable_claimUserData(&table, 1, &first),
      "the user data of the table is claimed already",
      "Releasing slot 0 does not release slot 1");
#endif
  StringTable_releaseUserData(&table, 0, &second);
  StringTable_releaseUserData(&table, 1, &second);

  StringTable_done(&table);
  BumpAlloc_done(&alloc);
  TEST_PASS();
}

int test_string_table_main(void) {
  testBasicInterning();
  testDifferentStrings();
  testEmptyString();
  testSubstrings();
  testManyStrings();
  testLongStrings();
  testCaseSensitivity();
  testCustomCapacity();
  testUnicodeStrings();
  testAllocatorOwnership();
  testDone();
  testEmbeddedNul();
  testUserData();
  testUserDataClaim();

  return 0;
}