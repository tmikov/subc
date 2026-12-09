#ifndef STRINGREF_H
#define STRINGREF_H

/// \file StringRef.h
/// StringRef - Lightweight non-owning reference to a string.
///
/// StringRef provides an efficient way to pass strings around without copying.
/// It consists of a pointer to character data and a length. The string data
/// is NOT owned by StringRef and is NOT required to be null-terminated.
///
/// Key features:
/// - Non-owning: Does not manage memory lifetime
/// - Not null-terminated: Can reference substrings efficiently
/// - Immutable: Cannot modify the referenced string
/// - Lightweight: Just a pointer and length
/// - Zero-copy substring operations
///
/// This is similar to std::string_view in C++17 or llvm::StringRef.
///
/// An empty StringRef may have NULL data (StringRef_empty() returns one), and every function
/// accepts it, except those that require a non-empty reference (at, front, back). Functions
/// returning a StringRef never do pointer arithmetic on NULL data.

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/// Lightweight reference to a string
typedef struct StringRef {
  /// Pointer to the start of the string data (not necessarily null-terminated)
  const char *data;

  /// Length of the string
  size_t length;
} StringRef;

/// Initializes a StringRef from a C string.
///
/// The C string must remain valid for the lifetime of the StringRef.
///
/// \param str C string to reference (must not be NULL)
/// \return Initialized StringRef
static inline StringRef StringRef_fromCString(const char *str) {
  assert(str != NULL && "String cannot be NULL");
  StringRef ref = {str, strlen(str)};
  return ref;
}

/// Initializes a StringRef from a pointer and length.
///
/// The data does not need to be null-terminated. The referenced data
/// must remain valid for the lifetime of the StringRef.
///
/// \param data Pointer to string data (can be NULL if length is 0)
/// \param length Length of the string
/// \return Initialized StringRef
static inline StringRef StringRef_fromData(const char *data, size_t length) {
  assert((data != NULL || length == 0) && "Data cannot be NULL with non-zero length");
  StringRef ref = {data, length};
  return ref;
}

/// Creates an empty StringRef.
///
/// \return Empty StringRef with NULL data and 0 length
static inline StringRef StringRef_empty(void) {
  StringRef ref = {NULL, 0};
  return ref;
}

/// Checks if the StringRef is empty.
///
/// \param ref StringRef to check
/// \return true if length is 0, false otherwise
static inline bool StringRef_isEmpty(StringRef ref) {
  return ref.length == 0;
}

/// Gets the character at the specified index.
///
/// \param ref StringRef instance
/// \param index Index of character to retrieve (must be < length)
/// \return Character at the specified index
static inline char StringRef_at(StringRef ref, size_t index) {
  assert(index < ref.length && "Index out of bounds");
  return ref.data[index];
}

/// Gets a pointer to the first character.
///
/// \param ref StringRef instance (must not be empty)
/// \return Pointer to first character
static inline const char *StringRef_front(StringRef ref) {
  assert(ref.length > 0 && "StringRef is empty");
  return ref.data;
}

/// Gets a pointer to the last character.
///
/// \param ref StringRef instance (must not be empty)
/// \return Pointer to last character
static inline const char *StringRef_back(StringRef ref) {
  assert(ref.length > 0 && "StringRef is empty");
  return ref.data + ref.length - 1;
}

/// Creates a substring reference.
///
/// Returns a new StringRef that references a portion of the original string.
/// This is a zero-copy operation.
///
/// \param ref Original StringRef
/// \param start Starting index (must be <= length)
/// \param length Length of substring, clamped to the length - start characters available. Any
///   value is allowed, including SIZE_MAX to take the rest of the string.
/// \return New StringRef referencing the substring
static inline StringRef StringRef_substr(StringRef ref, size_t start, size_t length) {
  assert(start <= ref.length && "Start index out of bounds");

  // Clamp length to available data, without computing start + length, which can overflow.
  if (length > ref.length - start)
    length = ref.length - start;

  // Don't add an offset of 0 to NULL data: NULL + 0 is undefined.
  StringRef result = {start ? ref.data + start : ref.data, length};
  return result;
}

/// Removes n characters from the front.
///
/// \param ref Original StringRef
/// \param n Number of characters to remove (will be clamped to length)
/// \return New StringRef with first n characters removed
static inline StringRef StringRef_dropFront(StringRef ref, size_t n) {
  if (n > ref.length)
    n = ref.length;
  // Don't add an offset of 0 to NULL data: NULL + 0 is undefined.
  StringRef result = {n ? ref.data + n : ref.data, ref.length - n};
  return result;
}

/// Removes n characters from the back.
///
/// \param ref Original StringRef
/// \param n Number of characters to remove (will be clamped to length)
/// \return New StringRef with last n characters removed
static inline StringRef StringRef_dropBack(StringRef ref, size_t n) {
  if (n > ref.length)
    n = ref.length;
  StringRef result = {ref.data, ref.length - n};
  return result;
}

/// Takes first n characters.
///
/// \param ref Original StringRef
/// \param n Number of characters to take (will be clamped to length)
/// \return New StringRef with only first n characters
static inline StringRef StringRef_takeFront(StringRef ref, size_t n) {
  if (n > ref.length)
    n = ref.length;
  StringRef result = {ref.data, n};
  return result;
}

/// Takes last n characters.
///
/// \param ref Original StringRef
/// \param n Number of characters to take (will be clamped to length)
/// \return New StringRef with only last n characters
static inline StringRef StringRef_takeBack(StringRef ref, size_t n) {
  if (n > ref.length)
    n = ref.length;
  // Don't add an offset of 0 to NULL data: NULL + 0 is undefined.
  size_t start = ref.length - n;
  StringRef result = {start ? ref.data + start : ref.data, n};
  return result;
}

/// Compares two StringRefs for equality.
///
/// \param a First StringRef
/// \param b Second StringRef
/// \return true if equal, false otherwise
bool StringRef_equals(StringRef a, StringRef b);

/// Compares two StringRefs for equality (case-insensitive).
///
/// \param a First StringRef
/// \param b Second StringRef
/// \return true if equal ignoring case, false otherwise
bool StringRef_equalsIgnoreCase(StringRef a, StringRef b);

/// Compares two StringRefs lexicographically, byte by byte as unsigned char (like memcmp).
/// Embedded NUL bytes are ordinary characters.
///
/// \param a First StringRef
/// \param b Second StringRef
/// \return negative if a < b, 0 if equal, positive if a > b
int StringRef_compare(StringRef a, StringRef b);

/// Checks if StringRef starts with the given prefix.
///
/// \param ref StringRef to check
/// \param prefix Prefix to look for
/// \return true if ref starts with prefix, false otherwise
bool StringRef_startsWith(StringRef ref, StringRef prefix);

/// Checks if StringRef starts with the given C string prefix.
///
/// \param ref StringRef to check
/// \param prefix C string prefix to look for, must not be NULL
/// \return true if ref starts with prefix, false otherwise
static inline bool StringRef_startsWithCString(StringRef ref, const char *prefix) {
  return StringRef_startsWith(ref, StringRef_fromCString(prefix));
}

/// Checks if StringRef ends with the given suffix.
///
/// \param ref StringRef to check
/// \param suffix Suffix to look for
/// \return true if ref ends with suffix, false otherwise
bool StringRef_endsWith(StringRef ref, StringRef suffix);

/// Checks if StringRef ends with the given C string suffix.
///
/// \param ref StringRef to check
/// \param suffix C string suffix to look for, must not be NULL
/// \return true if ref ends with suffix, false otherwise
static inline bool StringRef_endsWithCString(StringRef ref, const char *suffix) {
  return StringRef_endsWith(ref, StringRef_fromCString(suffix));
}

/// Finds the first occurrence of a character.
///
/// \param ref StringRef to search
/// \param ch Character to find
/// \param from Starting index for search; any value is allowed
/// \return Index of first occurrence at or after \p from, or SIZE_MAX if not found
size_t StringRef_find(StringRef ref, char ch, size_t from);

/// Finds the first occurrence of a substring.
///
/// \param ref StringRef to search
/// \param needle Substring to find
/// \param from Starting index for search; any value is allowed
/// \return Index of first occurrence at or after \p from, or SIZE_MAX if not found. An empty
///   needle is found at \p from if from <= length.
size_t StringRef_findString(StringRef ref, StringRef needle, size_t from);

/// Finds the last occurrence of a character.
///
/// \param ref StringRef to search
/// \param ch Character to find
/// \return Index of last occurrence, or SIZE_MAX if not found
size_t StringRef_rfind(StringRef ref, char ch);

/// Checks if StringRef contains the given character.
///
/// \param ref StringRef to search
/// \param ch Character to find
/// \return true if character is found, false otherwise
static inline bool StringRef_contains(StringRef ref, char ch) {
  return StringRef_find(ref, ch, 0) != SIZE_MAX;
}

/// Checks if StringRef contains the given substring.
///
/// \param ref StringRef to search
/// \param needle Substring to find
/// \return true if substring is found, false otherwise
static inline bool StringRef_containsString(StringRef ref, StringRef needle) {
  return StringRef_findString(ref, needle, 0) != SIZE_MAX;
}

/// Counts occurrences of a character.
///
/// \param ref StringRef to search
/// \param ch Character to count
/// \return Number of occurrences
size_t StringRef_count(StringRef ref, char ch);

/// Splits the string at the first occurrence of a separator.
///
/// If the separator is found, splits the string into two parts.
/// If not found, first part contains the whole string, second part is empty.
///
/// \param ref StringRef to split
/// \param separator Character to split on
/// \param first Output for first part (before separator), must not be NULL
/// \param second Output for second part (after separator), must not be NULL
/// \return true if separator was found, false otherwise
bool StringRef_split(StringRef ref, char separator, StringRef *first, StringRef *second);

/// Removes leading and trailing whitespace.
///
/// Whitespace is defined as space, tab, newline, and carriage return.
///
/// \param ref StringRef to trim
/// \return New StringRef with whitespace removed, pointing into \p ref (NULL only if \p ref's
///   data is NULL). If nothing is left, it is the empty reference just after the whitespace.
StringRef StringRef_trim(StringRef ref);

/// Copies StringRef content to a buffer.
///
/// Copies up to bufferSize-1 characters and null-terminates the result. The buffer may
/// overlap the referenced data.
///
/// \param ref StringRef to copy
/// \param buffer Destination buffer, must not be NULL
/// \param bufferSize Size of destination buffer. If it is 0, nothing is written.
/// \return Number of characters copied (not including null terminator)
size_t StringRef_copy(StringRef ref, char *buffer, size_t bufferSize);

/// Creates a null-terminated C string from StringRef.
///
/// Allocates memory using xmalloc. Caller must free the result.
///
/// \param ref StringRef to convert
/// \return Newly allocated null-terminated string (never NULL)
char *StringRef_toCString(StringRef ref);

#endif // STRINGREF_H