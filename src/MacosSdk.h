#ifndef MACOS_SDK_H
#define MACOS_SDK_H

/// \file MacosSdk.h
/// What the driver needs to know about a macOS SDK and that every host can compile and test:
/// running a tool and collecting its output, judging what `xcrun --show-sdk-path` printed, and
/// finding the default deployment target in the text of the SDK's SDKSettings.json. Part of the
/// driver, not of a library: MacosSdk_runTool() starts a process.

#include "StringBuffer.h"
#include "StringRef.h"
#include "Target.h"

#include <stdbool.h>

/// Judge what `xcrun --show-sdk-path` printed: the path of the SDK is its first line, without
/// the new-line, if that line is an absolute path other than "/", nothing but an optional final
/// new-line follows it, and no character of it is a NUL. A line that ends in a carriage return
/// is not such a path either: it was written for another system.
/// \param output What was read from the standard output of xcrun.
/// \param path Receives the path on success (initialized; its contents are replaced).
/// \return false if the output is not such a path; \p path is then empty.
bool MacosSdk_parseXcrunOutput(StringRef output, StringBuffer *path);

/// The most bytes of an SDKSettings.json that the driver reads: a larger file is treated as one
/// that cannot be read.
#define MACOS_SDK_SETTINGS_MAX (4 * 1024 * 1024)

/// The deepest nesting of values that MacosSdk_parseSettings() follows, counting the top-level
/// object as 1: a value nested deeper than that anywhere in the text makes its result false.
#define MACOS_SDK_JSON_MAX_DEPTH 64

/// Find the default deployment target in the text of an SDKSettings.json: the value of the
/// first member "DefaultDeploymentTarget" of the top-level object, if it is a string that
/// TargetVersion_parse() accepts. The whole text is scanned: the top-level object must close,
/// and only JSON white space may follow it. The escapes of JSON strings are decoded in the names
/// of the top-level object and in the member's value; an escaped NUL or character outside ASCII
/// matches no name and is part of no version. The text must be one JSON object from its first
/// character to its last, white space aside: in every string, an escape that JSON does not
/// have or a raw control character makes it malformed, and every other value must be true,
/// false, null or a number of JSON.
/// \param json The text of the file.
/// \param version Receives the version on success.
/// \return false if the text is not such a JSON object, has no such member at its top level, or
///   the member's value is not such a string.
bool MacosSdk_parseSettings(StringRef json, TargetVersion *version);

/// The most bytes of a tool's output that MacosSdk_runTool() accepts.
#define MACOS_SDK_TOOL_OUTPUT_MAX (64 * 1024)

/// Run a program and collect what it writes to its standard output. The program is started by
/// its path (PATH is not searched) with the environment of this process, its standard input
/// and its standard error connected to /dev/null, and is waited for without a limit of time.
/// No signal handler is installed and no signal mask or disposition is changed.
/// \param path The path of the executable.
/// \param argv The arguments, argv[0] first, ended by NULL.
/// \param output Receives the output on success (initialized; its contents are replaced).
/// \return true if the program was started, wrote no more than MACOS_SDK_TOOL_OUTPUT_MAX
///   bytes, and exited normally with status 0; otherwise false, and \p output is empty.
bool MacosSdk_runTool(const char *path, char *const argv[], StringBuffer *output);

/// Ask `/usr/bin/xcrun --show-sdk-path` for the SDK (see MacosSdk_runTool()). On a host that is
/// not macOS this does nothing and returns false.
/// \param path Receives the path (see MacosSdk_parseXcrunOutput()) on success.
/// \return false if xcrun could not be started, did not exit with status 0, or printed
///   something else than such a path.
bool MacosSdk_askXcrun(StringBuffer *path);

#endif // MACOS_SDK_H
