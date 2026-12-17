#ifndef RESOURCE_DIR_H
#define RESOURCE_DIR_H

/// \file ResourceDir.h
/// subc's resource directory, whose "include" subdirectory holds subc's own headers: the
/// directory "../lib/subc" relative to the directory of the executable, so that an installation
/// has bin/subc and lib/subc/include. Part of the driver, not of a library: it looks at the
/// process and the file system.

#include "StringBuffer.h"
#include "StringRef.h"

#include <stdbool.h>

/// Find subc's resource directory: "../lib/subc" relative to the directory of the running
/// executable. There are two candidates. The first is the one of the path the system gives for
/// the executable: on Linux the path that ResourceDir_exeFromProcLink() takes from the text of
/// the link /proc/self/exe, on macOS the resolved path from _NSGetExecutablePath(); other
/// systems have none. The second is the one of ResourceDir_resolveArgv0(\p argv0);
/// ResourceDir_choose() picks one. The second matters when the first is not subc (subc started
/// through the dynamic loader on Linux), cannot be found, or does not exist on the system.
///
/// \param argv0 argv[0] of the process.
/// \param out Receives the directory, or stays empty if the executable cannot be located
///   (initialized; its contents are replaced).
void ResourceDir_find(const char *argv0, StringBuffer *out);

/// Choose the resource directory from two candidates: the first one that is not empty and has
/// an "include" subdirectory; if neither has one, the first one that is not empty.
///
/// \param first The preferred candidate, or empty for none.
/// \param second The other candidate, or empty for none.
/// \param out Receives the chosen directory, or stays empty if both candidates are empty
///   (initialized; its contents are replaced).
void ResourceDir_choose(StringRef first, StringRef second, StringBuffer *out);

/// \param dir A directory, or empty for none.
/// \return true if \p dir is not empty and has a subdirectory "include" (a directory, or a
///   symbolic link to one).
bool ResourceDir_hasInclude(StringRef dir);

/// Read the text of a symbolic link, however long it is.
///
/// \param path The path of the link.
/// \param out Receives the text, or stays empty if \p path is not a symbolic link or cannot be
///   read (initialized; its contents are replaced).
/// \return true if the text was read.
bool ResourceDir_readLink(const char *path, StringBuffer *out);

/// The path of the executable, given the text of the link /proc/self/exe. The kernel gives the
/// resolved absolute path, and appends " (deleted)" to it when the executable was unlinked or
/// replaced after it started. The result is \p linkText without that suffix if \p linkText
/// ends in it and no file has the path \p linkText; otherwise \p linkText as it is.
///
/// \param linkText The text of the link.
/// \param out Receives the path (initialized; its contents are replaced).
void ResourceDir_exeFromProcLink(StringRef linkText, StringBuffer *out);

/// The path of the executable named by \p argv0, with every symbolic link, "." and ".."
/// resolved, or nothing if \p argv0 has no '/' or does not name an existing file.
///
/// \param argv0 argv[0] of the process: a path, absolute or relative to the working directory.
/// \param out Receives the absolute path, or stays empty (initialized; its contents are
///   replaced).
void ResourceDir_resolveArgv0(const char *argv0, StringBuffer *out);

/// The resource directory for an executable at a resolved absolute path: the path without
/// its last two components, followed by "/lib/subc". The text is not examined further, so the
/// path must be resolved: absolute, with no symbolic link, no empty component and no "." or
/// ".." component. All but the symbolic links are asserted.
///
/// \param exePath The resolved absolute path of the executable.
/// \param out Receives the directory, or stays empty if \p exePath has fewer than two
///   components (initialized; its contents are replaced).
void ResourceDir_fromExecutable(StringRef exePath, StringBuffer *out);

#endif // RESOURCE_DIR_H
