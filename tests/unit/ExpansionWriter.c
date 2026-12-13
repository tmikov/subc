#include "ExpansionWriter.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// Free the text of an expansion buffer.
static void freeText(const BufferZ *buffer, void *context) {
  (void)context;
  free((void *)buffer->start);
}

/// The text of the buffer added by ExpansionWriter_addScratch().
static const char kScratch[] = "12zz\nab\n";

SMLoc ExpansionWriter_addScratch(SourceMgr *sm, StringTable *st, SMLoc operatorLoc) {
  assert(sm != NULL && st != NULL && "arguments cannot be NULL");
  BufferZ bz;
  BufferZ_init(&bz, kScratch, kScratch + sizeof(kScratch) - 1, NULL, NULL);
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      sb, &bz, StringTable_getString(st, StringRef_fromCString("<scratch space>")), NULL);
  SourceBuffer_addOperatorLoc(sb, operatorLoc);
  SourceBuffer_addOperatorLoc(sb, NULL);
  SourceMgr_addBuffer(sm, sb);
  return kScratch;
}

void ExpansionWriter_init(ExpansionWriter *w, SourceMgr *sm, StringTable *st, size_t size) {
  assert(w != NULL && sm != NULL && st != NULL && "arguments cannot be NULL");
  assert(size != 0 && "the buffer cannot be empty");

  char *data = xmalloc(size + 1);
  memset(data, ' ', size);
  data[size] = '\0';

  BufferZ bufZ;
  BufferZ_init(&bufZ, data, data + size, freeText, NULL);
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      sb, &bufZ, StringTable_getString(st, StringRef_fromCString("<macro expansion>")), NULL);
  SourceBuffer_enableExpansions(sb);
  SourceMgr_addBuffer(sm, sb);

  w->sb = sb;
  w->st = st;
  w->cur = data;
  w->end = data + size;
  w->lineEmpty = true;
}

void ExpansionWriter_done(ExpansionWriter *w) {
  assert(w != NULL && "w cannot be NULL");
  memset(w, 0, sizeof(*w));
}

void ExpansionWriter_lineBegin(ExpansionWriter *w, const char *name, SMLoc invocation, SMLoc end) {
  assert(w != NULL && name != NULL && "arguments cannot be NULL");
  SourceBuffer_addExpansion(
      w->sb, StringTable_getString(w->st, StringRef_fromCString(name)), invocation, end);
  w->lineEmpty = true;
}

SMLoc ExpansionWriter_lineAdd(ExpansionWriter *w, const char *text, SMLoc origin, bool isArgument) {
  assert(w != NULL && text != NULL && "arguments cannot be NULL");
  size_t len = strlen(text);
  assert(len != 0 && memchr(text, '\n', len) == NULL && "a text is not empty or multi-line");
  // The separator (the buffer holds spaces there already), the text, and room for the new-line.
  size_t sep = w->lineEmpty ? 0 : 1;
  assert((size_t)(w->end - w->cur) > sep + len && "the buffer is full");

  char *start = w->cur + sep;
  memcpy(start, text, len);
  SourceBuffer_addOriginEntry(w->sb, start, len, origin, isArgument);
  w->cur = start + len;
  w->lineEmpty = false;
  return start;
}

void ExpansionWriter_lineEnd(ExpansionWriter *w) {
  assert(w != NULL && "w cannot be NULL");
  assert(w->cur < w->end && "the buffer is full");
  *w->cur++ = '\n';
  // A final new-line does not start a line.
  if (w->cur < w->end)
    SourceBuffer_appendPhysicalLine(w->sb, w->cur);
  w->lineEmpty = true;
}

void ExpansionWriter_writeFoo(
    ExpansionWriter *w0,
    ExpansionWriter *w1,
    const char *src,
    SMLoc other,
    FooLocs *locs) {
  assert(w0 != NULL && w1 != NULL && src != NULL && locs != NULL && "arguments cannot be NULL");
  const char *line2 = strchr(src, '\n') + 1;
  const char *line3 = strchr(line2, '\n') + 1;
  memset(locs, 0, sizeof(*locs));

  ExpansionWriter_lineBegin(w0, "FOO", line3 + 1, line3 + 1);
  locs->add = ExpansionWriter_lineAdd(w0, "ADD(", line2 + 19, false);
  locs->tt1 = ExpansionWriter_lineAdd(w0, "\"\\xTT\"", line3 + 5, true);
  locs->nn1 = ExpansionWriter_lineAdd(w0, ", \"\\xNN\")", line2 + 24, false) + 2;
  ExpansionWriter_lineEnd(w0);
  ExpansionWriter_lineBegin(w1, "ADD", locs->add, locs->add);
  locs->lp = ExpansionWriter_lineAdd(w1, "(", src + 19, false);
  locs->tt2 = ExpansionWriter_lineAdd(w1, "\"\\xTT\"", locs->tt1, true);
  locs->plus = ExpansionWriter_lineAdd(w1, "+", src + 22, false);
  locs->nn2 = ExpansionWriter_lineAdd(w1, "\"\\xNN\"", locs->nn1, true);
  if (other)
    locs->zz = ExpansionWriter_lineAdd(w1, "zz", other, false);
  ExpansionWriter_lineEnd(w1);
}
