#ifndef STRINGBUFFER_H
#define STRINGBUFFER_H

/// \file StringBuffer.h
/// StringBuffer - Dynamic string implementation with small string optimization.
///
/// StringBuffer provides a std::string-like interface for C, with automatic
/// memory management and efficient operations. It uses small string optimization
/// to avoid heap allocations for strings up to 15 characters (plus null terminator).
///
/// Key features:
/// - Automatic memory management with growth strategy
/// - Small string optimization (16-byte embedded buffer)
/// - Null-terminated strings for C compatibility
/// - Efficient append, insert, and substring operations
/// - Non-NULL pointer requirement (asserted in all functions)

#include "CompilerSupport.h"

#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>

/// Small string optimization buffer size (including null terminator)
#define STRINGBUFFER_SSO_SIZE 16

/// StringBuffer structure with small string optimization
typedef struct StringBuffer {
#ifndef NDEBUG
  unsigned _initTag_;
#endif
  /// Current length of the string (excluding null terminator)
  size_t length;

  /// Current capacity of the allocated buffer (excluding null terminator)
  size_t capacity;

  /// Pointer to string data (either embedded buffer or heap-allocated)
  char *data;

  /// Small string optimization buffer
  char ssoBuffer[STRINGBUFFER_SSO_SIZE];
} StringBuffer;

/// Initializes an empty StringBuffer.
///
/// The StringBuffer is initialized with the small string optimization buffer
/// and zero length. Never fails - aborts on allocation failure.
///
/// \param sb StringBuffer to initialize (must not be NULL)
void StringBuffer_init(StringBuffer *sb);

#ifndef NDEBUG
/// Used to check if a StringBuffer is initialized in debug builds.
static inline bool StringBuffer_isInitialized(const StringBuffer *sb) {
  return sb->_initTag_ == 684169333;
}
#endif

/// Initializes a StringBuffer from a C string.
///
/// Copies the content of the provided C string into the StringBuffer.
/// Uses small string optimization if the string fits.
///
/// \param sb StringBuffer to initialize (must not be NULL)
/// \param str C string to copy (must not be NULL)
void StringBuffer_initFromCString(StringBuffer *sb, const char *str);

/// Initializes a StringBuffer from a substring.
///
/// Copies the specified portion of the source string into the StringBuffer.
/// Uses small string optimization if the substring fits.
///
/// \param sb StringBuffer to initialize (must not be NULL)
/// \param str Source string (must not be NULL)
/// \param start Starting index in the source string
/// \param length Number of characters to copy
/// \return true if successful, false if indices are invalid
bool StringBuffer_initSubstring(StringBuffer *sb, const char *str, size_t start, size_t length);

/// Initializes a StringBuffer with specified initial capacity.
///
/// Pre-allocates memory for the specified capacity to avoid reallocations
/// during subsequent operations.
///
/// \param sb StringBuffer to initialize (must not be NULL)
/// \param initialCapacity Initial capacity to allocate
void StringBuffer_initWithCapacity(StringBuffer *sb, size_t initialCapacity);

/// Finalizes a StringBuffer and frees its associated memory.
///
/// Does not free the StringBuffer struct itself (for stack allocation).
///
/// \param sb StringBuffer to finalize (must not be NULL)
void StringBuffer_done(StringBuffer *sb);

/// "Steal" the data buffer from the StringBuffer, which no longer owns it.
char *StringBuffer_steal(StringBuffer *sb, size_t *length);

/// Gets the character at the specified index.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param index Index of character to retrieve (must be < length)
/// \return Character at the specified index
static inline char StringBuffer_charAt(const StringBuffer *sb, size_t index) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(index < sb->length && "Index out of bounds");
  return sb->data[index];
}

/// Sets the character at the specified index.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param index Index of character to set (must be < length)
/// \param ch Character to set
static inline void StringBuffer_setCharAt(StringBuffer *sb, size_t index, char ch) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(index < sb->length && "Index out of bounds");
  sb->data[index] = ch;
}

/// Appends a sequence of characters to the StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param begin Pointer to the start of the character sequence.
/// \param end Pointer to the end of the character sequence (exclusive).
void StringBuffer_appendSequence(StringBuffer *sb, const char *begin, const char *end);

/// Appends a C string to the StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param str C string to append (must not be NULL)
void StringBuffer_append(StringBuffer *sb, const char *str);

/// Internal slow-path for pushBack when growth is needed
/// \param sb StringBuffer instance (must not be NULL)
/// \param ch Character to append
void StringBuffer_pushBackSlow(StringBuffer *sb, char ch);

/// Appends a single character to the StringBuffer (fast inline path).
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param ch Character to append
static inline void StringBuffer_pushBack(StringBuffer *sb, char ch) {
  assert(sb != NULL && "StringBuffer cannot be NULL");

  if (sb->length < sb->capacity) {
    // Fast path - we have capacity
    sb->data[sb->length] = ch;
    sb->length++;
    sb->data[sb->length] = '\0';
  } else {
    // Slow path - need to grow
    StringBuffer_pushBackSlow(sb, ch);
  }
}

/// Appends a substring to the StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param str Source string (must not be NULL)
/// \param start Starting index in the source string
/// \param length Number of characters to append
void StringBuffer_appendSubstring(StringBuffer *sb, const char *str, size_t start, size_t length);

/// Appends another StringBuffer to this StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param other StringBuffer to append (must not be NULL)
void StringBuffer_appendStringBuffer(StringBuffer *sb, const StringBuffer *other);

/// Prepends a C string to the StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param str C string to prepend (must not be NULL)
void StringBuffer_prepend(StringBuffer *sb, const char *str);

/// Inserts a C string at the specified position.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param index Position to insert at (must be <= length)
/// \param str C string to insert (must not be NULL)
void StringBuffer_insert(StringBuffer *sb, size_t index, const char *str);

/// Removes characters from the StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param start Starting index of removal (must be < length)
/// \param length Number of characters to remove
void StringBuffer_remove(StringBuffer *sb, size_t start, size_t length);

/// Clears the StringBuffer, setting length to 0.
///
/// Does not deallocate memory, allowing for efficient reuse.
///
/// \param sb StringBuffer instance (must not be NULL)
void StringBuffer_clear(StringBuffer *sb);

/// Reserves capacity for at least the specified number of characters.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param newCapacity Minimum capacity to ensure
void StringBuffer_reserve(StringBuffer *sb, size_t newCapacity);

/// Shrinks the capacity to fit the current length.
///
/// May switch back to small string optimization if the string is small enough.
///
/// \param sb StringBuffer instance (must not be NULL)
void StringBuffer_shrinkToFit(StringBuffer *sb);

/// Compares two StringBuffer instances for equality.
///
/// \param sb1 First StringBuffer (must not be NULL)
/// \param sb2 Second StringBuffer (must not be NULL)
/// \return true if strings are equal, false otherwise
bool StringBuffer_equals(const StringBuffer *sb1, const StringBuffer *sb2);

/// Compares two StringBuffer instances lexicographically.
///
/// \param sb1 First StringBuffer (must not be NULL)
/// \param sb2 Second StringBuffer (must not be NULL)
/// \return negative if sb1 < sb2, 0 if equal, positive if sb1 > sb2
int StringBuffer_compare(const StringBuffer *sb1, const StringBuffer *sb2);

/// Finds the first occurrence of a character in the StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param ch Character to find
/// \param startIndex Index to start searching from
/// \return Index of first occurrence, or SIZE_MAX if not found
size_t StringBuffer_indexOf(const StringBuffer *sb, char ch, size_t startIndex);

/// Finds the first occurrence of a substring in the StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param substr Substring to find (must not be NULL)
/// \param startIndex Index to start searching from
/// \return Index of first occurrence, or SIZE_MAX if not found
size_t StringBuffer_indexOfString(const StringBuffer *sb, const char *substr, size_t startIndex);

/// Finds the last occurrence of a character in the StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param ch Character to find
/// \return Index of last occurrence, or SIZE_MAX if not found
size_t StringBuffer_lastIndexOf(const StringBuffer *sb, char ch);

// Printf-style formatting functions

/// Formats a string using printf-style formatting, replacing the buffer contents.
///
/// Uses vsnprintf internally with automatic buffer growth to handle any size output.
/// The StringBuffer is cleared before formatting.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param format Printf-style format string (must not be NULL)
/// \param args Variable argument list
void StringBuffer_vsprintf(StringBuffer *sb, const char *format, va_list args);

/// Formats a string using printf-style formatting, replacing the buffer contents.
///
/// Convenience wrapper around StringBuffer_vsprintf.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param format Printf-style format string (must not be NULL)
void StringBuffer_sprintf(StringBuffer *sb, const char *format, ...) COMPILER_FORMAT(2, 3);

/// Formats a string using printf-style formatting and appends to the buffer.
///
/// Uses vsnprintf internally with automatic buffer growth to handle any size output.
/// The formatted string is appended to the existing content.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param format Printf-style format string (must not be NULL)
/// \param args Variable argument list
void StringBuffer_appendVsprintf(StringBuffer *sb, const char *format, va_list args);

/// Formats a string using printf-style formatting and appends to the buffer.
///
/// Convenience wrapper around StringBuffer_appendVsprintf.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param format Printf-style format string (must not be NULL)
void StringBuffer_appendSprintf(StringBuffer *sb, const char *format, ...) COMPILER_FORMAT(2, 3);

#endif // STRINGBUFFER_H
