#ifndef INCLUDE_DEFAULTS_H
#define INCLUDE_DEFAULTS_H

/// \file IncludeDefaults.h
/// The default directories of a target: subc's own headers and those of the C library, added
/// at the end of the system group of an IncludeSearch.
///
/// For a Linux target named NAME, in this order:
/// 1. <resourceDir>/include, if there is a resource directory;
/// 2. <sysroot>/usr/local/include;
/// 3. <sysroot>/usr/NAME/include;
/// 4. <sysroot>/usr/include/NAME;
/// 5. <sysroot>/usr/include.
///
/// For a macOS target, in this order:
/// 1. <sysroot>/usr/local/include;
/// 2. <resourceDir>/include, if there is a resource directory;
/// 3. <sysroot>/usr/include.
///
/// A path is joined to its prefix with one '/', which is not doubled when the prefix ends with
/// one; an empty sysroot gives "/usr/...". The paths are added without looking at the file
/// system: IncludeSearch drops the directories that do not exist, and the duplicates, by its
/// own rules.

#include "IncludeSearch.h"
#include "StringRef.h"
#include "Target.h"

/// Which of the default directories to add.
typedef enum IncludeDefaultsKind {
  /// subc's own headers and the C library's.
  INCLUDE_DEFAULTS_ALL,
  /// Only subc's own headers.
  INCLUDE_DEFAULTS_OWN,
} IncludeDefaultsKind;

/// Add the default directories for \p target at the end of the system group of \p is. Call it
/// after the directories of the command line have been added and before the first lookup.
///
/// \param is The search (must not be NULL), whose lists are not fixed.
/// \param target The target, or NULL for none: then only subc's own directory is added. For a
///   target of another operating system than Linux or macOS, too, only subc's own directory.
/// \param resourceDir subc's resource directory, whose "include" subdirectory holds its own
///   headers, or an empty string if there is none.
/// \param sysroot The directory in front of the C library's directories; empty for none.
/// \param kind Which directories to add.
void IncludeDefaults_add(
    IncludeSearch *is,
    const Target *target,
    StringRef resourceDir,
    StringRef sysroot,
    IncludeDefaultsKind kind);

#endif // INCLUDE_DEFAULTS_H
