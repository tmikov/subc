/// \file SemaTypo.c
/// Clang 18's typo correction, with its measured rules: the name of an undeclared identifier,
/// an unknown member and an undeclared function that is called are compared with the names that
/// could have been meant (their edit distance: insertions, deletions and replacements, case
/// sensitive), and the closest one is suggested if it is close enough and the only one that
/// close.

#include "SemaExprInternal.h"
#include "SemaTag.h"

#include "xmalloc.h"

#include <stdlib.h>
#include <string.h>

/// The keywords Clang adds to the candidates in an expression: those that start one.
static const char *const s_exprKeywords[] = {"sizeof", "_Alignof"};

/// The keywords Clang adds where a type name may start: the type specifiers and the
/// storage-class specifiers of C, as its AddKeywordsToConsumer() lists them for C11.
static const char *const s_typeKeywords[] = {
    "char",   "const",  "double", "enum",     "float",    "int",      "long",     "short",
    "signed", "struct", "union",  "unsigned", "void",     "volatile", "_Complex", "_Imaginary",
    "extern", "inline", "static", "typedef",  "restrict", "_Bool",    "typeof",
};

/// The search for the name closest to a typo.
typedef struct TypoSearch {
  /// The typo.
  const char *typo;
  /// Its length.
  size_t length;
  /// The distance of the best candidate so far; above every distance allowed while none.
  unsigned best;
  /// The name of the best candidate.
  const char *bestName;
  /// The declaration of the best candidate, or NULL for a keyword.
  const Decl *bestDecl;
  /// The member that is the best candidate, or NULL.
  const RecordMember *bestMember;
  /// Whether another candidate of another name is as close as the best one.
  bool tie;
  /// The least distance of a candidate, the invalid ones that are not suggested included; above
  /// every distance allowed while none.
  unsigned nearest;
  /// A row of the edit distance, xmalloc'ed, of length + 1 entries.
  unsigned *row;
} TypoSearch;

/// Start a search.
///
/// \param t The search.
/// \param typo The typo.
static void beginSearch(TypoSearch *t, const char *typo) {
  t->typo = typo;
  t->length = strlen(typo);
  t->best = UINT32_MAX;
  t->bestName = NULL;
  t->bestDecl = NULL;
  t->bestMember = NULL;
  t->nearest = UINT32_MAX;
  t->tie = false;
  t->row = xmalloc((t->length + 1) * sizeof(unsigned));
}

/// \param t The search.
/// \param name A candidate.
/// \param len Its length.
/// \param bound The largest distance of interest.
/// \return the edit distance of the typo and \p name (insertion, deletion and replacement each
///   1, case sensitive, as LLVM's edit_distance() with replacements), or a value above \p bound
///   once it is certain to be.
static unsigned editDistance(TypoSearch *t, const char *name, size_t len, unsigned bound) {
  unsigned *row = t->row;
  size_t n = t->length;
  for (size_t j = 0; j <= n; ++j)
    row[j] = (unsigned)j;
  for (size_t i = 1; i <= len; ++i) {
    unsigned prev = row[0];
    row[0] = (unsigned)i;
    unsigned best = row[0];
    for (size_t j = 1; j <= n; ++j) {
      unsigned old = row[j];
      unsigned replace = prev + (name[i - 1] == t->typo[j - 1] ? 0 : 1);
      unsigned v = row[j] + 1;
      if (row[j - 1] + 1 < v)
        v = row[j - 1] + 1;
      if (replace < v)
        v = replace;
      row[j] = v;
      prev = old;
      if (v < best)
        best = v;
    }
    if (best > bound)
      return bound + 1;
  }
  return row[n];
}

/// Compare a name with the typo, as Clang's TypoCorrectionConsumer::addName() does: a length too
/// far from the typo's (`|len(typo) - len(name)| * 3 > len(typo)`) or a distance above
/// `(len(typo) + 2) / 3` makes no candidate; a typo shorter than 3 characters has none.
///
/// \param t The search; a candidate is counted in its `nearest`.
/// \param name The name.
/// \return its distance, or UINT32_MAX if it is no candidate.
static unsigned candidateDistance(TypoSearch *t, const char *name) {
  size_t len = strlen(name);
  size_t minED = len > t->length ? len - t->length : t->length - len;
  if (t->length < 3 || (minED && t->length / minED < 3))
    return UINT32_MAX;
  unsigned bound = (unsigned)(t->length + 2) / 3;
  unsigned ed = editDistance(t, name, len, bound);
  if (ed > bound)
    return UINT32_MAX;
  if (ed < t->nearest)
    t->nearest = ed;
  return ed;
}

/// Consider a name for the typo.
///
/// \param t The search.
/// \param name The name.
/// \param d Its declaration, or NULL.
/// \param m The member it is, or NULL.
static void consider(TypoSearch *t, const char *name, const Decl *d, const RecordMember *m) {
  unsigned ed = candidateDistance(t, name);
  if (ed == UINT32_MAX)
    return;
  if (ed < t->best) {
    t->best = ed;
    t->bestName = name;
    t->bestDecl = d;
    t->bestMember = m;
    t->tie = false;
  } else if (ed == t->best && strcmp(name, t->bestName) != 0) {
    t->tie = true;
  }
}

/// End a search.
///
/// \param t The search.
/// \param strict Whether the typo must also be at least three times as long as the distance of the
///   nearest candidate (Clang's rule for members and functions).
/// \param out Receives the correction.
/// \return whether there is one.
static bool endSearch(TypoSearch *t, bool strict, TypoCorrection *out) {
  free(t->row);
  out->near = t->nearest && t->nearest != UINT32_MAX && !(strict && t->length / t->nearest < 3);
  if (!out->near || !t->bestName || t->tie)
    return false;
  out->name = t->bestName;
  out->decl = t->bestDecl;
  out->member = t->bestMember;
  return true;
}

/// The most typo corrections Clang tries in a translation unit (its `-fspell-checking-limit`).
#define TYPO_CORRECTION_LIMIT 50

/// \param s The state.
/// \return whether a typo correction may be tried, as Clang decides it: at most
///   TYPO_CORRECTION_LIMIT, the failed ones counted; and not once the diagnostics are silenced
///   (past a fatal error), where it would not be seen.
static bool mayCorrect(Sema *s) {
  if (s->typosCorrected_ >= TYPO_CORRECTION_LIMIT || SourceMgr_errorLimitReached(s->sm))
    return false;
  ++s->typosCorrected_;
  return true;
}

bool Sema_correctIdentifier(Sema *s, const Ident *id, bool typeKeywords, TypoCorrection *out) {
  out->near = false;
  if (!mayCorrect(s))
    return false;
  TypoSearch t;
  beginSearch(&t, id->name->str.data);
  size_t count = Scope_visibleCount(&s->scopes);
  for (size_t i = 0; i < count; ++i) {
    const Decl *d = Scope_visible(&s->scopes, i);
    if (!d->ident ||
        (d->kind != DECL_VAR && d->kind != DECL_FUNCTION && d->kind != DECL_PARAM &&
         d->kind != DECL_ENUM_CONST))
      continue;
    // The declaration lookup finds, not one hidden since; an implicit one too. An invalid one is
    // not suggested, as in Clang, nor a builtin that must be called: Clang takes that back wherever
    // an operator is around it.
    if (d->invalid || Sema_builtinMustBeCalled(d) || Scope_lookup(d->ident, NS_ORDINARY) != d)
      continue;
    consider(&t, d->ident->name->str.data, d, NULL);
  }
  for (size_t i = 0; i < sizeof s_exprKeywords / sizeof s_exprKeywords[0]; ++i)
    consider(&t, s_exprKeywords[i], NULL, NULL);
  if (typeKeywords) {
    for (size_t i = 0; i < sizeof s_typeKeywords / sizeof s_typeKeywords[0]; ++i)
      consider(&t, s_typeKeywords[i], NULL, NULL);
  }
  return endSearch(&t, false, out);
}

bool Sema_correctFunction(Sema *s, const Ident *id, TypoCorrection *out) {
  out->near = false;
  if (!mayCorrect(s))
    return false;
  TypoSearch t;
  beginSearch(&t, id->name->str.data);
  size_t count = Scope_visibleCount(&s->scopes);
  for (size_t i = 0; i < count; ++i) {
    const Decl *d = Scope_visible(&s->scopes, i);
    if (!d->ident || d->kind != DECL_FUNCTION || Scope_lookup(d->ident, NS_ORDINARY) != d)
      continue;
    consider(&t, d->ident->name->str.data, d, NULL);
  }
  // An implicit declaration is as near as any other, but Clang does not suggest it.
  return endSearch(&t, true, out) && !out->decl->implicit;
}

/// Add the named members of \p record, and those of its anonymous members at any depth, to the
/// search. As in Clang, an invalid one is not suggested; it is a candidate all the same.
///
/// \param t The search.
/// \param record A structure or union type.
static void considerMembers(TypoSearch *t, QualType record) {
  // The records still to look into: anonymous members may nest deeply, so off the machine stack.
  size_t count = 0, capacity = 8;
  QualType *pending = xmalloc(capacity * sizeof(QualType));
  pending[count++] = record;
  while (count) {
    QualType r = pending[--count];
    size_t n = RecordType_memberCount(r);
    for (size_t i = 0; i < n; ++i) {
      const RecordMember *m = RecordType_member(r, i);
      TypeKind k = QualType_kind(m->type);
      if (m->name) {
        if (!m->decl || !m->decl->invalid)
          consider(t, m->name->str.data, NULL, m);
        else
          candidateDistance(t, m->name->str.data);
      } else if (m->bitWidth < 0 && (k == TY_STRUCT || k == TY_UNION)) {
        if (count == capacity) {
          capacity *= 2;
          pending = xrealloc(pending, capacity * sizeof(QualType));
        }
        pending[count++] = m->type;
      }
    }
  }
  free(pending);
}

bool Sema_correctDesignator(Sema *s, QualType record, const UniqString *name, TypoCorrection *out) {
  out->near = false;
  if (!mayCorrect(s))
    return false;
  TypoSearch t;
  beginSearch(&t, name->str.data);
  size_t n = RecordType_memberCount(record);
  for (size_t i = 0; i < n; ++i) {
    const RecordMember *m = RecordType_member(record, i);
    if (m->name)
      consider(&t, m->name->str.data, NULL, m);
  }
  return endSearch(&t, true, out);
}

bool Sema_correctMember(Sema *s, QualType record, const UniqString *name, TypoCorrection *out) {
  out->near = false;
  if (!mayCorrect(s))
    return false;
  TypoSearch t;
  beginSearch(&t, name->str.data);
  considerMembers(&t, record);
  return endSearch(&t, true, out);
}
