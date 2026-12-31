/// \file SemaAvailability.c
/// The uses of declarations with the attribute `deprecated` or `unavailable` (SemaAvailability.h),
/// as Clang 18's SemaAvailability.cpp judges them and its delayed diagnostics keep them.

#include "SemaAvailability.h"

#include "SemaExprInternal.h"
#include "SemaTagInternal.h"
#include "StringBuffer.h"

#include <assert.h>

/// The use of a declaration that is deprecated or unavailable.
typedef struct AvailabilityUse {
  /// The declaration used, which is named.
  const Decl *referring;
  /// The one that has the attribute: \c referring, or the tag it leads to.
  const Decl *offending;
  /// The attribute, as it was when the declaration was used: `unavailable` if it has both.
  const Attr *attr;
  /// Where it is used.
  SMLoc loc;
} AvailabilityUse;

/// An entry of Sema::uses_.
typedef struct WaitingDeclUse {
  /// The use, if \c record is NULL.
  AvailabilityUse use;
  /// Or the uses in a record of diagnostics (its items of the kind DIAG_ITEM_USE).
  const DiagRecord *record;
  /// How many times over they are.
  uint64_t times;
  /// The enumeration constant whose value has it, once that is declared; NULL for any other.
  const Decl *enumerator;
} WaitingDeclUse;

/// Where a use is, for reportUse().
typedef struct UseContext {
  /// The state.
  Sema *s;
  /// The declaration it is in; NULL for the definition being parsed.
  const Decl *decl;
  /// Whether nothing is said of a deprecated declaration there.
  bool isDeprecated;
  /// Whether nothing is said of an unavailable one either.
  bool isUnavailable;
} UseContext;

// ---------------------------------------------------------------------------------------------
// What has the attribute

Decl *Sema_tagOfType(const Sema *s, QualType type) {
  TypeKind k = QualType_kind(type);
  if (k != TY_STRUCT && k != TY_UNION && k != TY_ENUM)
    return NULL;
  Decl *first = TagType_decl(type);
  if (!first || first->u.tag.definition)
    return first ? first->u.tag.definition : NULL;
  const TagFrame *frames = (const TagFrame *)(const void *)s->tags_.frames_.data;
  for (size_t i = s->tags_.frames_.used / sizeof(TagFrame); i-- > 0;) {
    if (frames[i].tag->first == first)
      return frames[i].tag;
  }
  return first;
}

/// \param d A declaration.
/// \return whether it has one of the attributes itself.
static bool isMarked(const Decl *d) {
  return d->deprecated || d->unavailable;
}

/// \param s The state.
/// \param d A declaration.
/// \return the declaration whose attribute counts for a use of \p d, or NULL if none has one.
static const Decl *offendingDecl(const Sema *s, const Decl *d) {
  if (isMarked(d))
    return d;
  const Decl *tag = NULL;
  if (d->kind == DECL_TYPEDEF)
    tag = Sema_tagOfType(s, d->type);
  else if (d->kind == DECL_ENUM_CONST)
    tag = Sema_tagOfType(s, d->u.enumConst.enumType);
  return tag && isMarked(tag) ? tag : NULL;
}

bool Sema_isUseReported(const Sema *s, const Decl *d) {
  return offendingDecl(s, d) != NULL;
}

// ---------------------------------------------------------------------------------------------
// The reports

/// Note what \p d says of the uses in it.
///
/// \param at The context.
/// \param d A declaration that has the uses in it.
static void addContext(UseContext *at, const Decl *d) {
  at->isUnavailable |= d->unavailable;
  at->isDeprecated |= isMarked(d);
}

/// Find out what is said of the uses in a declaration: it, and all that it is in, count. As in
/// Clang a structure, union or enumeration with a tag is not in the one its definition is written
/// in, and what a block declares with linkage is not in its function.
///
/// \param s The state.
/// \param decl The declaration; NULL for the innermost definition being parsed.
/// \return the context.
static UseContext contextOf(Sema *s, const Decl *decl) {
  UseContext at = {s, decl, false, false};
  if (decl) {
    addContext(&at, decl);
    if (decl->inBlock && (decl->kind == DECL_FUNCTION || (decl->storage & SC_EXTERN)))
      return at;
  }
  bool isMember = !decl || decl->kind != DECL_TAG || !decl->ident;
  const TagFrame *frames = (const TagFrame *)(const void *)s->tags_.frames_.data;
  for (size_t i = s->tags_.frames_.used / sizeof(TagFrame); isMember && i-- > 0;) {
    addContext(&at, frames[i].tag);
    isMember = !frames[i].tag->ident;
  }
  if (s->function)
    addContext(&at, s->function->fn);
  return at;
}

bool Sema_isUnavailableRefused(Sema *s) {
  return !contextOf(s, s->initOwner).isUnavailable;
}

bool Sema_isCorrectionRefused(Sema *s, const Decl *d) {
  if (s->usesWait_)
    return false;
  const Decl *offending = offendingDecl(s, d);
  return offending && offending->unavailable && Sema_isUnavailableRefused(s);
}

/// \param at Where a use is.
/// \param use The use.
/// \return whether something is said of it.
static bool isGiven(const UseContext *at, const AvailabilityUse *use) {
  if (use->attr->kind == ATTR_UNAVAILABLE)
    return !at->isUnavailable;
  // As in Clang, whatever `-Wsystem-headers` says: a header of the system may use what is its own.
  return !at->isDeprecated &&
      !(SourceMgr_isInSystemHeader(at->s->sm, use->loc) &&
        SourceMgr_isInSystemHeader(at->s->sm, use->referring->nameRange.start));
}

/// Append the name of a declaration in quotes, that of an anonymous tag as Clang prints it:
/// `'struct (unnamed at t.c:1:1)'`, or `(anonymous at` for that of an anonymous member.
///
/// \param at Where it is used.
/// \param d The declaration.
/// \param out Receives the text.
static void appendName(const UseContext *at, const Decl *d, StringBuffer *out) {
  if (d->kind == DECL_TAG) {
    const Decl *member = at->decl;
    bool isAnonymousMember = member && member->kind == DECL_FIELD && !member->ident &&
        QualType_equals(QualType_unqualified(member->type), d->type);
    Sema_appendTagName(at->s, d, isAnonymousMember, out);
  } else {
    StringBuffer_appendSprintf(out, "'%s'", Decl_name(d));
  }
}

/// Report a use, unless where it is nothing is said of it. The note is where Clang puts it: at the
/// attribute `deprecated`, but at the name of an unavailable declaration.
///
/// \param item The use (AvailabilityUse).
/// \param context Where it is (UseContext).
static void reportUse(const void *item, void *context) {
  const AvailabilityUse *use = item;
  const UseContext *at = context;
  if (!isGiven(at, use))
    return;
  SourceMgr *sm = at->s->sm;
  bool isError = use->attr->kind == ATTR_UNAVAILABLE;
  StringRef message = Attr_firstArg(use->attr)->string;
  const char *state = isError ? "unavailable" : "deprecated";
  StringBuffer text;
  StringBuffer_init(&text);
  appendName(at, use->referring, &text);
  StringBuffer_appendSprintf(&text, " is %s", state);
  if (message.length) {
    StringBuffer_append(&text, ": ");
    Sema_appendEscaped(message, &text);
  }
  // A use in a header of the system is given for what is declared elsewhere.
  bool wasReported = SourceMgr_setSystemHeaderWarnings(sm, true);
  if (isError)
    SourceMgr_reportError(sm, use->loc, "%s", text.data);
  else
    SourceMgr_reportWarning(sm, use->loc, WARN_DEPRECATED_DECLARATIONS, "%s", text.data);
  StringBuffer_clear(&text);
  appendName(at, use->offending, &text);
  SourceMgr_reportNote(
      sm,
      isError ? use->offending->nameRange.start : use->attr->loc,
      "%s has been explicitly marked %s here",
      text.data,
      state);
  SourceMgr_setSystemHeaderWarnings(sm, wasReported);
  StringBuffer_done(&text);
}

/// Note in a flag whether something is said of a use.
///
/// \param item The use (AvailabilityUse).
/// \param context Where it is (UseContext); its state is NULL once one is found.
static void findGiven(const void *item, void *context) {
  UseContext *at = context;
  if (at->s && isGiven(at, item))
    at->s = NULL;
}

/// Report the uses of an entry.
///
/// \param entry The entry.
/// \param at Where they are.
static void reportEntry(const WaitingDeclUse *entry, UseContext *at) {
  if (!entry->record) {
    reportUse(&entry->use, at);
    return;
  }
  // The elements of a range may be any number, and nothing said of any of them.
  UseContext probe = *at;
  DiagRecorder_visitItems(&at->s->recorder, entry->record, DIAG_ITEM_USE, findGiven, &probe);
  if (!probe.s)
    DiagRecorder_replayItems(
        &at->s->recorder, entry->record, DIAG_ITEM_USE, entry->times, reportUse, at);
}

/// Report the entries of Sema::uses_ from \p start to \p end.
///
/// \param s The state.
/// \param start Where they start, in bytes.
/// \param end Where they end.
/// \param at Where they are.
static void reportEntries(Sema *s, size_t start, size_t end, UseContext *at) {
  for (size_t i = start; i < end && !SourceMgr_isSilenced(s->sm); i += sizeof(WaitingDeclUse))
    reportEntry((const WaitingDeclUse *)(const void *)(s->uses_.data + i), at);
}

// ---------------------------------------------------------------------------------------------
// The uses

/// Report a use, or let it wait.
///
/// \param s The state.
/// \param d The declaration used.
/// \param offending The one that has the attribute.
/// \param loc Where it is used.
static void addUse(Sema *s, const Decl *d, const Decl *offending, SMLoc loc) {
  if (SourceMgr_isSilenced(s->sm))
    return;
  const DeclExtra *extra = Decl_extra(offending);
  AvailabilityUse use = {
      d, offending, offending->unavailable ? extra->unavailable : extra->deprecated, loc};
  if (!s->usesWait_) {
    UseContext at = contextOf(s, NULL);
    reportUse(&use, &at);
    return;
  }
  WaitingDeclUse entry = {use, NULL, 0, NULL};
  GrowableBuffer_append(&s->uses_, &entry, sizeof(entry));
  if (DiagRecorder_isOpen(&s->recorder)) {
    AvailabilityUse *item = BumpAlloc_alloc(s->cur, sizeof(*item));
    *item = use;
    DiagRecorder_addItem(&s->recorder, DIAG_ITEM_USE, item);
  }
}

void Sema_checkAvailability(Sema *s, const Decl *d, SMLoc loc) {
  const Decl *offending = offendingDecl(s, d);
  if (offending)
    addUse(s, d, offending, loc);
}

void Sema_replayDeclUses(Sema *s, const DiagRecord *record, uint64_t times) {
  WaitingDeclUse entry = {{NULL, NULL, NULL, NULL}, record, times, NULL};
  assert(s->usesWait_ && "only what waits is an item");
  GrowableBuffer_append(&s->uses_, &entry, sizeof(entry));
}

// ---------------------------------------------------------------------------------------------
// The declarations

DeclUses Sema_openDeclUses(Sema *s) {
  DeclUses uses = {s->uses_.used, s->uses_.used, s->usesWait_};
  s->usesWait_ = true;
  return uses;
}

void Sema_startDeclaratorUses(Sema *s, DeclUses *uses) {
  uses->declarator_ = s->uses_.used;
}

void Sema_giveDeclUses(Sema *s, DeclUses *uses, const Decl *d) {
  if (s->uses_.used == uses->start_ || !d || d->invalid)
    return;
  UseContext at = contextOf(s, d);
  reportEntries(s, uses->declarator_, s->uses_.used, &at);
  reportEntries(s, uses->start_, uses->declarator_, &at);
  s->uses_.used = uses->declarator_ = uses->start_;
}

void Sema_dropDeclaratorUses(Sema *s, DeclUses *uses) {
  s->uses_.used = uses->declarator_;
}

void Sema_closeDeclUses(Sema *s, DeclUses *uses) {
  s->uses_.used = uses->start_;
  s->usesWait_ = uses->waited_;
}

void Sema_keepEnumeratorUses(Sema *s, DeclUses *uses, const Decl *d) {
  if (!d)
    s->uses_.used = uses->start_;
  for (size_t i = uses->start_; i < s->uses_.used; i += sizeof(WaitingDeclUse))
    ((WaitingDeclUse *)(void *)(s->uses_.data + i))->enumerator = d;
  s->usesWait_ = uses->waited_;
}

void Sema_giveEnumeratorUses(Sema *s, size_t start) {
  size_t end = s->uses_.used;
  for (size_t i = start; i < end; i += sizeof(WaitingDeclUse)) {
    const WaitingDeclUse *entry = (const WaitingDeclUse *)(const void *)(s->uses_.data + i);
    if (entry->enumerator->invalid)
      continue;
    UseContext at = contextOf(s, entry->enumerator);
    reportEntries(s, i, i + sizeof(WaitingDeclUse), &at);
  }
  s->uses_.used = start;
}
