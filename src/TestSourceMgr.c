/// \file TestSourceMgr.c
/// Implementation of testing utilities for SourceMgr-based unit tests.

#include "TestSourceMgr.h"

#include "FileReader.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Custom diagnostic handler for capturing diagnostics during tests.
static void testDiagnosticHandler(const DiagnosticInfo *info, void *context) {
  assert(info != NULL && "info cannot be NULL");
  assert(context != NULL && "context cannot be NULL");

  TestDiagnosticCapture *capture = (TestDiagnosticCapture *)context;

  // Create a captured diagnostic
  CapturedDiagnostic *diag = xmalloc(sizeof(CapturedDiagnostic));
  diag->kind = info->kind;
  diag->warningId = info->warningId;
  diag->message = xstrdup(info->message);
  diag->primaryLoc = info->primaryLoc;
  diag->primaryRange = info->primaryRange;
  diag->line = 0;
  diag->column = 0;

  // Extract line/column if we have a valid location
  if (info->primaryLoc && capture->captureFullInfo && capture->sm) {
    BufferID bufferId = SourceMgr_findBufferContainingLoc(capture->sm, info->primaryLoc);
    if (bufferId != INVALID_BUFFER_ID) {
      SourceBuffer *buffer = SourceMgr_getBuffer(capture->sm, bufferId);
      SourceBufferLineInfo lineInfo;
      if (SourceBuffer_getLineInfoForLoc(buffer, info->primaryLoc, &lineInfo)) {
        SourceBuffer_getLogicalLineInfo(buffer, &lineInfo);
        diag->line = lineInfo.logicalLineNo;
        // Calculate column from line start
        const char *lineStart = lineInfo.lineContents.data;
        diag->column = (info->primaryLoc - lineStart) + 1;
      }
    }
  }

  // Add to captured diagnostics
  CapturedDiagnosticVector_pushBack(&capture->capturedDiagnostics, diag);

  // Append to concatenated messages
  if (capture->allMessages.data[0] != '\0')
    StringBuffer_pushBack(&capture->allMessages, '\n');
  StringBuffer_append(&capture->allMessages, info->message);
}

void TestSourceMgr_init(TestSourceMgr *tsm) {
  assert(tsm != NULL && "tsm cannot be NULL");

  BumpAlloc_init(&tsm->alloc, 4096, 65536, 16384);
  StringTable_init(&tsm->st, &tsm->alloc);

  // Initialize SourceMgr
  SourceMgr_init(&tsm->sm);

  // Initialize capture
  CapturedDiagnosticVector_init(&tsm->capture.capturedDiagnostics);
  StringBuffer_init(&tsm->capture.allMessages);
  tsm->capture.captureFullInfo = true;
  tsm->capture.sm = &tsm->sm;

  // Configure SourceMgr for testing
  DiagnosticOptions opts = {
      .showColors = false, // No colors in tests
      .showCarets = false, // No visual indicators
      .showLineNumbers = true, // Include line:column
      .showSourceLine = false, // Don't show source lines
      .tabWidth = 8, // Standard tab width
      .maxDiagnostics = 0 // Unlimited diagnostics
  };
  SourceMgr_setDiagnosticOptions(&tsm->sm, &opts);

  // Set our custom handler
  SourceMgr_setDiagnosticHandler(&tsm->sm, testDiagnosticHandler, &tsm->capture);

  // Initialize other fields
  tsm->testBuffer = NULL;
  tsm->testBufferId = INVALID_BUFFER_ID;
}

void TestSourceMgr_done(TestSourceMgr *tsm) {
  assert(tsm != NULL && "tsm cannot be NULL");

  // Free captured diagnostics
  size_t count = CapturedDiagnosticVector_size(&tsm->capture.capturedDiagnostics);
  for (size_t i = 0; i < count; ++i) {
    CapturedDiagnostic *diag = CapturedDiagnosticVector_at(&tsm->capture.capturedDiagnostics, i);
    free(diag->message);
    free(diag);
  }
  CapturedDiagnosticVector_done(&tsm->capture.capturedDiagnostics);
  StringBuffer_done(&tsm->capture.allMessages);

  // Clean up SourceMgr (this will free all buffers)
  SourceMgr_done(&tsm->sm);

  StringTable_done(&tsm->st);
  BumpAlloc_done(&tsm->alloc);

  // Clear fields
  tsm->testBuffer = NULL;
  tsm->testBufferId = INVALID_BUFFER_ID;
}

void TestSourceMgr_setSource(TestSourceMgr *tsm, const char *source, const char *filename) {
  assert(tsm != NULL && "tsm cannot be NULL");
  assert(source != NULL && "source cannot be NULL");

  if (!filename)
    filename = "test.c";

  // Create a BufferZ from the source string
  size_t len = strlen(source);
  char *data = xmalloc(len + 1);
  memcpy(data, source, len + 1);
  BufferZ *bufferZ = xmalloc(sizeof(BufferZ));
  BufferZ_init(bufferZ, data, data + len, NULL, NULL);

  // Create a SourceBuffer
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      sb, bufferZ, StringTable_getString(&tsm->st, StringRef_fromCString(filename)), NULL);

  // Add to SourceMgr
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
  assert(tsm != NULL && "tsm cannot be NULL");
  return SourceMgr_getErrorCount(&tsm->sm) > 0;
}

bool TestSourceMgr_hasExactlyNErrors(TestSourceMgr *tsm, unsigned int n) {
  assert(tsm != NULL && "tsm cannot be NULL");
  return SourceMgr_getErrorCount(&tsm->sm) == n;
}

bool TestSourceMgr_hasWarnings(TestSourceMgr *tsm) {
  assert(tsm != NULL && "tsm cannot be NULL");
  return SourceMgr_getWarningCount(&tsm->sm) > 0;
}

bool TestSourceMgr_hasExactlyNWarnings(TestSourceMgr *tsm, unsigned int n) {
  assert(tsm != NULL && "tsm cannot be NULL");
  return SourceMgr_getWarningCount(&tsm->sm) == n;
}

unsigned int TestSourceMgr_getDiagnosticCount(TestSourceMgr *tsm) {
  assert(tsm != NULL && "tsm cannot be NULL");
  return CapturedDiagnosticVector_size(&tsm->capture.capturedDiagnostics);
}

bool TestSourceMgr_hasErrorContaining(TestSourceMgr *tsm, const char *substring) {
  assert(tsm != NULL && "tsm cannot be NULL");
  assert(substring != NULL && "substring cannot be NULL");

  size_t count = CapturedDiagnosticVector_size(&tsm->capture.capturedDiagnostics);
  for (size_t i = 0; i < count; ++i) {
    CapturedDiagnostic *diag = CapturedDiagnosticVector_at(&tsm->capture.capturedDiagnostics, i);
    if (diag->kind == DIAG_KIND_ERROR && strstr(diag->message, substring))
      return true;
  }
  return false;
}

bool TestSourceMgr_hasWarningContaining(TestSourceMgr *tsm, const char *substring) {
  assert(tsm != NULL && "tsm cannot be NULL");
  assert(substring != NULL && "substring cannot be NULL");

  size_t count = CapturedDiagnosticVector_size(&tsm->capture.capturedDiagnostics);
  for (size_t i = 0; i < count; ++i) {
    CapturedDiagnostic *diag = CapturedDiagnosticVector_at(&tsm->capture.capturedDiagnostics, i);
    if (diag->kind == DIAG_KIND_WARNING && strstr(diag->message, substring))
      return true;
  }
  return false;
}

bool TestSourceMgr_hasDiagnosticContaining(TestSourceMgr *tsm, const char *substring) {
  assert(tsm != NULL && "tsm cannot be NULL");
  assert(substring != NULL && "substring cannot be NULL");

  return strstr(tsm->capture.allMessages.data, substring) != NULL;
}

bool TestSourceMgr_hasErrorAt(
    TestSourceMgr *tsm,
    unsigned int line,
    unsigned int column,
    const char *expectedMsg) {
  assert(tsm != NULL && "tsm cannot be NULL");

  size_t count = CapturedDiagnosticVector_size(&tsm->capture.capturedDiagnostics);
  for (size_t i = 0; i < count; ++i) {
    CapturedDiagnostic *diag = CapturedDiagnosticVector_at(&tsm->capture.capturedDiagnostics, i);
    if (diag->kind == DIAG_KIND_ERROR && diag->line == line && diag->column == column) {
      if (!expectedMsg || strstr(diag->message, expectedMsg))
        return true;
    }
  }
  return false;
}

bool TestSourceMgr_hasWarningAt(
    TestSourceMgr *tsm,
    unsigned int line,
    unsigned int column,
    const char *expectedMsg) {
  assert(tsm != NULL && "tsm cannot be NULL");

  size_t count = CapturedDiagnosticVector_size(&tsm->capture.capturedDiagnostics);
  for (size_t i = 0; i < count; ++i) {
    CapturedDiagnostic *diag = CapturedDiagnosticVector_at(&tsm->capture.capturedDiagnostics, i);
    if (diag->kind == DIAG_KIND_WARNING && diag->line == line && diag->column == column) {
      if (!expectedMsg || strstr(diag->message, expectedMsg))
        return true;
    }
  }
  return false;
}

CapturedDiagnostic *TestSourceMgr_getDiagnostic(TestSourceMgr *tsm, unsigned int index) {
  assert(tsm != NULL && "tsm cannot be NULL");

  if (index >= CapturedDiagnosticVector_size(&tsm->capture.capturedDiagnostics))
    return NULL;

  return CapturedDiagnosticVector_at(&tsm->capture.capturedDiagnostics, index);
}

CapturedDiagnostic *TestSourceMgr_getFirstError(TestSourceMgr *tsm) {
  assert(tsm != NULL && "tsm cannot be NULL");

  size_t count = CapturedDiagnosticVector_size(&tsm->capture.capturedDiagnostics);
  for (size_t i = 0; i < count; ++i) {
    CapturedDiagnostic *diag = CapturedDiagnosticVector_at(&tsm->capture.capturedDiagnostics, i);
    if (diag->kind == DIAG_KIND_ERROR)
      return diag;
  }
  return NULL;
}

CapturedDiagnostic *TestSourceMgr_getFirstWarning(TestSourceMgr *tsm) {
  assert(tsm != NULL && "tsm cannot be NULL");

  size_t count = CapturedDiagnosticVector_size(&tsm->capture.capturedDiagnostics);
  for (size_t i = 0; i < count; ++i) {
    CapturedDiagnostic *diag = CapturedDiagnosticVector_at(&tsm->capture.capturedDiagnostics, i);
    if (diag->kind == DIAG_KIND_WARNING)
      return diag;
  }
  return NULL;
}

void TestSourceMgr_clearDiagnostics(TestSourceMgr *tsm) {
  assert(tsm != NULL && "tsm cannot be NULL");

  // Free existing diagnostics
  size_t count = CapturedDiagnosticVector_size(&tsm->capture.capturedDiagnostics);
  for (size_t i = 0; i < count; ++i) {
    CapturedDiagnostic *diag = CapturedDiagnosticVector_at(&tsm->capture.capturedDiagnostics, i);
    free(diag->message);
    free(diag);
  }

  // Clear vectors
  CapturedDiagnosticVector_clear(&tsm->capture.capturedDiagnostics);
  StringBuffer_clear(&tsm->capture.allMessages);

  // Reset SourceMgr counters
  tsm->sm.errorCount = 0;
  tsm->sm.warningCount = 0;
  tsm->sm.fatalCount = 0;
}

void TestSourceMgr_dumpDiagnostics(TestSourceMgr *tsm) {
  assert(tsm != NULL && "tsm cannot be NULL");

  size_t count = CapturedDiagnosticVector_size(&tsm->capture.capturedDiagnostics);
  fprintf(stderr, "=== Captured Diagnostics (%zu) ===\n", count);

  for (size_t i = 0; i < count; ++i) {
    CapturedDiagnostic *diag = CapturedDiagnosticVector_at(&tsm->capture.capturedDiagnostics, i);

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

    if (diag->line > 0) {
      fprintf(
          stderr, "[%zu] %s at %u:%u: %s\n", i, kindStr, diag->line, diag->column, diag->message);
    } else {
      fprintf(stderr, "[%zu] %s: %s\n", i, kindStr, diag->message);
    }
  }

  fprintf(stderr, "=================================\n");
}
