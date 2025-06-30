#ifndef SOURCE_BUFFER_H
#define SOURCE_BUFFER_H

/// \file SourceBuffer.h
/// Source buffer with line tracking and #line directive support.
///
/// SourceBuffer provides efficient source location tracking for C compiler
/// error reporting. It manages both physical lines (actual newlines in the buffer)
/// and logical lines (affected by #line preprocessor directives).

#include "BufferZ.h"
#include "StringRef.h"
#include "VarSizeVector.h"
#include "VoidVector.h"

#include <stdbool.h>
#include <stddef.h>

/// Source location type - pointer into a source buffer.
/// NULL value indicates an invalid location.
typedef const char *SMLoc;

/// Descriptor for a logical line mapping from #line directive.
/// Maps physical line numbers to logical line numbers and filenames.
struct LogicalLineDescriptor {
  /// Physical line number where this mapping starts (0-based).
  size_t physicalLine;
  /// Logical line number (1-based, from #line directive).
  size_t logicalLine;
  /// Filename from #line directive (borrowed pointer, not owned).
  const char *filename;
};
typedef struct LogicalLineDescriptor LogicalLineDescriptor;

/// Source buffer with line tracking and #line directive support.
struct SourceBuffer {
  /// The underlying buffer containing source text (embedded, not a pointer).
  BufferZ buffer;

  /// Vector of pointers to the start of each physical line.
  /// Entry N contains pointer to start of physical line N (0-based).
  VoidVector physicalLines;

  /// Sorted vector of logical line descriptors for #line mappings.
  VarSizeVector logicalLineDescriptors;

  /// Whether physical lines have been discovered/populated.
  bool physicalLinesPopulated;
};
typedef struct SourceBuffer SourceBuffer;

/// Initialize SourceBuffer with buffer data.
/// The SourceBuffer takes ownership of the buffer data via its embedded BufferZ.
/// If linePointers is provided, takes ownership and uses as physical lines.
/// Otherwise, lines will be discovered lazily on first access.
///
/// \param sb The SourceBuffer to initialize
/// \param start Pointer to the beginning of the buffer
/// \param end Pointer to the zero terminator
/// \param customDestroy Function to call when destroying the buffer (may be NULL)
/// \param context User context passed to the destructor
/// \param linePointers Optional pre-existing vector of line pointers (ownership transferred)
void SourceBuffer_init(
    SourceBuffer *sb,
    const char *start,
    const char *end,
    BufferZDestructor customDestroy,
    void *context,
    VoidVector *linePointers);

/// Finalize SourceBuffer, freeing all owned resources.
///
/// \param sb The SourceBuffer to finalize
void SourceBuffer_done(SourceBuffer *sb);

/// Add a logical line mapping from a #line directive.
/// Mappings must be added in increasing physical line order.
///
/// \param sb The SourceBuffer
/// \param physicalLine Physical line number where mapping starts (0-based)
/// \param logicalLine Logical line number from #line directive (1-based)
/// \param filename Filename from #line directive (borrowed, not copied)
void SourceBuffer_addLogicalLineMapping(
    SourceBuffer *sb,
    size_t physicalLine,
    size_t logicalLine,
    const char *filename);

/// Get the physical line number containing the given location.
/// Returns SIZE_MAX if location is invalid or outside buffer.
///
/// \param sb The SourceBuffer
/// \param loc Source location to query
/// \return Physical line number (0-based) or SIZE_MAX if invalid
size_t SourceBuffer_getPhysicalLineNumber(SourceBuffer *sb, SMLoc loc);

/// Get the logical line number and filename for a physical line.
/// Uses #line mappings if available, otherwise defaults to physical line + 1
/// and buffer filename.
///
/// \param sb The SourceBuffer
/// \param physicalLine Physical line number (0-based)
/// \param outLogicalLine Output parameter for logical line number (1-based)
/// \param outFilename Output parameter for filename (borrowed pointer)
/// \return true if successful, false if physicalLine is invalid
bool SourceBuffer_getLogicalLineInfo(
    SourceBuffer *sb,
    size_t physicalLine,
    size_t *outLogicalLine,
    const char **outFilename);

/// Get logical line number and filename for a source location.
/// Convenience function combining physical line lookup and logical mapping.
///
/// \param sb The SourceBuffer
/// \param loc Source location to query
/// \param outLogicalLine Output parameter for logical line number (1-based)
/// \param outFilename Output parameter for filename (borrowed pointer)
/// \return true if successful, false if location is invalid
bool SourceBuffer_getLogicalLineInfoForLoc(
    SourceBuffer *sb,
    SMLoc loc,
    size_t *outLogicalLine,
    const char **outFilename);

/// Get StringRef to the contents of a physical line.
/// The returned StringRef excludes the trailing newline character.
///
/// \param sb The SourceBuffer
/// \param physicalLine Physical line number (0-based)
/// \return StringRef to line contents, or empty StringRef if invalid
StringRef SourceBuffer_getPhysicalLineContents(SourceBuffer *sb, size_t physicalLine);

/// Get StringRef to the line containing the given location.
/// The returned StringRef excludes the trailing newline character.
///
/// \param sb The SourceBuffer
/// \param loc Source location to query
/// \return StringRef to line contents, or empty StringRef if invalid
StringRef SourceBuffer_getLineContentsForLoc(SourceBuffer *sb, SMLoc loc);

/// Get the column number (0-based) of a location within its line.
/// Returns SIZE_MAX if location is invalid.
///
/// \param sb The SourceBuffer
/// \param loc Source location to query
/// \return Column number (0-based) or SIZE_MAX if invalid
size_t SourceBuffer_getColumnNumber(SourceBuffer *sb, SMLoc loc);

#endif // SOURCE_BUFFER_H