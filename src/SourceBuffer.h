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

#include <stdbool.h>
#include <stddef.h>

/// Source location type - pointer into a source buffer.
/// NULL value indicates an invalid location.
typedef const char *SMLoc;

/// Range of source locations (inclusive start, exclusive end).
typedef struct SMRange {
  SMLoc start;
  SMLoc end;
} SMRange;

/// \return the size of the range in bytes.
static inline size_t SMRange_size(SMRange r) {
  return (size_t)(r.end - r.start);
}

/// Create a range that includes the \p toHere param, unless it is < 0x20 (in other words
/// EOF or control character)
static inline SMRange SMRange_toHere(const char *start, const char *toHere) {
  return (SMRange){.start = start, .end = *toHere >= 32 ? toHere + 1 : toHere};
}

/// Descriptor for a logical line mapping from #line directive.
/// Maps physical line numbers to logical line numbers and filenames.
struct LogicalLineDescriptor {
  /// Location where the mapping starts.
  SMLoc startLoc;
  /// Physical line number (0-based, from start of buffer)
  size_t physicalLineNo;
  /// Logical line number (1-based, from #line directive).
  size_t logicalLineNo;
  /// Filename from #line directive (borrowed pointer, not owned).
  UniqString *filename;
};
typedef struct LogicalLineDescriptor LogicalLineDescriptor;

/// Source buffer with line tracking and #line directive support.
struct SourceBuffer {
  /// The underlying buffer containing source text (embedded, not a pointer).
  BufferZ buffer;

  /// Physical file name.
  UniqString *filename;

  /// If set, this entire buffer is relative to the specified base location in
  /// a different buffer.
  SMLoc baseLocation;

  /// Vector of pointers to the start of each physical line.
  /// Entry N contains pointer to start of physical line N (0-based).
  SmallVoidVector physicalLines;
  /// Inline storage for \c physicalLines vector.
  void *_physicalLinesInlineStorage[4];

  /// Sorted vector of logical line descriptors for #line mappings.
  VarSizeVector logicalLineDescriptors;
  /// Inline storage for \c logicalLineDescriptors vector.
  LogicalLineDescriptor _logicalLineDescriptorInlineStorage[2];

  /// Whether physical lines have been discovered/populated.
  bool physicalLinesPopulated;
};
typedef struct SourceBuffer SourceBuffer;

/// Initialize SourceBuffer by taking ownership of a BufferZ.
/// The SourceBuffer copies the BufferZ structure and zeros the source BufferZ.
/// This transfers ownership of the buffer data to the SourceBuffer.
/// If linePointers is provided, takes ownership and uses as physical lines.
/// Otherwise, lines will be discovered lazily on first access.
///
/// \param sb The SourceBuffer to initialize
/// \param source The BufferZ to transfer ownership from (will be zeroed)
/// \param filename The physical file name for the buffer (borrowed, not copied)
/// \param linePointers Optional pre-existing vector of line pointers (ownership transferred)
void SourceBuffer_init(
    SourceBuffer *sb,
    BufferZ *source,
    UniqString *filename,
    SmallVoidVector *linePointers);

/// Move initialize SourceBuffer from another SourceBuffer. The destination
/// SourceBuffer must not have been initialized before.
void SourceBuffer_moveInit(SourceBuffer *dest, SourceBuffer *src);

/// Finalize SourceBuffer, freeing all owned resources.
///
/// \param sb The SourceBuffer to finalize
void SourceBuffer_done(SourceBuffer *sb);

/// Set the base location for this SourceBuffer.
static inline void SourceBuffer_setBaseLocation(SourceBuffer *sb, SMLoc baseLoc) {
  sb->baseLocation = baseLoc;
}

/// \return this buffer's base location.
static inline SMLoc SourceBuffer_getBaseLocation(SourceBuffer *sb) {
  return sb->baseLocation;
}

/// Populate the physicalLines vector by scanning for newlines.
/// Called lazily when line information is first needed.
///
/// \param sb The SourceBuffer
void SourceBuffer_populatePhysicalLines(SourceBuffer *sb);

/// Return the number of physical lines in the buffer.
/// This requires physical lines to have been populated.
static inline size_t SourceBuffer_getPhysicalLineCount(SourceBuffer *sb) {
  assert(sb != NULL && "sb cannot be NULL");
  assert(sb->physicalLinesPopulated && "physical lines must be populated");
  return sb->physicalLines.size;
}

/// Add a logical line mapping from a #line directive.
/// Mappings must be added in increasing physical line order.
///
/// \param sb The SourceBuffer
/// \param startLoc Location where the mapping starts
/// \param logicalLine Logical line number from #line directive (1-based)
/// \param filename Filename from #line directive (borrowed, not copied)
void SourceBuffer_appendLogicalLineMapping(
    SourceBuffer *sb,
    SMLoc startLoc,
    size_t logicalLine,
    UniqString *filename);

/// Get the physical line number containing the given location.
/// Returns SIZE_MAX if location is invalid or outside buffer.
///
/// \param sb The SourceBuffer
/// \param loc Source location to query
/// \return Physical line number (0-based) or SIZE_MAX if invalid
size_t SourceBuffer_getPhysicalLineNumber(SourceBuffer *sb, SMLoc loc);

/// Get the physical line number containing the given location,
/// using a previous index and location to optimize the search.
///
/// \param sb The SourceBuffer
/// \param loc Source location to query
/// \param prevIndex Previous physical line index (0-based), the result of call to
///   this function or \c SourceBuffer_getPhysicalLineNumber().
/// \param prevLoc Previous source location (NULL if not set)
size_t SourceBuffer_getPhysicalLineNumberAfter(
    SourceBuffer *sb,
    SMLoc loc,
    size_t prevIndex,
    SMLoc prevLoc);

/// Encapsulates information about a source line.
struct SourceBufferLineInfo {
  /// The source location that was queried.
  SMLoc loc;
  /// The physical line number containing the location (0-based).
  size_t physicalLineNo;
  /// Contents of the physical line as a StringRef (excluding newline).
  StringRef lineContents;
  /// Physical file name (borrowed pointer, not owned).
  /// This is the original buffer name, not affected by #line directives.
  UniqString *physicalFileName;

  /// Logical file name, affected by #line directives.
  UniqString *logicalFileName;
  /// Logical line number (1-based).
  size_t logicalLineNo;
};
typedef struct SourceBufferLineInfo SourceBufferLineInfo;

/// Validate that a location is within the buffer bounds.
///
/// Note: This accepts loc == end (pointing to null terminator) to support
/// half-open ranges where end is an exclusive boundary. This is necessary
/// for validating range endpoints even though the null terminator itself
/// is not part of the source content.
///
/// \param sb The SourceBuffer
/// \param loc Location to validate
/// \return true if location is in range [start, end] where end points to the null terminator
static inline bool SourceBuffer_isValidLocation(SourceBuffer *sb, SMLoc loc) {
  assert(sb != NULL && "sb cannot be NULL");

  if (loc == NULL)
    return false;

  const char *start = BufferZ_getStart(&sb->buffer);
  const char *end = BufferZ_getEnd(&sb->buffer);

  return loc >= start && loc <= end;
}

/// Retrieve line information for a source location.
/// Populates SourceBufferLineInfo with physical line number and contents.
///
/// \param sb The SourceBuffer
/// \param loc Source location to query
/// \param info Output parameter for line information
/// \return true if successful, false if location is invalid
bool SourceBuffer_getLineInfoForLoc(SourceBuffer *sb, SMLoc loc, SourceBufferLineInfo *info);

/// Populates SourceBufferLineInfo with logical line information after the physical line
/// information has been retrieved. This function should be called after
/// SourceBuffer_getLineInfoForLoc to fill in logical line details.
/// Uses #line mappings if available, otherwise defaults to physical line + 1
/// and buffer filename.
///
/// \param sb The SourceBuffer
/// \param info Output parameter for line information, must be initialized with loc and
///   physicalLineNo
///
/// \return true if logical line information was applied, or false if no logical line mapping
/// exists and the physical line information is used as-is (the \c info is still valid!
bool SourceBuffer_getLogicalLineInfo(SourceBuffer *sb, SourceBufferLineInfo *info);

/// Get StringRef to the contents of a physical line.
/// The returned StringRef excludes the trailing newline character.
///
/// \param sb The SourceBuffer
/// \param physicalLine Physical line number (0-based)
/// \return StringRef to line contents, or empty StringRef if invalid
StringRef SourceBuffer_getPhysicalLineContents(SourceBuffer *sb, size_t physicalLine);

/// Get the start location of a physical line by index.
static inline SMLoc SourceBuffer_getPhysicalLineStart(SourceBuffer *sb, size_t index) {
  return *SmallVoidVector_at(&sb->physicalLines, index);
}

#endif // SOURCE_BUFFER_H
