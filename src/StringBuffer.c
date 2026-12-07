/// \file StringBuffer.c
/// Implementation of StringBuffer - Dynamic string with small string optimization.

#include "StringBuffer.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Maximum capacity that can use small string optimization (excluding null terminator)
#define SSO_MAX_LENGTH (STRINGBUFFER_SSO_SIZE - 1)

/// Initial capacity for heap allocation when SSO is exceeded
#define INITIAL_HEAP_CAPACITY 32

/// Checks if the StringBuffer is using small string optimization
/// \param sb StringBuffer to check
/// \return true if using SSO, false if using heap allocation
static inline bool isUsingSSO(const StringBuffer *sb) {
  return sb->data == sb->ssoBuffer;
}

/// Ensures the StringBuffer has capacity for at least the specified length
/// \param sb StringBuffer to resize
/// \param requiredCapacity Minimum required capacity (excluding null terminator)
static void ensureCapacity(StringBuffer *sb, size_t requiredCapacity) {
  assert(sb != NULL && "StringBuffer cannot be NULL");

  if (sb->capacity >= requiredCapacity) {
    return;
  }

  // Calculate new capacity - double current capacity or use requiredCapacity, whichever is larger
  size_t newCapacity = sb->capacity * 2;
  if (newCapacity < requiredCapacity) {
    newCapacity = requiredCapacity;
  }

  // Ensure minimum heap capacity when transitioning from SSO
  if (isUsingSSO(sb) && newCapacity < INITIAL_HEAP_CAPACITY) {
    newCapacity = INITIAL_HEAP_CAPACITY;
  }

  // Allocate new buffer
  char *newData = xmalloc((newCapacity + 1) * sizeof(char));

  // Copy existing data
  if (sb->length > 0) {
    memcpy(newData, sb->data, sb->length + 1); // +1 for null terminator
  } else {
    newData[0] = '\0';
  }

  // Free old buffer if it was heap-allocated
  if (!isUsingSSO(sb)) {
    free(sb->data);
  }

  sb->data = newData;
  sb->capacity = newCapacity;
}

void StringBuffer_init(StringBuffer *sb) {
  assert(sb != NULL && "StringBuffer cannot be NULL");

#ifndef NDEBUG
  sb->_initTag_ = 684169333;
#endif
  sb->length = 0;
  sb->capacity = SSO_MAX_LENGTH;
  sb->data = sb->ssoBuffer;
  sb->ssoBuffer[0] = '\0';
}

void StringBuffer_initFromCString(StringBuffer *sb, const char *str) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(str != NULL && "String cannot be NULL");

#ifndef NDEBUG
  sb->_initTag_ = 684169333;
#endif
  size_t len = strlen(str);
  sb->length = len;

  if (len <= SSO_MAX_LENGTH) {
    // Use small string optimization
    sb->capacity = SSO_MAX_LENGTH;
    sb->data = sb->ssoBuffer;
    memcpy(sb->ssoBuffer, str, len + 1);
  } else {
    // Use heap allocation
    sb->capacity = len < INITIAL_HEAP_CAPACITY ? INITIAL_HEAP_CAPACITY : len;
    sb->data = xmalloc((sb->capacity + 1) * sizeof(char));
    memcpy(sb->data, str, len + 1);
  }
}

bool StringBuffer_initSubstring(StringBuffer *sb, const char *str, size_t start, size_t length) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(str != NULL && "String cannot be NULL");

  size_t sourceLen = strlen(str);
  if (start > sourceLen || start + length > sourceLen) {
    return false;
  }

#ifndef NDEBUG
  sb->_initTag_ = 684169333;
#endif
  sb->length = length;

  if (length <= SSO_MAX_LENGTH) {
    // Use small string optimization
    sb->capacity = SSO_MAX_LENGTH;
    sb->data = sb->ssoBuffer;
    memcpy(sb->ssoBuffer, str + start, length);
    sb->ssoBuffer[length] = '\0';
  } else {
    // Use heap allocation
    sb->capacity = length < INITIAL_HEAP_CAPACITY ? INITIAL_HEAP_CAPACITY : length;
    sb->data = xmalloc((sb->capacity + 1) * sizeof(char));
    memcpy(sb->data, str + start, length);
    sb->data[length] = '\0';
  }

  return true;
}

void StringBuffer_initWithCapacity(StringBuffer *sb, size_t initialCapacity) {
  assert(sb != NULL && "StringBuffer cannot be NULL");

#ifndef NDEBUG
  sb->_initTag_ = 684169333;
#endif
  sb->length = 0;

  if (initialCapacity <= SSO_MAX_LENGTH) {
    // Use small string optimization
    sb->capacity = SSO_MAX_LENGTH;
    sb->data = sb->ssoBuffer;
    sb->ssoBuffer[0] = '\0';
  } else {
    // Use heap allocation
    sb->capacity = initialCapacity;
    sb->data = xmalloc((sb->capacity + 1) * sizeof(char));
    sb->data[0] = '\0';
  }
}

/// Resets the StringBuffer to its initial safe state.
static void resetToSafe(StringBuffer *sb) {
  sb->length = 0;
  sb->capacity = STRINGBUFFER_SSO_SIZE - 1;
  sb->data = sb->ssoBuffer;
  sb->ssoBuffer[0] = '\0';
}

void StringBuffer_done(StringBuffer *sb) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  // Free heap-allocated buffer if used
  if (!isUsingSSO(sb))
    free(sb->data);

  resetToSafe(sb);
}

char *StringBuffer_steal(StringBuffer *sb, size_t *length) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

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
  resetToSafe(sb);

  return result;
}

void StringBuffer_appendSequence(StringBuffer *sb, const char *begin, const char *end) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  size_t strLen = end - begin;

  ensureCapacity(sb, sb->length + strLen);

  memcpy(sb->data + sb->length, begin, strLen); // +1 for null terminator
  sb->data[sb->length + strLen] = '\0'; // Ensure null termination
  sb->length += strLen;
}

void StringBuffer_append(StringBuffer *sb, const char *str) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(str != NULL && "String cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  size_t strLen = strlen(str);
  if (strLen == 0)
    return;

  return StringBuffer_appendSequence(sb, str, str + strLen);
}

void StringBuffer_pushBackSlow(StringBuffer *sb, char ch) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  ensureCapacity(sb, sb->length + 1);

  sb->data[sb->length] = ch;
  sb->length++;
  sb->data[sb->length] = '\0';
}

void StringBuffer_appendSubstring(StringBuffer *sb, const char *str, size_t start, size_t length) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(str != NULL && "String cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  size_t sourceLen = strlen(str);
  if (start > sourceLen || length == 0) {
    return;
  }

  // Adjust length if it would exceed source string
  if (start + length > sourceLen) {
    length = sourceLen - start;
  }

  ensureCapacity(sb, sb->length + length);

  memcpy(sb->data + sb->length, str + start, length);
  sb->length += length;
  sb->data[sb->length] = '\0';
}

void StringBuffer_appendStringBuffer(StringBuffer *sb, const StringBuffer *other) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(other != NULL && "Other StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  if (other->length == 0) {
    return;
  }

  ensureCapacity(sb, sb->length + other->length);

  memcpy(sb->data + sb->length, other->data, other->length + 1); // +1 for null terminator
  sb->length += other->length;
}

void StringBuffer_prepend(StringBuffer *sb, const char *str) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(str != NULL && "String cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  size_t strLen = strlen(str);
  if (strLen == 0) {
    return;
  }

  ensureCapacity(sb, sb->length + strLen);

  // Move existing content to make room
  memmove(sb->data + strLen, sb->data, sb->length + 1); // +1 for null terminator

  // Copy new content to the beginning
  memcpy(sb->data, str, strLen);
  sb->length += strLen;
}

void StringBuffer_insert(StringBuffer *sb, size_t index, const char *str) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(str != NULL && "String cannot be NULL");
  assert(index <= sb->length && "Index out of bounds");
  assert(StringBuffer_isInitialized(sb));

  size_t strLen = strlen(str);
  if (strLen == 0) {
    return;
  }

  ensureCapacity(sb, sb->length + strLen);

  // Move existing content after insertion point
  memmove(
      sb->data + index + strLen,
      sb->data + index,
      sb->length - index + 1); // +1 for null terminator

  // Copy new content
  memcpy(sb->data + index, str, strLen);
  sb->length += strLen;
}

void StringBuffer_remove(StringBuffer *sb, size_t start, size_t length) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(start <= sb->length && "Start index out of bounds");
  assert(StringBuffer_isInitialized(sb));

  if (length == 0 || start >= sb->length) {
    return;
  }

  // Adjust length if it would exceed string bounds
  if (start + length > sb->length) {
    length = sb->length - start;
  }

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

  // If already using SSO or heap capacity is already minimal, nothing to do
  if (isUsingSSO(sb) || sb->capacity == sb->length) {
    return;
  }

  // Check if we can switch back to SSO
  if (sb->length <= SSO_MAX_LENGTH) {
    // Copy to SSO buffer and free heap memory
    memcpy(sb->ssoBuffer, sb->data, sb->length + 1);
    free(sb->data);
    sb->data = sb->ssoBuffer;
    sb->capacity = SSO_MAX_LENGTH;
  } else {
    // Shrink heap allocation to fit current length
    sb->data = xrealloc(sb->data, sb->length + 1);
    sb->capacity = sb->length;
  }
}

bool StringBuffer_equals(const StringBuffer *sb1, const StringBuffer *sb2) {
  assert(sb1 != NULL && "First StringBuffer cannot be NULL");
  assert(sb2 != NULL && "Second StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb1));
  assert(StringBuffer_isInitialized(sb2));

  if (sb1->length != sb2->length) {
    return false;
  }

  return memcmp(sb1->data, sb2->data, sb1->length) == 0;
}

int StringBuffer_compare(const StringBuffer *sb1, const StringBuffer *sb2) {
  assert(sb1 != NULL && "First StringBuffer cannot be NULL");
  assert(sb2 != NULL && "Second StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb1));
  assert(StringBuffer_isInitialized(sb2));

  return strcmp(sb1->data, sb2->data);
}

size_t StringBuffer_indexOf(const StringBuffer *sb, char ch, size_t startIndex) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  if (startIndex >= sb->length) {
    return SIZE_MAX;
  }

  const char *found = strchr(sb->data + startIndex, ch);
  if (found == NULL) {
    return SIZE_MAX;
  }

  return found - sb->data;
}

size_t StringBuffer_indexOfString(const StringBuffer *sb, const char *substr, size_t startIndex) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(substr != NULL && "Substring cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  if (startIndex >= sb->length) {
    return SIZE_MAX;
  }

  const char *found = strstr(sb->data + startIndex, substr);
  if (found == NULL) {
    return SIZE_MAX;
  }

  return found - sb->data;
}

size_t StringBuffer_lastIndexOf(const StringBuffer *sb, char ch) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  const char *found = strrchr(sb->data, ch);
  if (found == NULL) {
    return SIZE_MAX;
  }

  return found - sb->data;
}

// Printf-style formatting functions

void StringBuffer_vsprintf(StringBuffer *sb, const char *format, va_list args) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(format != NULL && "Format string cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  // Clear the buffer first
  StringBuffer_clear(sb);

  // Call the append version
  StringBuffer_appendVsprintf(sb, format, args);
}

void StringBuffer_appendVsprintf(StringBuffer *sb, const char *format, va_list args) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(format != NULL && "Format string cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  // First attempt with a reasonable size buffer on the stack
  char stackBuffer[256];
  va_list argsCopy;

  // We need to copy args because vsnprintf may modify it
  va_copy(argsCopy, args);

  // Try formatting into stack buffer first
  int result = vsnprintf(stackBuffer, sizeof(stackBuffer), format, argsCopy);
  va_end(argsCopy);

  if (result < 0) {
    // Formatting error - do nothing
    return;
  }

  size_t requiredSize = (size_t)result;

  if (requiredSize < sizeof(stackBuffer)) {
    // It fits in the stack buffer, just append it
    ensureCapacity(sb, sb->length + requiredSize);
    memcpy(sb->data + sb->length, stackBuffer, requiredSize);
    sb->length += requiredSize;
    sb->data[sb->length] = '\0';
  } else {
    // Need more space - ensure StringBuffer has capacity and format directly into it
    ensureCapacity(sb, sb->length + requiredSize);

    // Format directly into the StringBuffer at the append position
    va_copy(argsCopy, args);
    vsnprintf(sb->data + sb->length, requiredSize + 1, format, argsCopy);
    va_end(argsCopy);

    sb->length += requiredSize;
    sb->data[sb->length] = '\0';
  }
}

void StringBuffer_sprintf(StringBuffer *sb, const char *format, ...) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(format != NULL && "Format string cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  va_list args;
  va_start(args, format);
  StringBuffer_vsprintf(sb, format, args);
  va_end(args);
}

void StringBuffer_appendSprintf(StringBuffer *sb, const char *format, ...) {
  assert(sb != NULL && "StringBuffer cannot be NULL");
  assert(format != NULL && "Format string cannot be NULL");
  assert(StringBuffer_isInitialized(sb));

  va_list args;
  va_start(args, format);
  StringBuffer_appendVsprintf(sb, format, args);
  va_end(args);
}
