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
/// - Automatic memory management with geometric growth; allocation failure aborts
/// - Small string optimization (16-byte embedded buffer)
/// - The contents are always null-terminated (data[length] == '\0') for C
///   compatibility, but may also contain embedded null bytes. Functions that take
///   a C string (const char *) read it up to its first null byte; all other
///   operations use the explicit length.
/// - Functions that add characters accept a source pointing into the buffer itself.
/// - Any operation that grows or shrinks the storage invalidates pointers into data.
/// - StringBuffer pointers must not be NULL and must be initialized (asserted).
/// - A StringBuffer must not be copied or moved by value (assigned, returned, passed by value,
///   or relocated with memcpy/realloc, including as a field of a containing struct or an
///   element of a container that relocates its elements): while the contents fit in the
///   built-in buffer, data points into the struct itself, so the copy would alias the
///   original. Pass pointers instead, and use StringBuffer_steal() to transfer the contents.
///   Debug builds catch some copies of a short string (asserted).
/// - A length or capacity that leaves no room in size_t for the null terminator
///   aborts the program.

#include "CompilerSupport.h"

#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>

/// Small string optimization buffer size (including null terminator)
#define STRINGBUFFER_SSO_SIZE 16

/// Value of _initTag_ in an initialized StringBuffer (debug builds only).
#define STRINGBUFFER_INIT_TAG 684169333

/// StringBuffer structure with small string optimization.
///
/// The fields may be read directly; modify them only through the functions below. The struct
/// must not be copied or moved by value (see the file comment).
typedef struct StringBuffer {
#ifndef NDEBUG
  /// STRINGBUFFER_INIT_TAG once initialized; used to catch use of uninitialized buffers.
  unsigned _initTag_;
#endif
  /// Current length of the string (excluding null terminator)
  size_t length;

  /// Current capacity of the storage (excluding null terminator). At least
  /// STRINGBUFFER_SSO_SIZE - 1.
  size_t capacity;

  /// Pointer to string data (either ssoBuffer or heap-allocated). Never NULL;
  /// data[length] is always '\0'.
  char *data;

  /// Small string optimization buffer
  char ssoBuffer[STRINGBUFFER_SSO_SIZE];
} StringBuffer;

/// Initializes an empty StringBuffer.
///
/// The StringBuffer uses the small string optimization buffer and does not
/// allocate.
///
/// \param sb StringBuffer to initialize (must not be NULL)
void StringBuffer_init(StringBuffer *sb);

#ifndef NDEBUG
/// Used to check if a StringBuffer is initialized in debug builds.
///
/// \param sb StringBuffer to check (must not be NULL)
/// \return true if \p sb was initialized by one of the init functions
static inline bool StringBuffer_isInitialized(const StringBuffer *sb) {
  return sb->_initTag_ == STRINGBUFFER_INIT_TAG;
}

/// Used to check, in debug builds, that a StringBuffer has not been copied or moved by value
/// while its contents are in the built-in buffer. The built-in buffer is in use exactly when
/// the capacity is STRINGBUFFER_SSO_SIZE - 1, and then data must point to this struct's own
/// ssoBuffer. (A copy of a heap-allocated StringBuffer is not detected.)
///
/// \param sb StringBuffer to check (must not be NULL)
/// \return false if \p sb is a by-value copy of a StringBuffer using its built-in buffer
static inline bool StringBuffer_isNotMoved(const StringBuffer *sb) {
  return (sb->data == sb->ssoBuffer) == (sb->capacity == STRINGBUFFER_SSO_SIZE - 1);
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
/// Uses small string optimization if the substring fits. \p sb is initialized
/// even on failure (as an empty string), so it must be finalized with
/// StringBuffer_done either way.
///
/// \param sb StringBuffer to initialize (must not be NULL)
/// \param str Source C string (must not be NULL)
/// \param start Starting index in the source string
/// \param length Number of characters to copy
/// \return true if successful, false (leaving \p sb empty) if the range
///   [start, start + length) does not lie within strlen(str)
bool StringBuffer_initSubstring(StringBuffer *sb, const char *str, size_t start, size_t length);

/// Initializes a StringBuffer with specified initial capacity.
///
/// Pre-allocates memory for the specified capacity to avoid reallocations
/// during subsequent operations. A capacity that fits in the small string
/// optimization buffer does not allocate.
///
/// \param sb StringBuffer to initialize (must not be NULL)
/// \param initialCapacity Initial capacity (excluding null terminator); the
///   resulting capacity is max(initialCapacity, STRINGBUFFER_SSO_SIZE - 1)
void StringBuffer_initWithCapacity(StringBuffer *sb, size_t initialCapacity);

/// Finalizes a StringBuffer and frees its associated memory.
///
/// Does not free the StringBuffer struct itself (for stack allocation). Leaves
/// \p sb as an empty, initialized StringBuffer, so calling done again is
/// harmless.
///
/// \param sb StringBuffer to finalize (must not be NULL)
void StringBuffer_done(StringBuffer *sb);

/// Takes ownership of the contents and leaves \p sb empty.
///
/// If the contents are in the small string optimization buffer they are copied
/// to a new heap block, so the result is always heap-allocated. \p sb stays
/// initialized and may be reused; it still needs StringBuffer_done eventually.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param length If not NULL, receives the length of the contents (excluding the
///   null terminator)
/// \return The null-terminated contents, to be released with free()
char *StringBuffer_steal(StringBuffer *sb, size_t *length);

/// Gets the character at the specified index.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param index Index of character to retrieve (must be < length)
/// \return Character at the specified index
static inline char StringBuffer_charAt(const StringBuffer *sb, size_t index) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb) && "StringBuffer is not initialized");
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
  assert(StringBuffer_isInitialized(sb) && "StringBuffer is not initialized");
  assert(StringBuffer_isNotMoved(sb) && "StringBuffer was copied or moved by value");
  assert(index < sb->length && "Index out of bounds");
  sb->data[index] = ch;
}

/// Appends a sequence of characters to the StringBuffer.
///
/// The sequence may contain null bytes and may point into \p sb itself.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param begin Pointer to the start of the character sequence
/// \param end Pointer to the end of the character sequence (exclusive, >= begin)
void StringBuffer_appendSequence(StringBuffer *sb, const char *begin, const char *end);

/// Appends a C string to the StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param str C string to append (must not be NULL, may point into \p sb)
void StringBuffer_append(StringBuffer *sb, const char *str);

/// Internal slow path of StringBuffer_pushBack, called when growth is needed.
/// Appends \p ch like StringBuffer_pushBack.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param ch Character to append
void StringBuffer_pushBackSlow(StringBuffer *sb, char ch);

/// Appends a single character to the StringBuffer (fast inline path).
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param ch Character to append (may be '\0')
static inline void StringBuffer_pushBack(StringBuffer *sb, char ch) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb) && "StringBuffer is not initialized");
  assert(StringBuffer_isNotMoved(sb) && "StringBuffer was copied or moved by value");

  if (sb->length < sb->capacity) {
    // Fast path - we have capacity
    sb->data[sb->length] = ch;
    ++sb->length;
    sb->data[sb->length] = '\0';
  } else {
    // Slow path - need to grow
    StringBuffer_pushBackSlow(sb, ch);
  }
}

/// Appends a substring to the StringBuffer.
///
/// Appends the characters [start, start + length) of \p str, clamped to
/// strlen(str): if \p start is past the end of \p str nothing is appended, and
/// a \p length reaching past the end appends the rest of \p str.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param str Source C string (must not be NULL, may point into \p sb)
/// \param start Starting index in the source string
/// \param length Maximum number of characters to append
void StringBuffer_appendSubstring(StringBuffer *sb, const char *str, size_t start, size_t length);

/// Appends another StringBuffer to this StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param other StringBuffer to append (must not be NULL, may be \p sb); its
///   whole contents are appended, including embedded null bytes
void StringBuffer_appendStringBuffer(StringBuffer *sb, const StringBuffer *other);

/// Prepends a C string to the StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param str C string to prepend (must not be NULL, may point into \p sb)
void StringBuffer_prepend(StringBuffer *sb, const char *str);

/// Inserts a C string at the specified position.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param index Position to insert at (must be <= length)
/// \param str C string to insert (must not be NULL, may point into \p sb)
void StringBuffer_insert(StringBuffer *sb, size_t index, const char *str);

/// Removes characters from the StringBuffer.
///
/// Removes [start, start + length), clamped to the end of the string. Does not
/// shrink the storage.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param start Starting index of removal (must be <= length)
/// \param length Maximum number of characters to remove
void StringBuffer_remove(StringBuffer *sb, size_t start, size_t length);

/// Clears the StringBuffer, setting length to 0.
///
/// Does not deallocate memory, allowing for efficient reuse.
///
/// \param sb StringBuffer instance (must not be NULL)
void StringBuffer_clear(StringBuffer *sb);

/// Reserves capacity for at least the specified number of characters.
///
/// Never shrinks. When it grows, the capacity may become larger than requested
/// (the storage at least doubles).
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param newCapacity Minimum capacity to ensure (excluding null terminator)
void StringBuffer_reserve(StringBuffer *sb, size_t newCapacity);

/// Shrinks the capacity to fit the current length.
///
/// Switches back to the small string optimization buffer if the string fits
/// there; otherwise the heap storage is reallocated to exactly length + 1 bytes.
///
/// \param sb StringBuffer instance (must not be NULL)
void StringBuffer_shrinkToFit(StringBuffer *sb);

/// Compares two StringBuffer instances for equality of length and contents
/// (including embedded null bytes).
///
/// \param sb1 First StringBuffer (must not be NULL)
/// \param sb2 Second StringBuffer (must not be NULL)
/// \return true if strings are equal, false otherwise
bool StringBuffer_equals(const StringBuffer *sb1, const StringBuffer *sb2);

/// Compares two StringBuffer instances lexicographically.
///
/// Characters are compared as unsigned char (like memcmp), over the whole
/// length including embedded null bytes; a proper prefix is less than the
/// longer string.
///
/// \param sb1 First StringBuffer (must not be NULL)
/// \param sb2 Second StringBuffer (must not be NULL)
/// \return negative if sb1 < sb2, 0 if equal, positive if sb1 > sb2
int StringBuffer_compare(const StringBuffer *sb1, const StringBuffer *sb2);

/// Finds the first occurrence of a character in the StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param ch Character to find (may be '\0'; the terminator is not searched)
/// \param startIndex Index to start searching from
/// \return Index of the first occurrence at or after \p startIndex, or SIZE_MAX
///   if not found (always if startIndex >= length)
size_t StringBuffer_indexOf(const StringBuffer *sb, char ch, size_t startIndex);

/// Finds the first occurrence of a substring in the StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param substr C string to find (must not be NULL)
/// \param startIndex Index to start searching from
/// \return Index of the first occurrence at or after \p startIndex, or SIZE_MAX
///   if not found or startIndex > length. An empty \p substr is found at
///   \p startIndex if startIndex <= length.
size_t StringBuffer_indexOfString(const StringBuffer *sb, const char *substr, size_t startIndex);

/// Finds the last occurrence of a character in the StringBuffer.
///
/// \param sb StringBuffer instance (must not be NULL)
/// \param ch Character to find (may be '\0'; the terminator is not searched)
/// \return Index of last occurrence, or SIZE_MAX if not found
size_t StringBuffer_lastIndexOf(const StringBuffer *sb, char ch);

// Printf-style formatting functions

/// Formats a string using printf-style formatting, replacing the buffer contents.
///
/// Uses vsnprintf internally with automatic buffer growth to handle any size output.
/// The arguments may point into \p sb: they are formatted before the contents are
/// replaced. On a formatting error (vsnprintf fails) the StringBuffer is left empty.
///
/// The %n conversion is not supported: a long result is formatted twice, so %n would be
/// evaluated twice and its side effects could change the second result. Debug builds assert
/// that both passes produce the same length.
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
/// The formatted string is appended to the existing content. The arguments may
/// point into \p sb. On a formatting error (vsnprintf fails) nothing is appended.
///
/// The %n conversion is not supported: a long result is formatted twice, so %n would be
/// evaluated twice and its side effects could change the second result. Debug builds assert
/// that both passes produce the same length.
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
