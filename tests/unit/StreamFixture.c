/// \file StreamFixture.c
/// A token stream over a preprocessor fixture, for the unit tests of the token stream.

#include "StreamFixture.h"

#include "test_common.h"

#include <string.h>

void StreamFixture_initWithFiles(
    StreamFixture *f,
    const char *targetName,
    const PPTestFile *files,
    size_t fileCount,
    bool expandPack,
    const char *src) {
  const Target *target = targetName ? Target_find(StringRef_fromCString(targetName)) : NULL;
  TEST_ASSERT(!targetName || target, "the target is known");
  PPFixture_initUnstarted(&f->pp);
  if (files)
    PPFixture_setFiles(&f->pp, files, fileCount);
  if (target)
    PP_setTarget(&f->pp.pp, target);
  if (expandPack)
    TokenStream_registerPragmas(&f->pp.pp);
  PPFixture_startBuffer(&f->pp, src, strlen(src), "test.c");
  IdentTable_init(&f->idents, &f->pp.idents, &f->pp.alloc);
  TokenStream_init(&f->ts, &f->pp.pp, &f->idents, target);
}

void StreamFixture_init(StreamFixture *f, const char *targetName, const char *src) {
  StreamFixture_initWithFiles(f, targetName, NULL, 0, true, src);
}

void StreamFixture_done(StreamFixture *f) {
  TokenStream_done(&f->ts);
  IdentTable_done(&f->idents);
  PPFixture_done(&f->pp);
}
