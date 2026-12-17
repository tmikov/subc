#ifndef INCLUDE_SEARCH_H
#define INCLUDE_SEARCH_H

/// \file IncludeSearch.h
/// The search for the files named by #include directives, by the rules of GCC and Clang, as a
/// PPIncludeHandler.
///
/// The directories are kept in four groups, searched in this order: quote, angled, system and
/// after. `#include "name"` searches the directory of the including file first, then all four
/// groups; `#include <name>` searches the angled, system and after groups. A name that starts
/// with '/' is that path, for both forms, with no search. A candidate is the directory, a '/'
/// unless the directory ends with one, and the name; it counts only if the FileAccess says it is
/// a regular file. The directory of the including file is the part of its path, as it was
/// found, up to and including its last '/'. A name that contains a NUL byte names no file.
///
/// With PP_INCLUDE_FLAG_NEXT (#include_next) the search starts after the place where the
/// including file was found, in the whole order of the four groups, for both forms: the rest of
/// its group, then the later groups. The directory of the including file is not searched. If
/// the including file has no place (it was found in the directory of its includer or by an
/// absolute name), or there is no including file, all four groups are searched from the start,
/// for both forms; that search may find the including file itself again, through a directory of
/// the lists. An absolute name is that path, as without the flag.
///
/// The lists are fixed at the first lookup, and duplicates are removed then, in three passes:
/// a directory that does not exist or is not a directory is dropped; an angled directory that
/// is the same directory as a system or after directory is dropped; within the quote group,
/// and within the other three groups taken together, a directory that is the same as an
/// earlier one is dropped. "The same" means equal device and inode. These are Clang's rules;
/// GCC also drops a quote directory that is the same as a system directory, which this library,
/// like Clang, keeps.
///
/// A file found in the system or after group is a system header. A file found with no place
/// in the lists (in the directory of the including file, or by an absolute name) is reported
/// as not a system header: the preprocessor gives it the mark of the file that includes it.
///
/// The handle of a result is the number of the record of the pair (path, place), where the
/// place is the position in the lists or none; one path can so have several handles. The
/// identity is a number given to each distinct (device, inode), so several paths of one file
/// have different handles and the same identity. A lookup gives the identity of the status the
/// FileAccess reports at that time, so a path whose file was replaced keeps its handle and gets
/// the identity of the new file. Numbers start at 1.
///
/// The library reaches files only through its FileAccess.

#include "BumpAlloc.h"
#include "FileAccess.h"
#include "PPInclude.h"
#include "StringBuffer.h"
#include "StringRef.h"
#include "StringRefVoidTable.h"
#include "VarSizeVector.h"

#include <stddef.h>
#include <stdint.h>

/// The four groups of directories, in search order.
typedef enum IncludeDirGroup {
  INCLUDE_DIR_QUOTE, ///< -iquote: only for #include "name"
  INCLUDE_DIR_ANGLED, ///< -I: for both forms
  INCLUDE_DIR_SYSTEM, ///< -isystem: both forms, system headers
  INCLUDE_DIR_AFTER, ///< -idirafter: both forms, system headers, searched last
} IncludeDirGroup;

/// The state of the search. All fields are private. It must not be moved after
/// IncludeSearch_init(): the handler and \c candidate_ refer to it.
typedef struct IncludeSearch {
  /// The file system.
  FileAccess fa_;
  /// Holds the copies of the paths and the keys of \c identities_.
  BumpAlloc alloc_;
  /// The directories (IncludeDir, private to IncludeSearch.c): in the order they were added
  /// until the lists are fixed, then the fixed lists, in search order.
  VarSizeVector dirs_;
  /// Whether the lists are fixed.
  bool fixed_;
  /// The index in \c dirs_ of the first directory that is not a quote directory, once the lists
  /// are fixed.
  size_t firstNonQuote_;
  /// The records of found files (IncludeRecord, private to IncludeSearch.c); the handle of a
  /// record is its index + 1.
  VarSizeVector records_;
  /// Map from a path (borrowing the characters of a record) to the handle of the newest record
  /// with that path, cast to a pointer; the records with one path are chained.
  StringRefVoidTable recordsByPath_;
  /// Map from a (device, inode) pair, as the bytes of two uint64_t in \c alloc_, to its
  /// identity, cast to a pointer.
  StringRefVoidTable identities_;
  /// The number of identities given so far.
  uintptr_t identityCount_;
  /// The candidate path being examined.
  StringBuffer candidate_;
} IncludeSearch;

/// Initialize an IncludeSearch with no directories.
///
/// \param is The object to initialize (must not be NULL).
/// \param fa The file system (must not be NULL): the struct is copied. Its context must
///   outlive \p is and every preprocessor that uses the handler of \p is.
void IncludeSearch_init(IncludeSearch *is, const FileAccess *fa);

/// Release everything \p is allocated. It must outlive every preprocessor that uses its
/// handler.
///
/// \param is The object to release (must not be NULL).
void IncludeSearch_done(IncludeSearch *is);

/// Add a directory at the end of its group: the path is copied. Not after the first lookup.
///
/// \param is The search (must not be NULL), whose lists are not fixed.
/// \param group The group.
/// \param path The path of the directory, as it is to be written in front of the names.
void IncludeSearch_addDir(IncludeSearch *is, IncludeDirGroup group, StringRef path);

/// Make the main file known: the path is copied. Its #include "name" directives search its
/// directory first. Its identity comes from the status the FileAccess gives now, or is a new
/// one if the path cannot be examined. A later lookup that finds the same path with no place
/// (in the directory of an including file, or by an absolute name) returns the same handle and
/// gives it the identity of the file's status at that time.
///
/// \param is The search (must not be NULL).
/// \param path The path of the main file.
/// \return its handle, for PP_startFile().
uintptr_t IncludeSearch_addMainFile(IncludeSearch *is, StringRef path);

/// Fill in the handler for PP_setIncludeHandler(). It refers to \p is. The name of a result
/// stays valid until IncludeSearch_done(). load() passes on the reason of the FileAccess.
///
/// \param is The search (must not be NULL).
/// \param handler Receives the handler (must not be NULL).
void IncludeSearch_getHandler(IncludeSearch *is, PPIncludeHandler *handler);

/// The number of directories searched, after the duplicates were removed. The first call of
/// this function, of IncludeSearch_getDir() or of the handler fixes the lists.
///
/// \param is The search (must not be NULL).
/// \return the number of directories in the lists.
size_t IncludeSearch_getDirCount(IncludeSearch *is);

/// \param is The search (must not be NULL).
/// \param index The position, less than IncludeSearch_getDirCount().
/// \param group Receives the group of the directory, unless it is NULL.
/// \return the path of the directory searched at position \p index (0 is searched first).
StringRef IncludeSearch_getDir(IncludeSearch *is, size_t index, IncludeDirGroup *group);

#endif // INCLUDE_SEARCH_H
