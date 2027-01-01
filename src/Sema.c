/// \file Sema.c
/// Sema's state, the arena of expressions, the built-in typedefs, the texts of its diagnostics, and
/// the opening and closing of scopes.

#include "SemaExprInternal.h"
#include "SemaTagInternal.h"

#include "StringBuffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

/// Declare an implicit typedef at file scope.
///
/// \param s The state.
/// \param name Its name.
/// \param type Its typedef type.
static void declareBuiltinTypedef(Sema *s, const char *name, QualType type) {
  const UniqString *str = StringTable_getString(s->strings, StringRef_fromCString(name));
  SMRange none = {NULL, NULL};
  Decl *d = Decl_create(s->alloc, DECL_TYPEDEF, IdentTable_get(s->idents, str), none, none, type);
  d->implicit = true;
  Scope_declare(&s->scopes, d, NS_ORDINARY);
}

void Sema_init(
    Sema *s,
    SourceMgr *sm,
    TypeTable *types,
    IdentTable *idents,
    StringTable *strings,
    BumpAlloc *alloc) {
  s->sm = sm;
  s->types = types;
  s->idents = idents;
  s->strings = strings;
  s->alloc = s->cur = alloc;
  Scopes_init(&s->scopes);
  Scope_push(&s->scopes, SCOPE_FILE);
  PragmaPack_init(&s->pack, TypeTable_target(types));
  s->context = (EvalContext){EVAL_CONSTANT, EVAL_AGAIN_NEVER, false};
  s->function = NULL;
  s->bodyCount_ = 0;
  GrowableBuffer_init(&s->bodyInits_, 16 * sizeof(void *));
  GrowableBuffer_init(&s->bodyLabels_, 16 * sizeof(void *));
  s->initOwner = NULL;
  s->deferTypos_ = 0;
  s->openUndeclared_ = 0;
  s->openCorrected_ = 0;
  s->typosCorrected_ = 0;
  s->failedTypo_ = NULL;
  GrowableBuffer_init(&s->deferredTypos_, 4 * sizeof(void *));
  GrowableBuffer_init(&s->lateTypos_, 4 * sizeof(void *));
  GrowableBuffer_init(&s->evalFrames_, 64 * sizeof(void *));
  GrowableBuffer_init(&s->evalResults_, 4096);
  GrowableBuffer_init(&s->evalSaved_, 64);
  UintptrVoidTable_initWithCapacity(&s->warnedValues_, 8);
  GrowableBuffer_init(&s->evalOverflows_, 4 * sizeof(void *));
  for (int i = 0; i < SEQUENCE_BUFFER_COUNT; ++i)
    s->sequence_[i] = (GrowableBuffer){NULL, 0, 0};
  DiagRecorder_init(&s->recorder, sm);
  GrowableBuffer_init(&s->waiting_, 64);
  GrowableBuffer_init(&s->again_, 64);
  s->lastWaiting_ = NULL;
  GrowableBuffer_init(&s->uses_, 64);
  s->usesWait_ = false;
  s->evaluatedNodes = 0;
  s->guessedConstantPs_ = 0;
  s->genericPairsCompared = 0;
  s->initItemsChecked = 0;
  s->compareSteps = 0;
  Sema_initTags(s);
  s->builtinDecls_ = NULL;
  GrowableBuffer_init(&s->undefinedUses_, 16 * sizeof(void *));
  StringRefVoidTable_initWithCapacity(&s->sections_, 8);
  TypeTable_setSizeExprPrinter(types, Expr_printArrayBound, types);
  // Clang declares these first, in this order (`-ast-dump`).
  declareBuiltinTypedef(s, "__int128_t", TypeTable_int128Typedef(types, false));
  declareBuiltinTypedef(s, "__uint128_t", TypeTable_int128Typedef(types, true));
  declareBuiltinTypedef(s, "__builtin_va_list", TypeTable_vaList(types));
}

void Sema_done(Sema *s) {
  Sema_doneTags(s);
  GrowableBuffer_done(&s->evalFrames_);
  GrowableBuffer_done(&s->evalResults_);
  GrowableBuffer_done(&s->evalSaved_);
  UintptrVoidTable_done(&s->warnedValues_);
  GrowableBuffer_done(&s->evalOverflows_);
  for (int i = 0; i < SEQUENCE_BUFFER_COUNT; ++i)
    GrowableBuffer_done(&s->sequence_[i]);
  DiagRecorder_done(&s->recorder);
  GrowableBuffer_done(&s->bodyInits_);
  GrowableBuffer_done(&s->bodyLabels_);
  GrowableBuffer_done(&s->waiting_);
  GrowableBuffer_done(&s->again_);
  GrowableBuffer_done(&s->uses_);
  GrowableBuffer_done(&s->deferredTypos_);
  GrowableBuffer_done(&s->lateTypos_);
  PragmaPack_done(&s->pack);
  Scopes_done(&s->scopes);
  free(s->builtinDecls_);
  GrowableBuffer_done(&s->undefinedUses_);
  StringRefVoidTable_done(&s->sections_);
}

BumpAlloc *Sema_setArena(Sema *s, BumpAlloc *arena) {
  BumpAlloc *old = s->cur;
  s->cur = arena;
  return old;
}

bool Sema_isBetweenDeclarations(const Sema *s) {
  const SemaTags *t = &s->tags_;
  return Scope_currentKind(&s->scopes) == SCOPE_FILE && !t->frames_.used && !t->members_.used &&
      !t->names_.used && !t->enumConsts_.used && !t->children_.used && !s->evalFrames_.used &&
      !s->evalResults_.used && UintptrVoidTable_isEmpty(&s->warnedValues_) &&
      !s->evalOverflows_.used && !s->openUndeclared_ && !s->openCorrected_ && !s->deferTypos_ &&
      !s->deferredTypos_.used && !s->initOwner && Sema_isInitialContext(s) && !s->function &&
      !DiagRecorder_isOpen(&s->recorder) && !s->bodyInits_.used && !s->bodyLabels_.used &&
      !s->waiting_.used && !s->lastWaiting_ && !s->uses_.used && !s->usesWait_;
}

// ---------------------------------------------------------------------------------------------
// Diagnostics

void Sema_formatText(StringBuffer *out, const char *format, va_list ap) {
  // A type already given in the text gets no `aka` again, as in Clang.
  QualType seen[4];
  unsigned seenCount = 0;
  for (const char *p = format; *p; ++p) {
    if (*p != '%') {
      StringBuffer_pushBack(out, *p);
      continue;
    }
    switch (*++p) {
    case 'C':
      StringBuffer_pushBack(out, '\'');
      QualType_printCanonical(va_arg(ap, QualType), out);
      StringBuffer_pushBack(out, '\'');
      break;
    case 'T': {
      QualType t = va_arg(ap, QualType);
      bool repeated = false;
      for (unsigned i = 0; i < seenCount && !repeated; ++i)
        repeated = QualType_equals(seen[i], t);
      if (repeated) {
        StringBuffer_pushBack(out, '\'');
        QualType_print(t, out);
        StringBuffer_pushBack(out, '\'');
      } else {
        QualType_printQuoted(t, out);
        if (seenCount < sizeof seen / sizeof seen[0])
          seen[seenCount++] = t;
      }
      break;
    }
    case 's':
      StringBuffer_append(out, va_arg(ap, const char *));
      break;
    case 'd':
      StringBuffer_appendSprintf(out, "%d", va_arg(ap, int));
      break;
    case 'u':
      StringBuffer_appendSprintf(out, "%u", va_arg(ap, unsigned));
      break;
    case 'z':
      assert(p[1] == 'u' && "only %zu");
      ++p;
      StringBuffer_appendSprintf(out, "%zu", va_arg(ap, size_t));
      break;
    case 'l':
      assert(p[1] == 'l' && p[2] == 'u' && "only %llu");
      p += 2;
      StringBuffer_appendSprintf(out, "%llu", va_arg(ap, unsigned long long));
      break;
    case '%':
      StringBuffer_pushBack(out, '%');
      break;
    default:
      assert(false && "an unsupported conversion");
      return;
    }
  }
}

void Sema_format(StringBuffer *out, const char *format, ...) {
  va_list ap;
  va_start(ap, format);
  Sema_formatText(out, format, ap);
  va_end(ap);
}

/// Sema_error() with the arguments of \p format in \p ap.
///
/// \param s The state.
/// \param loc The location.
/// \param format The format.
/// \param ap The arguments.
static void reportError(Sema *s, SMLoc loc, const char *format, va_list ap) {
  if (SourceMgr_isSilenced(s->sm))
    return;
  StringBuffer msg;
  StringBuffer_init(&msg);
  Sema_formatText(&msg, format, ap);
  SourceMgr_reportError(s->sm, loc, "%s", msg.data);
  StringBuffer_done(&msg);
}

void Sema_error(Sema *s, SMLoc loc, const char *format, ...) {
  va_list ap;
  va_start(ap, format);
  reportError(s, loc, format, ap);
  va_end(ap);
}

void Sema_errorIncomplete(Sema *s, SMLoc loc, QualType t, const char *format, ...) {
  if (Sema_isIncompleteReported(s, t))
    return;
  va_list ap;
  va_start(ap, format);
  reportError(s, loc, format, ap);
  va_end(ap);
  Sema_noteIncompleteType(s, t);
}

void Sema_note(Sema *s, SMLoc loc, const char *format, ...) {
  if (SourceMgr_isSilenced(s->sm))
    return;
  StringBuffer msg;
  StringBuffer_init(&msg);
  va_list ap;
  va_start(ap, format);
  Sema_formatText(&msg, format, ap);
  va_end(ap);
  SourceMgr_reportNote(s->sm, loc, "%s", msg.data);
  StringBuffer_done(&msg);
}

void Sema_warning(Sema *s, SMLoc loc, WarningID id, const char *format, ...) {
  if (SourceMgr_isSilenced(s->sm))
    return;
  StringBuffer msg;
  StringBuffer_init(&msg);
  va_list ap;
  va_start(ap, format);
  Sema_formatText(&msg, format, ap);
  va_end(ap);
  SourceMgr_reportWarning(s->sm, loc, id, "%s", msg.data);
  StringBuffer_done(&msg);
}

bool Sema_checkBlocks(Sema *s, SMLoc caret) {
  if (TypeTable_target(s->types)->blocks)
    return true;
  SourceMgr_reportError(
      s->sm,
      caret,
      "blocks support disabled - compile with -fblocks or pick a deployment target that "
      "supports them");
  return false;
}

// ---------------------------------------------------------------------------------------------
// Scopes

void Sema_pushScope(Sema *s, ScopeKind kind) {
  assert(kind != SCOPE_FILE && "the file scope is opened by Sema_init()");
  Scope_push(&s->scopes, kind);
}

void Sema_popScope(Sema *s) {
  assert(Scope_currentKind(&s->scopes) != SCOPE_FILE && "the file scope stays open");
  Scope_pop(&s->scopes);
}
