# Preprocessor: `#include`, stage 1

Status: design, agreed with the owner in conversation on 2026-12-14 and 2026-12-15. The
decisions the owner made and the ones the author made alone are listed at the end.

## Intent

`#include` is an "invalid preprocessing directive" today, so subc can only preprocess a single
file. This work adds source file inclusion (C11 6.10.2) in two stages. Stage 1, described here,
builds the whole mechanism: the directive, the search for a file through lists of directories
given on the command line, and everything a diagnostic or the `-E` output must say about
included files. Stage 2, designed separately later, makes subc able to read the system headers
that exist on Linux and macOS.

After stage 1, subc preprocesses programs made of several files, and headers found through a
"system" directory are treated as system headers. The headers of a real C library are not
expected to work yet: they need platform macros and extensions that stage 2 will add. Stage 1
is tested with header trees constructed for it.

## Goals

- `#include "name"` and `#include <name>`, also when the operand comes from macro expansion
  (C11 6.10.2p4).
- Three levels with clean interfaces between them:
  1. The preprocessor (in `c99core`) knows nothing about directories or the file system. It
     asks its embedder to find a file and to load it.
  2. An include-search library outside `c99core` holds the lists of directories and decides
     the search order.
  3. The search library reaches files only through a small replaceable file-access layer.
- Driver options with GCC's meaning: `-I`, `-iquote`, `-isystem`, `-idirafter`.
- System headers have their two consequences: warnings located in them are not reported, and
  `-E` marks their lines with flag `3`.
- Diagnostics in an included file are preceded by the "In file included from" chain.
- A header protected by an include guard is not opened again while its guard macro is defined.
- The interfaces already carry what stage 2 needs, so stage 2 adds to them and does not
  reshape them.
- Where the standard leaves a choice, behave like Clang 18. The exceptions are named in the
  decisions at the end.
- No measurable slowdown for input without `#include`: the existing benchmarks stay within 1%
  of their instruction counts.

## Non-goals

All of these are stage 2 or separate work, and the design says where each will fit (see "What
stage 2 adds, and where"):

- Default system directories, the compiler's own headers (`stddef.h`, `stdarg.h`, ...),
  `-nostdinc`, `-isysroot`.
- `#include_next`, `__has_include`, `#import`, macOS frameworks.
- `#pragma once` (dz 01a276a8-d276) and `#pragma` in general.
- Platform and compiler macros (`__x86_64__`, `__GNUC__`, ...), `#warning`, `__has_attribute`.
- `-include`, `-imacros`, dependency output (`-M`, `-H`), the environment variables `CPATH`
  and `C_INCLUDE_PATH`.
- A cache of file contents or of directory lookups.

## Design

### The three levels

```
  c99core                      |  incsearch (new library)           |  host
                               |                                    |
  PP  --- PPIncludeHandler --->|  IncludeSearch --- FileAccess ---->|  HostFileAccess
       find(name, form,        |   quote list, angled list,         |   stat(), read
            includer)          |   system mark, file identity       |
       load(file)              |                                    |  (tests: MemFileAccess)
```

- `c99core` never calls the search library and cannot link against it.
- The driver creates a `HostFileAccess`, an `IncludeSearch` on top of it, fills the lists from
  the command line, and gives the search library's handler to the preprocessor.
- Another embedder can replace level 2 and 3 together (its own handler), or only level 3 (its
  own `FileAccess` under the same search rules).

The names of types and functions below are the intended ones. The plan may adjust a name; it
may not change what crosses an interface.

### Interface 1: the preprocessor and its embedder

Declared in a new header `src/PPInclude.h`, included by `PP.h`.

```c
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

/// How the preprocessor asks its embedder for files.
typedef struct PPIncludeHandler {
  /// Passed to both functions.
  void *context;
  /// Find the file named by an #include directive, without reading it.
  /// \param name The characters between the delimiters, never empty.
  /// \param includer The handle of the file that contains the directive, or 0 if that
  ///   buffer has no file.
  /// \param flags What kind of search is asked for. No flag is defined yet: always 0.
  /// \return false if there is no such file.
  bool (*find)(
      void *context, StringRef name, PPIncludeForm form, uintptr_t includer, unsigned flags,
      PPIncludeFile *file);
  /// Load the content of a file returned by find().
  /// \param content Receives the content on success: text followed by a zero byte, as
  ///   FileReader makes it. Every call must return memory of its own, also for a file loaded
  ///   before: the SourceMgr tells buffers apart by their addresses. If the BufferZ is a view,
  ///   the memory must outlive the SourceMgr.
  /// \param error On failure, receives a NUL-terminated reason such as "Permission denied",
  ///   valid until the next call of the handler, or NULL.
  /// \return false if the file cannot be read.
  bool (*load)(void *context, const PPIncludeFile *file, BufferZ *content, const char **error);
} PPIncludeHandler;

/// Set the handler: the struct is copied. May be called only before the first PP_start() or
/// PP_startFile(), like PP_setDateTime(). Without a handler, no #include finds its file.
void PP_setIncludeHandler(PP *pp, const PPIncludeHandler *handler);

/// Like PP_start(), for a buffer that is a file known to the handler: \p handle is the
/// includer passed to find() for the #include directives of the buffer.
void PP_startFile(PP *pp, SourceBuffer *sb, uintptr_t handle);
```

Points that matter:

- **Two steps.** `find` returns the identity before anything is read, so the preprocessor can
  decide not to load the file at all (include guards now, `#pragma once` and `__has_include`
  later).
- **The handle hides the search state.** The directory a file was found in, and the directory
  the file itself lies in, are the embedder's business and stay behind the handle. The
  preprocessor never sees a path or a position in a list.
- **The main file is not loaded through the handler.** The embedder reads it as it does today
  and starts it with `PP_startFile()`, or with `PP_start()` when it has no file (the buffers of
  `-D` options, the buffers of unit tests). `PP_start(pp, sb)` is `PP_startFile(pp, sb, 0)`.
- **One handler for the life of a preprocessor.** The preprocessor remembers handles (of the
  open files) and identities (of every file entered, with its guard) across buffers, so the
  handler is set once, before the first buffer, and never replaced. Its context, and the
  meaning of every handle and identity it has returned, must stay valid until `PP_done()`.
- **`flags`** is there for `#include_next`, which asks for a different search with the same
  name, form and includer. Stage 1 always passes 0.
- **The name is copied at once.** The preprocessor interns `file.name` as soon as `find`
  returns, before it calls `load`.
- **Ownership.** The preprocessor moves the loaded `BufferZ` into a new `SourceBuffer` that it
  adds to the `SourceMgr`. The text stays valid as long as the `SourceMgr`, like every other
  buffer. If the `BufferZ` owns its memory through a release function with a context of its
  own, that function and context must stay valid until the `SourceMgr` releases the buffer,
  which can be after `PP_done()` and after the handler's context is gone. Because the
  `SourceMgr` rejects two buffers at one address, `load` returns distinct
  memory on every call; a handler that keeps texts in memory (the test handler, a future
  cache) hands out a copy per call.

### The `#include` directive

A new file `src/PPInclude.c` holds the directive and the stack of open files.

**Reading the operand.** After `include` and optional white space:

- If the next character is `<` or `"`, the operand is a header name as written (C11 6.4.7),
  lexed by the existing `PPLex_scanIncludeName()`. The lexer gains a function to look at the
  next unread character so the preprocessor can tell before lexing a token.
- Otherwise the rest of the line is read through macro expansion (the existing directive
  mode). After expansion it must be one of:
  - a string literal without a prefix: the name is its spelling between the quotes, with no
    escape processing;
  - `<`, tokens, `>`: the name is the spellings of the tokens up to the first `>`, joined,
    with one space wherever white space came before a token or before the `>` (`<a  /  b.h>`
    from a macro names the file `a / b.h` in GCC and Clang; `< a.h >` names ` a.h ` in Clang,
    which the design follows, and ` a.h` in GCC).
- An expansion error or a malformed token in the operand cancels the directive, as for
  `#line`.
- Tokens after the header name: a warning, and the file is still included.

**Diagnostics**, with Clang's wording. The lexer's three existing messages for header names
are reworded to match.

| Situation | Diagnostic |
|---|---|
| No operand, or one that is neither form | error: `expected "FILENAME" or <FILENAME>` |
| `<` without `>` on the line | error at the end of the line: `expected '>'`, with a note at the `<`: `to match this '<'` |
| `"` without a closing `"` on the line | error at the end of the line: `missing terminating '"' character` |
| `""` or `<>` | error: `empty filename` |
| Tokens after the header name | warning `WARN_EXTRA_TOKENS` at the first of them: `extra tokens at end of #include directive` |
| The directive is among the arguments of a macro invocation | error at `include`: `embedding a #include directive within macro arguments is not supported`, with a note at the macro name: `expansion of macro 'F' requested here` |
| 200 files already open | error: `#include nested too deeply` |
| `find` returns false | fatal error: `'NAME' file not found` |
| `load` returns false | fatal error: `cannot open file 'NAME': REASON` |

Where the table names no place, the diagnostic is located at the header name (for a name made
by macro expansion, at its first token, which brings the usual "expanded from macro" notes).
The two "end of the line" rows are where Clang and today's lexer report them; the lexer has to
attach the note itself.

**Among macro arguments.** A directive line inside the argument list of a function-like macro
invocation is executed today (C11 6.10.3p11 leaves it undefined). `#include` there is an
error, as in Clang, and the rest of its line is skipped: the file is not entered. The
preprocessor therefore records while it collects arguments that it is doing so. This has a
useful consequence: a file is entered, and a fatal error is raised, only when no macro
invocation is in progress.

**Entering a file.** In this order:

1. Call `find`. If it fails, report the fatal error and stop (see "Stopping").
2. If the file's identity has a recorded guard macro and that macro is defined, the directive
   is complete: nothing is loaded.
3. If the nesting error (next step) has been reported since the current top-level buffer was
   started and this identity has been entered before, the directive is complete: nothing is
   loaded. Without this rule a header
   that includes itself twice would be entered 2^199 times: GCC does not come back from it,
   Clang reports one error and finishes, by this rule.
4. If 200 files are open, counting the main file, report the error and go on with the next
   line. (GCC and Clang both allow 199 nested files below the main one.)
5. Call `load`. If it fails, report the fatal error and stop.
6. Create the `SourceBuffer` from the content. Its name is the handler's name, interned in the
   file-name string table. It records as its include location the expansion location of
   the header name (the header name itself, or the macro invocation that produced it), so an
   include location is never inside a macro expansion. And it records the system mark: **a file is a system header if the handler says so, or if the file
   that includes it is one.** (GCC and Clang agree: a header found through `-I` but included
   from a system header is a system header, flag `3` and all.)
7. Record the identity as entered, push an entry on the stack of open files and start lexing
   the new buffer.

Steps 2, 3 and 7 use one table in the preprocessor, keyed by identity. An entry means "this
file has been entered" and holds its guard macro, if it has one.

**The stack of open files** lives in the preprocessor. An entry holds what must come back when
the file ends: the lexer's position in the including file, the index of that file's first open
conditional (`condBase_`), its handle and identity, and its guard-detection state. The lexer
stays a lexer of one buffer and gains two functions, to save its position and to restore it.
The position is its whole buffer state, including the saved source position while a
continuation buffer is being lexed, so a spliced `#include` line needs no special case.

**The end of an included file:**

- Conditionals still open in it are reported there, as at the end of any buffer today.
- It ends the file's last line: if that line produced tokens and has no new-line, a `TOK_EOL`
  located at the end of the file is returned.
- It is the end of the input for a macro invocation in progress. A function-like macro name
  last in the file is not an invocation, even if the including file continues with `(`. An
  argument list still open is "unterminated function-like macro invocation".
- The end of file itself is not returned to the consumer of tokens: the preprocessor restores
  the including file and continues with the line after the directive. The stack is popped in
  one place: where the reader of the source meets the end of the buffer while no macro
  invocation is looking ahead or collecting arguments. Nothing is added to the path of a
  token.

**Stopping.** After a fatal error the preprocessor stops: it discards the open conditionals of
every open file (silently) and the stack of open files, and `PP_next()` returns `TOK_EOF` from
then on. No macro invocation can be in progress at that point (see "Among macro arguments"),
so nothing else reports an error on the way out. `PP_stop()` works as usual afterwards.
`PP_stop()` with files still open discards the stack the same way.

**The predefined macros** need no change: `__FILE__` in an included file is the buffer's name,
and `__LINE__` its line.

### Include guards

A file is *guarded by macro M* when:

- its first directive is `#ifndef M`, well formed, and before it there is only white space
  and comments;
- the conditional that this `#ifndef` opens has no `#elif` and no `#else`;
- after its `#endif` there is only white space and comments up to the end of the file.

Any other directive (also the null directive) or token before the `#ifndef` or after the
`#endif` means the file is not guarded. When a guarded file ends, the preprocessor records M
in the file's entry of the identity table. A later `#include` whose `find` returns that identity does nothing if M is
defined at that moment; if M is not defined (it was undefined in between), the file is loaded
and processed again.

This is a small state machine per open file: start, inside the guard, after the guard, not
guarded. Its checks sit where a line starts with a token and in the directive dispatcher, not
on the path of every token. Only `#ifndef` is recognized; `#if !defined(M)` is not (see the
decisions).

Programs cannot observe the difference, except in two ways. In `-E` output a skipped file
leaves no line markers. And what the lexer reports in the white space and comments around the
guard, and on the lines of the `#ifndef` and the `#endif` (an unterminated comment after the
`#endif`, extra tokens after it), is reported for the first inclusion only: the text is not
read again.

### Source buffers and diagnostics

`SourceBuffer` gets two facts, both absent in every buffer made today:

- the **include location**: where the `#include` that entered this buffer names it;
- the **system mark**.

`SourceMgr` uses them:

- **Queries.** `SourceMgr_getIncludeLoc(sm, loc)` returns the include location of the file
  that contains `loc`, and `SourceMgr_isInSystemHeader(sm, loc)` whether that file is a system
  header. Both look at the expansion location of `loc`: where the outermost macro invocation
  was written, or `loc` itself outside of macros. A continuation buffer belongs to its base
  buffer's file.
- **One file per invocation.** A macro invocation never spans two files: the end of an
  included file ends it, and `#include` among its arguments is an error. So the place where
  a token of an expansion was written as an argument (its file location, which is where a
  diagnostic is delivered) and its expansion location are always in the same file, and the
  two queries give the same answer for either. A diagnostic handler can therefore use the
  queries on the location it receives.
- **Warnings in system headers are dropped** in `SourceMgr_reportDiagnostic()`, before they
  are counted, promoted to errors or checked against the limit. The notes attached to a
  dropped warning go with it. Errors and fatal errors are always reported.
  `SourceMgr_setSystemHeaderWarnings(sm, true)` turns the dropping off.
- **Which warnings are "in a system header"** is decided by the expansion location, as Clang
  does. A warning inside a system header is dropped. A warning caused by a macro that a system
  header defines, used in user code, is reported:

  ```
  a.c:4:5: warning: integer overflow in preprocessor expression
      4 | #if OVF
        |     ^~~
  sys/s.h:4:33: note: expanded from macro 'OVF'
  ```

  (Clang 18, with `sys` given by `-isystem`. GCC reports the same warning at `a.c:4:5`.)
- **The include chain.** The default rendering prints, before an error, warning or fatal error
  located in an included file, one line per including file, outermost first, as Clang does:

  ```
  In file included from a.c:1:
  In file included from b.h:1:
  c.h:2:9: warning: 'A' macro redefined
  ```

  The file names and line numbers are the presumed ones (after `#line`). The chain is printed
  when the include location of the diagnostic differs from that of the diagnostic delivered
  just before it, so consecutive diagnostics in one file share one chain. Notes never get a
  chain. A custom diagnostic handler receives no chain; it can use the query above. This
  closes dz 01a26cc9-5aa5.

### Interface 2: the include-search library

A second static library, `incsearch`, built in `src/CMakeLists.txt` from files in `src/`. It
links against `c99core` for its utilities (strings, vectors, tables, `FileReader`). `c99core`
does not link against it. The driver and the unit tests link both.

Ownership: `IncludeSearch_init()` copies the `FileAccess` struct, and `IncludeSearch_addDir()`
and `IncludeSearch_addMainFile()` copy their paths. The `IncludeSearch`, and the context of
its `FileAccess`, must outlive the preprocessor that uses its handler.

```c
/// The four groups of directories, in search order.
typedef enum IncludeDirGroup {
  INCLUDE_DIR_QUOTE,  ///< -iquote: only for #include "name"
  INCLUDE_DIR_ANGLED, ///< -I: for both forms
  INCLUDE_DIR_SYSTEM, ///< -isystem: both forms, system headers
  INCLUDE_DIR_AFTER,  ///< -idirafter: both forms, system headers, searched last
} IncludeDirGroup;

void IncludeSearch_init(IncludeSearch *is, const FileAccess *fa);
void IncludeSearch_done(IncludeSearch *is);

/// Add a directory at the end of its group. Not allowed after the first lookup.
void IncludeSearch_addDir(IncludeSearch *is, IncludeDirGroup group, StringRef path);

/// Make the main file known, so that its #include "name" directives search its directory.
/// \return its handle, for PP_startFile().
uintptr_t IncludeSearch_addMainFile(IncludeSearch *is, StringRef path);

/// Fill in the handler to give to PP_setIncludeHandler(). It refers to \p is.
void IncludeSearch_getHandler(IncludeSearch *is, PPIncludeHandler *handler);
```

The owner's "two lists" are here: the user list is the quote group followed by the angled
group, and the system list is the system group followed by the after group. Stage 2 puts the
default system directories between `-isystem` and `-idirafter`, where GCC has them.

**The search order**, the same in GCC and Clang (verified with both on a tree with the same
file name in every directory):

- `#include "name"`: the directory of the including file, then quote, angled, system, after.
- `#include <name>`: angled, system, after.
- A name that starts with `/` is that file, for both forms, with no search.

Details:

- The directory of the including file is the directory part of *its* path as it was found,
  not of the main file and not after resolving symbolic links. A file found there is a system
  header exactly when the including file is one: the search library reports it as not a
  system header, and the preprocessor's rule for the mark does the rest.
- A candidate is the directory, a `/` unless the directory already ends with one, and the
  name. It counts only if the file-access layer says it is a regular file. A directory with a
  header's name is passed over and the search continues.
- A file found in the system or the after group is a system header.
- The name reported to the preprocessor is the candidate path, with nothing added or
  normalized: `inc/x.h` for `-I inc`, `sub/y.h` for a file next to `sub/a.c`, and plain `b.h`
  for a file next to `a.c`.

**Duplicate directories** are removed when the lists are first used, by Clang's rules (GCC
differs in one case, see the decisions):

1. A directory that does not exist, or is not a directory, is dropped.
2. An angled (`-I`) directory that is the same directory as a system or after directory is
   dropped, so the directory keeps its place and its system mark.
3. Within the quote group, and within the other three groups taken together, a directory that
   is the same as an earlier one is dropped.

"The same directory" is decided by the identity the file-access layer reports, not by the
spelling of the path.

**Handles and identities.** The library keeps one record per distinct pair of a found path
and the place it was found through. The place is a position in the lists, or "no place" for
the including file's directory and for an absolute name. The record holds the path, the
place, the system mark that follows from the place, and the identity. The handle is the
record's number. One path can so have two handles: with `-isystem sys`, `#include "sys/x.h"`
from the main file is not a system header, and `#include <x.h>` right after it is, in GCC
and Clang alike. The identity is a number the library assigns to each distinct pair (device, inode)
reported by the file-access layer, so two paths to one file (a symbolic link, `a/../a/x.h`)
have different handles and names and the same identity.

### Interface 3: file access

Declared in `src/FileAccess.h`, part of `incsearch`.

```c
typedef enum FileKind { FILE_KIND_REGULAR, FILE_KIND_DIRECTORY, FILE_KIND_OTHER } FileKind;

/// What is known about a path. Two paths name the same object exactly when their devices
/// and inodes are equal.
typedef struct FileStatus {
  FileKind kind;
  uint64_t device;
  uint64_t inode;
} FileStatus;

typedef struct FileAccess {
  void *context;
  /// \return false if nothing exists at \p path or it cannot be examined.
  bool (*status)(void *context, const char *path, FileStatus *status);
  /// Read a whole file. On failure \p error receives a reason, valid until the next call.
  bool (*read)(void *context, const char *path, BufferZ *content, const char **error);
} FileAccess;
```

- `HostFileAccess` (`src/HostFileAccess.{h,c}`, part of `incsearch`) is the real one: `stat()`
  following symbolic links, and `FileReader_readPath()` without memory mapping, as the driver
  reads the main file today. Relative paths mean what the operating system says at the moment
  of each call, so it depends on the working directory of the process. That is acceptable
  here and only here: it is outside `c99core`, and an embedder that cannot accept it supplies
  absolute paths or its own `FileAccess`.
- `MemFileAccess` (`tests/unit/`, test-only) is a table from paths to contents, with
  directories given explicitly and a way to give two paths one identity.
- Every inclusion reads the file again. The second read of a file comes from the operating
  system's file cache; a cache inside subc is not part of stage 1.

### The driver

- New options, each accepted with the directory joined or as the next argument, like GCC:
  `-I`, `-iquote`, `-isystem`, `-idirafter`. Directories keep the order of the command line
  within their group.
- `-Wsystem-headers`: report warnings in system headers.
- The main file is read as today, made known with `IncludeSearch_addMainFile()` and started
  with `PP_startFile()`. The `-D` buffers have no file.
- **`-E` line markers** get GCC's and Clang's flags: `1` after the file name when a file is
  entered, `2` when the output returns to a file, and `3` after either on every marker printed
  for a system header:

  ```
  # 1 "sys/e2.h" 1 3
  # 1 "sys/e2b.h" 1 3
  int e2b;
  # 4 "sys/e2.h" 2 3
  # 4 "e.c" 2
  ```

  The printer decides from the tokens it prints. It keeps the *output file*: the file buffer
  that the markers printed so far say the output is in. When a token that starts a new output
  line comes from a different file buffer, the printer follows the include locations of the two
  buffers to their common including file and prints a return marker for every file left and an
  enter marker (`# 1 "name" 1`) for every file entered. The markers are therefore balanced,
  which is what a reader of the output relies on.
  - A reader of the output takes a return marker to name the file that was current when the
    matching enter marker was printed. So before an enter marker, if the presumed name at the
    `#include` differs from the name the output is under (a `#line` came in between, or nothing
    was printed yet), a plain marker with the presumed line and name of the `#include` is
    printed first. And a return marker names the file as it was called at the `#include`; if a
    `#line` has renamed it since, a plain marker for the new name follows.
  - A file that contributes no tokens, and is not on the way to one that does, gets no markers
    (GCC and Clang print an enter and a return marker for it). White space alone is no token
    here.
  - A `#` produced by a macro is kept on the output line before it, as the printer does today
    so that it cannot be read back as a directive. It causes no markers and does not change the
    output file, also when it comes from another file: a header whose only token is such a `#`
    gets none.
  - A return marker for a file that is only passed through carries the line of the header name
    of its `#include` plus one; no token is printed under that marker, so the number is never
    used.
  - At the end of the output, also after a fatal error, the printer returns to the main file
    the same way, with a return marker for every file still entered, so the markers are
    balanced also when the last token comes from an included file.

### What stage 2 adds, and where

| Stage 2 need | Where it goes | What stage 1 already provides |
|---|---|---|
| Default system directories, `-nostdinc`, `-isysroot` | driver, search library | the system group and its order |
| The compiler's own headers | a directory shipped with subc, first in the system group | the same |
| `#include_next` | a flag in `find`'s `flags` | the parameter, and the group and position of the includer behind its handle |
| `__has_include` | the `#if` evaluator calls `find` alone; reading the operand in the middle of an `#if` line needs its own code, since the directive's reader decides the form by looking at the characters right after `include` | `find` separate from `load` |
| `#pragma once` | one more kind of entry in the identity table; `PP_startFile()` gets the main file's identity, so that a main file that is included again is covered | the identity and the table |
| `#pragma GCC system_header` | sets the mark of the buffer | the mark on the buffer |
| macOS frameworks, `-F` | a new kind of directory in the search library | nothing in the core changes |
| Faster lookups (cached directory contents, memory mapping, a cache of file texts that copies per inclusion) | search library, file access | the layering |
| `-M`, `-H` | needs a notification from the preprocessor when a file is entered | not provided: a new, optional handler function |
| `#warning`, `__has_attribute`, platform macros | the preprocessor proper | independent of `#include` |

## Testing

**Unit tests, core** (`tests/unit/test_pp_include.c`, with a test handler that maps names to
texts and counts its calls):

- Both forms; nested files; the operand from macro expansion in both forms, including the
  single space between tokens; every row of the diagnostics table.
- The limit of 200 open files; a header that includes itself twice ends after one error, and
  a header not seen before is still included afterwards; a fatal error stops the token
  stream; `PP_stop()` with open files; no handler set.
- `#include` among macro arguments: the error, the note, and no call of the handler.
- The end of a file: unterminated conditional, last line without a new-line, a function-like
  macro name last in the file, an unterminated argument list.
- Guards: each way a file fails to be guarded; a guarded file is found again but not loaded
  (the handler's counters show it); it is loaded again after `#undef`; two names with one
  identity.
- `__FILE__` and `__LINE__` in an included file and after returning; `#line` in an included
  file.
- The system mark: from the handler, and inherited from the including file.

**Unit tests, source manager** (`tests/unit/` next to the existing ones): the chain for one,
two and many levels, its suppression for consecutive diagnostics, none for notes; warnings
dropped by expansion location in all four combinations of "macro defined in" and "used in";
dropped warnings are not counted and take their notes with them; the switch.

**Unit tests, search library** (`tests/unit/test_include_search.c`, on `MemFileAccess`): the
order for both forms across the four groups; the including file's directory at several
depths; absolute names; a directory with a header's name; the three rules for duplicates; the
names produced; handles and identities for two paths to one file, and for one path found
through two places; a failing read.

**FileCheck tests** run the driver on real trees under `tests/filecheck/Inputs/`. The runner
gets a `%S` substitution, the directory of the test file. They cover the options in both
spellings, the search order, `-E` markers with all three flags, the chain, dropped warnings
and `-Wsystem-headers`, and a missing file.

**The constructed system tree.** One of the trees is a small imitation of a C library's
headers: `stdio.h`, `stddef.h`, `stdint.h`, `assert.h` and a `bits/` directory, with guards,
headers that include each other, a header meant to be included repeatedly, and constructs
that warn. A test program includes all of it through `-isystem` and its `-E` output is
checked in full. While it is being written, its output is compared token by token with
Clang's for the same tree.

**Every test is shown to fail** when the code it tests is broken, as in the earlier work.

**Performance.** The four existing benchmarks stay within 1% of their instruction counts. They
are not in the repository: the inputs and `measure.sh` are in `/tmp/ppbench` on the owner's
machine (`macro.c`, `plain.c`, `cond.c`, `assert.c`; the generators are next to them). The
plan measures its own baseline at the commit it starts from, and recreates the inputs from
the generators if `/tmp` was cleared. A
new generated benchmark with a few thousand `#include` directives of guarded headers measures
the mechanism, with guard detection and with it disabled, against GCC and Clang.

**Checks before the work is called done:** the full matrix (GCC and Clang, Debug and Release,
unit tests and FileCheck), and the sanitizer build.

## Order of work

Two plans, one commit each:

1. **The core.** Source buffer and source manager (include location, system mark, chain,
   dropped warnings), the lexer's additions, the handler interface, the directive, the stack
   of open files, guards. Tested by unit tests with the test handler. The driver does not
   change, so `#include` still finds nothing from the command line.
2. **The search library and the driver.** `FileAccess`, `HostFileAccess`, `IncludeSearch`, the
   driver options, the `-E` markers, `%S`, the FileCheck trees, the benchmark, and the
   documentation: `CLAUDE.md` (the driver's options, the second library, `%S`), the file
   comment of `PP.h`, and the tracker (close dz 01a26cc9-5aa5, update the inventory
   dz 01a25896-9379).

## Decisions

### Made by the owner

- Two stages, with stage 1 tested only on constructed headers.
- Three levels, as boxes and as interfaces; the core only asks its embedder.
- The driver's options follow GCC: `-I`, `-iquote`, `-isystem`, `-idirafter`.
- The system mark has its consequences in stage 1.
- Guard detection in stage 1; `#pragma once` later, filed as dz 01a276a8-d276.
- The search library is a second library whose files stay in `src/`.
- Callbacks from the core; the stack of open files in the preprocessor; one buffer per
  inclusion.

### Made by the author

Where GCC and Clang agree, the design follows them without comment. These are the places
where they differ or where the design does something else:

- **File names have no `./` prefix.** Clang names a header next to `a.c` as `./b.h`, in
  diagnostics, line markers and `__FILE__`. GCC says `b.h`. The design follows GCC: the prefix
  is an artifact of how Clang joins paths.
- **A macro invocation does not continue past the end of an included file.** GCC reports an
  unterminated argument list there. Clang keeps collecting arguments in the including file.
  The design follows GCC, which matches C11 5.1.1.2 (an included file is processed through
  phase 4 by itself) and needs no special case.
- **A fatal error stops preprocessing.** GCC terminates. Clang keeps preprocessing and
  suppresses every later diagnostic. The design follows GCC.
- **An unterminated `"name` is one error.** Clang gives a warning and then an error.
- **A written `<` without a `>` on the line is an error.** GCC and Clang then try the line as
  a macro-expanded operand, so `#include <b.h GT` with `#define GT >` includes `b.h` in GCC
  (Clang builds the name `b.h ` and does not find it). No real code depends on it.
- **The include location of a spliced directive is the line of the header name.** For
  `#include \` followed by `"b.h"` on the next line, the chain says "In file included from
  m.c:3:", as GCC does. Clang says line 2, because it places a token that follows a line
  splice at the splice.
- **Two places where the design follows Clang against GCC**, both found by the builder check:
  after the nesting error, a file entered before is not entered again (GCC does not
  terminate on a header that includes itself twice); and `#include` among macro arguments is
  an error (GCC enters the file and loses its tokens in the argument list).
- **No line markers for a file that contributes no tokens.** GCC and Clang print them. The
  design keeps the preprocessor free of notifications; a reader of the output cannot tell.
- **Guards: only `#ifndef`.** GCC and Clang also recognize `#if !defined(M)`. It can be added
  without touching an interface.
- **Guards: any directive before the `#ifndef` or after the `#endif` disqualifies.** A simple
  rule that is certainly safe.
- **Guards: lexical diagnostics around the guard are reported once.** Clang does the same
  when the guard macro is undefined at the first inclusion, and reports an unterminated
  comment after the `#endif` on every inclusion when the macro was already defined then. The
  design always reports once, also when the first inclusion's diagnostic was a warning dropped
  in a system header. The tokens and the macros are the same either way.
- **The handler is set once, before the first buffer**, and an identity is never 0 or
  `UINTPTR_MAX` (the two values the table of entered files cannot hold).
- **`find` has a `flags` parameter that stage 1 does not use**, so that `#include_next` adds a
  flag and changes no signature.
- **The inherited system mark is applied by the preprocessor**, not by the search library, so
  every embedder gets the same rule.
- **Duplicate directories are removed in stage 1**, because that is part of what `-I` and
  `-isystem` mean in GCC and Clang. Where the two differ the design follows Clang: a quote
  directory that is the same as a system directory is kept (GCC drops it, so with
  `-iquote s -isystem s` the header found by `#include "x.h"` is a system header in GCC and
  not in Clang or subc).
- **Only a regular file is a header.** `#include "/dev/null"` is "file not found"; GCC and
  Clang include it. A directory, a FIFO or a device with a header's name is passed over.
- **A directory that cannot be searched reads as "not found"**: GCC and Clang report
  "Permission denied" for a header in a search directory without permission. The file-access
  layer reports only whether a path can be examined. Filed as dz 01a28025-f4d0.
- **A line marker counts lines, not `#line` jumps, before an `#include`.** When a `#line` with
  the same file name precedes an `#include`, no plain marker is printed before the enter
  marker, so a compiler reading the output back names the physical line in "In file included
  from". The nesting is right.
- **`-Wsystem-headers`** is included, because the tests need a way to show that a dropped
  warning exists.
- **The identity is a number assigned by the search library**, from the device and inode that
  the file-access layer reports.
- **The host file-access layer depends on the working directory**; nothing in `c99core` does.
- **Every inclusion reads the file again**, a consequence of one buffer per inclusion.
- **The lexer's messages for header names are reworded** to Clang's.
- **The FileCheck runner gets `%S`.**
- **The `-E` printer is a file of the driver**, `src/PrintPreprocessed.c`, linked into `subc`
  only.
- **Markers name the line of the header name.** For a directive spliced over two lines, the
  first marker and a passed-through return marker count from the line of the header name,
  where GCC and Clang count from the line of the `#`. No token is printed under either, so the
  number is not used.
