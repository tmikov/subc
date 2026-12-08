/// \file StringRef.c
/// Implementation of StringRef - Lightweight non-owning string reference.

#include "StringRef.h"

#include "xmalloc.h"

#include <ctype.h>
#include <string.h>

bool StringRef_equals(StringRef a, StringRef b) {
  if (a.length != b.length)
    return false;
  if (a.length == 0)
    return true;
  if (a.data == b.data)
    return true;

  return memcmp(a.data, b.data, a.length) == 0;
}

bool StringRef_equalsIgnoreCase(StringRef a, StringRef b) {
  if (a.length != b.length) {
    return false;
  }

  for (size_t i = 0; i < a.length; i++) {
    if (tolower((unsigned char)a.data[i]) != tolower((unsigned char)b.data[i])) {
      return false;
    }
  }

  return true;
}

int StringRef_compare(StringRef a, StringRef b) {
  size_t minLen = a.length < b.length ? a.length : b.length;

  if (minLen > 0) {
    int result = memcmp(a.data, b.data, minLen);
    if (result != 0) {
      return result;
    }
  }

  // If equal up to minLen, shorter string comes first
  if (a.length < b.length) {
    return -1;
  } else if (a.length > b.length) {
    return 1;
  }

  return 0;
}

bool StringRef_startsWith(StringRef ref, StringRef prefix) {
  if (prefix.length > ref.length) {
    return false;
  }

  if (prefix.length == 0) {
    return true;
  }

  return memcmp(ref.data, prefix.data, prefix.length) == 0;
}

bool StringRef_endsWith(StringRef ref, StringRef suffix) {
  if (suffix.length > ref.length) {
    return false;
  }

  if (suffix.length == 0) {
    return true;
  }

  return memcmp(ref.data + ref.length - suffix.length, suffix.data, suffix.length) == 0;
}

size_t StringRef_find(StringRef ref, char ch, size_t from) {
  if (from >= ref.length) {
    return SIZE_MAX;
  }

  const char *found = memchr(ref.data + from, ch, ref.length - from);
  if (found == NULL) {
    return SIZE_MAX;
  }

  return found - ref.data;
}

size_t StringRef_findString(StringRef ref, StringRef needle, size_t from) {
  if (needle.length == 0) {
    return from <= ref.length ? from : SIZE_MAX;
  }

  // Written so that from + needle.length cannot overflow.
  if (from > ref.length || needle.length > ref.length - from) {
    return SIZE_MAX;
  }

  // Simple brute force search - could be optimized with Boyer-Moore etc.
  for (size_t i = from; i <= ref.length - needle.length; i++) {
    if (memcmp(ref.data + i, needle.data, needle.length) == 0) {
      return i;
    }
  }

  return SIZE_MAX;
}

size_t StringRef_rfind(StringRef ref, char ch) {
  if (ref.length == 0) {
    return SIZE_MAX;
  }

  // Search backwards
  for (size_t i = ref.length; i > 0; i--) {
    if (ref.data[i - 1] == ch) {
      return i - 1;
    }
  }

  return SIZE_MAX;
}

size_t StringRef_count(StringRef ref, char ch) {
  size_t count = 0;

  for (size_t i = 0; i < ref.length; i++) {
    if (ref.data[i] == ch) {
      count++;
    }
  }

  return count;
}

bool StringRef_split(StringRef ref, char separator, StringRef *first, StringRef *second) {
  assert(first != NULL && "first output cannot be NULL");
  assert(second != NULL && "second output cannot be NULL");

  size_t pos = StringRef_find(ref, separator, 0);

  if (pos == SIZE_MAX) {
    // Separator not found
    *first = ref;
    *second = StringRef_empty();
    return false;
  }

  // Split at separator
  *first = StringRef_fromData(ref.data, pos);
  *second = StringRef_fromData(ref.data + pos + 1, ref.length - pos - 1);
  return true;
}

/// Helper function to check if character is whitespace
static inline bool isWhitespace(char ch) {
  return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r';
}

StringRef StringRef_trim(StringRef ref) {
  // Trim leading whitespace
  size_t start = 0;
  while (start < ref.length && isWhitespace(ref.data[start])) {
    start++;
  }

  // If all whitespace, return empty
  if (start == ref.length) {
    return StringRef_empty();
  }

  // Trim trailing whitespace
  size_t end = ref.length;
  while (end > start && isWhitespace(ref.data[end - 1])) {
    end--;
  }

  return StringRef_fromData(ref.data + start, end - start);
}

size_t StringRef_copy(StringRef ref, char *buffer, size_t bufferSize) {
  assert(buffer != NULL && "buffer cannot be NULL");

  if (bufferSize == 0) {
    return 0;
  }

  // Copy up to bufferSize-1 characters
  size_t copyLen = ref.length;
  if (copyLen >= bufferSize) {
    copyLen = bufferSize - 1;
  }

  if (copyLen > 0) {
    memcpy(buffer, ref.data, copyLen);
  }

  // Null terminate
  buffer[copyLen] = '\0';

  return copyLen;
}

char *StringRef_toCString(StringRef ref) {
  char *result = xmalloc(ref.length + 1);

  if (ref.length > 0) {
    memcpy(result, ref.data, ref.length);
  }

  result[ref.length] = '\0';

  return result;
}
