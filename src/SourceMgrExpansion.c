/// \file SourceMgrExpansion.c
/// Resolution of locations in macro expansion buffers: the spelling, file and expansion locations
/// of a location, the end of its outermost invocation, the spelling of a range and the order of
/// locations. Each function is a loop over the records of the buffers
/// (SourceBuffer_getExpansionInfo()); none recurses. Also the delivery of a diagnostic with its
/// locations resolved and its "expanded from macro" and "expanded from here" notes.

#include "SourceMgr.h"
#include "SourceMgrInternal.h"

#include "StringBuffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>

/// Which origin a resolution follows from a location in an expansion.
typedef enum ResolveKind {
  /// Always the origin.
  RESOLVE_SPELLING,
  /// The origin of an argument token, the invocation location of any other.
  RESOLVE_FILE,
  /// Always the invocation location.
  RESOLVE_EXPANSION,
} ResolveKind;

/// \return the buffer containing \p loc, or NULL if none does.
static SourceBuffer *findBuffer(const SourceMgr *sm, SMLoc loc) {
  BufferID id = SourceMgr_findBufferContainingLoc(sm, loc);
  return id == INVALID_BUFFER_ID ? NULL : SourceMgr_getBuffer(sm, id);
}

/// Resolve \p loc as \p kind says, until it is not in an expansion buffer. Each step looks up one
/// buffer.
///
/// \param sb The buffer that contains \p loc, or NULL if none does (found by the caller).
/// \param buffer If not NULL, receives the buffer that contains the result, or NULL if none does.
/// \param lastInvoked If not NULL, receives the macro name of the last expansion whose invocation
///   location was followed, or NULL if none was.
static SMLoc resolveFrom(
    const SourceMgr *sm,
    SMLoc loc,
    SourceBuffer *sb,
    ResolveKind kind,
    SourceBuffer **buffer,
    UniqString **lastInvoked) {
  if (lastInvoked)
    *lastInvoked = NULL;
  for (;;) {
    SourceExpansionInfo info;
    if (!sb || !SourceBuffer_getExpansionInfo(sb, loc, &info)) {
      if (buffer)
        *buffer = sb;
      return loc;
    }
    bool useOrigin = kind == RESOLVE_SPELLING || (kind == RESOLVE_FILE && info.isArgument);
    if (!useOrigin && lastInvoked)
      *lastInvoked = info.macroName;
    loc = useOrigin ? info.originLoc : info.invocationLoc;
    sb = findBuffer(sm, loc);
  }
}

/// Like resolveFrom(), looking up the buffer of \p loc itself.
static SMLoc resolve(
    const SourceMgr *sm,
    SMLoc loc,
    ResolveKind kind,
    SourceBuffer **buffer,
    UniqString **lastInvoked) {
  return resolveFrom(sm, loc, findBuffer(sm, loc), kind, buffer, lastInvoked);
}

bool SourceMgr_getExpansionInfo(const SourceMgr *sm, SMLoc loc, SourceExpansionInfo *info) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(info != NULL && "info cannot be NULL");
  SourceBuffer *sb = findBuffer(sm, loc);
  return sb && SourceBuffer_getExpansionInfo(sb, loc, info);
}

SMLoc SourceMgr_getOperatorLoc(const SourceMgr *sm, SMLoc loc) {
  assert(sm != NULL && "sm cannot be NULL");
  SourceBuffer *sb = findBuffer(sm, loc);
  return sb ? SourceBuffer_getOperatorLoc(sb, loc) : NULL;
}

SMLoc SourceMgr_getSpellingLoc(const SourceMgr *sm, SMLoc loc) {
  assert(sm != NULL && "sm cannot be NULL");
  return resolve(sm, loc, RESOLVE_SPELLING, NULL, NULL);
}

SMLoc SourceMgr_getFileLoc(const SourceMgr *sm, SMLoc loc) {
  assert(sm != NULL && "sm cannot be NULL");
  return resolve(sm, loc, RESOLVE_FILE, NULL, NULL);
}

SMLoc SourceMgr_getExpansionLoc(const SourceMgr *sm, SMLoc loc) {
  assert(sm != NULL && "sm cannot be NULL");
  return resolve(sm, loc, RESOLVE_EXPANSION, NULL, NULL);
}

SMLoc SourceMgr_getExpansionLocAndBuffer(const SourceMgr *sm, SMLoc loc, SourceBuffer **buffer) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(buffer != NULL && "buffer cannot be NULL");
  // The common case of a location that is not in an expansion buffer, without a call per step.
  SourceBuffer *sb = findBuffer(sm, loc);
  if (!sb || !SourceBuffer_hasExpansions(sb)) {
    *buffer = sb;
    return loc;
  }
  return resolveFrom(sm, loc, sb, RESOLVE_EXPANSION, buffer, NULL);
}

SMLoc SourceMgr_getExpansionEndLoc(const SourceMgr *sm, SMLoc loc) {
  assert(sm != NULL && "sm cannot be NULL");
  for (;;) {
    SourceBuffer *sb = findBuffer(sm, loc);
    SMLoc end = sb ? SourceBuffer_getExpansionEnd(sb, loc) : NULL;
    if (!end)
      return loc;
    loc = end;
  }
}

SMLoc SourceMgr_getLocAfterToken(const SourceMgr *sm, SMLoc end) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(end != NULL && "end cannot be NULL");
  for (;;) {
    // In the token: what follows it may be of another expansion.
    SMLoc loc = end - 1;
    SourceBuffer *sb = findBuffer(sm, loc);
    SourceExpansionInfo info;
    if (!sb || !SourceBuffer_getExpansionInfo(sb, loc, &info))
      return end;
    for (SMLoc rest = end; rest < info.line.end; ++rest) {
      if (*rest != ' ')
        return NULL;
    }
    // The last token of the invocation: its `)`, or its name.
    end = SourceBuffer_getExpansionEnd(sb, loc);
    if (*end == ')') {
      ++end;
    } else {
      while ((*end >= 'a' && *end <= 'z') || (*end >= 'A' && *end <= 'Z') ||
             (*end >= '0' && *end <= '9') || *end == '_' || (unsigned char)*end >= 0x80)
        ++end;
    }
  }
}

SMRange SourceMgr_getSpellingRange(const SourceMgr *sm, SMRange range) {
  assert(sm != NULL && "sm cannot be NULL");
  if (!range.start || !range.end)
    return (SMRange){NULL, NULL};

  SMLoc start = SourceMgr_getSpellingLoc(sm, range.start);
  // The last byte of a range that is not empty is resolved, and the end is one past its spelling.
  SMLoc end = range.end == range.start ? SourceMgr_getSpellingLoc(sm, range.end)
                                       : SourceMgr_getSpellingLoc(sm, range.end - 1) + 1;
  if (findBuffer(sm, start) != findBuffer(sm, end) || (uintptr_t)end < (uintptr_t)start)
    return (SMRange){NULL, NULL};
  return (SMRange){start, end};
}

SourceOrder SourceMgr_getOrder(const SourceMgr *sm, SMLoc loc) {
  assert(sm != NULL && "sm cannot be NULL");
  BufferID id = SourceMgr_findBufferContainingLoc(sm, loc);
  assert(id != INVALID_BUFFER_ID && "a location in a buffer");
  const SourceBuffer *sb = SourceMgr_getBuffer(sm, id);
  SourceBufferLineInfo line;
  SourceBuffer_getLineInfo(sb, loc, &line);
  SourceExpansionInfo info;
  bool inExpansion = SourceBuffer_getExpansionInfo(sb, loc, &info);
  for (; SourceBuffer_getBaseBuffer(sb); sb = SourceMgr_getBuffer(sm, id))
    id = SourceMgr_findBufferContainingLoc(sm, SourceBuffer_getBaseLocation(sb));
  return (SourceOrder){
      .inExpansion = inExpansion,
      .buffer = id,
      .line = line.physicalLineNo,
      .isArgument = inExpansion && info.isArgument,
      .column = (size_t)(loc - line.lineContents.data),
  };
}

int SourceOrder_compare(const SourceOrder *a, const SourceOrder *b) {
  if (a->inExpansion != b->inExpansion)
    return a->inExpansion ? 1 : -1;
  if (a->buffer != b->buffer)
    return a->buffer < b->buffer ? -1 : 1;
  if (a->line != b->line)
    return a->line < b->line ? -1 : 1;
  if (a->isArgument != b->isArgument)
    return a->isArgument ? 1 : -1;
  return a->column < b->column ? -1 : a->column > b->column;
}

/// An "expanded from macro" or "expanded from here" note found by collectNotes().
typedef struct ExpansionNote {
  /// The macro of the expansion (borrowed), or NULL for an "expanded from here" note.
  UniqString *macroName;
  /// Where the note is: the spelling location of the token in the expansion, or the location of
  /// the operator that made the token.
  SMLoc loc;
  /// Whether the note is for the token of the diagnostic itself, and carries its range.
  bool withRange;
} ExpansionNote;

/// The growing array of notes of collectNotes().
typedef struct ExpansionNoteList {
  /// The notes (heap-allocated), or NULL if there are none.
  ExpansionNote *data;
  /// The number of notes.
  size_t count;
  /// The number of notes \c data has room for.
  size_t capacity;
} ExpansionNoteList;

/// Append a note to \p list.
///
/// \param list The list.
/// \param macroName The name of the macro, or NULL for an "expanded from here" note.
/// \param loc The location of the note.
/// \param withRange Whether the note highlights the range of the token at \p loc.
static void addNote(ExpansionNoteList *list, UniqString *macroName, SMLoc loc, bool withRange) {
  if (list->count == list->capacity) {
    list->capacity = list->capacity ? list->capacity * 2 : 8;
    list->data = xreallocArray(list->data, list->capacity, sizeof(ExpansionNote));
  }
  list->data[list->count++] = (ExpansionNote){macroName, loc, withRange};
}

/// \return whether \p loc is in an expansion (see SourceMgr_getExpansionInfo()).
static bool isInExpansion(const SourceMgr *sm, SMLoc loc) {
  SourceExpansionInfo info;
  return SourceMgr_getExpansionInfo(sm, loc, &info);
}

/// \return whether a location or an end of a range of \p info is in an expansion buffer.
static bool needsResolution(const SourceMgr *sm, const DiagnosticInfo *info) {
  if (isInExpansion(sm, info->primaryLoc) || isInExpansion(sm, info->primaryRange.start) ||
      isInExpansion(sm, info->primaryRange.end))
    return true;
  for (unsigned int i = 0; i < info->secondaryCount; ++i) {
    if (isInExpansion(sm, info->secondaryLocs[i].loc))
      return true;
  }
  return false;
}

/// \return the operator location of the line that contains \p loc (see
///   SourceMgr_getOperatorLoc()), or NULL; \p lineStart receives the start of that line, or NULL
///   if \p loc is in no buffer.
static SMLoc getOperatorLocAndLine(const SourceMgr *sm, SMLoc loc, SMLoc *lineStart) {
  SourceBuffer *sb = findBuffer(sm, loc);
  if (!sb) {
    *lineStart = NULL;
    return NULL;
  }
  *lineStart = SourceBuffer_getPhysicalLineStart(sb, SourceBuffer_getPhysicalLineNumber(sb, loc));
  return SourceBuffer_getOperatorLoc(sb, loc);
}

/// Find the expansion notes of a diagnostic at \p loc: from a body token a note for
/// its expansion, at the token's spelling, then on to the invocation; from an argument token on to
/// its origin if that is in an expansion, and otherwise to the invocation, without a note. A body
/// token spelled on a line made by an operator (see SourceMgr_getOperatorLoc()) gets two notes
/// instead: "expanded from here" at its spelling, and the note for its expansion at the operator,
/// without a range. A body token spelled on a line that is its own operator location (the text of
/// a predefined macro) gets only the note "expanded from here" at its spelling. The note at the
/// spelling of the first token that gets one carries the range unless an invocation was reached
/// before it.
///
/// \param notes Receives the notes in the order they were found (the caller frees the array), or
///   NULL if there are none
/// \return the number of notes
static size_t collectNotes(const SourceMgr *sm, SMLoc loc, ExpansionNote **notes) {
  ExpansionNoteList list = {NULL, 0, 0};
  bool invoked = false;
  SourceExpansionInfo info;
  while (SourceMgr_getExpansionInfo(sm, loc, &info)) {
    if (info.isArgument) {
      if (isInExpansion(sm, info.originLoc)) {
        loc = info.originLoc;
        continue;
      }
    } else {
      SMLoc spelling = SourceMgr_getSpellingLoc(sm, loc);
      bool withRange = list.count == 0 && !invoked;
      SMLoc lineStart;
      SMLoc operatorLoc = getOperatorLocAndLine(sm, spelling, &lineStart);
      if (operatorLoc && operatorLoc == lineStart) {
        // A text that stands for nothing written anywhere: no note for the macro.
        addNote(&list, NULL, spelling, withRange);
      } else if (operatorLoc) {
        // The notes are delivered in reverse: the one at the operator comes first.
        addNote(&list, NULL, spelling, withRange);
        addNote(&list, info.macroName, operatorLoc, false);
      } else {
        addNote(&list, info.macroName, spelling, withRange);
      }
    }
    loc = info.invocationLoc;
    invoked = true;
  }
  *notes = list.data;
  return list.count;
}

void SourceMgr_deliverResolved(SourceMgr *sm, const DiagnosticInfo *info) {
  assert(sm != NULL && "sm cannot be NULL");
  assert(info != NULL && "info cannot be NULL");
  if (!needsResolution(sm, info)) {
    SourceMgr_deliver(sm, info);
    return;
  }

  DiagnosticInfo resolved = *info;
  UniqString *macroName;
  resolved.primaryLoc = resolve(sm, info->primaryLoc, RESOLVE_FILE, NULL, &macroName);
  SMRange spellingRange = SourceMgr_getSpellingRange(sm, info->primaryRange);
  if (resolved.primaryLoc == SourceMgr_getSpellingLoc(sm, info->primaryLoc)) {
    resolved.primaryRange = spellingRange;
  } else {
    // The file location differs from the spelling, so an invocation was followed: the first
    // line is at the name of that macro.
    assert(macroName != NULL && "an invocation was followed");
    resolved.primaryRange =
        (SMRange){resolved.primaryLoc, resolved.primaryLoc + macroName->str.length};
  }
  for (unsigned int i = 0; i < resolved.secondaryCount; ++i)
    resolved.secondaryLocs[i].loc = SourceMgr_getFileLoc(sm, info->secondaryLocs[i].loc);
  SourceMgr_deliver(sm, &resolved);

  ExpansionNote *notes;
  size_t count = collectNotes(sm, info->primaryLoc, &notes);
  // With more notes than the limit, the first half and the last half of the limit are delivered.
  size_t limit = sm->diagnosticOptions_.macroBacktraceLimit;
  size_t skipFrom = count, skipTo = count;
  if (limit != 0 && count > limit) {
    skipFrom = limit / 2;
    skipTo = count - (limit - limit / 2);
  }

  StringBuffer message;
  StringBuffer_init(&message);
  // The notes are delivered from the outermost expansion in. A handler may report a diagnostic
  // from inside a delivery and reach the diagnostic limit: from then on every note is dropped.
  // (The skipping note is always followed by a skipped note, so the loop test comes after it too.)
  for (size_t i = 0; i < count && !sm->diagnosticLimitReached_; ++i) {
    if (i == skipFrom) {
      StringBuffer_sprintf(
          &message, "(skipping %u macro expansions)", (unsigned)(skipTo - skipFrom));
      SourceMgr_deliver(sm, &(DiagnosticInfo){.kind = DIAG_KIND_NOTE, .message = message.data});
    }
    if (i >= skipFrom && i < skipTo)
      continue;
    const ExpansionNote *note = &notes[count - 1 - i];
    if (note->macroName)
      StringBuffer_sprintf(&message, "expanded from macro '%s'", note->macroName->data);
    else
      StringBuffer_sprintf(&message, "expanded from here");
    SourceMgr_deliver(
        sm,
        &(DiagnosticInfo){
            .kind = DIAG_KIND_NOTE,
            .message = message.data,
            .primaryLoc = note->loc,
            .primaryRange = note->withRange ? spellingRange : (SMRange){NULL, NULL}});
  }
  StringBuffer_done(&message);
  free(notes);
}
