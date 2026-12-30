/// \file Scope.c
/// The scopes and the declarations visible in them.

#include "Scope.h"

#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// \param id An identifier.
/// \param ns A name space.
/// \return the head of the chain of \p id in \p ns.
static Decl **chainOf(Ident *id, NameSpace ns) {
  switch (ns) {
  case NS_ORDINARY:
    return &id->ordinary;
  case NS_TAG:
    return &id->tag;
  }
  assert(false && "unknown name space");
  return &id->ordinary;
}

void Scopes_init(Scopes *scopes) {
  scopes->frames_ = NULL;
  scopes->depth_ = 0;
  scopes->capacity_ = 0;
  VoidVector_init(&scopes->visible_);
  VoidVector_init(&scopes->fileDecls_);
  GrowableBuffer_init(&scopes->listedTags_, 4 * sizeof(ListedTag));
}

void Scopes_done(Scopes *scopes) {
  while (scopes->depth_)
    Scope_pop(scopes);
  free(scopes->frames_);
  scopes->frames_ = NULL;
  scopes->capacity_ = 0;
  VoidVector_done(&scopes->visible_);
  VoidVector_done(&scopes->fileDecls_);
  GrowableBuffer_done(&scopes->listedTags_);
}

void Scope_push(Scopes *scopes, ScopeKind kind) {
  assert((kind == SCOPE_FILE) == (scopes->depth_ == 0) && "the file scope is the outermost");
  if (scopes->depth_ == scopes->capacity_) {
    scopes->capacity_ = scopes->capacity_ ? scopes->capacity_ * 2 : 8;
    scopes->frames_ = xrealloc(scopes->frames_, scopes->capacity_ * sizeof(ScopeFrame));
  }
  ScopeFrame *frame = &scopes->frames_[scopes->depth_++];
  frame->kind_ = kind;
  frame->start_ = scopes->visible_.size;
}

void Scope_pop(Scopes *scopes) {
  assert(scopes->depth_ && "no scope is open");
  size_t start = scopes->frames_[scopes->depth_ - 1].start_;
  // The latest first: each is then the head of its chain.
  for (size_t i = scopes->visible_.size; i > start; --i) {
    Decl *d = *VoidVector_at(&scopes->visible_, i - 1);
    Decl **head = chainOf(d->ident, d->ns_);
    assert(*head == d && "a declaration leaves its chain in the reverse order");
    *head = d->shadowed;
    // Not visible any more: it may be made visible again in another scope.
    d->scopeDepth_ = 0;
  }
  VoidVector_resize(&scopes->visible_, start, NULL);
  --scopes->depth_;
}

ScopeKind Scope_currentKind(const Scopes *scopes) {
  assert(scopes->depth_ && "no scope is open");
  return scopes->frames_[scopes->depth_ - 1].kind_;
}

/// Record a declaration just made in the innermost scope for those who want all of the file scope.
///
/// \param scopes The stack.
/// \param d The declaration.
static void record(Scopes *scopes, Decl *d) {
  if (scopes->depth_ == 1)
    VoidVector_pushBack(&scopes->fileDecls_, d);
}

void Scope_declare(Scopes *scopes, Decl *d, NameSpace ns) {
  assert(scopes->depth_ && "no scope is open");
  assert(d->ident && "an unnamed declaration cannot be visible");
  assert(d->scopeDepth_ == 0 && "declared twice");
  Decl **head = chainOf(d->ident, ns);
  d->shadowed = *head;
  d->ns_ = ns;
  d->scopeDepth_ = (unsigned)scopes->depth_;
  *head = d;
  VoidVector_pushBack(&scopes->visible_, d);
  record(scopes, d);
}

void Scope_declareAround(Scopes *scopes, Decl *d, NameSpace ns, ScopeKind kind) {
  assert(scopes->depth_ && "no scope is open");
  assert(d->ident && "an unnamed declaration cannot be visible");
  assert(d->scopeDepth_ == 0 && "declared twice");
  size_t depth = scopes->depth_;
  while (depth > 1 && scopes->frames_[depth - 1].kind_ != kind)
    --depth;
  if (depth == scopes->depth_) {
    Scope_declare(scopes, d, ns);
    return;
  }
  // Under what the inner scopes have of the name.
  Decl **at = chainOf(d->ident, ns);
  while (*at && (*at)->scopeDepth_ > depth)
    at = &(*at)->shadowed;
  d->shadowed = *at;
  *at = d;
  d->ns_ = ns;
  d->scopeDepth_ = (unsigned)depth;
  // Last among the declarations of its scope: those of the inner ones move up.
  size_t index = scopes->frames_[depth].start_;
  VoidVector_pushBack(&scopes->visible_, NULL);
  void **data = scopes->visible_.data;
  memmove(data + index + 1, data + index, (scopes->visible_.size - 1 - index) * sizeof(*data));
  data[index] = d;
  for (size_t i = depth; i < scopes->depth_; ++i)
    ++scopes->frames_[i].start_;
  if (depth == 1)
    VoidVector_pushBack(&scopes->fileDecls_, d);
}

void Scope_declareAgain(Scopes *scopes, Decl *d) {
  Scope_declare(scopes, d, (NameSpace)d->ns_);
}

void Scope_recordHidden(Scopes *scopes, Decl *d) {
  assert(scopes->depth_ && "no scope is open");
  assert(d->scopeDepth_ == 0 && "a visible declaration");
  record(scopes, d);
}

Decl *Scope_lookup(const Ident *id, NameSpace ns) {
  switch (ns) {
  case NS_ORDINARY:
    return id->ordinary;
  case NS_TAG:
    return id->tag;
  }
  assert(false && "unknown name space");
  return NULL;
}

Decl *Scope_lookupCurrent(const Scopes *scopes, const Ident *id, NameSpace ns) {
  // The declarations of a closed scope have left the chains, so a visible one made at the
  // current depth was made in the current scope.
  Decl *d = Scope_lookup(id, ns);
  return d && d->scopeDepth_ == scopes->depth_ ? d : NULL;
}

Decl *Scope_lookupFile(const Ident *id, NameSpace ns) {
  Decl *d = Scope_lookup(id, ns);
  while (d && d->scopeDepth_ > 1)
    d = d->shadowed;
  return d;
}

size_t Scope_fileDeclCount(const Scopes *scopes) {
  return scopes->fileDecls_.size;
}

Decl *Scope_fileDecl(const Scopes *scopes, size_t i) {
  assert(i < scopes->fileDecls_.size && "index out of range");
  return scopes->fileDecls_.data[i];
}

void Scope_listTag(Scopes *scopes, Decl *d) {
  assert(d->kind == DECL_TAG && "not a tag");
  ScopeKind kind = Scope_currentKind(scopes);
  if (kind != SCOPE_DECLARATION_LIST && kind != SCOPE_TYPE_PROTOTYPE && kind != SCOPE_PROTOTYPE)
    return;
  for (size_t i = 1; i < scopes->depth_; ++i) {
    if (scopes->frames_[i].kind_ == SCOPE_BLOCK)
      return;
  }
  ListedTag listed = {d, scopes->fileDecls_.size};
  GrowableBuffer_append(&scopes->listedTags_, &listed, sizeof(listed));
}

const ListedTag *Scope_listedTags(const Scopes *scopes, size_t *count) {
  *count = scopes->listedTags_.used / sizeof(ListedTag);
  return (const ListedTag *)scopes->listedTags_.data;
}

size_t Scope_visibleCount(const Scopes *scopes) {
  return scopes->visible_.size;
}

size_t Scope_firstVisible(const Scopes *scopes) {
  assert(scopes->depth_ && "no scope is open");
  return scopes->frames_[scopes->depth_ - 1].start_;
}

Decl *Scope_visible(const Scopes *scopes, size_t i) {
  assert(i < scopes->visible_.size && "index out of range");
  return scopes->visible_.data[i];
}
