#ifndef PPINCLUDE_H
#define PPINCLUDE_H

/// \file PPInclude.h
/// How the preprocessor asks its embedder for the files named by #include directives.
///
/// The preprocessor never touches the file system. For each #include it asks the handler set
/// with PP_setIncludeHandler() to find the file (find(), which reads nothing) and then to load
/// it (load()). The handler's handles hide where a file was found: the preprocessor only stores
/// a handle and passes it back, to load() and as the includer of the #include directives of
/// that file. The main file is not loaded through the handler: the embedder reads it and starts
/// it with PP_startFile(), or with PP_start() when it has no file.

#include "BufferZ.h"
#include "SourceBuffer.h"
#include "StringRef.h"

#include <stdbool.h>
#include <stdint.h>

/// The preprocessor (see PP.h).
typedef struct PP PP;

/// The two forms of a header name.
typedef enum PPIncludeForm {
  PP_INCLUDE_QUOTED, ///< #include "name"
  PP_INCLUDE_ANGLED, ///< #include <name>
} PPIncludeForm;

/// What the embedder says about a file it has found.
typedef struct PPIncludeFile {
  /// The embedder's own reference to the found file, never 0. The preprocessor only stores
  /// it and passes it back: to load(), and as the includer of the #include directives of
  /// that file.
  uintptr_t handle;
  /// The identity of the file, never 0 and never UINTPTR_MAX: two results name the same file
  /// exactly when their identities are equal, whatever their handles and names are.
  uintptr_t identity;
  /// The name of the file for diagnostics, line markers and __FILE__. It need only stay
  /// valid until the next call of the handler: the preprocessor copies it.
  StringRef name;
  /// Whether the file is a system header.
  bool isSystem;
} PPIncludeFile;

/// Bits of the \c flags argument of PPIncludeHandler::find.
enum {
  /// The directive is #include_next: search after the place where the including file was found.
  PP_INCLUDE_FLAG_NEXT = 1,
};

/// How the preprocessor asks its embedder for files.
typedef struct PPIncludeHandler {
  /// Passed to both functions.
  void *context;
  /// Find the file named by an #include directive, without reading it. A find() is not
  /// necessarily followed by a load(): the preprocessor may decide from the result not to read
  /// the file at all. It is also called, with the flags 0 and never followed by a load(), for
  /// each expansion of __has_include (see PP.h).
  /// \param context The handler's context.
  /// \param name The characters between the delimiters, never empty. Valid only during the
  ///   call: it may point into a buffer of the preprocessor.
  /// \param form The form of the header name.
  /// \param includer The handle of the file that contains the directive (for __has_include, the
  ///   #if or #elif), or 0 if that buffer has no file.
  /// \param flags What kind of search is asked for: 0 for #include, PP_INCLUDE_FLAG_NEXT for
  ///   #include_next in an included file. With the flag, the search starts after the place where
  ///   the including file was found, in the handler's own order of places; what a place is, and
  ///   where a file found without one starts the search, is up to the handler. #include_next in
  ///   a buffer with no file above it (the top-level buffer) asks with 0. #import asks with 0, as
  ///   #include does: the handler is not told that a file is imported.
  /// \param file Receives what the handler says about the file, if it is found.
  /// \return false if there is no such file.
  bool (*find)(
      void *context,
      StringRef name,
      PPIncludeForm form,
      uintptr_t includer,
      unsigned flags,
      PPIncludeFile *file);
  /// Load the content of a file returned by find().
  /// \param content Receives the content on success: text followed by a zero byte, as
  ///   FileReader makes it. Every call must return memory of its own, also for a file loaded
  ///   before: the SourceMgr tells buffers apart by their addresses. If the BufferZ is a view,
  ///   the memory must outlive the SourceMgr. If it owns its memory through a release function
  ///   with a context of its own, that function and context must stay valid until the
  ///   SourceMgr releases the buffer, which can be after PP_done() and after the handler's
  ///   context is gone.
  /// \param error On failure, receives a NUL-terminated reason such as "Permission denied",
  ///   valid until the next call of the handler, or NULL.
  /// \return false if the file cannot be read.
  bool (*load)(void *context, const PPIncludeFile *file, BufferZ *content, const char **error);
} PPIncludeHandler;

/// Told when the preprocessor enters an included file and when it leaves one: for a compiler
/// whose state is compared around each #include, as `#pragma pack` is. An #include that enters
/// no file (a guarded one, one that is not found) tells it nothing.
typedef struct PPIncludeObserver {
  /// Passed to both functions.
  void *context;
  /// Called when an included file has been entered, before any token of it is read.
  ///
  /// \param context The observer's context.
  void (*entered)(void *context);
  /// Called when an included file has ended, before anything after its #include is read.
  ///
  /// \param context The observer's context.
  /// \param includeLoc Where the #include names the file: the start of the header name, or of
  ///   the macro that gives it.
  void (*left)(void *context, SMLoc includeLoc);
} PPIncludeObserver;

/// Set or remove the observer of included files: the struct is copied. It must be set before the
/// first included file is entered, so that every file it is told to have left was entered first.
///
/// \param pp The preprocessor (must not be NULL).
/// \param observer The observer, with both functions set, or NULL for none. Its context must stay
///   valid until the observer is removed or PP_done().
void PP_setIncludeObserver(PP *pp, const PPIncludeObserver *observer);

/// \param pp The preprocessor (must not be NULL).
/// \return the observer of included files PP_setIncludeObserver() set, or NULL for none.
const PPIncludeObserver *PP_getIncludeObserver(const PP *pp);

/// Set the handler: the struct is copied. May be called only before the first PP_start() or
/// PP_startFile(), like PP_setDateTime(). Without a handler, no #include finds its file.
///
/// \param pp The preprocessor (must not be NULL), never started.
/// \param handler The handler (must not be NULL, with both functions set). Its context, and the
///   meaning of every handle and identity it returns, must stay valid until PP_done().
void PP_setIncludeHandler(PP *pp, const PPIncludeHandler *handler);

/// Like PP_start(), for a buffer that is a file known to the handler: \p handle is the
/// includer passed to find() for the #include directives of the buffer.
///
/// \param pp The preprocessor (must not be NULL).
/// \param sb The buffer, with the same requirements as for PP_start().
/// \param handle The handle of the file, or 0 if the buffer has no file.
void PP_startFile(PP *pp, SourceBuffer *sb, uintptr_t handle);

#endif // PPINCLUDE_H
