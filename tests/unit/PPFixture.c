/// \file PPFixture.c
/// Helpers for the unit tests of the preprocessor.

#include "PPFixture.h"

#include "test_common.h"
#include "xmalloc.h"

#include <assert.h>
#include <inttypes.h>
#include <string.h>

/// Seconds a test function may run before it counts as hanging: many times what the slowest takes,
/// since a loaded machine can stretch it.
#define PP_TEST_TIMEOUT 60

void PPFixture_init(PPFixture *f, const char *src) {
  PPFixture_initLen(f, src, strlen(src));
}

void PPFixture_initLen(PPFixture *f, const char *src, size_t len) {
  PPFixture_initUnstarted(f);
  PPFixture_startBuffer(f, src, len, "test.c");
}

void PPFixture_initUnstarted(PPFixture *f) {
  TestSourceMgr_init(&f->tsm);
  // The extensions that are off by default are reported too, as under -pedantic.
  SourceMgr_setPedantic(&f->tsm.sm, true, false);
  BumpAlloc_init(&f->alloc, 4096, 65536, 16384);
  StringTable_init(&f->idents, &f->alloc);
  StringTable_init(&f->strings, &f->alloc);
  f->sb = NULL;
  PP_init(&f->pp, &f->alloc, &f->tsm.sm, &f->idents, &f->strings);
  f->ppDone = false;
  f->files = NULL;
  f->fileCount = 0;
  StringBuffer_init(&f->includeLog);
  f->maxLoads = 10000;
  f->loads = 0;
}

/// Append a space to \p log unless it is empty.
///
/// \param log The log.
static void separateLogEntry(StringBuffer *log) {
  if (log->length)
    StringBuffer_pushBack(log, ' ');
}

/// The find() of the test handler (see PPFixture_setFiles()).
static bool testFind(
    void *context,
    StringRef name,
    PPIncludeForm form,
    uintptr_t includer,
    unsigned flags,
    PPIncludeFile *file) {
  PPFixture *f = context;
  TEST_ASSERT((flags & ~(unsigned)PP_INCLUDE_FLAG_NEXT) == 0, "find() is asked with known flags");
  separateLogEntry(&f->includeLog);
  StringBuffer_appendSprintf(
      &f->includeLog,
      form == PP_INCLUDE_QUOTED ? "%c\"%.*s\"@%ju" : "%c<%.*s>@%ju",
      flags & PP_INCLUDE_FLAG_NEXT ? 'N' : 'F',
      (int)name.length,
      name.data,
      (uintmax_t)includer);
  // The handle of a file is its index + 1: a search for the next file starts at the index of
  // the includer + 1.
  size_t first = flags & PP_INCLUDE_FLAG_NEXT ? (size_t)includer : 0;
  for (size_t i = first; i < f->fileCount; ++i) {
    if (StringRef_equals(name, StringRef_fromCString(f->files[i].name))) {
      file->handle = i + 1;
      file->identity = f->files[i].identity ? f->files[i].identity : file->handle;
      file->name = StringRef_fromCString(f->files[i].name);
      file->isSystem = f->files[i].isSystem;
      return true;
    }
  }
  return false;
}

/// The load() of the test handler (see PPFixture_setFiles()).
static bool
testLoad(void *context, const PPIncludeFile *file, BufferZ *content, const char **error) {
  PPFixture *f = context;
  separateLogEntry(&f->includeLog);
  StringBuffer_appendSprintf(&f->includeLog, "L%ju", (uintmax_t)file->handle);
  TEST_ASSERT(file->handle >= 1 && file->handle <= f->fileCount, "load() gets a known handle");
  if (f->loads++ >= f->maxLoads) {
    *error = "too many loads";
    return false;
  }
  const PPTestFile *tf = &f->files[file->handle - 1];
  if (tf->unreadable) {
    *error = tf->error;
    return false;
  }
  size_t len = strlen(tf->text);
  char *data = xmalloc(len + 1);
  memcpy(data, tf->text, len + 1);
  BufferZ_init(content, data, data + len, BufferZ_standardMallocDestructor, NULL);
  return true;
}

void PPFixture_setFiles(PPFixture *f, const PPTestFile *files, size_t count) {
  f->files = files;
  f->fileCount = count;
  PPIncludeHandler handler = {.context = f, .find = testFind, .load = testLoad};
  PP_setIncludeHandler(&f->pp, &handler);
}

size_t countTestFiles(const PPTestFile *files) {
  size_t count = 0;
  while (files[count].name)
    ++count;
  return count;
}

void PPFixture_initWithFiles(PPFixture *f, const PPTestFile *files, const char *src) {
  PPFixture_initUnstarted(f);
  if (files)
    PPFixture_setFiles(f, files, countTestFiles(files));
  PPFixture_startBuffer(f, src, strlen(src), "test.c");
}

bool checkIncludeRow(const IncludeRow *row, size_t loads) {
  PPFixture f;
  PPFixture_initWithFiles(&f, row->files, row->src);
  StringBuffer out, diags;
  StringBuffer_init(&out);
  StringBuffer_init(&diags);
  PPFixture_run(&f, &out);
  PPFixture_describeDiags(&f, false, &diags);
  bool ok = strcmp(out.data, row->output) == 0 && strcmp(diags.data, row->diags) == 0 &&
      (!row->log || strcmp(f.includeLog.data, row->log) == 0) && (!loads || f.loads == loads);
  if (!ok) {
    printf(
        "  %s: source:\n%s\n  expected output: '%s'\n  actual:          '%s'\n"
        "  expected diagnostics: '%s'\n  actual:               '%s'\n"
        "  expected log: '%s'\n  actual:       '%s'\n"
        "  expected loads: %zu (0: not checked)\n  actual:         %zu\n",
        row->name,
        row->src,
        row->output,
        out.data,
        row->diags,
        diags.data,
        row->log ? row->log : "(not checked)",
        f.includeLog.data,
        loads,
        f.loads);
  }
  StringBuffer_done(&diags);
  StringBuffer_done(&out);
  PPFixture_done(&f);
  return ok;
}

size_t checkIncludeLoadsRows(const IncludeLoadsRow *rows, size_t count) {
  size_t failures = 0;
  for (size_t i = 0; i != count; ++i)
    if (!checkIncludeRow(&rows[i].row, rows[i].loads))
      ++failures;
  return failures;
}

void PPFixture_initAfterDefs(PPFixture *f, const char *defs, const char *src) {
  PPFixture_initUnstarted(f);
  PPFixture_startBuffer(f, defs, strlen(defs), "defs.c");
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(f, &out);
  TEST_ASSERT(out.length == 0, "the definitions produce no output");
  TEST_ASSERT(TestSourceMgr_getDiagnosticCount(&f->tsm) == 0, "the definitions are valid");
  StringBuffer_done(&out);
  PPFixture_startBuffer(f, src, strlen(src), "test.c");
}

void PPFixture_expectRest(PPFixture *f, const char *output, const char *diags, const char *log) {
  StringBuffer out, d;
  StringBuffer_init(&out);
  StringBuffer_init(&d);
  PPFixture_run(f, &out);
  PPFixture_describeDiags(f, false, &d);
  if (strcmp(out.data, output) != 0 || (diags && strcmp(d.data, diags) != 0) ||
      (log && strcmp(f->includeLog.data, log) != 0)) {
    printf(
        "  expected output: '%s'\n  actual:          '%s'\n"
        "  expected diagnostics: '%s'\n  actual:               '%s'\n"
        "  expected log: '%s'\n  actual:       '%s'\n",
        output,
        out.data,
        diags ? diags : "(not checked)",
        d.data,
        log ? log : "(not checked)",
        f->includeLog.data);
    TEST_FAIL("unexpected results");
  }
  TestSourceMgr_clearDiagnostics(&f->tsm);
  StringBuffer_clear(&f->includeLog);
  StringBuffer_done(&d);
  StringBuffer_done(&out);
}

void PPFixture_startBuffer(PPFixture *f, const char *src, size_t len, const char *name) {
  if (f->sb)
    PP_stop(&f->pp);
  char *data = xmalloc(len + 1);
  memcpy(data, src, len);
  data[len] = 0;
  BufferZ bufZ;
  BufferZ_init(&bufZ, data, data + len, BufferZ_standardMallocDestructor, NULL);
  f->sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      f->sb,
      &bufZ,
      name ? StringTable_getString(&f->tsm.st, StringRef_fromCString(name)) : NULL,
      NULL);
  SourceMgr_addBuffer(&f->tsm.sm, f->sb);
  PP_start(&f->pp, f->sb);
}

void PPFixture_donePreprocessor(PPFixture *f) {
  assert(!f->ppDone && "the preprocessor is released once");
  if (f->sb)
    PP_stop(&f->pp);
  PP_done(&f->pp);
  f->ppDone = true;
}

void PPFixture_done(PPFixture *f) {
  if (!f->ppDone)
    PPFixture_donePreprocessor(f);
  StringBuffer_done(&f->includeLog);
  StringTable_done(&f->strings);
  StringTable_done(&f->idents);
  BumpAlloc_done(&f->alloc);
  TestSourceMgr_done(&f->tsm);
}

void PPFixture_run(PPFixture *f, StringBuffer *out) {
  for (;;) {
    const Token *tok = PP_next(&f->pp);
    if (tok->kind == TOK_EOF)
      break;
    if (tok->kind == TOK_WHITESPACE)
      continue;
    if (out->length)
      StringBuffer_pushBack(out, ' ');
    if (tok->kind == TOK_EOL)
      StringBuffer_pushBack(out, '$');
    else if (tok->kind == TOK_PRAGMA)
      StringBuffer_append(out, "#pragma[");
    else if (tok->kind == TOK_PRAGMA_END)
      StringBuffer_pushBack(out, ']');
    else
      StringBuffer_appendSequence(out, tok->range.start, tok->range.end);
  }
  TEST_ASSERT(PP_next(&f->pp)->kind == TOK_EOF, "EOF must repeat");
}

void checkPPDiags(const char *src, const char *expected, unsigned errors, unsigned warnings) {
  PPFixture f;
  PPFixture_init(&f, src);
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  if (strcmp(out.data, expected) != 0) {
    printf("  source:\n%s\n  expected: '%s'\n  actual:   '%s'\n", src, expected, out.data);
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL("unexpected output");
  }
  if (!TestSourceMgr_hasExactlyNErrors(&f.tsm, errors) ||
      !TestSourceMgr_hasExactlyNWarnings(&f.tsm, warnings)) {
    printf("  source:\n%s\n", src);
    TestSourceMgr_dumpDiagnostics(&f.tsm);
    TEST_FAIL("unexpected number of diagnostics");
  }
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

void checkPP(const char *src, const char *expected) {
  checkPPDiags(src, expected, 0, 0);
}

/// \param sm The source manager.
/// \param loc A location.
/// \param sb The test buffer.
/// \return true if \p loc is in \p sb, or in a continuation buffer whose base buffer is \p sb.
static bool isInTestBuffer(SourceMgr *sm, SMLoc loc, SourceBuffer *sb) {
  BufferID id = SourceMgr_findBufferContainingLoc(sm, loc);
  if (id == INVALID_BUFFER_ID)
    return false;
  SourceBuffer *buf = SourceMgr_getBuffer(sm, id);
  return buf == sb || SourceBuffer_getBaseBuffer(buf) == sb;
}

void PPFixture_describeDiags(PPFixture *f, bool withRanges, StringBuffer *out) {
  SourceMgr *sm = &f->tsm.sm;
  for (unsigned i = 0, e = TestSourceMgr_getDiagnosticCount(&f->tsm); i != e; ++i) {
    CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(&f->tsm, i);
    if (out->length)
      StringBuffer_append(out, " / ");
    const char *kind = d->kind == DIAG_KIND_ERROR ? "error"
        : d->kind == DIAG_KIND_WARNING            ? "warning"
        : d->kind == DIAG_KIND_NOTE               ? "note"
        : d->kind == DIAG_KIND_FATAL              ? "fatal"
                                                  : "?";
    BufferID id = SourceMgr_findBufferContainingLoc(sm, d->primaryLoc);
    SourceBuffer *buf = id == INVALID_BUFFER_ID ? NULL : SourceMgr_getBuffer(sm, id);
    SourceBuffer *fileBuf =
        buf && SourceBuffer_getBaseBuffer(buf) ? SourceBuffer_getBaseBuffer(buf) : buf;
    if (!buf) {
      StringBuffer_appendSprintf(out, "%s ?", kind);
    } else if (SourceBuffer_getIncludeLoc(fileBuf)) {
      SourceBufferLineInfo info;
      SourceMgr_getLineInfo(sm, d->primaryLoc, &info);
      StringBuffer_appendSprintf(
          out,
          "%s %s:%zu:%zu",
          kind,
          info.logicalFileName ? info.logicalFileName->data : "?",
          d->line,
          d->column);
      if (withRanges && d->primaryRange.start)
        StringBuffer_appendSprintf(out, "+%zu", SMRange_size(d->primaryRange));
    } else if (buf != f->sb && SourceBuffer_getBaseBuffer(buf) != f->sb) {
      const char *end = d->primaryRange.start ? d->primaryRange.end : d->primaryLoc;
      if (!d->primaryRange.start)
        while (*end != '\n' && end != buf->buffer.end)
          ++end;
      // A continuation buffer has no name of its own: name the buffer of its file.
      StringBuffer_appendSprintf(
          out, "%s %s", kind, fileBuf->filename ? fileBuf->filename->data : "?");
      StringBuffer_appendSequence(out, d->primaryLoc, end);
    } else {
      StringBuffer_appendSprintf(out, "%s %zu:%zu", kind, d->line, d->column);
      if (withRanges && d->primaryRange.start)
        StringBuffer_appendSprintf(out, "+%zu", SMRange_size(d->primaryRange));
    }
    StringBuffer_appendSprintf(out, " %s", d->message);
  }
}

void checkDiagsOutputLen(const char *src, size_t len, const char *expected, const char *output) {
  PPFixture f;
  PPFixture_initLen(&f, src, len);
  StringBuffer out;
  StringBuffer_init(&out);
  PPFixture_run(&f, &out);
  if (output && strcmp(out.data, output) != 0) {
    printf("  source:\n%s\n  expected output: '%s'\n  actual:   '%s'\n", src, output, out.data);
    TEST_FAIL("unexpected output");
  }
  StringBuffer_clear(&out);
  SourceMgr *sm = &f.tsm.sm;
  for (unsigned i = 0, e = TestSourceMgr_getDiagnosticCount(&f.tsm); i != e; ++i) {
    CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(&f.tsm, i);
    if (!isInTestBuffer(sm, d->primaryLoc, f.sb) ||
        (d->primaryRange.start && d->primaryRange.start != d->primaryLoc)) {
      printf("  source:\n%s\n  diagnostic: %s\n", src, d->message);
      TEST_FAIL("a diagnostic is not located in the test buffer, at the start of its range");
    }
  }
  PPFixture_describeDiags(&f, true, &out);
  if (strcmp(out.data, expected) != 0) {
    printf("  source:\n%s\n  expected: '%s'\n  actual:   '%s'\n", src, expected, out.data);
    TEST_FAIL("unexpected diagnostics");
  }
  StringBuffer_done(&out);
  PPFixture_done(&f);
}

void checkDiagsOutput(const char *src, const char *expected, const char *output) {
  checkDiagsOutputLen(src, strlen(src), expected, output);
}

void checkDiags(const char *src, const char *expected) {
  checkDiagsOutput(src, expected, NULL);
}

bool checkSourceLen(
    const char *name,
    const char *src,
    size_t len,
    const char *diags,
    const char *output) {
  PPFixture f;
  PPFixture_initLen(&f, src, len);
  StringBuffer out, actual;
  StringBuffer_init(&out);
  StringBuffer_init(&actual);
  PPFixture_run(&f, &out);
  PPFixture_describeDiags(&f, false, &actual);
  bool ok = strcmp(out.data, output) == 0 && strcmp(actual.data, diags) == 0;
  if (!ok) {
    printf(
        "  %s: source:\n%s\n  expected output: '%s'\n  actual:          '%s'\n"
        "  expected diagnostics: '%s'\n  actual:               '%s'\n",
        name,
        src,
        output,
        out.data,
        diags,
        actual.data);
  }
  StringBuffer_done(&actual);
  StringBuffer_done(&out);
  PPFixture_done(&f);
  return ok;
}

bool checkSource(const char *name, const char *src, const char *diags, const char *output) {
  return checkSourceLen(name, src, strlen(src), diags, output);
}

void checkPPRows(const PPRow *rows, size_t count) {
  size_t failures = 0;
  for (size_t i = 0; i != count; ++i)
    if (!checkSource(rows[i].name, rows[i].src, rows[i].diags, rows[i].output))
      ++failures;
  if (failures) {
    printf("  %zu of %zu cases failed\n", failures, count);
    TEST_FAIL("unexpected results");
  }
}

void checkPPRowsAfterDefs(const char *defs, const PPRow *rows, size_t count) {
  size_t failures = 0;
  for (size_t i = 0; i != count; ++i) {
    PPFixture f;
    PPFixture_initAfterDefs(&f, defs, rows[i].src);
    StringBuffer out, diags;
    StringBuffer_init(&out);
    StringBuffer_init(&diags);
    PPFixture_run(&f, &out);
    PPFixture_describeDiags(&f, false, &diags);
    if (strcmp(out.data, rows[i].output) != 0 || strcmp(diags.data, rows[i].diags) != 0) {
      printf(
          "  %s: source:\n%s\n  expected output: '%s'\n  actual:          '%s'\n"
          "  expected diagnostics: '%s'\n  actual:               '%s'\n",
          rows[i].name,
          rows[i].src,
          rows[i].output,
          out.data,
          rows[i].diags,
          diags.data);
      ++failures;
    }
    StringBuffer_done(&diags);
    StringBuffer_done(&out);
    PPFixture_done(&f);
  }
  if (failures) {
    printf("  %zu of %zu cases failed\n", failures, count);
    TEST_FAIL("unexpected results");
  }
}

void PPFixture_runIsolated(void (*fn)(void), const char *name) {
  printf("Testing %s...\n", name);
  fflush(stdout);
  pid_t pid = fork();
  TEST_ASSERT(pid >= 0, "fork should succeed");
  if (pid == 0) {
    alarm(PP_TEST_TIMEOUT);
    fn();
    // exit() rather than _exit(), so that the leak checker of a sanitizer build runs.
    exit(0);
  }
  int status;
  TEST_ASSERT(waitpid(pid, &status, 0) == pid, "waitpid failed");
  if (WIFSIGNALED(status)) {
    printf("  %s: killed by signal %d\n", name, WTERMSIG(status));
    TEST_FAIL("test crashed or timed out");
  }
  TEST_ASSERT(WIFEXITED(status) && WEXITSTATUS(status) == 0, "test failed");
}
