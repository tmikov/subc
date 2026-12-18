/// \file MacosSdk.c
/// Implementation of MacosSdk.

#include "MacosSdk.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <spawn.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/// The environment of this process, which the started program receives.
extern char **environ;

/// The name of the member that holds the default deployment target.
static const char kDefaultDeploymentTarget[] = "DefaultDeploymentTarget";

/// The UTF-8 byte-order mark.
static const char kByteOrderMark[] = "\xEF\xBB\xBF";

/// The size of the buffer through which MacosSdk_runTool() reads.
#define READ_CHUNK_SIZE 4096

bool MacosSdk_parseXcrunOutput(StringRef output, StringBuffer *path) {
  assert(path && "the path must not be NULL");
  StringBuffer_clear(path);
  size_t newLine = StringRef_find(output, '\n', 0);
  StringRef line = output;
  if (newLine != SIZE_MAX) {
    // Only a final new-line may follow the path.
    if (newLine + 1 != output.length)
      return false;
    line = StringRef_takeFront(output, newLine);
  }
  if (line.length < 2 || line.data[0] != '/')
    return false;
  if (line.data[line.length - 1] == '\r' || memchr(line.data, '\0', line.length) != NULL)
    return false;
  StringBuffer_appendSequence(path, line.data, line.data + line.length);
  return true;
}

/// The position of a scan of JSON text.
typedef struct JsonScan {
  /// The next character to look at.
  const char *cur;
  /// The end of the text.
  const char *end;
} JsonScan;

/// The most bytes of a decoded name that the scan keeps: more than the name of the member, so
/// that a longer name, which keeps this many, never has the length of that name.
#define JSON_NAME_MAX 32

_Static_assert(
    sizeof(kDefaultDeploymentTarget) <= JSON_NAME_MAX,
    "a name cut off at JSON_NAME_MAX bytes must be longer than the name of the member");

/// A string decoded by jsonScanString().
typedef struct JsonString {
  /// The first \c length decoded bytes, at most JSON_NAME_MAX of them.
  char data[JSON_NAME_MAX];
  /// The number of bytes in \c data.
  size_t length;
  /// Whether no escape in the string decoded to a character outside ASCII (a surrogate
  /// included), which is part of no name and no version.
  bool ascii;
} JsonString;

/// Skip the white space of JSON at \p scan.
static void jsonSkipSpace(JsonScan *scan);

/// \param c A character.
/// \return the value of \p c as a hex digit of either case, or -1 if it is not one.
static int jsonHexDigit(char c);

/// Scan a string whose opening quote is at \p scan, checking it as JSON: every escape is one
/// that JSON has (a backslash followed by one of `"\/bfnrt`, or by `u` and four hex digits of
/// either case), and no character is a raw control character (below 0x20).
///
/// \param scan The scan, at the opening quote; on success, just after the closing quote.
/// \param decoded If not NULL, receives the string with its escapes decoded (see JsonString).
/// \param whole If not NULL, the whole decoded string is appended to it.
/// \return false if the string is malformed or the text ends before the closing quote.
static bool jsonScanString(JsonScan *scan, JsonString *decoded, StringBuffer *whole);

/// Skip a run of decimal digits.
///
/// \param scan The scan; afterwards, just after the digits.
/// \return false if there is no digit.
static bool jsonSkipDigits(JsonScan *scan);

/// Skip a value other than an object, an array or a string: one of the literals true, false and
/// null, or a number of JSON (an optional '-', then 0 or a digit 1 to 9 followed by digits, then
/// optionally '.' and digits, then optionally 'e' or 'E', an optional sign and digits). What
/// follows it is not looked at: the caller requires a ',', the end of a container or white
/// space, so that a value such as 01, truex or 0x10 is rejected there; so is a NUL.
///
/// \param scan The scan, at the first character of the value; afterwards, just after it.
/// \return false if no such value starts there.
static bool jsonSkipScalar(JsonScan *scan);

static void jsonSkipSpace(JsonScan *scan) {
  while (scan->cur < scan->end &&
         (*scan->cur == ' ' || *scan->cur == '\t' || *scan->cur == '\n' || *scan->cur == '\r'))
    ++scan->cur;
}

static int jsonHexDigit(char c) {
  if (c >= '0' && c <= '9')
    return c - '0';
  if (c >= 'a' && c <= 'f')
    return c - 'a' + 10;
  if (c >= 'A' && c <= 'F')
    return c - 'A' + 10;
  return -1;
}

static bool jsonScanString(JsonScan *scan, JsonString *decoded, StringBuffer *whole) {
  assert(scan->cur < scan->end && *scan->cur == '"' && "the scan must be at a quote");
  ++scan->cur;
  // Kept even when the caller does not want the string, so that both cases check the same.
  JsonString ignored;
  JsonString *out = decoded ? decoded : &ignored;
  out->length = 0;
  out->ascii = true;
  while (scan->cur < scan->end) {
    unsigned char c = (unsigned char)*scan->cur++;
    if (c == '"')
      return true;
    if (c < 0x20)
      return false;
    if (c == '\\') {
      if (scan->cur == scan->end)
        return false;
      switch (*scan->cur++) {
      case '"':
        c = '"';
        break;
      case '\\':
        c = '\\';
        break;
      case '/':
        c = '/';
        break;
      case 'b':
        c = '\b';
        break;
      case 'f':
        c = '\f';
        break;
      case 'n':
        c = '\n';
        break;
      case 'r':
        c = '\r';
        break;
      case 't':
        c = '\t';
        break;
      case 'u': {
        if (scan->end - scan->cur < 4)
          return false;
        unsigned value = 0;
        for (int i = 0; i < 4; ++i) {
          int digit = jsonHexDigit(*scan->cur++);
          if (digit < 0)
            return false;
          value = value * 16 + (unsigned)digit;
        }
        // A character outside ASCII (a surrogate included) is part of no name and no version;
        // the string is still well formed. A NUL is kept: it is in neither either, so a string
        // with one matches neither.
        if (value >= 0x80)
          out->ascii = false;
        c = (unsigned char)value;
        break;
      }
      default:
        return false;
      }
    }
    if (out->length < JSON_NAME_MAX)
      out->data[out->length++] = (char)c;
    if (whole)
      StringBuffer_pushBack(whole, (char)c);
  }
  return false;
}

static bool jsonSkipDigits(JsonScan *scan) {
  const char *start = scan->cur;
  while (scan->cur < scan->end && *scan->cur >= '0' && *scan->cur <= '9')
    ++scan->cur;
  return scan->cur != start;
}

static bool jsonSkipScalar(JsonScan *scan) {
  static const char *const literals[] = {"true", "false", "null"};
  for (size_t i = 0; i < sizeof(literals) / sizeof(literals[0]); ++i) {
    size_t length = strlen(literals[i]);
    if ((size_t)(scan->end - scan->cur) >= length && memcmp(scan->cur, literals[i], length) == 0) {
      scan->cur += length;
      return true;
    }
  }
  if (scan->cur < scan->end && *scan->cur == '-')
    ++scan->cur;
  if (scan->cur == scan->end)
    return false;
  if (*scan->cur == '0')
    ++scan->cur;
  else if (!(*scan->cur >= '1' && *scan->cur <= '9') || !jsonSkipDigits(scan))
    return false;
  if (scan->cur < scan->end && *scan->cur == '.') {
    ++scan->cur;
    if (!jsonSkipDigits(scan))
      return false;
  }
  if (scan->cur < scan->end && (*scan->cur == 'e' || *scan->cur == 'E')) {
    ++scan->cur;
    if (scan->cur < scan->end && (*scan->cur == '+' || *scan->cur == '-'))
      ++scan->cur;
    if (!jsonSkipDigits(scan))
      return false;
  }
  return true;
}

/// \param s A decoded string.
/// \param text A C string.
/// \return true if \p s has no character outside ASCII and holds exactly \p text (shorter than
///   JSON_NAME_MAX bytes).
static bool jsonStringIs(const JsonString *s, const char *text) {
  return s->ascii && s->length == strlen(text) && memcmp(s->data, text, s->length) == 0;
}

bool MacosSdk_parseSettings(StringRef json, TargetVersion *version) {
  assert(version && "the version must not be NULL");
  // The data of an empty StringRef may be NULL, to which nothing may be added.
  if (json.length == 0)
    return false;
  JsonScan scan = {json.data, json.data + json.length};
  if (StringRef_startsWithCString(json, kByteOrderMark))
    scan.cur += sizeof(kByteOrderMark) - 1;
  jsonSkipSpace(&scan);
  if (scan.cur == scan.end || *scan.cur != '{')
    return false;
  ++scan.cur;

  // The kind of each open container, '{' or '['; the top-level object is the first.
  char kinds[MACOS_SDK_JSON_MAX_DEPTH];
  int depth = 1;
  kinds[0] = '{';
  // Whether the next token begins an element of the innermost container (a member of an
  // object, a value of an array), rather than following one.
  bool atElement = true;
  // Whether the innermost container has no element so far, so that it may end at once.
  bool empty = true;
  // Whether the first member of the name was found, with a version, which is in \p version.
  bool found = false;

  while (depth > 0) {
    jsonSkipSpace(&scan);
    if (scan.cur == scan.end)
      return false;
    char c = *scan.cur;
    char closer = kinds[depth - 1] == '{' ? '}' : ']';

    if (!atElement) {
      // After an element: a ',' or the end of the container.
      if (c == ',') {
        ++scan.cur;
        atElement = true;
        empty = false;
        continue;
      }
      if (c != closer)
        return false;
      ++scan.cur;
      --depth;
      continue;
    }

    if (empty && c == closer) {
      ++scan.cur;
      --depth;
      atElement = false;
      continue;
    }
    empty = false;

    if (kinds[depth - 1] == '{') {
      // A member: its name, then ':'.
      JsonString name;
      if (c != '"' || !jsonScanString(&scan, &name, NULL))
        return false;
      jsonSkipSpace(&scan);
      if (scan.cur == scan.end || *scan.cur != ':')
        return false;
      ++scan.cur;
      jsonSkipSpace(&scan);
      if (scan.cur == scan.end)
        return false;
      c = *scan.cur;
      if (depth == 1 && !found && jsonStringIs(&name, kDefaultDeploymentTarget)) {
        // The first member of the name decides: a value that is no version makes the result
        // false whatever follows.
        if (c != '"')
          return false;
        JsonString value;
        StringBuffer whole;
        StringBuffer_init(&whole);
        bool isVersion = jsonScanString(&scan, &value, &whole) && value.ascii &&
            TargetVersion_parse(StringRef_fromData(whole.data, whole.length), version);
        StringBuffer_done(&whole);
        if (!isVersion)
          return false;
        found = true;
        atElement = false;
        continue;
      }
    }

    // A value.
    atElement = false;
    if (c == '{' || c == '[') {
      if (depth == MACOS_SDK_JSON_MAX_DEPTH)
        return false;
      kinds[depth++] = c;
      ++scan.cur;
      atElement = true;
      empty = true;
    } else if (c == '"') {
      if (!jsonScanString(&scan, NULL, NULL))
        return false;
    } else if (!jsonSkipScalar(&scan)) {
      return false;
    }
  }

  // Nothing but white space may follow the top-level object.
  jsonSkipSpace(&scan);
  return found && scan.cur == scan.end;
}

/// Make \p *fd, one end of a new pipe, close-on-exec and not one of the standard descriptors 0,
/// 1 and 2, which the started program receives: such a descriptor is moved to the lowest free
/// one from 3 up and the old one is closed.
///
/// \param fd The descriptor; replaced if it is moved, and -1 if moving it failed (it is then
///   closed).
/// \return false if it failed.
static bool prepareEnd(int *fd);

/// Close \p fd if it is open (not -1), and set it to -1.
static void closeEnd(int *fd);

/// Read \p fd to its end, keeping at most MACOS_SDK_TOOL_OUTPUT_MAX bytes in \p output.
///
/// \param fd The read end of the pipe.
/// \param output Receives what was read.
/// \return false if a read failed or there was more than MACOS_SDK_TOOL_OUTPUT_MAX bytes.
static bool readAll(int fd, StringBuffer *output);

/// Wait for the process \p pid.
///
/// \return true if waitpid() returned that process and it exited normally with status 0.
static bool waitSucceeded(pid_t pid);

static bool prepareEnd(int *fd) {
  if (*fd >= 3)
    return fcntl(*fd, F_SETFD, FD_CLOEXEC) == 0;
  // A dup2() of a descriptor onto itself would leave it close-on-exec in the program, so a
  // standard descriptor is moved out of the way instead.
  int moved = fcntl(*fd, F_DUPFD_CLOEXEC, 3);
  close(*fd);
  *fd = moved;
  return moved >= 0;
}

static void closeEnd(int *fd) {
  if (*fd < 0)
    return;
  close(*fd);
  *fd = -1;
}

static bool readAll(int fd, StringBuffer *output) {
  char chunk[READ_CHUNK_SIZE];
  bool ok = true;
  for (;;) {
    ssize_t n = read(fd, chunk, sizeof(chunk));
    if (n == 0)
      return ok;
    if (n < 0) {
      if (errno == EINTR)
        continue;
      return false;
    }
    // What is over the limit is read and dropped, so that the program is not left blocked on a
    // full pipe.
    if (!ok || output->length + (size_t)n > MACOS_SDK_TOOL_OUTPUT_MAX) {
      ok = false;
      continue;
    }
    StringBuffer_appendSequence(output, chunk, chunk + n);
  }
}

static bool waitSucceeded(pid_t pid) {
  int status = 0;
  pid_t r;
  do
    r = waitpid(pid, &status, 0);
  while (r < 0 && errno == EINTR);
  // A waitpid() that fails (ECHILD when SIGCHLD is ignored) received no status.
  return r == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

bool MacosSdk_runTool(const char *path, char *const argv[], StringBuffer *output) {
  assert(path && argv && output && "the arguments must not be NULL");
  StringBuffer_clear(output);

  int fds[2] = {-1, -1};
  if (pipe(fds) != 0)
    return false;
  bool readyRead = prepareEnd(&fds[0]);
  bool readyWrite = prepareEnd(&fds[1]);
  if (!readyRead || !readyWrite) {
    closeEnd(&fds[0]);
    closeEnd(&fds[1]);
    return false;
  }

  posix_spawn_file_actions_t actions;
  if (posix_spawn_file_actions_init(&actions) != 0) {
    closeEnd(&fds[0]);
    closeEnd(&fds[1]);
    return false;
  }
  pid_t pid = -1;
  int spawnError = posix_spawn_file_actions_addopen(&actions, 0, "/dev/null", O_RDONLY, 0);
  if (spawnError == 0)
    spawnError = posix_spawn_file_actions_adddup2(&actions, fds[1], 1);
  if (spawnError == 0)
    spawnError = posix_spawn_file_actions_addopen(&actions, 2, "/dev/null", O_WRONLY, 0);
  if (spawnError == 0)
    spawnError = posix_spawn(&pid, path, &actions, NULL, argv, environ);
  posix_spawn_file_actions_destroy(&actions);
  // Only the program may hold the write end, so that the read below ends when it exits.
  closeEnd(&fds[1]);
  if (spawnError != 0) {
    closeEnd(&fds[0]);
    return false;
  }

  bool ok = readAll(fds[0], output);
  // Closing the read end before waiting ends a program that is still writing after a failed
  // read.
  closeEnd(&fds[0]);
  ok = waitSucceeded(pid) && ok;
  if (!ok)
    StringBuffer_clear(output);
  return ok;
}

bool MacosSdk_askXcrun(StringBuffer *path) {
#ifdef __APPLE__
  assert(path && "the path must not be NULL");
  char name[] = "xcrun";
  char option[] = "--show-sdk-path";
  char *const argv[] = {name, option, NULL};
  StringBuffer output;
  StringBuffer_init(&output);
  bool ok = MacosSdk_runTool("/usr/bin/xcrun", argv, &output) &&
      MacosSdk_parseXcrunOutput(StringRef_fromData(output.data, output.length), path);
  StringBuffer_done(&output);
  return ok;
#else
  (void)path;
  return false;
#endif
}
