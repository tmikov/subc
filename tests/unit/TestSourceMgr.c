/// \file TestSourceMgr.c
/// Implementation of the SourceMgr wrapper for unit tests.

#include "TestSourceMgr.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Append a copy of a diagnostic to the TestSourceMgr's list.
///
/// \param tsm The TestSourceMgr
/// \param kind The diagnostic kind
/// \param warningId The warning ID
/// \param message The message (copied)
/// \param loc The location (may be NULL)
/// \param range The range, or {NULL, NULL}
static void captureOne(
    TestSourceMgr *tsm,
    DiagnosticKind kind,
    WarningID warningId,
    const char *message,
    SMLoc loc,
    SMRange range) {
  CapturedDiagnostic *diag = xmalloc(sizeof(CapturedDiagnostic));
  diag->kind = kind;
  diag->warningId = warningId;
  diag->message = xstrdup(message);
  diag->primaryLoc = loc;
  diag->primaryRange = range;
  diag->line = 0;
  diag->column = 0;

  SourceBufferLineInfo lineInfo;
  if (SourceMgr_getLineInfo(&tsm->sm, loc, &lineInfo)) {
    size_t offset = (size_t)(loc - lineInfo.lineContents.data);
    if (offset > lineInfo.lineContents.length)
      offset = lineInfo.lineContents.length;
    diag->line = lineInfo.logicalLineNo;
    diag->column = offset + 1;
  }

  CapturedDiagnosticVector_pushBack(&tsm->diagnostics, diag);
}

/// Diagnostic handler that appends a copy of each diagnostic to the TestSourceMgr's list,
/// followed by each of its secondary locations as a note (as the default rendering shows them).
///
/// \param info The diagnostic
/// \param context The TestSourceMgr
static void captureDiagnostic(const DiagnosticInfo *info, void *context) {
  TestSourceMgr *tsm = (TestSourceMgr *)context;

  captureOne(tsm, info->kind, info->warningId, info->message, info->primaryLoc, info->primaryRange);
  for (unsigned int i = 0; i < info->secondaryCount; ++i) {
    const SecondaryLoc *sec = &info->secondaryLocs[i];
    captureOne(tsm, DIAG_KIND_NOTE, WARN_NONE, sec->message, sec->loc, (SMRange){NULL, NULL});
  }
}

/// Free all captured diagnostics and empty the list.
///
/// \param tsm The TestSourceMgr
static void freeDiagnostics(TestSourceMgr *tsm) {
  size_t count = CapturedDiagnosticVector_size(&tsm->diagnostics);
  for (size_t i = 0; i < count; ++i) {
    CapturedDiagnostic *diag = CapturedDiagnosticVector_at(&tsm->diagnostics, i);
    free(diag->message);
    free(diag);
  }
  CapturedDiagnosticVector_clear(&tsm->diagnostics);
}

/// Check whether a captured diagnostic matches all the given criteria.
///
/// \param diag The diagnostic
/// \param anyKind If true, \p kind is ignored
/// \param kind The kind to match; DIAG_KIND_ERROR matches fatal errors too
/// \param line The line to match, or 0 for any location
/// \param column The column to match (ignored if \p line is 0)
/// \param substring A substring the message must contain, or NULL
/// \return true if \p diag matches
static bool matches(
    const CapturedDiagnostic *diag,
    bool anyKind,
    DiagnosticKind kind,
    size_t line,
    size_t column,
    const char *substring) {
  if (!anyKind && diag->kind != kind && !(kind == DIAG_KIND_ERROR && diag->kind == DIAG_KIND_FATAL))
    return false;
  if (line != 0 && (diag->line != line || diag->column != column))
    return false;
  return substring == NULL || strstr(diag->message, substring) != NULL;
}

/// Find the first captured diagnostic matching all the given criteria.
///
/// \param tsm The TestSourceMgr
/// \param anyKind, kind, line, column, substring The criteria, as in matches()
/// \return the first matching diagnostic, or NULL if there is none
static CapturedDiagnostic *findFirst(
    TestSourceMgr *tsm,
    bool anyKind,
    DiagnosticKind kind,
    size_t line,
    size_t column,
    const char *substring) {
  assert(tsm != NULL && "tsm cannot be NULL");

  size_t size = CapturedDiagnosticVector_size(&tsm->diagnostics);
  for (size_t i = 0; i < size; ++i) {
    CapturedDiagnostic *diag = CapturedDiagnosticVector_at(&tsm->diagnostics, i);
    if (matches(diag, anyKind, kind, line, column, substring))
      return diag;
  }
  return NULL;
}

/// Count the captured diagnostics of a kind.
///
/// \param tsm The TestSourceMgr
/// \param kind The kind; DIAG_KIND_ERROR includes fatal errors
/// \return the number of captured diagnostics of \p kind
static unsigned int countKind(TestSourceMgr *tsm, DiagnosticKind kind) {
  assert(tsm != NULL && "tsm cannot be NULL");

  unsigned int count = 0;
  size_t size = CapturedDiagnosticVector_size(&tsm->diagnostics);
  for (size_t i = 0; i < size; ++i)
    count += matches(CapturedDiagnosticVector_at(&tsm->diagnostics, i), false, kind, 0, 0, NULL);
  return count;
}

void TestSourceMgr_init(TestSourceMgr *tsm) {
  assert(tsm != NULL && "tsm cannot be NULL");

  BumpAlloc_init(&tsm->alloc, 4096, 65536, 16384);
  StringTable_init(&tsm->st, &tsm->alloc);
  SourceMgr_init(&tsm->sm);
  CapturedDiagnosticVector_init(&tsm->diagnostics);
  SourceMgr_setDiagnosticHandler(&tsm->sm, captureDiagnostic, tsm);
  tsm->testBuffer = NULL;
  tsm->testBufferId = INVALID_BUFFER_ID;
}

void TestSourceMgr_done(TestSourceMgr *tsm) {
  assert(tsm != NULL && "tsm cannot be NULL");

  freeDiagnostics(tsm);
  CapturedDiagnosticVector_done(&tsm->diagnostics);
  SourceMgr_done(&tsm->sm);
  StringTable_done(&tsm->st);
  BumpAlloc_done(&tsm->alloc);
  tsm->testBuffer = NULL;
  tsm->testBufferId = INVALID_BUFFER_ID;
}

void TestSourceMgr_setSource(TestSourceMgr *tsm, const char *source, const char *filename) {
  assert(tsm != NULL && "tsm cannot be NULL");
  assert(source != NULL && "source cannot be NULL");

  if (!filename)
    filename = "test.c";

  size_t len = strlen(source);
  char *data = xmalloc(len + 1);
  memcpy(data, source, len + 1);
  BufferZ bufferZ;
  BufferZ_init(&bufferZ, data, data + len, BufferZ_standardMallocDestructor, NULL);

  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      sb, &bufferZ, StringTable_getString(&tsm->st, StringRef_fromCString(filename)), NULL);
  tsm->testBufferId = SourceMgr_addBuffer(&tsm->sm, sb);
  tsm->testBuffer = sb;
}

SMRange TestSourceMgr_getSourceRange(TestSourceMgr *tsm) {
  assert(tsm != NULL && "tsm cannot be NULL");
  assert(tsm->testBuffer != NULL && "No test buffer set");

  const BufferZ *bufferZ = &tsm->testBuffer->buffer;
  return (SMRange){BufferZ_getStart(bufferZ), BufferZ_getEnd(bufferZ)};
}

bool TestSourceMgr_hasErrors(TestSourceMgr *tsm) {
  return countKind(tsm, DIAG_KIND_ERROR) != 0;
}

bool TestSourceMgr_hasExactlyNErrors(TestSourceMgr *tsm, unsigned int n) {
  return countKind(tsm, DIAG_KIND_ERROR) == n;
}

bool TestSourceMgr_hasWarnings(TestSourceMgr *tsm) {
  return countKind(tsm, DIAG_KIND_WARNING) != 0;
}

bool TestSourceMgr_hasExactlyNWarnings(TestSourceMgr *tsm, unsigned int n) {
  return countKind(tsm, DIAG_KIND_WARNING) == n;
}

unsigned int TestSourceMgr_getDiagnosticCount(TestSourceMgr *tsm) {
  assert(tsm != NULL && "tsm cannot be NULL");
  return (unsigned int)CapturedDiagnosticVector_size(&tsm->diagnostics);
}

bool TestSourceMgr_hasErrorContaining(TestSourceMgr *tsm, const char *substring) {
  assert(substring != NULL && "substring cannot be NULL");
  return findFirst(tsm, false, DIAG_KIND_ERROR, 0, 0, substring) != NULL;
}

bool TestSourceMgr_hasWarningContaining(TestSourceMgr *tsm, const char *substring) {
  assert(substring != NULL && "substring cannot be NULL");
  return findFirst(tsm, false, DIAG_KIND_WARNING, 0, 0, substring) != NULL;
}

bool TestSourceMgr_hasDiagnosticContaining(TestSourceMgr *tsm, const char *substring) {
  assert(substring != NULL && "substring cannot be NULL");
  return findFirst(tsm, true, DIAG_KIND_ERROR, 0, 0, substring) != NULL;
}

bool TestSourceMgr_hasErrorAt(
    TestSourceMgr *tsm,
    size_t line,
    size_t column,
    const char *expectedMsg) {
  assert(line != 0 && column != 0 && "line and column are 1-based");
  return findFirst(tsm, false, DIAG_KIND_ERROR, line, column, expectedMsg) != NULL;
}

bool TestSourceMgr_hasWarningAt(
    TestSourceMgr *tsm,
    size_t line,
    size_t column,
    const char *expectedMsg) {
  assert(line != 0 && column != 0 && "line and column are 1-based");
  return findFirst(tsm, false, DIAG_KIND_WARNING, line, column, expectedMsg) != NULL;
}

CapturedDiagnostic *TestSourceMgr_getDiagnostic(TestSourceMgr *tsm, unsigned int index) {
  assert(tsm != NULL && "tsm cannot be NULL");

  if (index >= CapturedDiagnosticVector_size(&tsm->diagnostics))
    return NULL;
  return CapturedDiagnosticVector_at(&tsm->diagnostics, index);
}

CapturedDiagnostic *TestSourceMgr_getFirstError(TestSourceMgr *tsm) {
  return findFirst(tsm, false, DIAG_KIND_ERROR, 0, 0, NULL);
}

CapturedDiagnostic *TestSourceMgr_getFirstWarning(TestSourceMgr *tsm) {
  return findFirst(tsm, false, DIAG_KIND_WARNING, 0, 0, NULL);
}

void TestSourceMgr_clearDiagnostics(TestSourceMgr *tsm) {
  assert(tsm != NULL && "tsm cannot be NULL");
  freeDiagnostics(tsm);
}

void TestSourceMgr_dumpDiagnostics(TestSourceMgr *tsm) {
  assert(tsm != NULL && "tsm cannot be NULL");

  size_t count = CapturedDiagnosticVector_size(&tsm->diagnostics);
  fprintf(stderr, "=== Captured Diagnostics (%zu) ===\n", count);
  for (size_t i = 0; i < count; ++i) {
    CapturedDiagnostic *diag = CapturedDiagnosticVector_at(&tsm->diagnostics, i);
    const char *kindStr = "???";
    switch (diag->kind) {
    case DIAG_KIND_ERROR:
      kindStr = "ERROR";
      break;
    case DIAG_KIND_WARNING:
      kindStr = "WARNING";
      break;
    case DIAG_KIND_NOTE:
      kindStr = "NOTE";
      break;
    case DIAG_KIND_FATAL:
      kindStr = "FATAL";
      break;
    }
    fprintf(
        stderr, "[%zu] %s at %zu:%zu: %s\n", i, kindStr, diag->line, diag->column, diag->message);
  }
  fprintf(stderr, "=================================\n");
}
