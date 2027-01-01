/// \file Attr.c
/// The table of the GNU attributes Clang 18 knows, and the lists of parsed attributes.

#include "Attr.h"

#include <assert.h>
#include <string.h>

/// The places in kSubjects of the sets of declarations of the table.
enum {
  /// No restriction.
  SUBJECTS_ANYTHING,
#define ATTR_SUBJECTS(id, on, isError, text) SUBJECTS_##id,
#include "attrs.def"
};

/// What the attributes can be on, by the `SUBJECTS_` constants.
static const AttrSubjects kSubjects[] = {
    {0, false, NULL},
#define ATTR_SUBJECTS(id, on, isError, text) {on, isError, text},
#include "attrs.def"
};

/// The names of the table for the flags and the numbers.
enum {
  F_GCC = ATTR_FLAG_GCC,
  F_TYPE = ATTR_FLAG_TYPE,
  F_X86_64 = ATTR_FLAG_X86_64,
  F_AARCH64 = ATTR_FLAG_AARCH64,
  F_KEPT_FUNCTION = ATTR_FLAG_KEPT_FUNCTION,
  F_KEPT_OBJECT = ATTR_FLAG_KEPT_OBJECT,
  F_SKIP_ARGS = ATTR_FLAG_SKIP_ARGS,
  F_IDENT = ATTR_FLAG_IDENT,
  F_IDENTS = ATTR_FLAG_IDENTS,
  F_SILENT = ATTR_FLAG_SILENT,
  F_CALL_X86_64 = ATTR_FLAG_CALL_X86_64,
  F_CALL_AARCH64 = ATTR_FLAG_CALL_AARCH64,
  F_LATE = ATTR_FLAG_LATE,
  F_LOCK = ATTR_FLAG_UNEVALUATED | ATTR_FLAG_LATE,
  F_PARAMS = ATTR_FLAG_PARAMS,
  MANY = ATTR_ARGS_MANY,
  ALL = ATTR_STRINGS_ALL,
};

/// The attributes, sorted by name (bytewise).
static const AttrInfo kAttrs[] = {
#define ATTR(name, kind, action, flags, subjects, min, max, strings) \
  {#name, ATTR_##kind, ATTR_##action, min, max, strings, SUBJECTS_##subjects, flags},
#include "attrs.def"
};

StringRef Attr_normalizeName(StringRef spelling) {
  if (spelling.length >= 4 && spelling.data[0] == '_' && spelling.data[1] == '_' &&
      spelling.data[spelling.length - 1] == '_' && spelling.data[spelling.length - 2] == '_')
    return StringRef_substr(spelling, 2, spelling.length - 4);
  return spelling;
}

/// \param name A name.
/// \param entry A name of the table, NUL-terminated.
/// \return a negative, zero or positive value as \p name sorts before, as or after \p entry.
static int compareName(StringRef name, const char *entry) {
  size_t len = strlen(entry);
  size_t n = name.length < len ? name.length : len;
  int c = n ? memcmp(name.data, entry, n) : 0;
  if (c)
    return c;
  return name.length < len ? -1 : name.length > len ? 1 : 0;
}

const AttrInfo *Attr_lookup(StringRef spelling, const Target *target) {
  StringRef name = Attr_normalizeName(spelling);
  size_t lo = 0, hi = sizeof(kAttrs) / sizeof(kAttrs[0]);
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2;
    int c = compareName(name, kAttrs[mid].name);
    if (c < 0) {
      hi = mid;
    } else if (c > 0) {
      lo = mid + 1;
    } else {
      const AttrInfo *info = &kAttrs[mid];
      if ((info->flags & ATTR_FLAG_X86_64) && target->arch != TARGET_ARCH_X86_64)
        return NULL;
      if ((info->flags & ATTR_FLAG_AARCH64) && target->arch != TARGET_ARCH_AARCH64)
        return NULL;
      return info;
    }
  }
  return NULL;
}

const AttrSubjects *Attr_subjects(const AttrInfo *info) {
  return &kSubjects[info->subjects];
}

bool Attr_isStatementOnly(const AttrInfo *info) {
  unsigned on = kSubjects[info->subjects].on;
  return on && !(on & ~(unsigned)ATTR_ON_STATEMENTS);
}

size_t Attr_tableSize(void) {
  return sizeof(kAttrs) / sizeof(kAttrs[0]);
}

const AttrInfo *Attr_tableEntry(size_t i) {
  assert(i < Attr_tableSize() && "index out of range");
  return &kAttrs[i];
}

void AttrList_init(AttrList *list) {
  list->first = list->last = NULL;
}

void AttrList_append(AttrList *list, Attr *a) {
  a->next = NULL;
  if (list->last)
    list->last->next = a;
  else
    list->first = a;
  list->last = a;
}

void AttrList_appendList(AttrList *list, AttrList *other) {
  if (!other->first)
    return;
  if (list->last)
    list->last->next = other->first;
  else
    list->first = other->first;
  list->last = other->last;
  other->first = other->last = NULL;
}

bool AttrList_has(const AttrList *list, AttrKind kind) {
  return AttrList_find(list, kind) != NULL;
}

const Attr *AttrList_find(const AttrList *list, AttrKind kind) {
  for (const Attr *a = list->first; a; a = a->next) {
    if (a->kind == kind)
      return a;
  }
  return NULL;
}

const AttrArg *Attr_firstArg(const Attr *a) {
  static const AttrArg kNone = {.ident = NULL};
  return a->argCount ? a->args : &kNone;
}

bool Attr_hasNoReturn(const Attr *a) {
  while (a && (a->kind != ATTR_NORETURN || a->argCount))
    a = a->next;
  return a != NULL;
}

bool AttrList_hasRejected(const AttrList *list) {
  for (const Attr *a = list->first; a; a = a->next) {
    if (a->info && a->info->action == ATTR_REJECT && a->kind != ATTR_MS_STRUCT)
      return true;
  }
  return false;
}
