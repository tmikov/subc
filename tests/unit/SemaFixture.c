/// \file SemaFixture.c
/// A compilation's types, identifiers and sema for unit tests.

#include "SemaFixture.h"

#include "test_common.h"

#include <string.h>

void SemaFixture_init(SemaFixture *f, const char *targetName, const char *source) {
  const Target *target = Target_find(StringRef_fromCString(targetName));
  TEST_ASSERT(target, "the target is known");
  TestSourceMgr_init(&f->tsm);
  TestSourceMgr_setSource(&f->tsm, source, "t.c");
  BumpAlloc_init(&f->alloc, 4096, 65536, 1024);
  StringTable_init(&f->strings, &f->alloc);
  IdentTable_init(&f->idents, &f->strings, &f->alloc);
  TypeTable_init(&f->tt, target, &f->alloc, &f->strings);
  Sema_init(&f->sema, &f->tsm.sm, &f->tt, &f->idents, &f->strings, &f->alloc);
}

void SemaFixture_done(SemaFixture *f) {
  Sema_done(&f->sema);
  TypeTable_done(&f->tt);
  IdentTable_done(&f->idents);
  StringTable_done(&f->strings);
  BumpAlloc_done(&f->alloc);
  TestSourceMgr_done(&f->tsm);
}

SMLoc SemaFixture_at(SemaFixture *f, unsigned line, unsigned col) {
  SMRange r = TestSourceMgr_getSourceRange(&f->tsm);
  SMLoc p = r.start;
  for (unsigned l = 1; l < line; ++l) {
    while (p < r.end && *p != '\n')
      ++p;
    TEST_ASSERT(p < r.end, "the line is in the source");
    ++p;
  }
  TEST_ASSERT(p + col - 1 <= r.end, "the column is in the source");
  return p + col - 1;
}

Ident *SemaFixture_ident(SemaFixture *f, const char *text) {
  return IdentTable_get(
      &f->idents, StringTable_getString(&f->strings, StringRef_fromCString(text)));
}

Decl *SemaFixture_lookup(SemaFixture *f, const char *name) {
  return Scope_lookup(SemaFixture_ident(f, name), NS_ORDINARY);
}

Decl *SemaFixture_make(
    SemaFixture *f,
    DeclKind kind,
    const char *name,
    unsigned line,
    unsigned col,
    QualType type,
    unsigned storage) {
  SMLoc loc = SemaFixture_at(f, line, col);
  SMRange nameRange = {loc, loc + strlen(name)};
  SMRange range = {SemaFixture_at(f, line, 1), nameRange.end};
  Decl *d = Decl_create(&f->alloc, kind, SemaFixture_ident(f, name), nameRange, range, type);
  d->storage |= storage;
  if (kind == DECL_FUNCTION) {
    size_t count = FunctionType_paramCount(type);
    Decl *params[4];
    TEST_ASSERT(count <= 4, "at most 4 parameters");
    for (size_t i = 0; i < count; ++i) {
      SMRange empty = {loc, loc};
      params[i] = Decl_create(&f->alloc, DECL_PARAM, NULL, empty, empty, type);
      Decl_setParamType(params[i], &f->tt, FunctionType_param(type, i), 0, false, false, NULL);
    }
    Decl_setParams(d, &f->alloc, params, count, FunctionType_isPrototyped(type));
  }
  return d;
}

Decl *SemaFixture_declare(
    SemaFixture *f,
    DeclKind kind,
    const char *name,
    unsigned line,
    unsigned col,
    QualType type,
    unsigned storage,
    DefKind definition) {
  Decl *d = SemaFixture_make(f, kind, name, line, col, type, storage);
  d->definition = definition;
  TEST_ASSERT(Sema_declare(&f->sema, d), "the declaration is kept");
  return d;
}

QualType
SemaFixture_typedef(SemaFixture *f, const char *name, QualType underlying, unsigned align) {
  const UniqString *s = StringTable_getString(&f->strings, StringRef_fromCString(name));
  return TypeTable_typedef(&f->tt, s, underlying, align);
}

Decl *SemaFixture_declareTypedef(
    SemaFixture *f,
    const char *name,
    unsigned line,
    unsigned col,
    QualType underlying,
    unsigned align) {
  QualType type = SemaFixture_typedef(f, name, underlying, align);
  return SemaFixture_declare(f, DECL_TYPEDEF, name, line, col, type, SC_TYPEDEF, DEF_NONE);
}

bool SemaFixture_spelled(QualType t, const char *expected) {
  StringBuffer sb;
  StringBuffer_init(&sb);
  QualType_print(t, &sb);
  bool same = strcmp(sb.data, expected) == 0;
  if (!same)
    printf("  spelled '%s', expected '%s'\n", sb.data, expected);
  StringBuffer_done(&sb);
  return same;
}

void SemaFixture_expectDiags(SemaFixture *f, const ExpectedDiag *rows, size_t count) {
  unsigned n = TestSourceMgr_getDiagnosticCount(&f->tsm);
  bool ok = n == count;
  for (size_t i = 0; ok && i < count; ++i) {
    const CapturedDiagnostic *d = TestSourceMgr_getDiagnostic(&f->tsm, (unsigned)i);
    ok = d->kind == rows[i].kind && d->line == rows[i].line && d->column == rows[i].col &&
        strcmp(d->message, rows[i].message) == 0;
  }
  if (!ok) {
    printf("expected:\n");
    for (size_t i = 0; i < count; ++i)
      printf("  %zu:%zu: %s\n", rows[i].line, rows[i].col, rows[i].message);
    printf("got:\n");
    TestSourceMgr_dumpDiagnostics(&f->tsm);
  }
  TEST_ASSERT(ok, "the diagnostics are Clang's");
  TestSourceMgr_clearDiagnostics(&f->tsm);
}

void SemaFixture_expectNoDiags(SemaFixture *f) {
  SemaFixture_expectDiags(f, NULL, 0);
}

bool SemaFixture_inFileScope(SemaFixture *f, const Decl *d) {
  for (size_t i = 0; i < Scope_fileDeclCount(&f->sema.scopes); ++i) {
    if (Scope_fileDecl(&f->sema.scopes, i) == d)
      return true;
  }
  return false;
}
