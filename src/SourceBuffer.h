#ifndef SOURCE_BUFFER_H
#define SOURCE_BUFFER_H

/// \file SourceBuffer.h
/// Source buffer with line tracking and #line directive support.
///
/// SourceBuffer provides efficient source location tracking for C compiler
/// error reporting. It manages both physical lines (actual newlines in the buffer)
/// and logical lines (affected by #line preprocessor directives).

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
  /// Filename from #line directive (borrowed pointer, not owned).
  UniqString *filename;
};
typedef struct LogicalLineDescriptor LogicalLineDescriptor;

/// The largest logical line number of a #line mapping (C11 6.10.4p3), so that adding a physical
/// line offset to it cannot overflow.
#define SOURCEBUFFER_MAX_LOGICAL_LINE ((size_t)2147483647)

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
/// \param filename Filename from #line directive (borrowed, not copied, must not be NULL)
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
  /// text that came from one physical line), not the text of the base buffer.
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

#endif // SOURCE_BUFFER_H
