# SourceMgr Design

SourceMgr manages all SourceBuffers and provides centralized diagnostic reporting for the compiler.

## Overview

SourceMgr serves as the central hub for:
1. Managing all source buffers in the compilation unit
2. Mapping source locations (SMLoc) to their containing buffers
3. Providing a unified diagnostic reporting system with error/warning/note support
4. Tracking diagnostic counts and controlling warning behavior

## Detailed Design

### Core Components

#### SMRange - Source Range
```c
/// Range of source locations (inclusive start, exclusive end)
typedef struct SMRange {
  SMLoc start;
  SMLoc end;
} SMRange;
```

#### Buffer Management

```c
/// Buffer identifier type
typedef unsigned int BufferID;

/// Invalid buffer ID constant
#define INVALID_BUFFER_ID UINT_MAX
```

SourceMgr will maintain:
- A TypedPtrVector of SourceBuffer pointers, where the vector index serves as the buffer ID
- A sorted auxiliary array of SourceBuffer pointers for efficient SMLoc lookup
- The main source file ID (typically 0) for primary diagnostics

```c
// In SourceBuffer struct, add:
struct SourceBuffer {
  // ... existing fields ...

  /// Unique identifier assigned by SourceMgr
  BufferID id;

  /// Optional display name for diagnostics (e.g., "<stdin>", "<built-in>")
  const char *displayName;
};
```

#### Diagnostic System

##### Diagnostic Kinds
```c
typedef enum DiagnosticKind {
  DIAG_KIND_ERROR,      // Hard errors that prevent compilation
  DIAG_KIND_WARNING,    // Warnings that may indicate problems
  DIAG_KIND_NOTE,       // Additional information for errors/warnings
  DIAG_KIND_FATAL      // Fatal errors that immediately terminate compilation
} DiagnosticKind;
```

##### Warning Control
```c
typedef enum WarningID {
  WARN_NONE = 0,              // Ad-hoc warnings without specific ID
  WARN_UNUSED_VARIABLE,       // Unused variable warning
  WARN_IMPLICIT_CONVERSION,   // Implicit type conversion
  WARN_MISSING_PROTOTYPE,     // Function without prototype
  // ... more warning types ...
  WARN_COUNT                  // Total number of warning IDs
} WarningID;

typedef enum WarningState {
  WARN_STATE_DEFAULT,    // Use default behavior
  WARN_STATE_ENABLED,    // Force enabled
  WARN_STATE_DISABLED,   // Force disabled
  WARN_STATE_ERROR      // Treat as error
} WarningState;
```

##### Diagnostic Information Structure
```c
/// Complete diagnostic information (location-independent)
typedef struct DiagnosticInfo {
  DiagnosticKind kind;
  WarningID warningId;        // WARN_NONE for errors/notes/ad-hoc warnings
  const char *message;         // Primary diagnostic message

  // Primary location information
  SMLoc primaryLoc;            // May be NULL for general diagnostics
  SMRange primaryRange;        // Optional range highlight

  // Secondary locations (e.g., "previous declaration was here")
  struct {
    SMLoc loc;
    const char *message;
  } secondaryLocs[3];          // Fixed array for simplicity
  unsigned int secondaryCount;

  // Associated notes (only for errors/warnings)
  struct DiagnosticInfo *notes[5];  // Fixed array
  unsigned int noteCount;
} DiagnosticInfo;
```

##### Diagnostic Handler
```c
/// Custom diagnostic handler function type
typedef void (*DiagnosticHandler)(const DiagnosticInfo *info, void *context);

/// Diagnostic presentation options
typedef struct DiagnosticOptions {
  bool showColors;             // Use ANSI colors in output
  bool showCarets;             // Show ^ and ~~~ indicators
  bool showLineNumbers;        // Include line:column info
  bool showSourceLine;         // Display the source line
  unsigned int contextLines;   // Number of context lines (0 = disabled)
  unsigned int tabWidth;       // Tab expansion width (usually 8)
} DiagnosticOptions;
```

### API Design

#### Initialization and Buffer Management
```c
/// Initialize SourceMgr
void SourceMgr_init(SourceMgr *sm);

/// Clean up SourceMgr and all owned buffers
void SourceMgr_done(SourceMgr *sm);

/// Add an existing source buffer (takes ownership)
/// The buffer must have been allocated with malloc/xmalloc
/// Returns the assigned buffer ID
BufferID SourceMgr_addBuffer(
    SourceMgr *sm,
    SourceBuffer *buffer,
    const char *displayName);

/// Get buffer by ID
SourceBuffer *SourceMgr_getBuffer(SourceMgr *sm, BufferID id);

/// Find buffer ID containing the given SMLoc
/// Returns INVALID_BUFFER_ID if not found
BufferID SourceMgr_findBufferContainingLoc(SourceMgr *sm, SMLoc loc);
```

#### Warning Control
```c
/// Set warning state for a specific warning
void SourceMgr_setWarningState(SourceMgr *sm, WarningID id, WarningState state);

/// Set state for all warnings
void SourceMgr_setAllWarningsState(SourceMgr *sm, WarningState state);

/// Check if a warning should be reported
bool SourceMgr_shouldReportWarning(SourceMgr *sm, WarningID id);
```

#### Diagnostic Reporting
```c
/// Report a diagnostic with full information
void SourceMgr_reportDiagnostic(SourceMgr *sm, const DiagnosticInfo *info);

/// Convenience functions for common cases
void SourceMgr_reportError(SourceMgr *sm, SMLoc loc, const char *format, ...);
void SourceMgr_reportWarning(SourceMgr *sm, SMLoc loc, WarningID id, const char *format, ...);
void SourceMgr_reportNote(SourceMgr *sm, SMLoc loc, const char *format, ...);
void SourceMgr_reportFatal(SourceMgr *sm, SMLoc loc, const char *format, ...);

/// Report error/warning with range highlighting
void SourceMgr_reportErrorWithRange(SourceMgr *sm, SMRange range, const char *format, ...);
void SourceMgr_reportWarningWithRange(SourceMgr *sm, SMRange range, WarningID id, const char *format, ...);

/// Set custom diagnostic handler (NULL for default terminal output)
void SourceMgr_setDiagnosticHandler(SourceMgr *sm, DiagnosticHandler handler, void *context);

/// Configure diagnostic presentation
void SourceMgr_setDiagnosticOptions(SourceMgr *sm, const DiagnosticOptions *options);
```

#### Statistics
```c
/// Get diagnostic counts
unsigned int SourceMgr_getErrorCount(SourceMgr *sm);
unsigned int SourceMgr_getWarningCount(SourceMgr *sm);
bool SourceMgr_hasErrors(SourceMgr *sm);
```

### Default Terminal Handler Implementation

The default handler should:

1. **Color Coding** (when connected to TTY):
   - Errors: Red
   - Warnings: Yellow/Orange (using red + green)
   - Notes: Green
   - Fatal: Bold Red
   - Source locations: Bold

2. **Source Line Display**:
   - Show the physical line content
   - If logical != physical, show both: `foo.c:10:5: (physical line 25)`
   - Handle tab expansion
   - Center long lines around the error column

3. **Caret Indicators**:
   ```
   test.c:10:5: error: undefined variable 'x'
       int y = x + 1;
               ^
   ```

   For ranges:
   ```
   test.c:10:5: warning: implicit conversion
       int y = 3.14159;
               ~~~~~~~
   ```

4. **Line Centering Algorithm**:
   - Get terminal width from Terminal module
   - If source line fits, display it entirely
   - Otherwise, center around the primary location column:
     - Calculate visible window: `[col - width/2, col + width/2]`
     - Adjust for line boundaries
     - Show ellipsis (...) for truncated parts
   - Account for line number prefix width

5. **Multi-line Context** (when enabled):
   - Show N lines before/after the error line
   - Maintain consistent line number column width
   - Dim context lines (if colors enabled)

### Implementation Details

#### Buffer Lookup Optimization

The sorted auxiliary array will directly contain SourceBuffer pointers:
- Sort by buffer start address (BufferZ_getStart())
- Use binary search (via Algo module) with a custom comparator
- This avoids the need for a separate lookup structure

```c
// Comparator for binary search
static int compareBufferByAddr(const void *key, const void *elem, void *context) {
  SMLoc loc = (SMLoc)key;
  SourceBuffer *buffer = *(SourceBuffer **)elem;
  const char *start = BufferZ_getStart(&buffer->buffer);
  const char *end = BufferZ_getEnd(&buffer->buffer);

  if (loc < start) return -1;
  if (loc >= end) return 1;
  return 0;  // loc is within this buffer
}
```

#### Memory Management

- SourceMgr owns all SourceBuffers and frees them on destruction
- Diagnostic messages are not owned (assumed to be string literals or externally managed)
- Use BumpAlloc for temporary string formatting during diagnostic output

#### Thread Safety

The current design assumes single-threaded use. If multi-threading is needed later:
- Buffer registration must be synchronized
- Diagnostic reporting may need per-thread collectors
- Statistics would need atomic operations

## Integration Example

```c
SourceMgr sm;
SourceMgr_init(&sm);

// Create and add main source file
BufferZ bufferZ;
BufferZ_create(&bufferZ, buffer, bufferEnd, NULL, NULL);

SourceBuffer *mainBuffer = xmalloc(sizeof(SourceBuffer));
SourceBuffer_init(mainBuffer, &bufferZ, NULL);

BufferID mainId = SourceMgr_addBuffer(&sm, mainBuffer, "main.c");

// Configure warnings
SourceMgr_setWarningState(&sm, WARN_UNUSED_VARIABLE, WARN_STATE_ERROR);

// Report diagnostics during compilation
SMLoc errorLoc = /* location in buffer */;
SourceMgr_reportError(&sm, errorLoc, "undefined variable '%s'", varName);

// Check if compilation should continue
if (SourceMgr_getErrorCount(&sm) > 0) {
    // Handle compilation failure
}

SourceMgr_done(&sm);
```

## Future Extensions

1. **Diagnostic Suppression**: Per-line warning suppression via comments
2. **Fix-it Hints**: Suggested code corrections
3. **Diagnostic Serialization**: JSON output for IDEs
4. **Macro Expansion Stack**: Show expansion history for macro-related errors
5. **Column Range Tracking**: More precise multi-column error ranges
6. **Unicode Support**: Proper column calculation for UTF-8 sources

