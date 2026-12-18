/// \file PPFeatureTest.c
/// The built-in function-like macros: Clang's feature tests __has_feature, __has_extension,
/// __has_builtin, __has_attribute and __has_include (see the file comment of PP.h). An invocation
/// is read and replaced here, by the number `0` or `1`, instead of being collected and substituted
/// like the invocation of a macro defined by #define: the operand of the first four is one
/// identifier, macro-expanded only for __has_attribute, and the operand of __has_include is a
/// header name, read as #include reads its own.

#include "PPInternal.h"

#include "StringBuffer.h"
#include "xmalloc.h"

#include <stdlib.h>

/// \param names The names.
/// \param count Their number.
/// \param name A name.
/// \return true if \p name is one of \p names.
static bool containsName(const StringRef *names, size_t count, StringRef name) {
  for (size_t i = 0; i != count; ++i)
    if (StringRef_equals(names[i], name))
      return true;
  return false;
}

/// \param name A name.
/// \return \p name without the two underscores in front and behind if it has both and at least
///   four characters, otherwise \p name.
static StringRef withoutUnderscores(StringRef name) {
  if (name.length >= 4 && name.data[0] == '_' && name.data[1] == '_' &&
      name.data[name.length - 2] == '_' && name.data[name.length - 1] == '_') {
    name.data += 2;
    name.length -= 4;
  }
  return name;
}

/// Look up the operand of a feature test. The kind of the macro decides where and how: the
/// operand of __has_builtin is looked up as written in the built-in functions; that of
/// __has_feature, __has_extension and __has_attribute without two underscores in front and behind
/// (see withoutUnderscores()), in the features, in the features and the extensions, and in the
/// attributes respectively. Not inlined, to keep the frame of expandHasAttribute(), which
/// recurses, small.
///
/// \param pp The preprocessor.
/// \param macro The macro, a feature test other than __has_include.
/// \param ident The operand.
/// \return the value of the invocation: whether the name is in the lists of the macro.
static COMPILER_NEVER_INLINE bool
featureTestValue(PP *pp, const PPMacro *macro, const UniqString *ident) {
  const PPFeatureLists *lists = &pp->featureLists_;
  PPPredefinedKind kind = PP_predefinedKind(macro);
  switch (kind) {
  case PP_PREDEF_HAS_BUILTIN:
    return containsName(lists->builtins, lists->builtinCount, ident->str);
  case PP_PREDEF_HAS_ATTRIBUTE:
    return containsName(lists->attributes, lists->attributeCount, withoutUnderscores(ident->str));
  case PP_PREDEF_HAS_EXTENSION:
    return containsName(lists->features, lists->featureCount, withoutUnderscores(ident->str)) ||
        containsName(lists->extensions, lists->extensionCount, withoutUnderscores(ident->str));
  default:
    assert(kind == PP_PREDEF_HAS_FEATURE && "a feature test that looks its operand up");
    return containsName(lists->features, lists->featureCount, withoutUnderscores(ident->str));
  }
}

/// Report the error "missing ')' after 'NAME'" at \p loc, with the note "to match this '('" at
/// \p lparenLoc. Not inlined: its diagnostic records would make the frames of expandHasInclude()
/// and expandHasAttribute(), which recurse up to PP_MAX_ARG_DEPTH times, three times as large.
///
/// \param pp The preprocessor.
/// \param after The NUL-terminated name in the message.
/// \param loc The location of the error.
/// \param lparenLoc The location of the '('.
static COMPILER_NEVER_INLINE void
reportMissingRParen(PP *pp, const char *after, SMLoc loc, SMLoc lparenLoc) {
  StringBuffer msg;
  StringBuffer_init(&msg);
  StringBuffer_sprintf(&msg, "missing ')' after '%s'", after);
  DiagnosticInfo note = {
      .kind = DIAG_KIND_NOTE, .message = "to match this '('", .primaryLoc = lparenLoc};
  DiagnosticInfo info = {.kind = DIAG_KIND_ERROR, .message = msg.data, .primaryLoc = loc};
  DiagnosticInfo_addNote(&info, &note);
  SourceMgr_reportDiagnostic(PP_getSourceMgr(pp), &info);
  StringBuffer_done(&msg);
}

/// Read the next token of the operand of a built-in function-like macro invocation that is not
/// white space or a new-line.
///
/// \param pp The preprocessor.
/// \param expand Whether to read it with PP_expandNext(); otherwise with PP_readToken(), without
///   macro expansion.
/// \param tok Receives the token.
static void readOperandToken(PP *pp, bool expand, Token *tok) {
  do {
    if (expand)
      PP_expandNext(pp, tok);
    else
      *tok = *PP_readToken(pp, false);
  } while (tok->kind == TOK_WHITESPACE || tok->kind == TOK_EOL);
}

/// Skip the rest of a built-in function-like macro invocation: read tokens (see
/// readOperandToken()), from \p tok, up to the ')' that closes the invocation, not counting those
/// that match a '(' read since, or to the end of the input.
///
/// \param pp The preprocessor.
/// \param expand Whether to read the tokens with macro expansion.
/// \param tok The first token of the rest, already read, not white space or a new-line; receives
///   the last token read.
/// \param end Receives the location of each token read that is not white space or a new-line:
///   in the end, the ')', or the last such token before the end of the input. Unchanged if there
///   is none.
static void skipOperand(PP *pp, bool expand, Token *tok, SMLoc *end) {
  size_t depth = 0;
  for (; tok->kind != TOK_EOF; readOperandToken(pp, expand, tok)) {
    *end = tok->range.start;
    if (tok->kind == TOK_LPAREN) {
      ++depth;
    } else if (tok->kind == TOK_RPAREN) {
      if (depth == 0)
        return;
      --depth;
    }
  }
}

/// Report what is wrong with the operand of an invocation of a feature test and count the error
/// in PP::expandErrors_. The caller skips the rest of the invocation (see skipOperand()) in its
/// own frame: a nested invocation read there must not run under the frame of this function too.
/// Not inlined, to keep the frame of expandHasAttribute() small.
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param name The macro name token of the invocation.
/// \param lparenLoc The location of the '('.
/// \param ident The identifier that came first in the operand, or NULL if the first token was
///   not one.
/// \param tok The token that is wrong: the first one of the operand, or the one after \p ident.
static COMPILER_NEVER_INLINE void rejectOperand(
    PP *pp,
    const PPMacro *macro,
    const Token *name,
    SMLoc lparenLoc,
    const UniqString *ident,
    const Token *tok) {
  SourceMgr *sm = PP_getSourceMgr(pp);
  if (tok->kind == TOK_EOF) {
    SourceMgr_reportErrorWithRange(sm, name->range, "unterminated function-like macro invocation");
  } else if (tok->kind == TOK_COMMA) {
    SourceMgr_reportError(
        sm, tok->range.start, "too many arguments provided to function-like macro invocation");
  } else if (ident) {
    reportMissingRParen(pp, ident->data, tok->range.start, lparenLoc);
  } else if (tok->kind == TOK_RPAREN) {
    SourceMgr_reportError(
        sm, tok->range.start, "too few arguments provided to function-like macro invocation");
  } else if (tok->kind == TOK_LPAREN) {
    SourceMgr_reportError(
        sm, tok->range.start, "nested parentheses not permitted in '%s'", macro->name->data);
  } else {
    SourceMgr_reportError(
        sm, tok->range.start, "builtin feature check macro requires a parenthesized identifier");
  }
  ++pp->expandErrors_;
}

/// Read the operand of an invocation of a feature test other than __has_include and its ')',
/// after the '('. The operand must be one identifier. On an error, report it (see
/// rejectOperand()), count it in PP::expandErrors_ and skip the tokens up to the ')' that closes
/// the invocation, or the end of the input (see skipOperand()). An error of macro expansion
/// reported while the operand is read also gives false: in the operand, where it may have dropped
/// tokens, or in a directive among the lines of the invocation. Always inlined: a frame of its
/// own would be one more on each level of the recursion of expandHasAttribute().
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param name The macro name token of the invocation.
/// \param lparenLoc The location of the '('.
/// \param expand Whether the operand is macro-expanded (see readOperandToken()).
/// \param end Receives the location where the invocation ends: its ')', or the last token read
///   before the end of the input.
/// \return the value of the invocation; false after an error.
COMPILER_ALWAYS_INLINE bool readFeatureTestOperand(
    PP *pp,
    const PPMacro *macro,
    const Token *name,
    SMLoc lparenLoc,
    bool expand,
    SMLoc *end) {
  *end = lparenLoc;
  size_t errors = pp->expandErrors_;
  Token tok;
  readOperandToken(pp, expand, &tok);
  const UniqString *ident = NULL;
  if (tok.kind == TOK_IDENT) {
    ident = tok.u.ident;
    *end = tok.range.start;
    readOperandToken(pp, expand, &tok);
    if (tok.kind == TOK_RPAREN) {
      *end = tok.range.start;
      return pp->expandErrors_ == errors && featureTestValue(pp, macro, ident);
    }
  }
  rejectOperand(pp, macro, name, lparenLoc, ident, &tok);
  skipOperand(pp, expand, &tok, end);
  return false;
}

/// Report a missing '(' after the name of a built-in function-like macro, an error of macro
/// expansion, and replace the name by `0`. Not inlined, to keep the frames of expandHasInclude()
/// and expandHasAttribute() small.
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param tok The macro name token; receives the number.
/// \return what PP_writeFeatureTestResult() returns.
static COMPILER_NEVER_INLINE bool expandWithoutLParen(PP *pp, const PPMacro *macro, Token *tok) {
  SourceMgr_reportError(
      PP_getSourceMgr(pp), tok->range.end, "missing '(' after '%s'", macro->name->data);
  ++pp->expandErrors_;
  return PP_writeFeatureTestResult(pp, macro, tok, tok->range.start, false);
}

/// Report an invocation of __has_include or __has_attribute at PP_MAX_ARG_DEPTH, an error of
/// macro expansion, skip its operand without macro expansion and replace the name by `0`. Not
/// inlined, to keep the frames of expandHasInclude() and expandHasAttribute() small.
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param tok The macro name token; receives the number.
/// \param lparenLoc The location of the '('.
/// \return what PP_writeFeatureTestResult() returns.
static COMPILER_NEVER_INLINE bool
expandTooDeep(PP *pp, const PPMacro *macro, Token *tok, SMLoc lparenLoc) {
  SourceMgr_reportError(
      PP_getSourceMgr(pp),
      tok->range.start,
      "operands of '%s' nested too deeply (the limit is %d)",
      macro->name->data,
      PP_MAX_ARG_DEPTH);
  ++pp->expandErrors_;
  SMLoc end = lparenLoc;
  Token next;
  readOperandToken(pp, false, &next);
  skipOperand(pp, false, &next, &end);
  return PP_writeFeatureTestResult(pp, macro, tok, end, false);
}

/// Expand an invocation of __has_feature, __has_extension, __has_builtin or __has_attribute: read
/// the '(', the operand and the ')', with PP::collecting_ and PP::collectingLoc_ set as while the
/// arguments of a macro are collected, and replace the name by `0` or `1` (see
/// PP_writeFeatureTestResult()). An error, also one of macro expansion while the operand is read,
/// is reported and gives `0`; without a '(' nothing after the name is consumed. The body of
/// expandFeatureTest() and expandHasAttribute(), inlined into each so that each has only the code
/// and the frame of its own way of reading the operand.
///
/// If \p expand (for __has_attribute), the operand is macro-expanded, one level deeper in
/// PP::argDepth_, which arguments being pre-expanded and operands of __has_include share: an
/// invocation in the operand of another, directly or through macros, calls expandHasAttribute()
/// again, either while the operand is read or while the rest of an invalid one is skipped. At
/// PP_MAX_ARG_DEPTH the invocation is an error of macro expansion, its operand is skipped without
/// macro expansion, and it gives `0`. The frames of this cycle are kept small: the diagnostics
/// and the lookup are in functions that are not inlined, and the rest of an invalid operand is
/// skipped in the frame of expandHasAttribute() itself. A level, whether its operand is valid or
/// not, thus costs no more stack than a level of arguments in an optimized build (the unit tests
/// measure both paths against the budget of the arguments).
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param tok The macro name token; receives the number.
/// \param expand Whether the operand is macro-expanded.
/// \return false if the expansion line is too long: the error has been reported and \p tok is
///   unchanged.
COMPILER_ALWAYS_INLINE bool
expandFeatureTestBody(PP *pp, const PPMacro *macro, Token *tok, bool expand) {
  SMLoc lparenLoc = NULL;
  if (!PP_findLParen(pp, &lparenLoc))
    return expandWithoutLParen(pp, macro, tok);
  if (expand && pp->argDepth_ == PP_MAX_ARG_DEPTH)
    return expandTooDeep(pp, macro, tok, lparenLoc);
  const PPMacro *outerMacro = pp->collecting_;
  SMLoc outerLoc = pp->collectingLoc_;
  pp->collecting_ = macro;
  pp->collectingLoc_ = tok->range.start;
  pp->argDepth_ += expand;
  SMLoc end = NULL;
  bool value = readFeatureTestOperand(pp, macro, tok, lparenLoc, expand, &end);
  pp->argDepth_ -= expand;
  pp->collecting_ = outerMacro;
  pp->collectingLoc_ = outerLoc;
  return PP_writeFeatureTestResult(pp, macro, tok, end, value);
}

/// Expand an invocation of __has_feature, __has_extension or __has_builtin, whose operand is not
/// macro-expanded (see expandFeatureTestBody()).
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param tok The macro name token; receives the number.
/// \return false if the expansion line is too long: the error has been reported and \p tok is
///   unchanged.
static COMPILER_NEVER_INLINE bool expandFeatureTest(PP *pp, const PPMacro *macro, Token *tok) {
  return expandFeatureTestBody(pp, macro, tok, false);
}

/// Expand an invocation of __has_attribute, whose operand is macro-expanded (see
/// expandFeatureTestBody()).
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param tok The macro name token; receives the number.
/// \return false if the expansion line is too long: the error has been reported and \p tok is
///   unchanged.
static COMPILER_NEVER_INLINE bool expandHasAttribute(PP *pp, const PPMacro *macro, Token *tok) {
  return expandFeatureTestBody(pp, macro, tok, true);
}

/// The capacity above which the name buffer of a PPHasIncludeOperand is freed instead of kept
/// when the record is released: one huge header name must not hold its memory until PP_done().
#define PP_HAS_INCLUDE_KEEP_CAPACITY 1024

/// What the reading of the operand of an invocation of __has_include keeps while the invocations
/// nested in it are expanded. An invocation in the operand of another, directly or through
/// macros, is read by a recursive call (see expandHasInclude()), up to PP_MAX_ARG_DEPTH deep, so
/// this is kept out of the C stack, in a record of PP::hasIncludeOperands_ for each level.
typedef struct PPHasIncludeOperand {
  /// The header name: the characters between its delimiters.
  StringBuffer name;
  /// What PP_readExpandedHeaderName() has read. For a header name as written, only \c form, its
  /// form, and \c stop, the token after it, are set. Also the token being read while the rest of
  /// the invocation is skipped after an error.
  PPExpandedHeaderName read;
  /// The location where the invocation ends: its ')', or the '(' if the end of the input came
  /// first.
  SMLoc end;
  /// The value of PP::expandErrors_ before the operand is read: an error of macro expansion
  /// reported while it is read, which may have dropped tokens of it, gives `0` even if a header
  /// name is left.
  size_t expandErrors;
} PPHasIncludeOperand;

/// Get the record of the next level of PP::hasIncludeOperands_, allocating it the first time this
/// level is reached, and count the level in PP::hasIncludeDepth_.
///
/// \param pp The preprocessor.
/// \return the record, its name empty.
static COMPILER_NEVER_INLINE PPHasIncludeOperand *acquireOperand(PP *pp) {
  VoidVector *records = &pp->hasIncludeOperands_;
  if (pp->hasIncludeDepth_ == records->size) {
    PPHasIncludeOperand *fresh = xmalloc(sizeof(*fresh));
    StringBuffer_init(&fresh->name);
    VoidVector_pushBack(records, fresh);
  }
  PPHasIncludeOperand *op = *VoidVector_at(records, pp->hasIncludeDepth_++);
  StringBuffer_clear(&op->name);
  return op;
}

/// Give back the record of acquireOperand(), the innermost one in use, keeping the storage of
/// its name unless it grew large.
///
/// \param pp The preprocessor.
/// \param op The record.
static void releaseOperand(PP *pp, PPHasIncludeOperand *op) {
  assert(
      pp->hasIncludeDepth_ != 0 &&
      *VoidVector_at(&pp->hasIncludeOperands_, pp->hasIncludeDepth_ - 1) == op &&
      "the innermost record in use");
  --pp->hasIncludeDepth_;
  if (op->name.capacity > PP_HAS_INCLUDE_KEEP_CAPACITY) {
    StringBuffer_done(&op->name);
    StringBuffer_init(&op->name);
  }
}

void PP_freeHasIncludeOperands(PP *pp) {
  assert(pp != NULL && "pp cannot be NULL");
  VoidVector *records = &pp->hasIncludeOperands_;
  for (size_t i = 0; i != records->size; ++i) {
    PPHasIncludeOperand *op = *VoidVector_at(records, i);
    StringBuffer_done(&op->name);
    free(op);
  }
  VoidVector_done(records);
  VoidVector_initCapacity(records, 0);
  pp->hasIncludeDepth_ = 0;
}

/// \param pp The preprocessor.
/// \param tok Receives the next token, read with PP_expandNext(), that is not white space.
static void expandNonWhitespace(PP *pp, Token *tok) {
  do
    PP_expandNext(pp, tok);
  while (tok->kind == TOK_WHITESPACE);
}

/// Skip the rest of an invocation of __has_include after an error: read tokens with
/// PP_expandNext(), from \p tok, up to the ')' that closes the invocation, not counting those
/// that match a '(' read since, or to the end of the input.
///
/// \param pp The preprocessor.
/// \param tok The first token of the rest, already read; receives the last token read.
/// \return the location of the ')', or NULL at the end of the input.
static SMLoc skipHasIncludeOperand(PP *pp, Token *tok) {
  size_t depth = 0;
  for (; tok->kind != TOK_EOF; PP_expandNext(pp, tok)) {
    if (tok->kind == TOK_LPAREN) {
      ++depth;
    } else if (tok->kind == TOK_RPAREN) {
      if (depth == 0)
        return tok->range.start;
      --depth;
    }
  }
  return NULL;
}

/// Skip the rest of an invocation of __has_include after an error, from \p tok (see
/// skipHasIncludeOperand()), and record where it ends in PPHasIncludeOperand::end.
///
/// \param pp The preprocessor.
/// \param lparenLoc The location of the '('.
/// \param op The record of the invocation.
/// \param tok The first token of the rest, already read, in \p op; receives the last token read.
static void skipOperandRest(PP *pp, SMLoc lparenLoc, PPHasIncludeOperand *op, Token *tok) {
  SMLoc rparen = skipHasIncludeOperand(pp, tok);
  op->end = rparen ? rparen : lparenLoc;
}

/// Read the rest of an operand of __has_include that is a header name as written, whose first
/// character is the next one of the lexer: the header name (PPLex_scanIncludeName()) and the ')'
/// after it, read with macro expansion. On an error, report it, count it in PP::expandErrors_ and
/// skip the rest of the invocation.
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param lparenLoc The location of the '('.
/// \param op The record of the invocation: receives the header name, its form and where the
///   invocation ends.
/// \return true if the header name is valid and followed by the ')'.
static bool
readWrittenOperand(PP *pp, const PPMacro *macro, SMLoc lparenLoc, PPHasIncludeOperand *op) {
  Token *tok = &op->read.stop;
  // A valid header name as written is not empty: the lexer rejects `<>` and `""`.
  bool valid = PPLex_scanIncludeName(&pp->lex_);
  if (valid) {
    const Token *header = &pp->lex_.tok;
    op->read.form = header->kind == TOK_HEADER_NAME ? PP_INCLUDE_ANGLED : PP_INCLUDE_QUOTED;
    StringBuffer_appendSequence(&op->name, header->range.start + 1, header->range.end - 1);
  }
  // An invalid header name has been reported by the lexer.
  expandNonWhitespace(pp, tok);
  if (valid && tok->kind == TOK_RPAREN) {
    op->end = tok->range.start;
    return true;
  }
  if (valid)
    reportMissingRParen(pp, macro->name->data, tok->range.start, lparenLoc);
  ++pp->expandErrors_;
  skipOperandRest(pp, lparenLoc, op, tok);
  return false;
}

/// Check what PP_readExpandedHeaderName() has read for an operand of __has_include, record where
/// the invocation ends, and report an error. Not inlined: the diagnostics would enlarge the frame
/// of readHasIncludeOperand(), which recurses.
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param lparenLoc The location of the '('.
/// \param op The record of the invocation.
/// \return true if the operand is a header name, not empty, followed by the ')'.
static COMPILER_NEVER_INLINE bool
checkExpandedOperand(PP *pp, const PPMacro *macro, SMLoc lparenLoc, PPHasIncludeOperand *op) {
  SourceMgr *sm = PP_getSourceMgr(pp);
  const PPExpandedHeaderName *read = &op->read;
  if (read->stop.kind == TOK_RPAREN)
    op->end = read->stop.range.start;
  // The end of a barrier context, where an argument being pre-expanded ends, has no location:
  // an error there is reported at the '('.
  SMLoc stopLoc = read->stop.range.start ? read->stop.range.start : lparenLoc;
  switch (read->state) {
  case PP_HEADER_NAME_START:
    SourceMgr_reportError(sm, stopLoc, "expected \"FILENAME\" or <FILENAME>");
    break;
  case PP_HEADER_NAME_INVALID:
    SourceMgr_reportError(sm, read->first.start, "expected \"FILENAME\" or <FILENAME>");
    break;
  case PP_HEADER_NAME_ANGLED:
    PP_reportExpectedGt(pp, stopLoc, read->first.start);
    break;
  case PP_HEADER_NAME_DONE:
    if (op->name.length == 0) {
      SourceMgr_reportError(sm, read->first.start, "empty filename");
    } else if (read->extra.start) {
      reportMissingRParen(pp, macro->name->data, read->extra.start, lparenLoc);
    } else if (read->stop.kind != TOK_RPAREN) {
      reportMissingRParen(pp, macro->name->data, stopLoc, lparenLoc);
    } else {
      return true;
    }
    break;
  }
  ++pp->expandErrors_;
  return false;
}

/// Read the operand of an invocation of __has_include and its ')', after the '(', in the
/// expression of #if or #elif. If the '(' came from the lexer and the next character, white space
/// and comments aside, is '<' or '"', the operand is a header name as written (see
/// readWrittenOperand()); otherwise it is built from the tokens up to the ')' after macro
/// expansion (PP_readExpandedHeaderName()). On an error, report it, count it in
/// PP::expandErrors_ and skip the rest of the invocation (see skipHasIncludeOperand()).
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param lparenLoc The location of the '('.
/// \param op The record of the invocation (its name empty): receives the header name, its form
///   and where the invocation ends.
/// \return true if the operand is a header name, not empty, followed by the ')'.
static bool
readHasIncludeOperand(PP *pp, const PPMacro *macro, SMLoc lparenLoc, PPHasIncludeOperand *op) {
  op->end = lparenLoc;
  if (pp->ctx_ == NULL) {
    assert(!pp->lexPending_ && "the '(' is the current token of the lexer");
    // White space and comments are passed without lexing a token after them, so that a header
    // name written after a comment is still lexed as one, as for #include.
    if (PPLex_skipWhitespace(&pp->lex_) && (pp->lex_.tok.flags & TOKEN_FLAG_ERROR)) {
      // A malformed comment, which the lexer has reported, makes the expression invalid like any
      // malformed token of the line (see PP::directiveBadTokens_).
      ++pp->directiveBadTokens_;
      PP_expandNext(pp, &op->read.stop);
      skipOperandRest(pp, lparenLoc, op, &op->read.stop);
      return false;
    }
    char c = PPLex_peekChar(&pp->lex_);
    if (c == '<' || c == '"')
      return readWrittenOperand(pp, macro, lparenLoc, op);
  }
  PP_readExpandedHeaderName(pp, true, &op->name, &op->read);
  return checkExpandedOperand(pp, macro, lparenLoc, op);
}

/// Ask the include handler whether the header name \p name of the form \p form can be found
/// from the file being lexed, as find() is asked for an #include there without a flag (see
/// PP_findIncludeFile()). Nothing is loaded. Not inlined: the file record would enlarge the frame
/// of expandHasInclude(), which recurses.
///
/// \param pp The preprocessor.
/// \param name The characters of the header name between its delimiters (not empty).
/// \param form The form of the header name.
/// \return true if the handler finds the file; false if it does not, or if there is no handler.
static COMPILER_NEVER_INLINE bool findHeader(PP *pp, StringRef name, PPIncludeForm form) {
  PPIncludeFile file;
  return PP_findIncludeFile(pp, name, form, 0, &file);
}

/// Report an invocation of __has_include outside the expression of #if or #elif, an error of
/// macro expansion. Not inlined, to keep the frame of expandHasInclude() small.
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param tok The macro name token.
static COMPILER_NEVER_INLINE void
reportHasIncludeOutsideDirective(PP *pp, const PPMacro *macro, const Token *tok) {
  SourceMgr_reportError(
      PP_getSourceMgr(pp),
      tok->range.start,
      "'%s' must be used within a preprocessing directive",
      macro->name->data);
  ++pp->expandErrors_;
}

/// Expand an invocation of __has_include. In the expression of #if or #elif (PP::condExpr_), read
/// the '(', the operand and the ')' (see readHasIncludeOperand()), ask the include handler for
/// the header name (see findHeader()) and replace the name by `0` or `1` (see
/// PP_writeFeatureTestResult()). An error is reported and gives `0`; without a '(' nothing after
/// the name is consumed; so does an error of macro expansion in the operand, and the handler is
/// not asked then. Anywhere else the name is an error of macro expansion and is left as it is,
/// with nothing after it read.
///
/// The operand is read one level deeper in PP::argDepth_, which arguments being pre-expanded
/// (see expandArg()) and operands of __has_attribute share: an invocation in the operand of
/// another, directly or through macros, calls this function again. At PP_MAX_ARG_DEPTH the
/// invocation is an error of macro expansion, its operand is skipped without macro expansion, and
/// it gives `0`. The frames of this cycle are kept small, so that a level costs no more stack than
/// a level of arguments: what the reading needs is in a PPHasIncludeOperand, and the diagnostics
/// are in functions that are not inlined.
///
/// \param pp The preprocessor.
/// \param macro The macro.
/// \param tok The macro name token; receives the number.
/// \return false if the expansion line is too long: the error has been reported and \p tok is
///   unchanged.
static COMPILER_NEVER_INLINE bool expandHasInclude(PP *pp, const PPMacro *macro, Token *tok) {
  if (!pp->condExpr_) {
    reportHasIncludeOutsideDirective(pp, macro, tok);
    return true;
  }
  SMLoc lparenLoc = NULL;
  if (!PP_findLParen(pp, &lparenLoc))
    return expandWithoutLParen(pp, macro, tok);
  if (pp->argDepth_ == PP_MAX_ARG_DEPTH)
    return expandTooDeep(pp, macro, tok, lparenLoc);
  PPHasIncludeOperand *op = acquireOperand(pp);
  op->expandErrors = pp->expandErrors_;
  ++pp->argDepth_;
  bool found = readHasIncludeOperand(pp, macro, lparenLoc, op);
  --pp->argDepth_;
  bool value = found && pp->expandErrors_ == op->expandErrors &&
      findHeader(pp, StringRef_fromData(op->name.data, op->name.length), op->read.form);
  SMLoc end = op->end;
  releaseOperand(pp, op);
  return PP_writeFeatureTestResult(pp, macro, tok, end, value);
}

bool PP_expandBuiltinFunction(PP *pp, const PPMacro *macro, Token *tok) {
  PPPredefinedKind kind = PP_predefinedKind(macro);
  switch (kind) {
  case PP_PREDEF_HAS_INCLUDE:
    return expandHasInclude(pp, macro, tok);
  case PP_PREDEF_HAS_ATTRIBUTE:
    return expandHasAttribute(pp, macro, tok);
  default:
    assert(
        (kind == PP_PREDEF_HAS_FEATURE || kind == PP_PREDEF_HAS_EXTENSION ||
         kind == PP_PREDEF_HAS_BUILTIN) &&
        "a built-in function-like macro");
    return expandFeatureTest(pp, macro, tok);
  }
}
