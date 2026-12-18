/// \file test_macos_sdk.c
/// Unit tests for MacosSdk: judging the output of xcrun, finding the default deployment target
/// in the text of an SDKSettings.json, and running a tool and collecting its output.

#include "MacosSdk.h"
#include "test_common.h"

#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

/// The seconds a forked child of these tests may run before it counts as hanging.
#define CHILD_TIMEOUT 5

/// The seconds the group of repeated calls may run before it counts as hanging: it starts
/// /bin/sh 200 times, has 100 failed starts and up to three waits of a second for children,
/// and a process start was measured at 7 to 12 ms on macOS, more under sanitizers.
#define REPEATED_CALLS_TIMEOUT 30

/// The number of descriptors whose state testRunToolNoDescriptorOrChildLeft() compares.
#define DESCRIPTORS_CHECKED 256

/// \param sb A string buffer.
/// \param expected The expected contents.
/// \return true if \p sb holds exactly \p expected.
static bool bufferIs(const StringBuffer *sb, const char *expected) {
  return sb->length == strlen(expected) && memcmp(sb->data, expected, sb->length) == 0;
}

// ---------------------------------------------------------------------------------------------
// MacosSdk_parseXcrunOutput()
// ---------------------------------------------------------------------------------------------

/// \param output The output of xcrun.
/// \param expected The expected path.
/// \return true if MacosSdk_parseXcrunOutput() accepts \p output and gives \p expected.
static bool xcrunGives(StringRef output, const char *expected) {
  StringBuffer path;
  StringBuffer_initFromCString(&path, "junk");
  bool ok = MacosSdk_parseXcrunOutput(output, &path) && bufferIs(&path, expected);
  StringBuffer_done(&path);
  return ok;
}

/// \param output The output of xcrun.
/// \return true if MacosSdk_parseXcrunOutput() rejects \p output and leaves the path empty.
static bool xcrunRejects(StringRef output) {
  StringBuffer path;
  StringBuffer_initFromCString(&path, "junk");
  bool ok = !MacosSdk_parseXcrunOutput(output, &path) && path.length == 0;
  StringBuffer_done(&path);
  return ok;
}

/// What MacosSdk_parseXcrunOutput() accepts.
static void testXcrunAccepted(void) {
  TEST_ASSERT(
      xcrunGives(
          StringRef_fromCString("/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk\n"),
          "/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk"),
      "a path and a new-line give the path");
  TEST_ASSERT(
      xcrunGives(
          StringRef_fromCString("/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk"),
          "/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk"),
      "a path without a new-line gives the path");
  TEST_ASSERT(
      xcrunGives(
          StringRef_fromCString("/Applications/My Xcode.app/SDKs/Mac OS X.sdk\n"),
          "/Applications/My Xcode.app/SDKs/Mac OS X.sdk"),
      "the spaces in a path are kept");
}

/// What MacosSdk_parseXcrunOutput() rejects.
static void testXcrunRejected(void) {
  TEST_ASSERT(xcrunRejects(StringRef_empty()), "empty output is rejected");
  TEST_ASSERT(xcrunRejects(StringRef_fromCString("\n")), "only a new-line is rejected");
  TEST_ASSERT(
      xcrunRejects(StringRef_fromCString("relative/path\n")), "a relative path is rejected");
  TEST_ASSERT(xcrunRejects(StringRef_fromCString("MacOSX.sdk")), "a name is rejected");
  TEST_ASSERT(xcrunRejects(StringRef_fromCString("/\n")), "the root is rejected");
  TEST_ASSERT(xcrunRejects(StringRef_fromCString("/a\n/b\n")), "two lines are rejected");
  TEST_ASSERT(
      xcrunRejects(StringRef_fromCString("/a\nmore")), "text after the new-line is rejected");
  TEST_ASSERT(
      xcrunRejects(StringRef_fromCString("/a/MacOSX.sdk\r\n")),
      "a line that ends in a carriage return is rejected");
  static const char withNul[] = "/a/Mac\0OSX.sdk\n";
  TEST_ASSERT(
      xcrunRejects(StringRef_fromData(withNul, sizeof(withNul) - 1)),
      "a path with a NUL character is rejected");
}

// ---------------------------------------------------------------------------------------------
// MacosSdk_parseSettings()
// ---------------------------------------------------------------------------------------------

/// \param json The text of the settings.
/// \param major The expected first number.
/// \param minor The expected second number.
/// \param patch The expected third number.
/// \return true if MacosSdk_parseSettings() finds major.minor.patch in \p json.
static bool settingsGive(StringRef json, unsigned major, unsigned minor, unsigned patch) {
  TargetVersion v = {.major = 0, .minor = 0, .patch = 0};
  if (!MacosSdk_parseSettings(json, &v))
    return false;
  return v.major == major && v.minor == minor && v.patch == patch;
}

/// \param json The text of the settings.
/// \return true if MacosSdk_parseSettings() finds nothing in \p json.
static bool settingsReject(StringRef json) {
  TargetVersion v = {.major = 0, .minor = 0, .patch = 0};
  return !MacosSdk_parseSettings(json, &v);
}

/// Shorthand for settingsGive() of a C string.
#define GIVES(text, major, minor, patch) \
  settingsGive(StringRef_fromCString(text), (major), (minor), (patch))
/// Shorthand for settingsReject() of a C string.
#define REJECTS(text) settingsReject(StringRef_fromCString(text))

/// The member is found only directly in the top-level object.
static void testSettingsTopLevelOnly(void) {
  TEST_ASSERT(
      GIVES(
          "{\"Version\":\"27.2\",\"DefaultDeploymentTarget\":\"27.2\","
          "\"MaximumDeploymentTarget\":\"27.2.99\"}",
          27,
          2,
          0),
      "the member of the top-level object is found");
  TEST_ASSERT(
      GIVES(
          "{\"SupportedTargets\":{\"macosx\":{\"DefaultDeploymentTarget\":\"13.1\"}},"
          "\"DefaultDeploymentTarget\":\"27.2\"}",
          27,
          2,
          0),
      "a member of the same name in a nested object is skipped");
  TEST_ASSERT(
      REJECTS("{\"SupportedTargets\":{\"DefaultDeploymentTarget\":\"13.1\"}}"),
      "a member only in a nested object is not found");
  TEST_ASSERT(
      REJECTS("[{\"DefaultDeploymentTarget\":\"27.2\"}]"),
      "a member in an array of objects at the top level is not found");
  TEST_ASSERT(
      REJECTS("{\"Targets\":[{\"DefaultDeploymentTarget\":\"27.2\"}]}"),
      "a member in an array of objects in the top-level object is not found");
  TEST_ASSERT(
      GIVES(
          " \n\t{ \n \"Version\" \n : \r\n \"27.2\" , \n \"DefaultDeploymentTarget\"\t:\n"
          "\"27.2\"\n}\n",
          27,
          2,
          0),
      "white space between all tokens is skipped");
  TEST_ASSERT(
      GIVES(
          "{\"DefaultDeploymentTarget\":\"14.1\",\"DefaultDeploymentTarget\":\"27.2\"}", 14, 1, 0),
      "the first of two members is found");
  TEST_ASSERT(
      GIVES(
          "{\"DefaultDeploymentTarget\":\"14.1\",\"x\":{\"DefaultDeploymentTarget\":1},"
          "\"DefaultDeploymentTarget\":\"latest\"}",
          14,
          1,
          0),
      "a second member of the name is scanned over, whatever its value");
  TEST_ASSERT(
      GIVES("{\"DefaultDeploymentTarget\":\"27.2\"} \t\r\n\n", 27, 2, 0),
      "white space and new-lines after the top-level object are accepted");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"27.2\"}\n}}]] not json"),
      "text after the top-level object makes the result false");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"27.2\"}x"),
      "a character after the top-level object makes the result false");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"27.2\"}{}"),
      "a second object after the top-level object makes the result false");
  TEST_ASSERT(GIVES(BOM "{\"DefaultDeploymentTarget\":\"27.2\"}", 27, 2, 0), "a BOM is skipped");
}

/// Strings end at their real closing quote.
static void testSettingsStrings(void) {
  TEST_ASSERT(
      GIVES(
          "{\"Note\":\"\\\"DefaultDeploymentTarget\\\":\\\"1.0\\\"\","
          "\"DefaultDeploymentTarget\":\"27.2\"}",
          27,
          2,
          0),
      "a member written with escaped quotes inside a string is not taken for one");
  TEST_ASSERT(
      GIVES(
          "{\"Note\":\"\\\"DefaultDeploymentTarget\\\":\\\"12.0\\\"\","
          "\"DefaultDeploymentTarget\":\"27.2\"}",
          27,
          2,
          0),
      "a member with a valid version inside a string is not taken for one");
  TEST_ASSERT(
      GIVES(
          "{\"a\":\"x\\\\\",\"b\":\"\\/\\u0041\",\"DefaultDeploymentTarget\":\"27.2\"}", 27, 2, 0),
      "a string ends at its real closing quote after an escaped backslash and other escapes");
}

/// The escapes of JSON strings are decoded in the names of the top-level object and in the
/// member's value; an escape that JSON does not have, or a raw control character, in any string
/// makes the text malformed.
static void testSettingsEscapes(void) {
  TEST_ASSERT(
      GIVES("{\"\\u0044efaultDeploymentTarget\":\"14.2\"}", 14, 2, 0),
      "a name written with an escape is decoded");
  TEST_ASSERT(
      GIVES("{\"DefaultDeploymentTarget\":\"\\u0031\\u0034.2\"}", 14, 2, 0),
      "a value written with escapes is decoded");
  TEST_ASSERT(
      GIVES("{\"DefaultDeploymentT\\u0061rget\":\"14.2\"}", 14, 2, 0),
      "an escape with lower-case hex digits is decoded");
  TEST_ASSERT(
      GIVES(
          "{\"Default\\u0044eploymentT\\u0041\\u0052GET\":\"1.0\",\"DefaultDeploymentTarget\":"
          "\"14.2\"}",
          14,
          2,
          0),
      "an escaped name that decodes to something else does not match");
  TEST_ASSERT(
      GIVES(
          "{\"DefaultDeploymentTarg\\u0045t\":\"1.0\",\"DefaultDeploymentTarget\":\"14.2\"}",
          14,
          2,
          0),
      "an escape with upper-case hex digits that decodes to another letter does not match");
  TEST_ASSERT(
      GIVES(
          "{\"\\\"\\\\\\/\\b\\f\\n\\r\\t\":\"x\",\"Default\\/DeploymentTarget\":\"1.0\","
          "\"DefaultDeploymentTarget\":\"14.2\"}",
          14,
          2,
          0),
      "every escape of JSON is accepted, and \\/ decodes to a slash");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14\\u002e2x\"}"),
      "a value that decodes to something that is not a version is rejected");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14\\u00002\"}"),
      "a value with an escaped NUL is not a version");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\\u0000\":\"14.2\"}"),
      "a name with an escaped NUL does not match");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14.\\u00b2\"}"),
      "a value with an escape outside ASCII is not a version");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14.2\\ud800\"}"),
      "a value with an escaped surrogate is not a version");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"\\u0131\\u0034.2\"}"),
      "a value with an escape outside ASCII whose low byte is a digit is not a version");
  TEST_ASSERT(
      REJECTS("{\"\\u0144efaultDeploymentTarget\":\"14.2\"}"),
      "a name with an escape outside ASCII does not match");
  TEST_ASSERT(
      REJECTS("{\"a\":\"\\x41\",\"DefaultDeploymentTarget\":\"14.2\"}"),
      "the escape \\x makes the text malformed");
  TEST_ASSERT(
      REJECTS("{\"a\":\"\\u12\",\"DefaultDeploymentTarget\":\"14.2\"}"),
      "an escape \\u with two hex digits makes the text malformed");
  TEST_ASSERT(
      REJECTS("{\"a\":\"\\u12G4\",\"DefaultDeploymentTarget\":\"14.2\"}"),
      "an escape \\u with a character that is not a hex digit makes the text malformed");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14.2\",\"a\":\"\\u12"),
      "an escape \\u cut off by the end of the text makes the text malformed");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14.2\",\"a\":\"x\\q\"}"),
      "an invalid escape after the member makes the text malformed");
  TEST_ASSERT(
      REJECTS("{\"a\":\"tab\there\",\"DefaultDeploymentTarget\":\"14.2\"}"),
      "a raw tab in an unrelated string makes the text malformed");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14.2\",\"a\\n\":\"line\nbreak\"}"),
      "a raw new-line in a string after the member makes the text malformed");
  static const char withNul[] = "{\"a\":\"x\0y\",\"DefaultDeploymentTarget\":\"14.2\"}";
  TEST_ASSERT(
      settingsReject(StringRef_fromData(withNul, sizeof(withNul) - 1)),
      "a raw NUL in a string makes the text malformed");
  TEST_ASSERT(
      GIVES("{\"a\":\"caf\xC3\xA9\",\"DefaultDeploymentTarget\":\"14.2\"}", 14, 2, 0),
      "a string value in UTF-8 outside ASCII is skipped");
  TEST_ASSERT(
      GIVES("{\"a\":\"caf\\u00e9\",\"DefaultDeploymentTarget\":\"14.2\"}", 14, 2, 0),
      "an escape outside ASCII in an unrelated string is skipped");
  TEST_ASSERT(
      GIVES(
          "{\"DefaultDeploymentTargetAndMuchMoreThanThat\":\"1.0\",\"DefaultDeploymentTarget\":"
          "\"14.2\"}",
          14,
          2,
          0),
      "a name longer than the member's that starts with it does not match");
  TEST_ASSERT(
      GIVES("{\"DefaultDeploymentTarget\":\"14.2.0000000000000000000000000000000001\"}", 14, 2, 1),
      "a long value is read whole");
  TEST_ASSERT(
      GIVES(
          "{\"DefaultDeploymentTarget\":\"14.2.000000000000000000000000000000000\\u0030\\u0031\"}",
          14,
          2,
          1),
      "a long value with escapes at its end is read whole");
  StringBuffer json;
  StringBuffer_initFromCString(&json, "{\"DefaultDeploymentTarget\":\"14.2.");
  for (int i = 0; i < 10000; ++i)
    StringBuffer_pushBack(&json, '0');
  StringBuffer_append(&json, "1\"}");
  TEST_ASSERT(
      settingsGive(StringRef_fromData(json.data, json.length), 14, 2, 1),
      "a patch number of 10,000 zeros and a 1 is 1, as TargetVersion_parse() reads it");
  StringBuffer_done(&json);
}

/// \param value A bare value.
/// \return true if a document with \p value before and after the member gives the member.
static bool bareValueAccepted(const char *value) {
  StringBuffer json;
  StringBuffer_init(&json);
  StringBuffer_appendSprintf(
      &json, "{\"a\":%s,\"DefaultDeploymentTarget\":\"14.2\",\"b\":[%s]}", value, value);
  bool ok = settingsGive(StringRef_fromData(json.data, json.length), 14, 2, 0);
  StringBuffer_done(&json);
  return ok;
}

/// \param value A bare value.
/// \return true if a document with \p value after the member, and one with it before the
///   member, are both rejected.
static bool bareValueRejected(const char *value) {
  StringBuffer json;
  StringBuffer_init(&json);
  StringBuffer_appendSprintf(&json, "{\"DefaultDeploymentTarget\":\"14.2\",\"x\":%s}", value);
  bool after = settingsReject(StringRef_fromData(json.data, json.length));
  StringBuffer_clear(&json);
  StringBuffer_appendSprintf(&json, "{\"x\":%s,\"DefaultDeploymentTarget\":\"14.2\"}", value);
  bool before = settingsReject(StringRef_fromData(json.data, json.length));
  StringBuffer_done(&json);
  return after && before;
}

/// Bare values must be the literals of JSON or JSON numbers.
static void testSettingsBareValues(void) {
  static const char *const accepted[] = {
      "true", "false", "null", "0", "-0", "12", "-1.5", "1e10", "1E-2", "2.5e+3", "0.25"};
  for (size_t i = 0; i < sizeof(accepted) / sizeof(accepted[0]); ++i) {
    if (!bareValueAccepted(accepted[i]))
      printf("  value: %s\n", accepted[i]);
    TEST_ASSERT(bareValueAccepted(accepted[i]), "a literal or a number of JSON is accepted");
  }
  static const char *const rejected[] = {
      "tru",
      "True",
      "nul",
      "01",
      "1.",
      ".5",
      "1e",
      "1e+",
      "+1",
      "--1",
      "0x10",
      "NaN",
      "1 2",
      "bare",
      "truex",
      "-",
      "1.5.3"};
  for (size_t i = 0; i < sizeof(rejected) / sizeof(rejected[0]); ++i) {
    if (!bareValueRejected(rejected[i]))
      printf("  value: %s\n", rejected[i]);
    TEST_ASSERT(bareValueRejected(rejected[i]), "a bare value that is not JSON is rejected");
  }
}

/// The value of the member must be a string that holds a version.
static void testSettingsValues(void) {
  TEST_ASSERT(REJECTS("{\"DefaultDeploymentTarget\":27.2}"), "a number is rejected");
  TEST_ASSERT(REJECTS("{\"DefaultDeploymentTarget\":null}"), "null is rejected");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":{\"Version\":\"27.2\"}}"), "an object is rejected");
  TEST_ASSERT(REJECTS("{\"DefaultDeploymentTarget\":[\"27.2\"]}"), "an array is rejected");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"latest\"}"), "a string that is not a version");
  TEST_ASSERT(REJECTS("{\"DefaultDeploymentTarget\":\"9.0\"}"), "a version before 10");
  TEST_ASSERT(REJECTS("{\"DefaultDeploymentTarget\":\"\"}"), "an empty string");
  TEST_ASSERT(
      GIVES("{\"DefaultDeploymentTarget\":\"14.2.1\"}", 14, 2, 1), "three numbers are found");
}

/// Texts that are not a JSON object with the member, and texts cut off.
static void testSettingsNotJson(void) {
  TEST_ASSERT(REJECTS("{}"), "an empty object");
  TEST_ASSERT(REJECTS(""), "the empty text");
  TEST_ASSERT(settingsReject(StringRef_empty()), "an empty StringRef without data");
  TEST_ASSERT(REJECTS("not json"), "a text that is not JSON");
  TEST_ASSERT(REJECTS("[1,2]"), "an array");
  TEST_ASSERT(REJECTS("\"string\""), "a string");
  TEST_ASSERT(REJECTS("{\"DefaultDeploymentTarget\":\"27.2"), "cut off in a string");
  TEST_ASSERT(REJECTS("{\"DefaultDeploymentTarget\""), "cut off after a name");
  TEST_ASSERT(REJECTS("{\"DefaultDeploymentTarget\":"), "cut off after ':'");
  TEST_ASSERT(REJECTS("{\"a\":{\"b\":1,"), "cut off inside a nested object");
  TEST_ASSERT(REJECTS("{\"a\":\"x"), "cut off in a string before the member");
  TEST_ASSERT(REJECTS("{\"Version\" \"27.2\"}"), "a member without ':'");
  TEST_ASSERT(REJECTS("{\"a\":1 \"DefaultDeploymentTarget\":\"27.2\"}"), "a member without ','");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14.2\""), "cut off after the value's closing quote");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14.2\" "), "cut off in white space after the value");
  TEST_ASSERT(REJECTS("{\"DefaultDeploymentTarget\":\"14.2\","), "cut off after a ',' after it");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14.2\",\"x\""),
      "cut off after a later member's name");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14.2\",\"x\":{\"y\":[1,"),
      "cut off inside a later nested value");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14.2\",\"x\":}"), "a later member without a value");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14.2\",\"x\" 1}"), "a later member without ':'");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14.2\",}"), "a ',' before the end of the object");
  TEST_ASSERT(
      REJECTS("{\"DefaultDeploymentTarget\":\"14.2\",\"x\":[1}}"), "a later array closed with '}'");
  static const char withNul[] = "{\"DefaultDeploymentTarget\":\"14.2\",\"x\":1\0}";
  TEST_ASSERT(
      settingsReject(StringRef_fromData(withNul, sizeof(withNul) - 1)),
      "a NUL after a bare value makes the text malformed");
}

/// Append to \p json an object that has the member "DefaultDeploymentTarget":"13.1", strings,
/// an array of strings and an array of objects.
///
/// \param json The text being built.
/// \param name The name of the object's platform.
static void appendSupportedTarget(StringBuffer *json, const char *name) {
  StringBuffer_appendSprintf(
      json,
      "{\"Archs\":[\"arm64\",\"arm64e\",\"x86_64\"],\"BuildVersionPlatformID\":\"1\","
      "\"DefaultDeploymentTarget\":\"13.1\",\"MaximumDeploymentTarget\":\"27.2.99\","
      "\"PlatformFamilyName\":\"%s\",\"Variants\":[{\"Name\":\"a \\\"variant\\\"\","
      "\"Settings\":{\"Path\":\"C:\\\\x\\\\\"}},{\"Name\":\"b\",\"Empty\":[]}]}",
      name);
}

/// A document of the shape of the SDKSettings.json of a macOS SDK: about 10 KB on one line, with
/// the member nested twice before the one of the top-level object.
static void testSettingsSdkShape(void) {
  StringBuffer json;
  StringBuffer_init(&json);
  StringBuffer_append(
      &json,
      "{\"CanonicalName\":\"macosx27.2\",\"DisplayName\":\"macOS 27.2\",\"IsBaseSDK\":\"YES\","
      "\"MinimalDisplayName\":\"27.2\",\"Version\":\"27.2\",\"BuildNumber\":12345,"
      "\"Ratio\":-1.5e+3,\"HasSwift\":true,\"Experimental\":false,\"Nothing\":null,"
      "\"Quoted\":\"a \\\"quoted\\\" word and a back\\\\slash\\\\\",");
  StringBuffer_append(&json, "\"SupportedTargets\":{\"iosmac\":");
  appendSupportedTarget(&json, "Mac Catalyst");
  StringBuffer_append(&json, ",\"macosx\":");
  appendSupportedTarget(&json, "macOS");
  StringBuffer_append(&json, "},\"DefaultProperties\":{");
  for (int i = 0; json.length < 10000; ++i) {
    StringBuffer_appendSprintf(
        &json,
        "\"PROPERTY_%d\":\"value \\\"%d\\\" \\\\ with \\u00e9scapes\",\"LIST_%d\":[\"a\",\"b\","
        "\"c\"],",
        i,
        i,
        i);
  }
  StringBuffer_append(&json, "\"LAST\":0},\"DefaultDeploymentTarget\":\"27.2\"}");
  TEST_ASSERT(json.length > 10000, "the document is about 10 KB");
  TEST_ASSERT(
      settingsGive(StringRef_fromData(json.data, json.length), 27, 2, 0),
      "the member of the top-level object is found in a document of the SDK's shape");
  StringBuffer_done(&json);
}

/// \param json Receives `{"a":` then \p depth opening brackets, then, if \p close, as many
///   closing brackets and the member, `,"DefaultDeploymentTarget":"27.2"}`.
/// \param depth The number of brackets.
/// \param close Whether to close the brackets and add the member.
static void buildNested(StringBuffer *json, int depth, bool close) {
  StringBuffer_clear(json);
  StringBuffer_append(json, "{\"a\":");
  for (int i = 0; i < depth; ++i)
    StringBuffer_pushBack(json, '[');
  if (!close)
    return;
  for (int i = 0; i < depth; ++i)
    StringBuffer_pushBack(json, ']');
  StringBuffer_append(json, ",\"DefaultDeploymentTarget\":\"27.2\"}");
}

/// The limit of nesting, and texts nested far deeper than it.
static void testSettingsNesting(void) {
  StringBuffer json;
  StringBuffer_init(&json);
  buildNested(&json, MACOS_SDK_JSON_MAX_DEPTH - 1, true);
  TEST_ASSERT(
      settingsGive(StringRef_fromData(json.data, json.length), 27, 2, 0),
      "values nested as deep as the limit are skipped");
  buildNested(&json, MACOS_SDK_JSON_MAX_DEPTH, true);
  TEST_ASSERT(
      settingsReject(StringRef_fromData(json.data, json.length)),
      "a value nested one level deeper than the limit makes the result false");
  buildNested(&json, 10000, true);
  TEST_ASSERT(
      settingsReject(StringRef_fromData(json.data, json.length)),
      "10,000 levels, closed, make the result false");
  buildNested(&json, 10000, false);
  TEST_ASSERT(
      settingsReject(StringRef_fromData(json.data, json.length)),
      "10,000 levels, cut off, make the result false");

  // After the member.
  StringBuffer_clear(&json);
  StringBuffer_append(&json, "{\"DefaultDeploymentTarget\":\"27.2\",\"a\":");
  for (int i = 0; i < MACOS_SDK_JSON_MAX_DEPTH - 1; ++i)
    StringBuffer_pushBack(&json, '[');
  for (int i = 0; i < MACOS_SDK_JSON_MAX_DEPTH - 1; ++i)
    StringBuffer_pushBack(&json, ']');
  StringBuffer_pushBack(&json, '}');
  TEST_ASSERT(
      settingsGive(StringRef_fromData(json.data, json.length), 27, 2, 0),
      "values after the member nested as deep as the limit are skipped");
  StringBuffer_clear(&json);
  StringBuffer_append(&json, "{\"DefaultDeploymentTarget\":\"27.2\",\"a\":");
  for (int i = 0; i < MACOS_SDK_JSON_MAX_DEPTH; ++i)
    StringBuffer_pushBack(&json, '[');
  for (int i = 0; i < MACOS_SDK_JSON_MAX_DEPTH; ++i)
    StringBuffer_pushBack(&json, ']');
  StringBuffer_pushBack(&json, '}');
  TEST_ASSERT(
      settingsReject(StringRef_fromData(json.data, json.length)),
      "a value after the member nested one level deeper than the limit makes the result false");
  StringBuffer_done(&json);
}

/// A text of 1 MB with the member at its end.
static void testSettingsLarge(void) {
  StringBuffer json;
  StringBuffer_init(&json);
  StringBuffer_append(&json, "{\"long\":\"");
  for (int i = 0; i < 900 * 1024; ++i)
    StringBuffer_pushBack(&json, (char)('a' + i % 26));
  StringBuffer_append(&json, "\"");
  for (int n = 0; json.length < 1024 * 1024; ++n) {
    StringBuffer_appendSprintf(&json, ",\"nested%d\":", n);
    for (int i = 0; i < 30; ++i)
      StringBuffer_append(&json, "{\"x\":[1,\"s\",");
    StringBuffer_append(&json, "{}");
    for (int i = 0; i < 30; ++i)
      StringBuffer_append(&json, "]}");
  }
  StringBuffer_append(&json, ",\"DefaultDeploymentTarget\":\"27.2\"}");
  TEST_ASSERT(json.length > 1024 * 1024, "the text is 1 MB");
  TEST_ASSERT(
      settingsGive(StringRef_fromData(json.data, json.length), 27, 2, 0),
      "the member at the end of a text of 1 MB is found");
  StringBuffer_done(&json);
}

// ---------------------------------------------------------------------------------------------
// MacosSdk_runTool()
// ---------------------------------------------------------------------------------------------

/// Run `/bin/sh -c script` with MacosSdk_runTool().
///
/// \param script The script.
/// \param output Receives the output (initialized).
/// \return the result of MacosSdk_runTool().
static bool runScript(const char *script, StringBuffer *output) {
  char *argv[] = {"/bin/sh", "-c", (char *)script, NULL};
  return MacosSdk_runTool("/bin/sh", argv, output);
}

/// \param script The script.
/// \param expected The expected output.
/// \return true if the script succeeds with the output \p expected.
static bool scriptGives(const char *script, const char *expected) {
  StringBuffer output;
  StringBuffer_initFromCString(&output, "junk");
  bool ok = runScript(script, &output) && bufferIs(&output, expected);
  StringBuffer_done(&output);
  return ok;
}

/// \param script The script.
/// \return true if the script fails and the output is left empty.
static bool scriptFails(const char *script) {
  StringBuffer output;
  StringBuffer_initFromCString(&output, "junk");
  bool ok = !runScript(script, &output) && output.length == 0;
  StringBuffer_done(&output);
  return ok;
}

/// \param path The path of a program, run with no arguments.
/// \return true if MacosSdk_runTool() fails and leaves the output empty.
static bool pathFails(const char *path) {
  char *argv[] = {(char *)path, NULL};
  StringBuffer output;
  StringBuffer_initFromCString(&output, "junk");
  bool ok = !MacosSdk_runTool(path, argv, &output) && output.length == 0;
  StringBuffer_done(&output);
  return ok;
}

/// Run the cases of MacosSdk_runTool() that need nothing but the tool itself. It prints
/// nothing, so that it can run with the standard descriptors closed.
///
/// \return 0 if every case gives its expected result, otherwise 1 + the index of the first that
///   does not.
static int runBasicCases(void) {
  int index = 0;
  ++index;
  if (!scriptGives("printf '/a/b\\n'", "/a/b\n"))
    return index;
  ++index;
  if (!scriptFails("exit 3"))
    return index;
  ++index;
  if (!scriptFails("printf x; exit 1"))
    return index;
  ++index;
  if (!pathFails("/nonexistent/tool"))
    return index;
  ++index;
  if (!pathFails("/"))
    return index;
  ++index;
  if (!scriptFails("kill -9 $$"))
    return index;
  ++index;
  if (!scriptGives("echo e >&2", ""))
    return index;
  ++index;
  if (!scriptGives("cat", ""))
    return index;
  ++index;
  if (!scriptGives("exec 1>&-; exit 0", ""))
    return index;
  return 0;
}

/// Wait for the forked child \p pid and check that it exited with 0.
///
/// \param pid The child.
/// \param what What the child checked, for the message of a failure.
static void expectChildSucceeded(pid_t pid, const char *what) {
  int status = 0;
  TEST_ASSERT(waitpid(pid, &status, 0) == pid, "waitpid should succeed");
  if (!(WIFEXITED(status) && WEXITSTATUS(status) == 0)) {
    if (WIFEXITED(status))
      printf("  %s: the child exited with %d\n", what, WEXITSTATUS(status));
    else if (WIFSIGNALED(status))
      printf("  %s: the child was killed by signal %d\n", what, WTERMSIG(status));
    TEST_FAIL("the child should succeed");
  }
}

/// Fork a child that, with \p setUp called first if not NULL, returns the result of \p check
/// as its exit status, and check that it exits with 0. The child is killed if it runs longer
/// than CHILD_TIMEOUT seconds, so a hang fails too.
///
/// \param setUp What the child does first, or NULL.
/// \param check The check, returning true on success; it must print nothing.
/// \param what What the child checks, for the message of a failure.
static void expectInChild(void (*setUp)(void), bool (*check)(void), const char *what) {
  fflush(stdout);
  pid_t pid = fork();
  TEST_ASSERT(pid >= 0, "fork should succeed");
  if (pid == 0) {
    alarm(CHILD_TIMEOUT);
    if (setUp)
      setUp();
    _exit(check() ? 0 : 1);
  }
  expectChildSucceeded(pid, what);
}

/// Fork a child that runs \p group, a group of tests whose TEST_ASSERT failures end the child
/// with status 1 after their message, and check that it exits with 0. The child is killed if it
/// runs longer than \p timeout seconds, so a call of MacosSdk_runTool() that hangs fails the
/// group instead of the whole run.
///
/// \param group The tests.
/// \param timeout The seconds the child may run.
/// \param what What the group checks, for the message of a failure.
static void runGroupInChild(void (*group)(void), unsigned timeout, const char *what) {
  fflush(stdout);
  pid_t pid = fork();
  TEST_ASSERT(pid >= 0, "fork should succeed");
  if (pid == 0) {
    alarm(timeout);
    group();
    fflush(stdout);
    _exit(0);
  }
  expectChildSucceeded(pid, what);
}

/// A program that succeeds, fails, cannot be started or is killed.
static void runToolResults(void) {
  TEST_ASSERT(scriptGives("printf '/a/b\\n'", "/a/b\n"), "the output of the program is collected");
  TEST_ASSERT(scriptFails("exit 3"), "a program that exits with 3 fails");
  TEST_ASSERT(scriptFails("printf x; exit 1"), "the output of a program that fails is dropped");
  TEST_ASSERT(pathFails("/nonexistent/tool"), "a program that does not exist fails");
  TEST_ASSERT(pathFails("/"), "a directory fails");
  TEST_ASSERT(scriptFails("kill -9 $$"), "a program killed by a signal fails");
  TEST_ASSERT(scriptGives("exec 1>&-; exit 0", ""), "a program that closes its output succeeds");
}

/// A program that succeeds, fails, cannot be started or is killed.
static void testRunToolResults(void) {
  runGroupInChild(runToolResults, CHILD_TIMEOUT, "the results of programs");
}

/// A file without execute permission cannot be run.
static void runToolNotExecutable(void) {
  char path[] = "/tmp/subc-test-macos-sdk-XXXXXX";
  int fd = mkstemp(path);
  TEST_ASSERT(fd >= 0, "mkstemp should succeed");
  static const char script[] = "#!/bin/sh\nexit 0\n";
  bool written = write(fd, script, sizeof(script) - 1) == (ssize_t)(sizeof(script) - 1);
  bool modeSet = fchmod(fd, 0644) == 0;
  close(fd);
  bool failed = pathFails(path);
  unlink(path);
  TEST_ASSERT(written && modeSet, "the file should be written");
  TEST_ASSERT(failed, "a file without execute permission fails");
}

/// A file without execute permission cannot be run.
static void testRunToolNotExecutable(void) {
  runGroupInChild(runToolNotExecutable, CHILD_TIMEOUT, "a file without execute permission");
}

/// \return true if 65,537 bytes of output fail.
static bool overLimitByOneFails(void) {
  return scriptFails("head -c 65537 /dev/zero");
}

/// \return true if 1 MiB of output fails.
static bool overLimitByMuchFails(void) {
  return scriptFails("head -c 1048576 /dev/zero");
}

/// Exactly the limit of the output is accepted and collected.
static void runToolExactLimit(void) {
  StringBuffer output;
  StringBuffer_init(&output);
  TEST_ASSERT(runScript("head -c 65536 /dev/zero", &output), "65,536 bytes are accepted");
  TEST_ASSERT_INT_EQ(65536u, output.length, "all 65,536 bytes are collected");
  bool zeros = true;
  for (size_t i = 0; i < output.length; ++i)
    zeros = zeros && output.data[i] == '\0';
  TEST_ASSERT(zeros, "the bytes are collected as written");
  StringBuffer_done(&output);
}

/// The limit of the output: the program is read to its end.
static void testRunToolOutputLimit(void) {
  runGroupInChild(runToolExactLimit, CHILD_TIMEOUT, "exactly the limit of the output");
  expectInChild(NULL, overLimitByOneFails, "one byte more than the limit fails");
  expectInChild(NULL, overLimitByMuchFails, "1 MiB fails and the call returns");
}

/// Make the standard input of this process a pipe that holds a line and is at its end after it.
static void stdinFromPipe(void) {
  int fds[2];
  if (pipe(fds) != 0 || write(fds[1], "line\n", 5) != 5 || dup2(fds[0], STDIN_FILENO) < 0)
    _exit(100);
  close(fds[0]);
  close(fds[1]);
}

/// \return true if `cat` gives empty output.
static bool catGivesNothing(void) {
  return scriptGives("cat", "");
}

/// The standard input of the program is /dev/null, not the standard input of the caller.
static void testRunToolInput(void) {
  expectInChild(stdinFromPipe, catGivesNothing, "cat with a line on the caller's input");
}

/// The error output of the program goes to /dev/null, not to the error output of the caller.
static void testRunToolDiscardsErrors(void) {
  int fds[2];
  TEST_ASSERT(pipe(fds) == 0, "pipe should succeed");
  fflush(stdout);
  pid_t pid = fork();
  TEST_ASSERT(pid >= 0, "fork should succeed");
  if (pid == 0) {
    alarm(CHILD_TIMEOUT);
    close(fds[0]);
    if (dup2(fds[1], STDERR_FILENO) < 0)
      _exit(100);
    close(fds[1]);
    _exit(scriptGives("echo e >&2", "") ? 0 : 1);
  }
  close(fds[1]);
  char buf[256];
  size_t total = 0;
  ssize_t n;
  while ((n = read(fds[0], buf, sizeof(buf))) > 0)
    total += (size_t)n;
  close(fds[0]);
  expectChildSucceeded(pid, "echo e >&2");
  TEST_ASSERT_INT_EQ((size_t)0, total, "nothing reaches the error output of the caller");
}

/// The basic cases give the same results when the caller has closed standard descriptors.
static void testRunToolClosedDescriptors(void) {
  for (int closed = 2; closed <= 3; ++closed) {
    fflush(stdout);
    pid_t pid = fork();
    TEST_ASSERT(pid >= 0, "fork should succeed");
    if (pid == 0) {
      alarm(CHILD_TIMEOUT);
      for (int fd = 0; fd < closed; ++fd)
        close(fd);
      _exit(runBasicCases());
    }
    expectChildSucceeded(
        pid, closed == 2 ? "descriptors 0 and 1 closed" : "descriptors 0, 1 and 2 closed");
  }
}

/// Make this process ignore SIGCHLD.
static void ignoreSigchld(void) {
  signal(SIGCHLD, SIG_IGN);
}

/// \return true if a program that succeeds gives false and no output.
static bool successfulProgramFails(void) {
  return scriptFails("printf '/a/b\\n'");
}

/// A caller that ignores SIGCHLD gets false: the system reaps the program, and no status of it
/// is ever received.
static void testRunToolSigchldIgnored(void) {
  expectInChild(ignoreSigchld, successfulProgramFails, "SIGCHLD ignored");
}

/// \param open Receives, for each descriptor below DESCRIPTORS_CHECKED, whether it is open.
static void openDescriptors(bool open[DESCRIPTORS_CHECKED]) {
  for (int fd = 0; fd < DESCRIPTORS_CHECKED; ++fd)
    open[fd] = fcntl(fd, F_GETFD) != -1;
}

/// Check that this process has no child to wait for. A child that exists but has not exited is
/// waited for, up to a second: on macOS a posix_spawn() that fails can leave a child that the
/// kernel removes by itself shortly after, which the caller can never reap.
///
/// \return true if waitpid() fails with ECHILD within a second; false if it returns a child (one
///   that could be reaped was left) or the second runs out.
static bool noChildLeft(void) {
  struct timespec start;
  clock_gettime(CLOCK_MONOTONIC, &start);
  for (;;) {
    errno = 0;
    pid_t r = waitpid(-1, NULL, WNOHANG);
    if (r > 0)
      return false;
    if (r < 0) {
      if (errno == EINTR)
        continue;
      return errno == ECHILD;
    }
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);
    if ((now.tv_sec - start.tv_sec) * 1000000000L + (now.tv_nsec - start.tv_nsec) >= 1000000000L)
      return false;
    struct timespec pause = {0, 1000000};
    nanosleep(&pause, NULL);
  }
}

/// Many calls, successful or not, leave no descriptor open and no child to wait for.
static void runToolNoDescriptorOrChildLeft(void) {
  bool before[DESCRIPTORS_CHECKED];
  bool after[DESCRIPTORS_CHECKED];
  TEST_ASSERT(noChildLeft(), "no child is left before the calls");

  openDescriptors(before);
  bool ok = true;
  for (int i = 0; i < 100; ++i)
    ok = scriptGives("printf '/a/b\\n'", "/a/b\n") && ok;
  openDescriptors(after);
  TEST_ASSERT(ok, "every successful call succeeds");
  TEST_ASSERT(memcmp(before, after, sizeof(before)) == 0, "successful calls leave no descriptor");
  TEST_ASSERT(noChildLeft(), "successful calls leave no child");

  for (int i = 0; i < 100; ++i)
    ok = pathFails("/nonexistent/tool") && ok;
  openDescriptors(after);
  TEST_ASSERT(ok, "every call of a program that does not exist fails");
  TEST_ASSERT(
      memcmp(before, after, sizeof(before)) == 0,
      "calls of a program that does not exist leave no descriptor");
  TEST_ASSERT(noChildLeft(), "calls of a program that does not exist leave no child");

  for (int i = 0; i < 100; ++i)
    ok = scriptFails("exit 3") && ok;
  openDescriptors(after);
  TEST_ASSERT(ok, "every call of a program that fails fails");
  TEST_ASSERT(memcmp(before, after, sizeof(before)) == 0, "failing programs leave no descriptor");
  TEST_ASSERT(noChildLeft(), "failing programs leave no child");
}

/// Many calls, successful or not, leave no descriptor open and no child to wait for.
static void testRunToolNoDescriptorOrChildLeft(void) {
  runGroupInChild(
      runToolNoDescriptorOrChildLeft, REPEATED_CALLS_TIMEOUT, "no descriptor or child left");
}

int test_macos_sdk_main(void) {
  printf("Testing MacosSdk...\n");

  testXcrunAccepted();
  testXcrunRejected();

  testSettingsTopLevelOnly();
  testSettingsStrings();
  testSettingsEscapes();
  testSettingsValues();
  testSettingsBareValues();
  testSettingsNotJson();
  testSettingsSdkShape();
  testSettingsNesting();
  testSettingsLarge();

  testRunToolResults();
  testRunToolNotExecutable();
  testRunToolOutputLimit();
  testRunToolInput();
  testRunToolDiscardsErrors();
  testRunToolClosedDescriptors();
  testRunToolSigchldIgnored();
  testRunToolNoDescriptorOrChildLeft();

  TEST_PASS();
  return 0;
}
