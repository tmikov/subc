#ifndef SOURCE_BUFFER_H
#define SOURCE_BUFFER_H

/// \file SourceBuffer.h
/// Source buffer with line tracking and #line directive support.
///
/// SourceBuffer provides efficient source location tracking for C compiler
/// error reporting. It manages both physical lines (actual newlines in the buffer)
/// and logical lines (affected by #line preprocessor directives).
///
/// A buffer may also hold the text of macro expansions, one expansion per physical line (an
/// "expansion buffer"): it then records, for each such line, the macro, the locations where its
/// invocation starts and ends, and a list of origin entries saying where each run of tokens of the
/// line came from. The data is absent in every other buffer.
///
/// An origin entry has a start, a length, an origin and a flag saying whether its tokens are
/// argument tokens. SourceBuffer_getExpansionInfo() maps a location L in a line with the last
/// entry of the line whose start is not after L: with k = L - start, limited to the entry's
/// length, the result is the entry's origin + k. So every byte of a token within the length maps to
/// the byte it is a copy of; the bytes between two tokens within the length (white space and
/// filler bytes) map to the bytes between them in their origin; and the bytes after the length, up
/// to the next entry or the end of the line (white space and separators), map to the entry's
/// origin + length: the end of the spelling of the token before them. A location before the first
/// entry of its line has no mapping. This file only stores and looks up the entries: the
/// preprocessor's PP_writeExpansionLine() decides which bytes share an entry.
///
/// A buffer may also record, for each of its physical lines, the location of the operator that
/// made the token spelled on it (the `#` or `##` in a macro definition, for the preprocessor's
/// scratch buffers): see SourceBuffer_addOperatorLoc(). Like the expansion data, these locations
/// are absent in a buffer that has none.
///
/// A buffer may also know where it was included from and whether it is a system header (see
/// SourceBuffer_setIncludeLoc() and SourceBuffer_setSystemHeader()). Both facts are absent in a
/// new buffer and travel with SourceBuffer_moveInit(). An include location is in the buffer of a
/// file or in a continuation buffer of one (see SourceBuffer_setBaseLocation()), never in an
/// expansion buffer: whoever sets it resolves it first.

#include "BufferZ.h"
#include "SmallVoidVector.h"
#include "StringRef.h"
#include "StringTable.h"
#include "VarSizeVector.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// Source location type - pointer into a source buffer.
/// NULL value indicates an invalid location.
typedef const char *SMLoc;

/// Range of source locations (inclusive start, exclusive end).
typedef struct SMRange {
  /// First location in the range.
  SMLoc start;
  /// Location just past the last one in the range.
  SMLoc end;
} SMRange;

/// \return the size of the range in bytes.
static inline size_t SMRange_size(SMRange r) {
  return (size_t)(r.end - r.start);
}

/// Create a range from \p start that includes the byte at \p toHere, unless that byte is below
/// 0x20 (a control character such as a newline, or the NUL terminator at the end of the buffer), in
/// which case the range ends at \p toHere. Bytes >= 0x80 (UTF-8 sequences) are included.
static inline SMRange SMRange_toHere(const char *start, const char *toHere) {
  return (SMRange){.start = start, .end = (unsigned char)*toHere >= 32 ? toHere + 1 : toHere};
}

/// Descriptor for a logical line mapping from a #line directive. It applies to every location
/// >= \c startLoc up to the next mapping: the physical line containing \c startLoc has logical
/// line number \c logicalLineNo, and the following physical lines are numbered consecutively.
struct LogicalLineDescriptor {
  /// Location where the mapping starts. It need not be at the start of a line.
  SMLoc startLoc;
  /// Physical line number (0-based, within this buffer) containing \c startLoc.
  size_t physicalLineNo;
  /// Logical line number (1-based, from #line directive) of that physical line.
  size_t logicalLineNo;
  /// Filename from #line directive (borrowed pointer, not owned). NULL only in a buffer without
  /// a name.
  UniqString *filename;
};
typedef struct LogicalLineDescriptor LogicalLineDescriptor;

/// The largest logical line number of a #line mapping (C11 6.10.4p3), so that adding a physical
/// line offset to it cannot overflow.
#define SOURCEBUFFER_MAX_LOGICAL_LINE ((size_t)2147483647)

/// The largest size of an expansion buffer and of an origin entry's length, so that offsets
/// and lengths fit in 32 bits.
#define SOURCEBUFFER_MAX_EXPANSION_SIZE ((size_t)INT32_MAX)

/// What SourceBuffer_getExpansionInfo() reports about a location in an expansion.
typedef struct SourceExpansionInfo {
  UniqString *macroName; ///< The macro whose expansion contains the location (borrowed)
  SMLoc invocationLoc; ///< The start of the macro name token of the invocation
  /// Where the byte at the queried location was spelled before it was written here.
  SMLoc originLoc;
  bool isArgument; ///< Whether the location is in an argument token
  /// The expansion line that contains the location: from its start to its new-line (excluded).
  /// Every location in it has the same macro name and invocation location.
  SMRange line;
} SourceExpansionInfo;

/// The expansion data of an expansion buffer (private to SourceBuffer.c).
typedef struct SourceExpansionData SourceExpansionData;

/// Source buffer with line tracking and #line directive support.
///
/// The physical lines are known from initialization on (except in a buffer written later, see
/// SourceBuffer_appendPhysicalLine()): there is always at least one line, even in an empty
/// buffer. A newline ends a line; a final newline does not start a new (empty) line.
///
/// A SourceBuffer must not be copied by value: its vectors may point into its own inline storage.
/// SourceBuffer_moveInit() is the way to move one.
struct SourceBuffer {
  /// The underlying buffer containing source text (embedded, not a pointer).
  BufferZ buffer;

  /// Physical file name (borrowed, may be NULL).
  UniqString *filename;

  /// If not NULL, this buffer is a copy of source text that starts at \c baseLocation_ in
  /// \c baseBuffer_ (e.g. lines joined by line continuations), and its physical line N is the
  /// physical line N after the one containing \c baseLocation_. Set by
  /// SourceBuffer_setBaseLocation().
  struct SourceBuffer *baseBuffer_;
  /// The location in \c baseBuffer_ that this buffer starts at, or NULL if there is no base.
  SMLoc baseLocation_;

  /// Vector of pointers to the start of each physical line.
  /// Entry N contains pointer to start of physical line N (0-based).
  SmallVoidVector physicalLines_;
  /// Inline storage for \c physicalLines_ vector.
  void *physicalLinesInlineStorage_[4];

  /// Sorted vector of logical line descriptors for #line mappings.
  VarSizeVector logicalLineDescriptors_;
  /// Inline storage for \c logicalLineDescriptors_ vector.
  LogicalLineDescriptor logicalLineDescriptorInlineStorage_[2];

  /// The expansion data (see SourceBuffer_enableExpansions()), owned by this buffer, or NULL if
  /// the buffer is not an expansion buffer.
  SourceExpansionData *expansions_;

  /// The operator location of each physical line, as SMLoc elements (see
  /// SourceBuffer_addOperatorLoc()), owned by this buffer, or NULL if none was added.
  VarSizeVector *operatorLocs_;

  /// Where the #include that entered this buffer names it, or NULL (see
  /// SourceBuffer_setIncludeLoc()).
  SMLoc includeLoc_;
  /// Whether this buffer is a system header (see SourceBuffer_setSystemHeader()).
  bool isSystemHeader_;
};
typedef struct SourceBuffer SourceBuffer;

/// Initialize SourceBuffer from a BufferZ.
/// The SourceBuffer moves the BufferZ in with BufferZ_moveInit(), leaving the source empty.
/// If the BufferZ owns its data, ownership moves to the SourceBuffer; a view stays a view.
/// The physical lines are taken from \p linePointers if it is not NULL, otherwise they are found
/// by scanning the buffer for newlines.
///
/// \param sb The SourceBuffer to initialize (must not be NULL)
/// \param source The BufferZ to move from (must not be NULL, left empty)
/// \param filename The physical file name for the buffer (borrowed, not copied, may be NULL)
/// \param linePointers Optional (may be NULL) vector of pointers to the start of each physical
///   line, in non-decreasing order. It must not be empty, and its first element must be the start
///   of the buffer. Equal pointers stand for empty lines; a location at a start shared by several
///   lines belongs to the last of them. Its contents are moved into the SourceBuffer with
///   SmallVoidVector_move(), leaving it empty as after SmallVoidVector_done().
void SourceBuffer_init(
    SourceBuffer *sb,
    BufferZ *source,
    UniqString *filename,
    SmallVoidVector *linePointers);

/// Move initialize SourceBuffer from another SourceBuffer. The destination must not have been
/// initialized before (or must have been finalized). \p src is left empty, as after
/// SourceBuffer_done(): it can only be finalized or initialized again.
/// Pointers into the buffer data stay valid.
///
/// \param dest The SourceBuffer to initialize (must not be NULL)
/// \param src The SourceBuffer to move from (must not be NULL, must not be \p dest)
void SourceBuffer_moveInit(SourceBuffer *dest, SourceBuffer *src);

/// Finalize SourceBuffer, freeing all owned resources. The SourceBuffer is left empty, so calling
/// done() again is harmless.
///
/// \param sb The SourceBuffer to finalize (must not be NULL)
void SourceBuffer_done(SourceBuffer *sb);

/// Validate that a location is within the buffer bounds.
///
/// Note: This accepts loc == end (pointing to null terminator) to support
/// half-open ranges where end is an exclusive boundary. This is necessary
/// for validating range endpoints even though the null terminator itself
/// is not part of the source content.
///
/// \param sb The SourceBuffer (must not be NULL)
/// \param loc Location to validate (may be NULL or point into another object)
/// \return true if location is in range [start, end] where end points to the null terminator
static inline bool SourceBuffer_isValidLocation(const SourceBuffer *sb, SMLoc loc) {
  assert(sb != NULL && "sb cannot be NULL");

  if (loc == NULL)
    return false;

  const char *start = BufferZ_getStart(&sb->buffer);
  const char *end = BufferZ_getEnd(&sb->buffer);

  // Compare as integers: relational comparisons of pointers into different objects are undefined.
  return (uintptr_t)loc >= (uintptr_t)start && (uintptr_t)loc <= (uintptr_t)end;
}

/// Declare that this buffer is a copy of source text starting at \p baseLoc in \p baseBuffer, with
/// one physical line of this buffer for each physical line of the original text. Line
/// information for this buffer (SourceBuffer_getLineInfo()) is then reported relative to the
/// line containing \p baseLoc.
///
/// \param sb The SourceBuffer (must not be NULL)
/// \param baseBuffer The buffer containing \p baseLoc (must not be NULL, must not be \p sb, and
///   must outlive \p sb)
/// \param baseLoc A valid location in \p baseBuffer
static inline void
SourceBuffer_setBaseLocation(SourceBuffer *sb, SourceBuffer *baseBuffer, SMLoc baseLoc) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(baseBuffer != NULL && "baseBuffer cannot be NULL");
  assert(baseBuffer != sb && "a buffer cannot be its own base");
  assert(SourceBuffer_isValidLocation(baseBuffer, baseLoc) && "baseLoc must be in baseBuffer");
  sb->baseBuffer_ = baseBuffer;
  sb->baseLocation_ = baseLoc;
}

/// \param sb The SourceBuffer (must not be NULL)
/// \return this buffer's base location, or NULL if it has none.
static inline SMLoc SourceBuffer_getBaseLocation(const SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");
  return sb->baseLocation_;
}

/// \param sb The SourceBuffer (must not be NULL)
/// \return the buffer containing this buffer's base location, or NULL if it has none.
static inline SourceBuffer *SourceBuffer_getBaseBuffer(const SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");
  return sb->baseBuffer_;
}

/// Record where this buffer was included from.
///
/// \param sb The SourceBuffer (must not be NULL)
/// \param includeLoc Where the #include that entered this buffer names it: a location in the
///   buffer of a file or in a continuation buffer of one, not in an expansion buffer (may be NULL
///   for none)
static inline void SourceBuffer_setIncludeLoc(SourceBuffer *sb, SMLoc includeLoc) {
  assert(sb != NULL && "sb cannot be NULL");
  sb->includeLoc_ = includeLoc;
}

/// \param sb The SourceBuffer (must not be NULL)
/// \return where this buffer was included from (see SourceBuffer_setIncludeLoc()), or NULL if
///   it was not.
static inline SMLoc SourceBuffer_getIncludeLoc(const SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");
  return sb->includeLoc_;
}

/// Mark this buffer as a system header, or not.
///
/// \param sb The SourceBuffer (must not be NULL)
/// \param isSystem Whether the buffer is a system header
static inline void SourceBuffer_setSystemHeader(SourceBuffer *sb, bool isSystem) {
  assert(sb != NULL && "sb cannot be NULL");
  sb->isSystemHeader_ = isSystem;
}

/// \param sb The SourceBuffer (must not be NULL)
/// \return whether this buffer is marked as a system header (see SourceBuffer_setSystemHeader()).
static inline bool SourceBuffer_isSystemHeader(const SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");
  return sb->isSystemHeader_;
}

/// \param sb The SourceBuffer (must not be NULL)
/// \return the number of physical lines in the buffer (at least 1).
static inline size_t SourceBuffer_getPhysicalLineCount(const SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");
  return sb->physicalLines_.size;
}

/// Add a physical line to a buffer whose text is written after initialization, like the
/// preprocessor's scratch buffers: the memory of such a buffer is owned by its writer, and the
/// part after the start of its last physical line is filled with text that has no new-line
/// until the writer overwrites it with lines. After overwriting the start of that part with a
/// line ending in a new-line, the writer calls this to start the next line after it. The text
/// before \p lineStart must not change afterwards.
///
/// \param sb The SourceBuffer (must not be NULL)
/// \param lineStart The start of the new line: right after a '\n' that follows the start of the
///   last line (and is the only new-line since that start), and before the end of the buffer
void SourceBuffer_appendPhysicalLine(SourceBuffer *sb, SMLoc lineStart);

/// Release the memory reserved for more physical lines, expansions, origin entries and operator
/// locations, for a buffer written later (see SourceBuffer_appendPhysicalLine()) that its writer
/// has finished. Adding to the buffer afterwards still works, but may allocate again.
///
/// \param sb The SourceBuffer (must not be NULL)
void SourceBuffer_shrinkToFit(SourceBuffer *sb);

/// Add a logical line mapping from a #line directive. The mapping applies to all locations from
/// \p startLoc up to the next mapping. The physical line containing \p startLoc gets the logical
/// line number \p logicalLine and the following lines are numbered consecutively. If
/// \p startLoc is in the middle of a line, the part of that line before \p startLoc keeps the
/// previous mapping. The preprocessor places the mapping at the start of the line following the
/// directive.
///
/// \param sb The SourceBuffer (must not be NULL)
/// \param startLoc Location where the mapping starts: a valid location in \p sb, not before the
///   start of the previous mapping
/// \param logicalLine Logical line number from #line directive (1-based, at most
///   SOURCEBUFFER_MAX_LOGICAL_LINE)
/// \param filename Filename from #line directive (borrowed, not copied). It may be NULL only in
///   a buffer without a name (\c filename NULL): the mapping then has no file name, and
///   SourceBuffer_getLineInfo() reports a NULL logical file name for the locations it covers.
void SourceBuffer_appendLogicalLineMapping(
    SourceBuffer *sb,
    SMLoc startLoc,
    size_t logicalLine,
    UniqString *filename);

/// Get the physical line number (0-based, within this buffer) containing the given location.
/// A location at the end of the buffer (on its NUL terminator) is on the last line.
///
/// \param sb The SourceBuffer (must not be NULL)
/// \param loc Source location to query (may be NULL)
/// \return Physical line number (0-based) or SIZE_MAX if \p loc is NULL or outside the buffer
size_t SourceBuffer_getPhysicalLineNumber(const SourceBuffer *sb, SMLoc loc);

/// Get the physical line number containing the given location, using a previous result to
/// speed up the search when \p loc is a little after \p prevLoc.
///
/// \param sb The SourceBuffer (must not be NULL)
/// \param loc Source location to query (must be a valid location in \p sb)
/// \param prevIndex The physical line containing \p prevLoc, as returned by this function or
///   SourceBuffer_getPhysicalLineNumber(). Ignored if \p prevLoc is NULL.
/// \param prevLoc A previous location in \p sb, or NULL if not available
/// \return Physical line number (0-based)
size_t SourceBuffer_getPhysicalLineNumberAfter(
    const SourceBuffer *sb,
    SMLoc loc,
    size_t prevIndex,
    SMLoc prevLoc);

/// Encapsulates information about a source line, as returned by SourceBuffer_getLineInfo().
struct SourceBufferLineInfo {
  /// The source location that was queried.
  SMLoc loc;
  /// The physical line number (0-based) in \c physicalFileName containing the location.
  size_t physicalLineNo;
  /// Contents of the line of the queried buffer containing \c loc, excluding the newline. The
  /// column of \c loc is \c loc - \c lineContents.data. For a buffer with a base location this
  /// is a line of the buffer's own text (for a PPLex continuation buffer, the part of the joined
  /// text that came from one physical line), not the text of the base buffer. The first line of
  /// a file still contains its UTF-8 byte-order mark, if it has one.
  StringRef lineContents;
  /// Physical file name (borrowed pointer, not owned, may be NULL).
  /// This is the original buffer name, not affected by #line directives.
  UniqString *physicalFileName;

  /// Logical file name, affected by #line directives (may be NULL).
  UniqString *logicalFileName;
  /// Logical line number (1-based).
  size_t logicalLineNo;
};
typedef struct SourceBufferLineInfo SourceBufferLineInfo;

/// Retrieve the physical and logical line information for a source location.
///
/// Without a base location, the physical line is the line of this buffer and the physical file
/// is the buffer's \c filename. The logical line and file come from the #line mapping covering
/// \p loc (see SourceBuffer_appendLogicalLineMapping()); without one they are the physical line
/// + 1 and the buffer's \c filename.
///
/// With a base location (see SourceBuffer_setBaseLocation()), the physical file and line are
/// those of the base buffer, offset by the line of \p loc in this buffer. The logical line and
/// file come from a #line mapping of this buffer if one covers \p loc, otherwise from the
/// logical line of the base location, offset in the same way.
///
/// For a location in an expansion buffer (see SourceBuffer_enableExpansions()), the information
/// describes the expansion buffer itself (file name "<macro expansion>"). A caller that wants the
/// position in the source resolves the location first with SourceMgr_getSpellingLoc(),
/// SourceMgr_getFileLoc() or SourceMgr_getExpansionLoc().
///
/// \param sb The SourceBuffer containing \p loc (must not be NULL)
/// \param loc Source location to query (may be NULL)
/// \param info Output parameter for line information (must not be NULL). It is zeroed if the
///   function returns false.
/// \return true if successful, false if \p loc is NULL or outside the buffer
bool SourceBuffer_getLineInfo(const SourceBuffer *sb, SMLoc loc, SourceBufferLineInfo *info);

/// Get StringRef to the contents of a physical line.
/// The returned StringRef excludes the newline that ends the line: a '\n', together with a single
/// '\r' right before it (CR LF). Any other '\r' is part of the contents, including a second CR
/// before CR LF and a CR at the end of a line that has no '\n'. PPLex relies on this to decide
/// whether a backslash ends the line.
///
/// \param sb The SourceBuffer (must not be NULL)
/// \param physicalLine Physical line number (0-based)
/// \return StringRef to line contents, or empty StringRef if \p physicalLine is out of range
StringRef SourceBuffer_getPhysicalLineContents(const SourceBuffer *sb, size_t physicalLine);

/// Get the start location of a physical line by index.
///
/// \param sb The SourceBuffer (must not be NULL)
/// \param index Physical line number (0-based), must be less than the line count
/// \return the location of the first character of the line
static inline SMLoc SourceBuffer_getPhysicalLineStart(const SourceBuffer *sb, size_t index) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(index < sb->physicalLines_.size && "line index out of range");
  return (SMLoc)sb->physicalLines_.data[index];
}

/// Make this buffer an expansion buffer: one whose physical lines are the texts of macro
/// expansions. Its text is written after initialization, like SourceBuffer_appendPhysicalLine()
/// describes.
///
/// \param sb The SourceBuffer (must not be NULL; at most SOURCEBUFFER_MAX_EXPANSION_SIZE bytes
///   long, and without expansion data)
void SourceBuffer_enableExpansions(SourceBuffer *sb);

/// \param sb The SourceBuffer (must not be NULL)
/// \return whether SourceBuffer_enableExpansions() was called on this buffer.
static inline bool SourceBuffer_hasExpansions(const SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");
  return sb->expansions_ != NULL;
}

/// Record that the next physical line without an expansion is the text of an expansion of
/// \p macroName. The expansions describe the physical lines in order: this one describes line N,
/// where N is the number of expansions added so far. (The preprocessor calls it for the last
/// physical line, the one it is about to write.)
///
/// \p invocationEnd is stored as the difference of the two locations, computed on integers, when
/// it is from 0 to 0xFFFFFFFE bytes after \p invocationLoc (4 bytes per line), and otherwise in a
/// side table of the buffer. SourceBuffer_getExpansionInfo() does not read it.
///
/// \param sb The SourceBuffer (must not be NULL, must have expansion data, and N must be less
///   than its physical line count)
/// \param macroName The macro that was expanded (borrowed, not copied, must not be NULL)
/// \param invocationLoc The start of the macro name token of the invocation
/// \param invocationEnd The start of the last token of the invocation: the ')' of a function-like
///   macro, \p invocationLoc itself otherwise (must not be NULL). It may be in any buffer and is
///   stored as given.
void SourceBuffer_addExpansion(
    SourceBuffer *sb,
    UniqString *macroName,
    SMLoc invocationLoc,
    SMLoc invocationEnd);

/// \param sb The SourceBuffer (must not be NULL)
/// \param loc The location to query (may be NULL or point into another object)
/// \return the invocation end recorded for the expansion line of \p sb that contains \p loc (see
///   SourceBuffer_addExpansion()), or NULL if \p loc is not in an expansion of this buffer.
SMLoc SourceBuffer_getExpansionEnd(const SourceBuffer *sb, SMLoc loc);

/// Add an origin entry to the line of the last added expansion: from \p start on, up to the next
/// entry or the end of the line, locations map to \p origin, as SourceBuffer_getExpansionInfo()
/// describes.
///
/// \param sb The SourceBuffer (must not be NULL, must have an expansion)
/// \param start The start of the entry: a location in the line of the last added expansion,
///   after the start of the previous entry
/// \param length The length of the mapping, at most SOURCEBUFFER_MAX_EXPANSION_SIZE
/// \param origin The location that \p start maps to
/// \param isArgument Whether the entry's tokens are argument tokens
void SourceBuffer_addOriginEntry(
    SourceBuffer *sb,
    SMLoc start,
    size_t length,
    SMLoc origin,
    bool isArgument);

/// \param sb The SourceBuffer (must not be NULL)
/// \return the number of origin entries of \p sb; 0 if it is not an expansion buffer.
size_t SourceBuffer_getOriginEntryCount(const SourceBuffer *sb);

/// Map a location in an expansion to its origin. The entry that applies is the last one of the
/// location's line whose start is not after \p loc. With k = loc - start, limited to the
/// entry's length, the origin is the entry's origin + k. The arithmetic is done on integers.
///
/// \param sb The SourceBuffer (must not be NULL)
/// \param loc The location to resolve (may be NULL or point into another object)
/// \param info Output parameter (must not be NULL), written only if the function returns true
/// \return true if the buffer has expansion data, \p loc is in the buffer, and its physical line
///   has an expansion with an origin entry that starts at or before \p loc; false otherwise
bool SourceBuffer_getExpansionInfo(const SourceBuffer *sb, SMLoc loc, SourceExpansionInfo *info);

/// Record the location of the operator that made a physical line of \p sb: the line whose
/// number is the count of locations recorded so far. NULL records that the line was not made
/// by an operator. The start of the line itself records that its text stands for nothing
/// written anywhere (for the preprocessor, the token of a predefined macro): a diagnostic at it
/// gets the single note `expanded from here`.
///
/// \param sb The SourceBuffer (must not be NULL; the count of locations recorded so far must be
///   less than its physical line count)
/// \param operatorLoc The location of the operator, or NULL
void SourceBuffer_addOperatorLoc(SourceBuffer *sb, SMLoc operatorLoc);

/// \param sb The SourceBuffer (must not be NULL)
/// \param loc The location to query (may be NULL or point into another object)
/// \return the operator location recorded for the physical line of \p sb that contains
///   \p loc; NULL if there is none, or \p loc is NULL or outside the buffer.
SMLoc SourceBuffer_getOperatorLoc(const SourceBuffer *sb, SMLoc loc);

#endif // SOURCE_BUFFER_H
