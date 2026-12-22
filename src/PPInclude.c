/// \file PPInclude.c
/// The #include directive (C11 6.10.2), GNU's #include_next, #import, and the stack of open files:
/// entering a file through the embedder's handler (see PPInclude.h), leaving it at its end, and
/// stopping the preprocessor after a fatal error.

#include "PPInternal.h"

#include "StringBuffer.h"
#include "xmalloc.h"

#include <string.h>

/// The largest number of included files open at once, not counting the main file.
#define PP_MAX_INCLUDE_DEPTH 199

/// The object whose address marks a file read once in PP::enteredFiles_ (see ONCE_MARK).
static char s_onceMark;
/// The value of the entry of PP::enteredFiles_ for a file marked by #pragma once or #import: an
/// address that no UniqString has.
#define ONCE_MARK ((void *)&s_onceMark)

void PP_setIncludeHandler(PP *pp, const PPIncludeHandler *handler) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(handler != NULL && "handler cannot be NULL");
  assert(handler->find != NULL && handler->load != NULL && "the handler needs both functions");
  assert(!pp->started_ && "the include handler can be set only before the first buffer");
  pp->includeHandler_ = *handler;
}

/// Stop the preprocessor after a fatal error: discard the open conditionals of every open file and
/// the stack of open files, without reporting or resuming anything, move the lexer to the end of
/// its buffer, so that the end of the input comes next and stays, and record the stop in
/// PP::stopped_. No pragma run can be ready or being delivered: a fatal error comes only from a
/// directive, and no directive is processed while a run is delivered.
///
/// \param pp The preprocessor.
static void stopAtFatal(PP *pp) {
  assert(!pp->pragmaActive_ && "no directive is processed while a run is delivered");
  VarSizeVector_clear(&pp->conds_);
  pp->condBase_ = 0;
  VarSizeVector_clear(&pp->includeStack_);
  PPLex_skipToEnd(&pp->lex_);
  pp->stopped_ = true;
  pp->atLineStart_ = true;
  pp->lexPending_ = false;
}

/// Report a fatal error at a header name and stop the preprocessor (see stopAtFatal()).
///
/// \param pp The preprocessor.
/// \param loc The location of the header name.
/// \param range Its range.
/// \param message The message; released here.
static void fatalAndStop(PP *pp, SMLoc loc, SMRange range, StringBuffer *message) {
  DiagnosticInfo info = {
      .kind = DIAG_KIND_FATAL, .message = message->data, .primaryLoc = loc, .primaryRange = range};
  SourceMgr_reportDiagnostic(PP_getSourceMgr(pp), &info);
  StringBuffer_done(message);
  stopAtFatal(pp);
}

void PP_setIncludeObserver(PP *pp, const PPIncludeObserver *observer) {
  assert(pp != NULL && "pp cannot be NULL");
  if (!observer) {
    memset(&pp->includeObserver_, 0, sizeof(pp->includeObserver_));
    return;
  }
  assert(observer->entered && observer->left && "an observer has both functions");
  pp->includeObserver_ = *observer;
}

const PPIncludeObserver *PP_getIncludeObserver(const PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  return pp->includeObserver_.entered ? &pp->includeObserver_ : NULL;
}

bool PP_findIncludeFile(
    PP *pp,
    StringRef name,
    PPIncludeForm form,
    unsigned flags,
    PPIncludeFile *file) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(file != NULL && "file cannot be NULL");
  // A header name as written is never empty: the lexer rejects `<>` and `""`. One built by macro
  // expansion is checked by its reader.
  assert(name.length != 0 && "a header name is not empty");
  const PPIncludeHandler *handler = &pp->includeHandler_;
  memset(file, 0, sizeof(*file));
  if (!handler->find || !handler->find(handler->context, name, form, pp->fileHandle_, flags, file))
    return false;
  assert(file->handle != 0 && "a handle is never 0");
  assert(
      file->identity != 0 && file->identity != UINTPTR_MAX &&
      "an identity is never 0 or UINTPTR_MAX");
  return true;
}

void PP_enterInclude(
    PP *pp,
    StringRef name,
    PPIncludeForm form,
    unsigned flags,
    bool import,
    SMLoc loc,
    SMRange range) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(!pp->lexPending_ && pp->ctx_ == NULL && "#include runs between lines");
  SourceMgr *sm = PP_getSourceMgr(pp);
  const PPIncludeHandler *handler = &pp->includeHandler_;

  PPIncludeFile file;
  if (!PP_findIncludeFile(pp, name, form, flags, &file)) {
    StringBuffer msg;
    StringBuffer_init(&msg);
    StringBuffer_sprintf(&msg, "'%.*s' file not found", (int)name.length, name.data);
    fatalAndStop(pp, loc, range, &msg);
    return;
  }
  UintptrVoidTableEntry *entered = UintptrVoidTable_find(&pp->enteredFiles_, file.identity);
  if (entered) {
    // #import of a file entered before: it is only marked.
    if (import) {
      entered->value = ONCE_MARK;
      return;
    }
    // A file marked by #pragma once or #import.
    if (entered->value == ONCE_MARK)
      return;
    // A guarded file whose guard macro is defined.
    UniqString *guard = entered->value;
    if (guard && PP_findMacro(pp, guard))
      return;
    // After the nesting error, a file entered before is not entered again: a file that includes
    // itself twice would otherwise be entered 2^199 times.
    if (pp->includeLimitHit_)
      return;
  }
  // GCC and Clang both allow 199 included files below the main one.
  if (pp->includeStack_.size >= PP_MAX_INCLUDE_DEPTH) {
    SourceMgr_reportDiagnostic(
        sm,
        &(DiagnosticInfo){
            .kind = DIAG_KIND_ERROR,
            .message = "#include nested too deeply",
            .primaryLoc = loc,
            .primaryRange = range});
    pp->includeLimitHit_ = true;
    return;
  }
  // The name is valid only until the next call of the handler.
  UniqString *fileName = StringTable_getString(pp->st_, file.name);

  BufferZ content;
  const char *error = NULL;
  if (!handler->load(handler->context, &file, &content, &error)) {
    StringBuffer msg;
    StringBuffer_init(&msg);
    StringBuffer_sprintf(&msg, "cannot open file '%s'", fileName->data);
    if (error)
      StringBuffer_appendSprintf(&msg, ": %s", error);
    fatalAndStop(pp, loc, range, &msg);
    return;
  }

  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(sb, &content, fileName, NULL);
  SourceBuffer_setIncludeLoc(sb, SourceMgr_getExpansionLoc(sm, loc));
  SourceBuffer *includer = SourceMgr_getFileBuffer(sm, loc);
  SourceBuffer_setSystemHeader(
      sb, file.isSystem || (includer && SourceBuffer_isSystemHeader(includer)));
  SourceMgr_addBuffer(sm, sb);

  // An entry that exists keeps its guard macro, which is merely not defined at the moment. A new
  // one is marked at once for #import, so that the file cannot enter itself.
  bool inserted;
  UintptrVoidTableEntry *newEntry =
      UintptrVoidTable_insertKey(&pp->enteredFiles_, file.identity, &inserted);
  if (inserted)
    newEntry->value = import ? ONCE_MARK : NULL;

  PPIncludeEntry *entry = VarSizeVector_pushBack(&pp->includeStack_);
  entry->includeLoc = SourceBuffer_getIncludeLoc(sb);
  entry->condBase = pp->condBase_;
  entry->handle = pp->fileHandle_;
  entry->identity = pp->fileIdentity_;
  entry->guardState = pp->guardState_;
  entry->guardMacro = pp->guardMacro_;
  PPLex_suspendBuffer(&pp->lex_, &entry->pos);
  PPLex_startBuffer(&pp->lex_, sb);
  pp->condBase_ = pp->conds_.size;
  pp->fileHandle_ = file.handle;
  pp->fileIdentity_ = file.identity;
  pp->guardState_ = PP_GUARD_START;
  pp->guardMacro_ = NULL;
  pp->atLineStart_ = true;
  if (pp->includeObserver_.entered)
    pp->includeObserver_.entered(pp->includeObserver_.context);
}

void PP_markFileOnce(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(pp->fileIdentity_ != 0 && "the file being lexed has an identity");
  UintptrVoidTableEntry *entered = UintptrVoidTable_find(&pp->enteredFiles_, pp->fileIdentity_);
  assert(entered && "an included file has an entry");
  entered->value = ONCE_MARK;
}

bool PP_leaveFile(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  if (pp->includeStack_.size == 0)
    return false;
  // Only white space and comments after the #endif of the guard: the file is guarded, unless
  // #pragma once has marked it already, which is stronger.
  if (pp->guardState_ == PP_GUARD_CLOSED) {
    UintptrVoidTableEntry *entered = UintptrVoidTable_find(&pp->enteredFiles_, pp->fileIdentity_);
    assert(entered && "an included file has an entry");
    // The table's values are not const; the name is only read back.
    if (entered->value != ONCE_MARK)
      entered->value = (void *)pp->guardMacro_;
  }
  PPIncludeEntry *entry = VarSizeVector_back(&pp->includeStack_);
  PPLex_stopBuffer(&pp->lex_);
  PPLex_resumeBuffer(&pp->lex_, &entry->pos);
  pp->condBase_ = entry->condBase;
  pp->fileHandle_ = entry->handle;
  pp->fileIdentity_ = entry->identity;
  pp->guardState_ = entry->guardState;
  pp->guardMacro_ = entry->guardMacro;
  SMLoc includeLoc = entry->includeLoc;
  VarSizeVector_popBack(&pp->includeStack_);
  pp->atLineStart_ = true;
  pp->lexPending_ = false;
  if (pp->includeObserver_.left)
    pp->includeObserver_.left(pp->includeObserver_.context, includeLoc);
  return true;
}

void PP_readExpandedHeaderName(
    PP *pp,
    bool stopAtRParen,
    StringBuffer *name,
    PPExpandedHeaderName *out) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(name != NULL && "name cannot be NULL");
  assert(out != NULL && "out cannot be NULL");
  StringBuffer_clear(name);
  PPHeaderNameState state = PP_HEADER_NAME_START;
  out->form = PP_INCLUDE_QUOTED;
  out->first.start = out->first.end = NULL;
  out->extra.start = out->extra.end = NULL;
  bool wsBefore = false;
  // The '(' read outside '<'...'>' that no ')' has matched yet.
  size_t depth = 0;

  Token *tok = &out->stop;
  for (PP_expandNext(pp, tok); tok->kind != TOK_EOF; PP_expandNext(pp, tok)) {
    if (tok->kind == TOK_WHITESPACE) {
      wsBefore = true;
      continue;
    }
    if (stopAtRParen && state != PP_HEADER_NAME_ANGLED) {
      if (tok->kind == TOK_LPAREN) {
        ++depth;
      } else if (tok->kind == TOK_RPAREN) {
        if (depth == 0)
          break;
        --depth;
      }
    }
    switch (state) {
    case PP_HEADER_NAME_START:
      out->first = tok->range;
      if (tok->kind == TOK_STRING && *tok->range.start == '"' && !(tok->flags & TOKEN_FLAG_ERROR)) {
        // The spelling between the quotes, without escape processing. A malformed literal (which
        // may be a lone '"') cannot start a name.
        StringBuffer_appendSequence(name, tok->range.start + 1, tok->range.end - 1);
        state = PP_HEADER_NAME_DONE;
      } else if (tok->kind == TOK_LT) {
        out->form = PP_INCLUDE_ANGLED;
        state = PP_HEADER_NAME_ANGLED;
      } else {
        state = PP_HEADER_NAME_INVALID;
      }
      break;
    case PP_HEADER_NAME_ANGLED:
      if (wsBefore)
        StringBuffer_pushBack(name, ' ');
      if (tok->kind == TOK_GT)
        state = PP_HEADER_NAME_DONE;
      else
        StringBuffer_appendSequence(name, tok->range.start, tok->range.end);
      break;
    case PP_HEADER_NAME_DONE:
      if (!out->extra.start)
        out->extra = tok->range;
      break;
    case PP_HEADER_NAME_INVALID:
      break;
    }
    wsBefore = false;
  }
  out->state = state;
}

/// Execute an #include, #include_next or #import whose operand is not a header name as written:
/// read the rest of the line through macro expansion and build the header name from the tokens
/// (in PP::includeName_, see PP_readExpandedHeaderName()). An expansion error or a malformed token
/// anywhere on the line cancels the directive without a further diagnostic.
///
/// \param pp The preprocessor. The current token of the lexer is the directive name.
/// \param directive The name of the directive, "include", "include_next" or "import", for the
///   messages.
/// \param flags The flags for the handler's find() (PP_INCLUDE_FLAG_*).
/// \param import true for #import.
static void processExpandedInclude(PP *pp, const char *directive, unsigned flags, bool import) {
  SourceMgr *sm = PP_getSourceMgr(pp);
  StringBuffer *name = &pp->includeName_;
  PPExpandedHeaderName operand;
  PP_beginDirectiveTokens(pp);
  PP_readExpandedHeaderName(pp, false, name, &operand);
  // The TOK_EOF is located at the end of the line.
  SMLoc end = operand.stop.range.start;
  if (!PP_endDirectiveTokens(pp))
    return;

  switch (operand.state) {
  case PP_HEADER_NAME_START:
    SourceMgr_reportError(sm, end, "expected \"FILENAME\" or <FILENAME>");
    return;
  case PP_HEADER_NAME_INVALID:
    SourceMgr_reportError(sm, operand.first.start, "expected \"FILENAME\" or <FILENAME>");
    return;
  case PP_HEADER_NAME_ANGLED:
    PP_reportExpectedGt(pp, end, operand.first.start);
    return;
  case PP_HEADER_NAME_DONE:
    break;
  }
  if (name->length == 0) {
    SourceMgr_reportError(sm, operand.first.start, "empty filename");
    return;
  }
  if (operand.extra.start) {
    SourceMgr_reportWarningWithRange(
        sm, operand.extra, WARN_EXTRA_TOKENS, "extra tokens at end of #%s directive", directive);
  }
  PP_enterInclude(
      pp,
      StringRef_fromData(name->data, name->length),
      operand.form,
      flags,
      import,
      operand.first.start,
      operand.first);
}

void PP_reportExpectedGt(PP *pp, SMLoc loc, SMLoc ltLoc) {
  assert(pp != NULL && "pp cannot be NULL");
  DiagnosticInfo note = {
      .kind = DIAG_KIND_NOTE, .message = "to match this '<'", .primaryLoc = ltLoc};
  DiagnosticInfo info = {.kind = DIAG_KIND_ERROR, .message = "expected '>'", .primaryLoc = loc};
  DiagnosticInfo_addNote(&info, &note);
  SourceMgr_reportDiagnostic(PP_getSourceMgr(pp), &info);
}

void PP_processInclude(PP *pp, PPIncludeDirective kind) {
  assert(pp != NULL && "pp cannot be NULL");
  bool next = kind == PP_INCLUDE_DIRECTIVE_INCLUDE_NEXT;
  bool import = kind == PP_INCLUDE_DIRECTIVE_IMPORT;
  UniqString *keyword = next ? pp->pp_include_next_ : import ? pp->pp_import_ : pp->pp_include_;
  assert(
      pp->lex_.tok.kind == TOK_IDENT && pp->lex_.tok.u.ident == keyword &&
      "the current token is the directive name");
  // The name of the directive, for the messages.
  const char *directive = keyword->data;
  // The file is not entered: the end of the input would come in the middle of the arguments.
  if (pp->collecting_) {
    PP_reportDirectiveInArgs(pp, directive);
    PP_skipLine(pp);
    return;
  }
  unsigned flags = 0;
  if (next) {
    if (pp->includeStack_.size != 0) {
      flags = PP_INCLUDE_FLAG_NEXT;
    } else {
      SourceMgr_reportWarning(
          PP_getSourceMgr(pp),
          pp->lex_.tok.range.start,
          WARN_INCLUDE_NEXT_OUTSIDE_HEADER,
          "#include_next in primary source file; will search from start of include path");
    }
  }
  // White space and comments are passed without lexing a token after them, so a header name
  // written after a comment is still lexed as one. A malformed comment cancels the directive.
  if (PPLex_skipWhitespace(&pp->lex_) && (pp->lex_.tok.flags & TOKEN_FLAG_ERROR)) {
    PP_skipLine(pp);
    return;
  }
  char c = PPLex_peekChar(&pp->lex_);
  if (c != '<' && c != '"') {
    processExpandedInclude(pp, directive, flags, import);
    return;
  }

  if (!PPLex_scanIncludeName(&pp->lex_)) {
    PP_skipLine(pp);
    return;
  }
  const Token *tok = &pp->lex_.tok;
  PPIncludeForm form = tok->kind == TOK_HEADER_NAME ? PP_INCLUDE_ANGLED : PP_INCLUDE_QUOTED;
  SMRange range = tok->range;
  StringRef name = StringRef_fromData(range.start + 1, SMRange_size(range) - 2);
  PP_nextTok(pp);
  PP_checkEndOfDirective(pp, directive);
  PP_enterInclude(pp, name, form, flags, import, range.start, range);
}
