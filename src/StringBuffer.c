/// \file StringBuffer.c
/// Implementation of StringBuffer - Dynamic string with small string optimization.

#include "StringBuffer.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Maximum length that fits in the small string buffer (excluding null terminator)
#define SSO_MAX_LENGTH (STRINGBUFFER_SSO_SIZE - 1)

/// Minimum capacity of the first heap allocation, when the small string buffer is outgrown
#define INITIAL_HEAP_CAPACITY 32

/// Checks if the StringBuffer is using small string optimization
/// \param sb StringBuffer to check
/// \return true if using SSO, false if using heap allocation
static inline bool isUsingSSO(const StringBuffer *sb) {
  return sb->data == sb->ssoBuffer;
}

/// Reports a length or capacity that does not fit in size_t (with room for the null terminator)
/// and aborts.
static _Noreturn void sizeOverflow(void) {
  fprintf(stderr, "StringBuffer: size overflow\n");
  abort();
}

/// Adds two lengths, aborting if the sum leaves no room for the null terminator.
/// \param a first length
/// \param b second length
/// \return a + b, which is less than SIZE_MAX
static size_t addLength(size_t a, size_t b) {
  if (b >= SIZE_MAX - a)
    sizeOverflow();
  return a + b;
}

/// Makes \p sb an empty string in the small string buffer. Does not free heap storage.
/// \param sb StringBuffer to reset
static void resetToEmpty(StringBuffer *sb) {
  sb->length = 0;
  sb->capacity = SSO_MAX_LENGTH;
  sb->data = sb->ssoBuffer;
  sb->ssoBuffer[0] = '\0';
}

/// Moves the contents of \p sb into a heap buffer of exactly \p newCapacity characters, or into
/// the small string buffer if \p newCapacity fits there (the capacity then becomes
/// SSO_MAX_LENGTH). Invalidates pointers into the old storage. Aborts if \p newCapacity is
/// SIZE_MAX, which leaves no room for the null terminator.
/// \param sb StringBuffer to resize
/// \param newCapacity New capacity (excluding null terminator), must be >= sb->length
static void setCapacity(StringBuffer *sb, size_t newCapacity) {
  assert(newCapacity >= sb->length && "Capacity must not be less than the length");
  if (newCapacity == SIZE_MAX)
    sizeOverflow();

  if (newCapacity <= SSO_MAX_LENGTH) {
    if (!isUsingSSO(sb)) {
      memcpy(sb->ssoBuffer, sb->data, sb->length + 1);
      free(sb->data);
      sb->data = sb->ssoBuffer;
    }
    sb->capacity = SSO_MAX_LENGTH;
    return;
  }

  if (isUsingSSO(sb)) {
    char *newData = xmalloc(newCapacity + 1);
    memcpy(newData, sb->ssoBuffer, sb->length + 1);
    sb->data = newData;
  } else {
    sb->data = xrealloc(sb->data, newCapacity + 1);
  }
  sb->capacity = newCapacity;
}

/// Ensures the StringBuffer has capacity for at least the specified length, growing
/// geometrically. Invalidates pointers into the old storage if it grows.
/// \param sb StringBuffer to resize
/// \param requiredCapacity Minimum required capacity (excluding null terminator)
static void ensureCapacity(StringBuffer *sb, size_t requiredCapacity) {
  if (sb->capacity >= requiredCapacity)
    return;

  // Double the capacity, or use requiredCapacity if that is larger. Stay below SIZE_MAX, which
  // setCapacity() rejects, unless requiredCapacity itself is SIZE_MAX.
  size_t newCapacity = sb->capacity < (SIZE_MAX - 1) / 2 ? sb->capacity * 2 : SIZE_MAX - 1;
  if (newCapacity < requiredCapacity)
    newCapacity = requiredCapacity;
  // Ensure minimum heap capacity when transitioning from SSO
  if (isUsingSSO(sb) && newCapacity < INITIAL_HEAP_CAPACITY)
    newCapacity = INITIAL_HEAP_CAPACITY;

  setCapacity(sb, newCapacity);
}

/// Checks whether a character range overlaps the storage of \p sb (all capacity + 1 bytes).
/// \param sb StringBuffer to check
/// \param src Start of the range
/// \param len Length of the range, must not be 0
/// \return true if the range overlaps the storage of \p sb
static bool overlapsStorage(const StringBuffer *sb, const char *src, size_t len) {
  // Compare as integers: relational comparison of pointers into different objects is undefined.
  uintptr_t start = (uintptr_t)sb->data;
  uintptr_t addr = (uintptr_t)src;
  return addr < start + sb->capacity + 1 && addr + len > start;
}

/// Inserts \p len characters at \p index, growing as needed. The characters may point into the
/// storage of \p sb: they are then copied to a temporary first, because growing or shifting the
/// contents would overwrite them. Aliasing is rare, so the cost of the copy does not matter.
/// \param sb StringBuffer to insert into
/// \param index Position to insert at, must be <= sb->length
/// \param src Characters to insert (may contain null bytes)
/// \param len Number of characters to insert
static void insertChars(StringBuffer *sb, size_t index, const char *src, size_t len) {
  assert(StringBuffer_isNotMoved(sb) && "StringBuffer was copied or moved by value");
  assert(index <= sb->length && "Index out of bounds");
  if (len == 0)
    return;

  char *copy = NULL;
  if (overlapsStorage(sb, src, len)) {
    copy = xmalloc(len);
    memcpy(copy, src, len);
    src = copy;
  }

  ensureCapacity(sb, addLength(sb->length, len));
  // Move the tail, including the null terminator, out of the way.
  memmove(sb->data + index + len, sb->data + index, sb->length - index + 1);
  memcpy(sb->data + index, src, len);
  sb->length += len;

  free(copy);
}

void StringBuffer_init(StringBuffer *sb) {
  assert(sb != NULL && "StringBuffer cannot be NULL");

#ifndef NDEBUG
  sb->_initTag_ = STRINGBUFFER_INIT_TAG;
#endif
  resetToEmpty(sb);
}

void StringBuffer_initFromCString(StringBuffer *sb, const char *str) {
  assert(str != NULL && "String cannot be NULL");

  StringBuffer_init(sb);
  insertChars(sb, 0, str, strlen(str));
}

bool StringBuffer_initSubstring(StringBuffer *sb, const char *str, size_t start, size_t length) {
  assert(str != NULL && "String cannot be NULL");

  StringBuffer_init(sb);
  size_t sourceLen = strlen(str);
  if (start > sourceLen || length > sourceLen - start)
    return false;
  insertChars(sb, 0, str + start, length);
  return true;
}

void StringBuffer_initWithCapacity(StringBuffer *sb, size_t initialCapacity) {
  StringBuffer_init(sb);
  if (initialCapacity > SSO_MAX_LENGTH)
    setCapacity(sb, initialCapacity);
}

void StringBuffer_done(StringBuffer *sb) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));
  assert(StringBuffer_isNotMoved(sb) && "StringBuffer was copied or moved by value");

  if (!isUsingSSO(sb))
    free(sb->data);
  resetToEmpty(sb);
}

char *StringBuffer_steal(StringBuffer *sb, size_t *length) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));
  assert(StringBuffer_isNotMoved(sb) && "StringBuffer was copied or moved by value");

  if (length)
    *length = sb->length;

  char *result;
  if (isUsingSSO(sb)) {
    // Must make a copy of the SSO buffer.
    result = xmalloc(sb->length + 1);
    memcpy(result, sb->data, sb->length + 1);
  } else {
    result = sb->data;
  }
  resetToEmpty(sb);

  return result;
}

void StringBuffer_appendSequence(StringBuffer *sb, const char *begin, const char *end) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));
  assert(begin <= end && "Invalid sequence");

  insertChars(sb, sb->length, begin, (size_t)(end - begin));
}

void StringBuffer_append(StringBuffer *sb, const char *str) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(str != NULL && "String cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  insertChars(sb, sb->length, str, strlen(str));
}

void StringBuffer_pushBackSlow(StringBuffer *sb, char ch) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  ensureCapacity(sb, addLength(sb->length, 1));

  sb->data[sb->length] = ch;
  ++sb->length;
  sb->data[sb->length] = '\0';
}

void StringBuffer_appendSubstring(StringBuffer *sb, const char *str, size_t start, size_t length) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(str != NULL && "String cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  size_t sourceLen = strlen(str);
  if (start > sourceLen)
    return;
  if (length > sourceLen - start)
    length = sourceLen - start;

  insertChars(sb, sb->length, str + start, length);
}

void StringBuffer_appendStringBuffer(StringBuffer *sb, const StringBuffer *other) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(other != NULL && "Other StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));
  assert(StringBuffer_isInitialized(other));

  insertChars(sb, sb->length, other->data, other->length);
}

void StringBuffer_prepend(StringBuffer *sb, const char *str) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(str != NULL && "String cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  insertChars(sb, 0, str, strlen(str));
}

void StringBuffer_insert(StringBuffer *sb, size_t index, const char *str) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(str != NULL && "String cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  insertChars(sb, index, str, strlen(str));
}

void StringBuffer_remove(StringBuffer *sb, size_t start, size_t length) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));
  assert(start <= sb->length && "Start index out of bounds");

  // Clamp to the end of the string.
  if (length > sb->length - start)
    length = sb->length - start;
  if (length == 0)
    return;

  // Move content after removed section
  memmove(
      sb->data + start,
      sb->data + start + length,
      sb->length - start - length + 1); // +1 for null terminator
  sb->length -= length;
}

void StringBuffer_clear(StringBuffer *sb) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  sb->length = 0;
  sb->data[0] = '\0';
}

void StringBuffer_reserve(StringBuffer *sb, size_t newCapacity) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  ensureCapacity(sb, newCapacity);
}

void StringBuffer_shrinkToFit(StringBuffer *sb) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));
  assert(StringBuffer_isNotMoved(sb) && "StringBuffer was copied or moved by value");

  if (!isUsingSSO(sb) && sb->capacity != sb->length)
    setCapacity(sb, sb->length);
}

bool StringBuffer_equals(const StringBuffer *sb1, const StringBuffer *sb2) {
  assert(sb1 != NULL && "First StringBuffer cannot be NULL");
  assert(sb2 != NULL && "Second StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb1));
  assert(StringBuffer_isInitialized(sb2));

  return sb1->length == sb2->length && memcmp(sb1->data, sb2->data, sb1->length) == 0;
}

int StringBuffer_compare(const StringBuffer *sb1, const StringBuffer *sb2) {
  assert(sb1 != NULL && "First StringBuffer cannot be NULL");
  assert(sb2 != NULL && "Second StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb1));
  assert(StringBuffer_isInitialized(sb2));

  size_t minLength = sb1->length < sb2->length ? sb1->length : sb2->length;
  int result = memcmp(sb1->data, sb2->data, minLength);
  if (result != 0)
    return result;
  return (sb1->length > sb2->length) - (sb1->length < sb2->length);
}

size_t StringBuffer_indexOf(const StringBuffer *sb, char ch, size_t startIndex) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  if (startIndex >= sb->length)
    return SIZE_MAX;

  const char *found = memchr(sb->data + startIndex, ch, sb->length - startIndex);
  return found ? (size_t)(found - sb->data) : SIZE_MAX;
}

size_t StringBuffer_indexOfString(const StringBuffer *sb, const char *substr, size_t startIndex) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(substr != NULL && "Substring cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  size_t subLen = strlen(substr);
  if (startIndex > sb->length || subLen > sb->length - startIndex)
    return SIZE_MAX;
  if (subLen == 0)
    return startIndex;

  // Candidate positions are [startIndex, last]. Jump between occurrences of the first character.
  size_t last = sb->length - subLen;
  for (size_t i = startIndex; i <= last; ++i) {
    const char *candidate = memchr(sb->data + i, substr[0], last - i + 1);
    if (!candidate)
      break;
    i = (size_t)(candidate - sb->data);
    if (memcmp(candidate, substr, subLen) == 0)
      return i;
  }
  return SIZE_MAX;
}

size_t StringBuffer_lastIndexOf(const StringBuffer *sb, char ch) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  for (size_t i = sb->length; i-- > 0;) {
    if (sb->data[i] == ch)
      return i;
  }
  return SIZE_MAX;
}

// Printf-style formatting functions

/// Formats into \p stackBuffer if the result fits, otherwise into a new heap block. Formatting
/// into a separate buffer, rather than into the StringBuffer itself, keeps arguments that point
/// into the StringBuffer valid.
/// \param stackBuffer Buffer to try first
/// \param stackSize Size of \p stackBuffer in bytes
/// \param resultLength Receives the length of the result (excluding null terminator)
/// \param format Printf-style format string
/// \param args Variable argument list (only copied with va_copy)
/// \return the formatted text: \p stackBuffer, a heap block the caller must free, or NULL on a
///   formatting error
static char *formatText(
    char *stackBuffer,
    size_t stackSize,
    size_t *resultLength,
    const char *format,
    va_list args) {
  va_list argsCopy;
  va_copy(argsCopy, args);
  int result = vsnprintf(stackBuffer, stackSize, format, argsCopy);
  va_end(argsCopy);
  if (result < 0)
    return NULL;

  *resultLength = (size_t)result;
  if (*resultLength < stackSize)
    return stackBuffer;

  // Format again into a big enough buffer. The result can differ only if the first pass had side
  // effects (the unsupported %n conversion); only a difference in length is detected.
  char *heapBuffer = xmalloc(*resultLength + 1);
  va_copy(argsCopy, args);
  int second = vsnprintf(heapBuffer, *resultLength + 1, format, argsCopy);
  va_end(argsCopy);
  assert(
      second == result &&
      "the second formatting pass has a different length (%n is not supported)");
  if (second < 0) {
    free(heapBuffer);
    return NULL;
  }
  // A longer second result was truncated to the buffer; a shorter one fills only part of it.
  if ((size_t)second < *resultLength)
    *resultLength = (size_t)second;
  return heapBuffer;
}

void StringBuffer_vsprintf(StringBuffer *sb, const char *format, va_list args) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(format != NULL && "Format string cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  char stackBuffer[256];
  size_t length;
  char *text = formatText(stackBuffer, sizeof(stackBuffer), &length, format, args);

  StringBuffer_clear(sb);
  if (!text)
    return;
  insertChars(sb, 0, text, length);
  if (text != stackBuffer)
    free(text);
}

void StringBuffer_appendVsprintf(StringBuffer *sb, const char *format, va_list args) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(format != NULL && "Format string cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  char stackBuffer[256];
  size_t length;
  char *text = formatText(stackBuffer, sizeof(stackBuffer), &length, format, args);

  if (!text)
    return;
  insertChars(sb, sb->length, text, length);
  if (text != stackBuffer)
    free(text);
}

void StringBuffer_sprintf(StringBuffer *sb, const char *format, ...) {
  va_list args;
  va_start(args, format);
  StringBuffer_vsprintf(sb, format, args);
  va_end(args);
}

void StringBuffer_appendSprintf(StringBuffer *sb, const char *format, ...) {
  va_list args;
  va_start(args, format);
  StringBuffer_appendVsprintf(sb, format, args);
  va_end(args);
}
