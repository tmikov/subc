/// \file PPFixture.c
/// Helpers for the unit tests of the preprocessor.

#include "PPFixture.h"

#include "test_common.h"
#include "xmalloc.h"

#include <string.h>

/// Seconds a test function may run before it counts as hanging.
#define PP_TEST_TIMEOUT 5

void PPFixture_init(PPFixture *f, const char *src) {
  TestSourceMgr_init(&f->tsm);
  BumpAlloc_init(&f->alloc, 4096, 65536, 16384);
  StringTable_init(&f->idents, &f->alloc);
  StringTable_init(&f->strings, &f->alloc);

  size_t len = strlen(src);
  char *data = xmalloc(len + 1);
  memcpy(data, src, len + 1);
  BufferZ bufZ;
  BufferZ_init(&bufZ, data, data + len, BufferZ_standardMallocDestructor, NULL);
  f->sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      f->sb, &bufZ, StringTable_getString(&f->tsm.st, StringRef_fromCString("test.c")), NULL);
  SourceMgr_addBuffer(&f->tsm.sm, f->sb);

  PP_init(&f->pp, &f->alloc, &f->tsm.sm, &f->idents, &f->strings);
  PP_start(&f->pp, f->sb);
}

void PPFixture_done(PPFixture *f) {
  PP_stop(&f->pp);
  PP_done(&f->pp);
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
