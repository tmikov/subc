/// \file LayoutFixture.c
/// The reader of layout fixtures: a tokenizer of lines, a switch on their first word, and the
/// comparison of the `expect` lines with what the TypeTable built.

#include "LayoutFixture.h"

#include "PragmaPack.h"
#include "RecordLayout.h"
#include "TestSourceMgr.h"
#include "Type.h"
#include "xmalloc.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// The most tokens a line may have.
#define MAX_TOKENS 64
/// The most named things (records, enumerations, typedefs, objects) a fixture may define.
#define MAX_SYMBOLS 64
/// The most members a record may have.
#define MAX_MEMBERS 64
/// The most dimensions a member may have.
#define MAX_DIMS 4
/// The most members a path through anonymous members may cross.
#define MAX_PATH_DEPTH 8

/// A line of the text, split into tokens, without its comment.
typedef struct Line {
  /// The tokens, NUL-terminated, in the reader's copy of the text.
  char *toks[MAX_TOKENS];
  /// The number of tokens, at least 1.
  unsigned count;
  /// The line number in the text, from 1.
  unsigned lineNo;
} Line;

/// A thing a fixture defines, found by its key: `struct:S`, `union:U`, `enum:E`, `typedef:T` or
/// `object:o`.
typedef struct Symbol {
  /// The key, interned in the builder's string table.
  const UniqString *key;
  /// The type: the record, the enumeration, the typedef, the object's type.
  QualType type;
  /// The alignment of an object; 0 for the others.
  unsigned objectAlign;
} Symbol;

/// The attributes written on a line.
typedef struct Attrs {
  /// `packed`.
  bool packed;
  /// 0, or the largest `aligned(N)` (`aligned` alone: Target::defaultAttributeAligned), as a
  /// member or an object takes them.
  unsigned aligned;
  /// 0, or the `aligned(N)` combined as a record definition or a typedef takes them, in order
  /// (see TypeTable_typeAligned()).
  unsigned typeAligned;
  /// 0, or the largest `alignas(N)`.
  unsigned alignAs;
} Attrs;

/// The state of building one fixture on one target.
typedef struct Builder {
  /// The target under test.
  const Target *target;
  /// The name of the fixture.
  const char *fixture;
  /// The fixture's lines after its `fixture` line.
  const Line *lines;
  /// The number of \c lines.
  size_t count;
  /// The index of the next line to read.
  size_t pos;
  /// Holds the strings and the types.
  BumpAlloc alloc;
  /// The names of members and the keys of symbols.
  StringTable strings;
  /// The types.
  TypeTable tt;
  /// The `#pragma pack` state.
  PragmaPack pack;
  /// Receives the warnings of PragmaPack_apply(), which a well-formed fixture never causes.
  TestSourceMgr tsm;
  /// The things defined so far.
  Symbol symbols[MAX_SYMBOLS];
  /// The number of \c symbols.
  unsigned symbolCount;
  /// Receives the failures.
  LayoutFixtureResult *r;
} Builder;

void LayoutFixtureResult_init(LayoutFixtureResult *r) {
  memset(r, 0, sizeof(*r));
  StringBuffer_init(&r->errorNames);
  StringBuffer_init(&r->failures);
}

void LayoutFixtureResult_done(LayoutFixtureResult *r) {
  StringBuffer_done(&r->errorNames);
  StringBuffer_done(&r->failures);
}

/// Report a failure of the fixture being built.
///
/// \param b The builder.
/// \param line The line it concerns, or NULL.
/// \param format A printf format, and its arguments.
static void fail(Builder *b, const Line *line, const char *format, ...) COMPILER_FORMAT(3, 4);

static void fail(Builder *b, const Line *line, const char *format, ...) {
  StringBuffer_appendSprintf(&b->r->failures, "fixture %s, %s", b->fixture, b->target->name);
  if (line)
    StringBuffer_appendSprintf(&b->r->failures, ", line %u", line->lineNo);
  StringBuffer_append(&b->r->failures, ": ");
  va_list ap;
  va_start(ap, format);
  StringBuffer_appendVsprintf(&b->r->failures, format, ap);
  va_end(ap);
  StringBuffer_pushBack(&b->r->failures, '\n');
  ++b->r->failureCount;
}

/// \param a A string.
/// \param b A string.
/// \return whether they are equal.
static bool eq(const char *a, const char *b) {
  return strcmp(a, b) == 0;
}

/// \param b The builder.
/// \param text A NUL-terminated string.
/// \return \p text interned in the builder's string table.
static const UniqString *intern(Builder *b, const char *text) {
  return StringTable_getString(&b->strings, StringRef_fromCString(text));
}

/// \param b The builder.
/// \param kind The kind of the key (`struct`, `typedef`, ...).
/// \param name The name.
/// \return the key `kind:name`, interned.
static const UniqString *makeKey(Builder *b, const char *kind, const char *name) {
  StringBuffer sb;
  StringBuffer_init(&sb);
  StringBuffer_appendSprintf(&sb, "%s:%s", kind, name);
  const UniqString *key = intern(b, sb.data);
  StringBuffer_done(&sb);
  return key;
}

/// \param b The builder.
/// \param key A key.
/// \return the symbol with the key, or NULL.
static Symbol *findSymbol(Builder *b, const UniqString *key) {
  for (unsigned i = 0; i < b->symbolCount; ++i) {
    if (b->symbols[i].key == key)
      return &b->symbols[i];
  }
  return NULL;
}

/// Define a symbol.
///
/// \param b The builder.
/// \param line The defining line.
/// \param key Its key.
/// \param type Its type.
/// \param objectAlign The alignment of an object; 0 for the others.
static void addSymbol(
    Builder *b,
    const Line *line,
    const UniqString *key,
    QualType type,
    unsigned objectAlign) {
  if (findSymbol(b, key)) {
    fail(b, line, "%s defined twice", key->data);
    return;
  }
  if (b->symbolCount == MAX_SYMBOLS) {
    fail(b, line, "too many definitions");
    return;
  }
  Symbol *s = &b->symbols[b->symbolCount++];
  s->key = key;
  s->type = type;
  s->objectAlign = objectAlign;
}

/// \param text A decimal or hexadecimal number.
/// \param value Receives it.
/// \return whether \p text is such a number and nothing else.
static bool parseNumber(const char *text, uint64_t *value) {
  if (!*text || *text == '-' || *text == '+')
    return false;
  char *end;
  *value = strtoull(text, &end, 0);
  return *end == '\0';
}

/// Parse an attribute.
///
/// \param b The builder.
/// \param tok The token.
/// \param a Receives the attribute.
/// \return false if \p tok is not an attribute.
static bool parseAttr(Builder *b, const char *tok, Attrs *a) {
  if (eq(tok, "packed")) {
    a->packed = true;
    return true;
  }
  if (eq(tok, "aligned")) {
    unsigned n = b->target->defaultAttributeAligned;
    if (n > a->aligned)
      a->aligned = n;
    a->typeAligned = TypeTable_typeAligned(&b->tt, a->typeAligned, n);
    return true;
  }
  bool isAligned = strncmp(tok, "aligned(", 8) == 0;
  bool isAlignas = strncmp(tok, "alignas(", 8) == 0;
  if (!isAligned && !isAlignas)
    return false;
  char digits[32];
  size_t len = strlen(tok + 8);
  if (len < 2 || len > sizeof(digits) || tok[8 + len - 1] != ')')
    return false;
  memcpy(digits, tok + 8, len - 1);
  digits[len - 1] = '\0';
  uint64_t n;
  if (!parseNumber(digits, &n) || n == 0 || n > 1u << 20 || (n & (n - 1)) != 0)
    return false;
  unsigned *slot = isAligned ? &a->aligned : &a->alignAs;
  if (n > *slot)
    *slot = (unsigned)n;
  if (isAligned)
    a->typeAligned = TypeTable_typeAligned(&b->tt, a->typeAligned, (unsigned)n);
  return true;
}

/// The base types of the format, by their names.
static const struct {
  /// The name in the format.
  const char *name;
  /// The kind of the built-in type.
  TypeKind kind;
  /// Whether it is the complex type of \c kind.
  bool isComplex;
} kBaseTypes[] = {
    {"bool", TY_BOOL, false},     {"char", TY_CHAR, false},     {"schar", TY_SCHAR, false},
    {"uchar", TY_UCHAR, false},   {"short", TY_SHORT, false},   {"ushort", TY_USHORT, false},
    {"int", TY_INT, false},       {"sint", TY_INT, false},      {"uint", TY_UINT, false},
    {"long", TY_LONG, false},     {"ulong", TY_ULONG, false},   {"llong", TY_LLONG, false},
    {"ullong", TY_ULLONG, false}, {"int128", TY_INT128, false}, {"uint128", TY_UINT128, false},
    {"float", TY_FLOAT, false},   {"double", TY_DOUBLE, false}, {"ldouble", TY_LDOUBLE, false},
    {"cfloat", TY_FLOAT, true},   {"cdouble", TY_DOUBLE, true}, {"cldouble", TY_LDOUBLE, true},
};

/// Parse a TYPE token; `atomic:TYPE` is the atomic type of TYPE, `const:TYPE` and `volatile:TYPE`
/// TYPE as a declaration qualifies it.
///
/// \param b The builder.
/// \param line The line.
/// \param tok The token.
/// \param out Receives the type.
/// \return false (after reporting it) if \p tok names no type.
static bool parseType(Builder *b, const Line *line, const char *tok, QualType *out) {
  unsigned quals = 0;
  const char *rest = tok;
  for (;;) {
    if (strncmp(rest, "const:", 6) == 0) {
      quals |= QUAL_CONST;
      rest += 6;
    } else if (strncmp(rest, "volatile:", 9) == 0) {
      quals |= QUAL_VOLATILE;
      rest += 9;
    } else {
      break;
    }
  }
  if (quals) {
    if (!parseType(b, line, rest, out))
      return false;
    *out = TypeTable_declaredQualified(&b->tt, *out, quals);
    return true;
  }
  if (strncmp(tok, "atomic:", 7) == 0) {
    QualType value;
    if (!parseType(b, line, tok + 7, &value))
      return false;
    if (QualType_kind(value) == TY_ATOMIC) {
      fail(b, line, "'%s' is atomic twice", tok);
      return false;
    }
    *out = TypeTable_atomic(&b->tt, value);
    return true;
  }
  for (size_t i = 0; i < sizeof(kBaseTypes) / sizeof(kBaseTypes[0]); ++i) {
    if (!eq(tok, kBaseTypes[i].name))
      continue;
    *out = kBaseTypes[i].isComplex ? TypeTable_complex(&b->tt, kBaseTypes[i].kind)
                                   : TypeTable_builtin(&b->tt, kBaseTypes[i].kind);
    return true;
  }
  if (eq(tok, "ptr")) {
    *out = TypeTable_pointer(&b->tt, TypeTable_builtin(&b->tt, TY_VOID));
    return true;
  }
  bool isTag = strncmp(tok, "struct:", 7) == 0 || strncmp(tok, "union:", 6) == 0 ||
      strncmp(tok, "enum:", 5) == 0;
  const UniqString *key = isTag ? intern(b, tok) : makeKey(b, "typedef", tok);
  const Symbol *s = findSymbol(b, key);
  if (!s) {
    fail(b, line, "unknown type '%s'", tok);
    return false;
  }
  *out = s->type;
  return true;
}

/// The name and the dimensions of a member or an object, as in `arr[3][]`.
typedef struct Declarator {
  /// The name, in a buffer of its own.
  char name[64];
  /// The dimensions, outermost first; -1 for an empty one (a flexible array member).
  long long dims[MAX_DIMS];
  /// The number of dimensions.
  unsigned dimCount;
} Declarator;

/// Parse `NAME[DIM]...`.
///
/// \param tok The token.
/// \param d Receives the declarator.
/// \return whether \p tok is one.
static bool parseDeclarator(const char *tok, Declarator *d) {
  const char *bracket = strchr(tok, '[');
  size_t len = bracket ? (size_t)(bracket - tok) : strlen(tok);
  if (len == 0 || len >= sizeof(d->name))
    return false;
  memcpy(d->name, tok, len);
  d->name[len] = '\0';
  d->dimCount = 0;
  const char *p = bracket;
  while (p && *p) {
    if (*p != '[' || d->dimCount == MAX_DIMS)
      return false;
    const char *close = strchr(p, ']');
    if (!close)
      return false;
    char digits[32];
    size_t n = (size_t)(close - p - 1);
    if (n >= sizeof(digits))
      return false;
    memcpy(digits, p + 1, n);
    digits[n] = '\0';
    uint64_t v;
    if (n == 0)
      d->dims[d->dimCount++] = -1;
    else if (parseNumber(digits, &v))
      d->dims[d->dimCount++] = (long long)v;
    else
      return false;
    p = close + 1;
  }
  return true;
}

/// \param name A member's name.
/// \return whether it is `size` or `align`, the keys of a record's own size and alignment in
///   an `expect` line, which no member may have (at any depth, as measure-layout.py rejects).
static bool isReservedName(const char *name) {
  return eq(name, "size") || eq(name, "align");
}

/// \param b The builder.
/// \param elem The element type.
/// \param d The declarator.
/// \return \p elem with the dimensions of \p d applied.
static QualType applyDims(Builder *b, QualType elem, const Declarator *d) {
  QualType t = elem;
  for (unsigned i = d->dimCount; i-- > 0;) {
    if (d->dims[i] < 0)
      t = TypeTable_declaredArray(&b->tt, t, ARRAY_BOUND_UNKNOWN, 0, NULL);
    else
      t = TypeTable_declaredArray(&b->tt, t, ARRAY_BOUND_CONSTANT, (uint64_t)d->dims[i], NULL);
  }
  return t;
}

/// Act on a `pack` line.
///
/// \param b The builder.
/// \param l The line.
static void applyPack(Builder *b, const Line *l) {
  uint64_t n = 0;
  PragmaPackAction action;
  bool hasValue = false;
  unsigned next = 2;
  if (l->count == 1 || (l->count == 2 && eq(l->toks[1], "reset"))) {
    action = PRAGMA_PACK_RESET;
    next = l->count;
  } else if (eq(l->toks[1], "push")) {
    action = PRAGMA_PACK_PUSH;
  } else if (eq(l->toks[1], "pop")) {
    action = PRAGMA_PACK_POP;
  } else {
    action = PRAGMA_PACK_SET;
    next = 1;
  }
  if (next < l->count) {
    if (!parseNumber(l->toks[next], &n) || n > 16) {
      fail(b, l, "malformed pack line");
      return;
    }
    hasValue = true;
    ++next;
  }
  if (next != l->count || (action == PRAGMA_PACK_SET && !hasValue)) {
    fail(b, l, "malformed pack line");
    return;
  }
  PragmaPack_apply(&b->pack, &b->tsm.sm, NULL, action, hasValue, (unsigned)n, NULL);
}

/// Parse an ordinary member line: `TYPE NAME[DIM]... [:W] [ATTR...]` or `TYPE :W [ATTR...]`.
///
/// \param b The builder.
/// \param l The line.
/// \param m Receives the member.
/// \return false (after reporting it) if the line is malformed.
static bool parseMember(Builder *b, const Line *l, RecordMember *m) {
  QualType type;
  if (!parseType(b, l, l->toks[0], &type))
    return false;
  unsigned i = 1;
  Declarator d;
  memset(&d, 0, sizeof(d));
  bool named = i < l->count && l->toks[i][0] != ':';
  if (named) {
    if (!parseDeclarator(l->toks[i], &d)) {
      fail(b, l, "malformed member '%s'", l->toks[i]);
      return false;
    }
    if (isReservedName(d.name)) {
      fail(b, l, "a member may not be named '%s'", d.name);
      return false;
    }
    ++i;
  }
  if (i < l->count && l->toks[i][0] == ':') {
    uint64_t w;
    if (!parseNumber(l->toks[i] + 1, &w) || w > 128) {
      fail(b, l, "malformed width '%s'", l->toks[i]);
      return false;
    }
    m->bitWidth = (int)w;
    ++i;
  } else if (!named) {
    fail(b, l, "a member without a name or a width");
    return false;
  }
  Attrs a;
  memset(&a, 0, sizeof(a));
  for (; i < l->count; ++i) {
    if (!parseAttr(b, l->toks[i], &a)) {
      fail(b, l, "unknown attribute '%s'", l->toks[i]);
      return false;
    }
  }
  if (!QualType_isComplete(type)) {
    fail(b, l, "a member of an incomplete type '%s'", l->toks[0]);
    return false;
  }
  m->name = named ? intern(b, d.name) : NULL;
  m->type = applyDims(b, type, &d);
  m->alignedAttr = a.aligned;
  m->alignAs = a.alignAs;
  m->packed = a.packed;
  return true;
}

/// Parse the members of a record up to its `end` line and complete the record. On the `end`
/// line of a nested record, the attributes before the member's name (alignas excepted) are the
/// record's.
///
/// \param b The builder.
/// \param rec The record, incomplete.
/// \param attrs The attributes on its opening line.
/// \param openPack The `#pragma pack` value at its opening line.
/// \param nested Whether it is a nested record, whose `end` line may name a member.
/// \param end Receives the `end` line.
/// \param endPos Receives the index in it of the first token after the record's attributes.
/// \param endAlignAs Receives the largest alignas before that token (0: none).
/// \return false (after reporting it) if the record is malformed.
static bool parseRecord(
    Builder *b,
    QualType rec,
    Attrs attrs,
    unsigned openPack,
    bool nested,
    const Line **end,
    unsigned *endPos,
    unsigned *endAlignAs);

/// Parse a nested record member, from its `struct` or `union` line to its `end` line.
///
/// \param b The builder.
/// \param l The `struct` or `union` line.
/// \param m Receives the member.
/// \return false (after reporting it) if the member is malformed.
static bool parseNestedMember(Builder *b, const Line *l, RecordMember *m) {
  Attrs typeAttrs, memberAttrs;
  memset(&typeAttrs, 0, sizeof(typeAttrs));
  memset(&memberAttrs, 0, sizeof(memberAttrs));
  for (unsigned i = 1; i < l->count; ++i) {
    if (!parseAttr(b, l->toks[i], &typeAttrs)) {
      fail(b, l, "unknown attribute '%s'", l->toks[i]);
      return false;
    }
  }
  // alignas belongs to the member wherever it is written.
  memberAttrs.alignAs = typeAttrs.alignAs;
  typeAttrs.alignAs = 0;
  QualType rec = TypeTable_newRecord(&b->tt, eq(l->toks[0], "union"), NULL);
  const Line *end;
  unsigned pos, alignAs;
  if (!parseRecord(b, rec, typeAttrs, PragmaPack_current(&b->pack), true, &end, &pos, &alignAs))
    return false;
  if (alignAs > memberAttrs.alignAs)
    memberAttrs.alignAs = alignAs;
  Declarator d;
  memset(&d, 0, sizeof(d));
  if (pos < end->count) {
    if (!parseDeclarator(end->toks[pos], &d)) {
      fail(b, end, "malformed member '%s'", end->toks[pos]);
      return false;
    }
    if (isReservedName(d.name)) {
      fail(b, end, "a member may not be named '%s'", d.name);
      return false;
    }
    for (++pos; pos < end->count; ++pos) {
      if (!parseAttr(b, end->toks[pos], &memberAttrs)) {
        fail(b, end, "unknown attribute '%s'", end->toks[pos]);
        return false;
      }
    }
  }
  m->name = d.name[0] ? intern(b, d.name) : NULL;
  m->type = applyDims(b, rec, &d);
  m->alignedAttr = memberAttrs.aligned;
  m->alignAs = memberAttrs.alignAs;
  m->packed = memberAttrs.packed;
  return true;
}

static bool parseRecord(
    Builder *b,
    QualType rec,
    Attrs attrs,
    unsigned openPack,
    bool nested,
    const Line **end,
    unsigned *endPos,
    unsigned *endAlignAs) {
  RecordMember members[MAX_MEMBERS];
  size_t count = 0;
  for (;;) {
    if (b->pos == b->count) {
      fail(b, NULL, "a record without 'end'");
      return false;
    }
    const Line *l = &b->lines[b->pos++];
    const char *w = l->toks[0];
    if (eq(w, "end")) {
      *end = l;
      break;
    }
    if (eq(w, "pack")) {
      applyPack(b, l);
      continue;
    }
    if (count == MAX_MEMBERS) {
      fail(b, l, "too many members");
      return false;
    }
    RecordMember *m = &members[count++];
    memset(m, 0, sizeof(*m));
    m->bitWidth = -1;
    bool ok = eq(w, "struct") || eq(w, "union") ? parseNestedMember(b, l, m) : parseMember(b, l, m);
    if (!ok)
      return false;
  }

  // The record's own attributes on the end line of a nested record, after those on its opening
  // line.
  unsigned pos = 1;
  *endAlignAs = 0;
  Attrs endAttrs;
  memset(&endAttrs, 0, sizeof(endAttrs));
  endAttrs.typeAligned = attrs.typeAligned;
  while (pos < (*end)->count && parseAttr(b, (*end)->toks[pos], &endAttrs))
    ++pos;
  if (!nested && (*end)->count != 1) {
    fail(b, *end, "malformed end line");
    return false;
  }
  *endAlignAs = endAttrs.alignAs;
  *endPos = pos;
  RecordAttrs ra;
  ra.packed = attrs.packed || endAttrs.packed;
  ra.alignedAttr = endAttrs.typeAligned;
  ra.pragmaPackAtOpen = openPack;
  ra.pragmaPackAtClose = PragmaPack_current(&b->pack);
  TypeTable_completeRecord(&b->tt, rec, members, count, &ra);
  return true;
}

/// Build a top-level record: `struct TAG [ATTR...]` or `union TAG [ATTR...]`, its members and
/// its `end` line.
///
/// \param b The builder.
/// \param l The opening line.
static void buildRecord(Builder *b, const Line *l) {
  if (l->count < 2) {
    fail(b, l, "a record without a tag");
    return;
  }
  Attrs attrs;
  memset(&attrs, 0, sizeof(attrs));
  for (unsigned i = 2; i < l->count; ++i) {
    if (!parseAttr(b, l->toks[i], &attrs) || attrs.alignAs) {
      fail(b, l, "bad attribute '%s' on a record", l->toks[i]);
      return;
    }
  }
  bool isUnion = eq(l->toks[0], "union");
  QualType rec = TypeTable_newRecord(&b->tt, isUnion, intern(b, l->toks[1]));
  addSymbol(b, l, makeKey(b, l->toks[0], l->toks[1]), rec, 0);
  const Line *end;
  unsigned pos, alignAs;
  parseRecord(b, rec, attrs, PragmaPack_current(&b->pack), false, &end, &pos, &alignAs);
}

/// Build an enumeration: `enum TAG [packed] [aligned(N)] V...`.
///
/// \param b The builder.
/// \param l The line.
static void buildEnum(Builder *b, const Line *l) {
  if (l->count < 2) {
    fail(b, l, "an enumeration without a tag");
    return;
  }
  Attrs attrs;
  memset(&attrs, 0, sizeof(attrs));
  unsigned i = 2;
  while (i < l->count && parseAttr(b, l->toks[i], &attrs)) {
    if (attrs.alignAs) {
      fail(b, l, "bad attribute '%s' on an enumeration", l->toks[i]);
      return;
    }
    ++i;
  }
  EnumValue values[MAX_TOKENS];
  QualType types[MAX_TOKENS];
  EnumValue converted[MAX_TOKENS];
  size_t count = 0;
  for (; i < l->count; ++i) {
    const char *tok = l->toks[i];
    bool negative = *tok == '-';
    uint64_t v;
    if (!parseNumber(tok + negative, &v)) {
      fail(b, l, "malformed value '%s'", tok);
      return;
    }
    EnumValue *ev = &values[count++];
    ev->lo = negative ? 0 - v : v;
    ev->hi = negative && v ? ~UINT64_C(0) : 0;
    ev->isUnsigned = !negative && v > (uint64_t)INT64_MAX;
    ev->wrapped = false;
  }
  QualType en = TypeTable_newEnum(&b->tt, intern(b, l->toks[1]));
  StringBuffer warning;
  StringBuffer_init(&warning);
  TypeTable_completeEnum(
      &b->tt, en, values, count, attrs.packed, attrs.aligned, types, converted, &warning);
  StringBuffer_done(&warning);
  addSymbol(b, l, makeKey(b, "enum", l->toks[1]), en, 0);
}

/// Build a typedef: `typedef NAME[DIM]... TYPE [ATTR...]` (`packed` is ignored, as both compilers
/// ignore it on a typedef).
///
/// \param b The builder.
/// \param l The line.
static void buildTypedef(Builder *b, const Line *l) {
  QualType type;
  if (l->count < 3 || !parseType(b, l, l->toks[2], &type))
    return;
  Declarator d;
  if (!parseDeclarator(l->toks[1], &d) || (d.dimCount && !QualType_isComplete(type))) {
    fail(b, l, "malformed typedef '%s'", l->toks[1]);
    return;
  }
  type = applyDims(b, type, &d);
  Attrs attrs;
  memset(&attrs, 0, sizeof(attrs));
  for (unsigned i = 3; i < l->count; ++i) {
    if (!parseAttr(b, l->toks[i], &attrs) || attrs.alignAs) {
      fail(b, l, "bad attribute '%s' on a typedef", l->toks[i]);
      return;
    }
  }
  QualType td = TypeTable_typedef(&b->tt, intern(b, d.name), type, attrs.typeAligned);
  addSymbol(b, l, makeKey(b, "typedef", d.name), td, 0);
}

/// Build an object: `object NAME[DIM]... TYPE [ATTR...]`, its alignment through
/// TypeTable_objectAlign().
///
/// \param b The builder.
/// \param l The line.
static void buildObject(Builder *b, const Line *l) {
  QualType type;
  if (l->count < 3 || !parseType(b, l, l->toks[2], &type))
    return;
  Declarator d;
  if (!parseDeclarator(l->toks[1], &d)) {
    fail(b, l, "malformed object '%s'", l->toks[1]);
    return;
  }
  if (QualType_isComplete(type))
    type = applyDims(b, type, &d);
  if (!QualType_isComplete(type)) {
    fail(b, l, "an object of an incomplete type '%s'", l->toks[2]);
    return;
  }
  Attrs attrs;
  memset(&attrs, 0, sizeof(attrs));
  for (unsigned i = 3; i < l->count; ++i) {
    if (!parseAttr(b, l->toks[i], &attrs) || attrs.packed) {
      fail(b, l, "bad attribute '%s' on an object", l->toks[i]);
      return;
    }
  }
  unsigned align = TypeTable_objectAlign(&b->tt, type, attrs.aligned, attrs.alignAs);
  addSymbol(b, l, makeKey(b, "object", d.name), type, align);
}

/// \param list A comma-separated list of target names.
/// \param name A target name.
/// \return whether \p name is in \p list.
static bool targetListHas(const char *list, const char *name) {
  size_t len = strlen(name);
  for (const char *p = list; *p;) {
    const char *comma = strchr(p, ',');
    size_t n = comma ? (size_t)(comma - p) : strlen(p);
    if (n == len && strncmp(p, name, len) == 0)
      return true;
    if (!comma)
      break;
    p = comma + 1;
  }
  return false;
}

/// Find a member by its path through named members (`n.p`), each component also found among
/// the members of anonymous members.
///
/// \param b The builder.
/// \param rec The record.
/// \param path The path.
/// \param bitOffset Receives the member's offset from the start of \p rec, in bits.
/// \return the member, or NULL if there is none.
static const RecordMember *
findPath(Builder *b, QualType rec, const char *path, uint64_t *bitOffset) {
  char buf[128];
  if (strlen(path) >= sizeof(buf))
    return NULL;
  strcpy(buf, path);
  QualType cur = rec;
  const RecordMember *m = NULL;
  *bitOffset = 0;
  for (char *comp = strtok(buf, "."); comp; comp = strtok(NULL, ".")) {
    TypeKind k = QualType_kind(cur);
    if (k != TY_STRUCT && k != TY_UNION)
      return NULL;
    size_t indices[MAX_PATH_DEPTH], depth;
    uint64_t off;
    if (!RecordType_findMember(cur, intern(b, comp), indices, MAX_PATH_DEPTH, &depth, &off))
      return NULL;
    *bitOffset += off;
    QualType t = cur;
    for (size_t i = 0; i < depth; ++i) {
      m = RecordType_member(t, indices[i]);
      t = m->type;
    }
    cur = t;
  }
  return m;
}

/// Compare one value with its expectation, reporting a difference.
///
/// \param b The builder.
/// \param l The `expect` line.
/// \param what What the value is (`struct:S size`).
/// \param actual The value built.
/// \param expected The value expected.
static void
compare(Builder *b, const Line *l, const char *what, const char *actual, const char *expected) {
  if (!eq(actual, expected))
    fail(b, l, "%s=%s, expected %s", what, actual, expected);
}

/// Check an `expect` line whose targets include the target under test.
///
/// \param b The builder.
/// \param l The line.
static void checkExpect(Builder *b, const Line *l) {
  if (l->count < 3) {
    fail(b, l, "malformed expect line");
    return;
  }
  // `error` is the one expectation without a `key=value` pair; such a fixture is not built.
  if (l->count == 3) {
    fail(b, l, "an expect line without an expectation");
    return;
  }
  const char *item = l->toks[2];
  const Symbol *s = findSymbol(b, intern(b, item));
  if (!s) {
    fail(b, l, "nothing named %s", item);
    return;
  }
  // A record whose definition failed stays incomplete; a too large one has no size.
  if (!QualType_isComplete(s->type)) {
    fail(b, l, "%s was not built", item);
    return;
  }
  if (QualType_isTooLarge(s->type)) {
    fail(b, l, "%s is too large", item);
    return;
  }
  bool isRecord = strncmp(item, "struct:", 7) == 0 || strncmp(item, "union:", 6) == 0;
  for (unsigned i = 3; i < l->count; ++i) {
    char *eqSign = strchr(l->toks[i], '=');
    if (!eqSign) {
      fail(b, l, "malformed expectation '%s'", l->toks[i]);
      continue;
    }
    char key[128];
    size_t keyLen = (size_t)(eqSign - l->toks[i]);
    if (keyLen >= sizeof(key)) {
      fail(b, l, "malformed expectation '%s'", l->toks[i]);
      continue;
    }
    memcpy(key, l->toks[i], keyLen);
    key[keyLen] = '\0';
    const char *expected = eqSign + 1;
    char what[300], actual[64];
    snprintf(what, sizeof(what), "%s %s", item, key);
    if (eq(key, "size")) {
      snprintf(actual, sizeof(actual), "%llu", (unsigned long long)QualType_sizeOf(s->type));
    } else if (eq(key, "align")) {
      unsigned a = s->objectAlign ? s->objectAlign : QualType_alignOf(s->type);
      snprintf(actual, sizeof(actual), "%u", a);
    } else if (isRecord) {
      uint64_t bits;
      const RecordMember *m = findPath(b, s->type, key, &bits);
      if (!m) {
        fail(b, l, "%s: no such member", what);
        continue;
      }
      if (m->bitWidth >= 0)
        snprintf(actual, sizeof(actual), "b%llu:%d", (unsigned long long)bits, m->bitWidth);
      else if (bits % 8 != 0)
        snprintf(actual, sizeof(actual), "b%llu", (unsigned long long)bits);
      else
        snprintf(actual, sizeof(actual), "%llu", (unsigned long long)(bits / 8));
    } else {
      fail(b, l, "%s: not a size or an alignment", what);
      continue;
    }
    compare(b, l, what, actual, expected);
  }
}

/// Build one fixture on the builder's target and check its expectations.
///
/// \param b The builder, with its fixture's lines.
static void buildFixture(Builder *b) {
  while (b->pos < b->count) {
    const Line *l = &b->lines[b->pos++];
    const char *w = l->toks[0];
    if (eq(w, "pack"))
      applyPack(b, l);
    else if (eq(w, "enum"))
      buildEnum(b, l);
    else if (eq(w, "typedef"))
      buildTypedef(b, l);
    else if (eq(w, "object"))
      buildObject(b, l);
    else if (eq(w, "struct") || eq(w, "union"))
      buildRecord(b, l);
    else if (eq(w, "expect")) {
      if (l->count >= 2 && targetListHas(l->toks[1], b->target->name))
        checkExpect(b, l);
    } else if (eq(w, "arrays")) {
      // Which compiler was measured: the type table has one rule for arrays.
      if (l->count != 2 || !eq(l->toks[1], "clang"))
        fail(b, l, "malformed arrays line");
    } else
      fail(b, l, "unknown line '%s'", w);
  }
  if (TestSourceMgr_getDiagnosticCount(&b->tsm)) {
    fail(b, NULL, "a diagnostic: %s", TestSourceMgr_getDiagnostic(&b->tsm, 0)->message);
  }
}

/// Split \p text into lines of tokens, without comments and empty lines.
///
/// \param text A modifiable copy of the text; the tokens point into it.
/// \param count Receives the number of lines.
/// \param bad Receives the number of the first line with too many tokens, or 0.
/// \return the lines (free them).
static Line *splitLines(char *text, size_t *count, unsigned *bad) {
  size_t cap = 256, n = 0;
  Line *lines = xmalloc(cap * sizeof(Line));
  unsigned lineNo = 0;
  *bad = 0;
  for (char *p = text; *p;) {
    char *nl = strchr(p, '\n');
    char *next = nl ? nl + 1 : p + strlen(p);
    if (nl)
      *nl = '\0';
    char *hash = strchr(p, '#');
    if (hash)
      *hash = '\0';
    ++lineNo;
    Line l;
    l.count = 0;
    l.lineNo = lineNo;
    for (char *tok = strtok(p, " \t\r"); tok; tok = strtok(NULL, " \t\r")) {
      if (l.count == MAX_TOKENS) {
        if (!*bad)
          *bad = lineNo;
        break;
      }
      l.toks[l.count++] = tok;
    }
    if (l.count) {
      if (n == cap) {
        cap *= 2;
        lines = xrealloc(lines, cap * sizeof(Line));
      }
      lines[n++] = l;
    }
    p = next;
  }
  *count = n;
  return lines;
}

void LayoutFixture_run(const char *text, const Target *target, LayoutFixtureResult *r) {
  char *copy = xstrdup(text);
  size_t count;
  unsigned bad;
  Line *lines = splitLines(copy, &count, &bad);
  if (bad) {
    StringBuffer_appendSprintf(&r->failures, "line %u: too many tokens\n", bad);
    ++r->failureCount;
  }
  if (count && !eq(lines[0].toks[0], "fixture")) {
    StringBuffer_appendSprintf(&r->failures, "line %u: outside a fixture\n", lines[0].lineNo);
    ++r->failureCount;
  }
  for (size_t start = 0; start < count;) {
    size_t end = start + 1;
    while (end < count && !eq(lines[end].toks[0], "fixture"))
      ++end;
    const Line *head = &lines[start];
    if (!eq(head->toks[0], "fixture")) {
      start = end;
      continue;
    }
    ++r->fixtureCount;
    const char *name = head->count == 2 ? head->toks[1] : "?";
    bool isError = false, hasExpect = false;
    for (size_t i = start + 1; i < end; ++i) {
      const Line *l = &lines[i];
      if (eq(l->toks[0], "expect")) {
        if (l->count < 2 || !targetListHas(l->toks[1], target->name))
          continue;
        hasExpect = true;
        if (l->count == 3 && eq(l->toks[2], "error"))
          isError = true;
      }
    }
    if (isError) {
      if (r->errorNames.length)
        StringBuffer_pushBack(&r->errorNames, ' ');
      StringBuffer_append(&r->errorNames, name);
    } else if (!hasExpect) {
      StringBuffer_appendSprintf(
          &r->failures, "fixture %s, %s: no expectation\n", name, target->name);
      ++r->failureCount;
    } else {
      ++r->runCount;
      Builder b;
      memset(&b, 0, sizeof(b));
      b.target = target;
      b.fixture = name;
      b.lines = lines + start + 1;
      b.count = end - start - 1;
      b.r = r;
      BumpAlloc_init(&b.alloc, 4096, 65536, 1024);
      StringTable_init(&b.strings, &b.alloc);
      TypeTable_init(&b.tt, target, &b.alloc, &b.strings);
      PragmaPack_init(&b.pack, target);
      TestSourceMgr_init(&b.tsm);
      buildFixture(&b);
      TestSourceMgr_done(&b.tsm);
      PragmaPack_done(&b.pack);
      TypeTable_done(&b.tt);
      StringTable_done(&b.strings);
      BumpAlloc_done(&b.alloc);
    }
    start = end;
  }
  free(lines);
  free(copy);
}

bool LayoutFixture_readFile(const char *path, StringBuffer *out) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
  char buf[4096];
  size_t n;
  while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
    StringBuffer_appendSequence(out, buf, buf + n);
  bool ok = !ferror(f);
  fclose(f);
  return ok;
}
