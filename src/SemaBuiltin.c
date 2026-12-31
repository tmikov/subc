/// \file SemaBuiltin.c
/// The builtin functions and the GNU and C11 primary expressions that are not calls: the
/// builtins whose calls sema folds or checks itself (`__builtin_expect`, `__builtin_strlen`, the
/// floating constants...), `_Generic`,
/// `__builtin_choose_expr`, `__builtin_types_compatible_p`, `__builtin_offsetof`,
/// `__builtin_va_arg`, the GNU statement expression at file scope, and the type of `__typeof__`
/// of an expression, with Clang 18's diagnostics.

#include "SemaBuiltinInternal.h"
#include "SemaExprInternal.h"
#include "SemaTag.h"
#include "StringBuffer.h"
#include "UintptrVoidTable.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/// A builtin whose calls sema folds or checks itself, and its id.
typedef struct SpecialBuiltin {
  /// The name.
  const char *name;
  /// The id; several names may share one (the `l` and `ll` forms of `__builtin_clz`...).
  BuiltinId id;
} SpecialBuiltin;

/// The builtins whose calls sema folds or checks itself.
static const SpecialBuiltin kSpecial[] = {
    {"__builtin_constant_p", BUILTIN_CONSTANT_P},
    {"__builtin_classify_type", BUILTIN_CLASSIFY_TYPE},
    {"__builtin_object_size", BUILTIN_OBJECT_SIZE},
    {"__builtin_dynamic_object_size", BUILTIN_OBJECT_SIZE},
    {"__builtin_expect", BUILTIN_EXPECT},
    {"__builtin_expect_with_probability", BUILTIN_EXPECT},
    {"__builtin_strlen", BUILTIN_STRLEN},
    {"__builtin_huge_val", BUILTIN_HUGE_VAL},
    {"__builtin_huge_valf", BUILTIN_HUGE_VALF},
    {"__builtin_huge_vall", BUILTIN_HUGE_VALL},
    {"__builtin_inf", BUILTIN_INF},
    {"__builtin_inff", BUILTIN_INFF},
    {"__builtin_infl", BUILTIN_INFL},
    {"__builtin_nan", BUILTIN_NAN},
    {"__builtin_nanf", BUILTIN_NANF},
    {"__builtin_nanl", BUILTIN_NANL},
    {"__builtin_nans", BUILTIN_NANS},
    {"__builtin_nansf", BUILTIN_NANSF},
    {"__builtin_nansl", BUILTIN_NANSL},
    {"__builtin_align_up", BUILTIN_ALIGN_UP},
    {"__builtin_align_down", BUILTIN_ALIGN_DOWN},
    {"__builtin_is_aligned", BUILTIN_IS_ALIGNED},
    {"__c11_atomic_is_lock_free", BUILTIN_C11_ATOMIC_IS_LOCK_FREE},
    {"__atomic_is_lock_free", BUILTIN_ATOMIC_IS_LOCK_FREE},
    {"__atomic_always_lock_free", BUILTIN_ATOMIC_ALWAYS_LOCK_FREE},
    {"__builtin_clz", BUILTIN_CLZ},
    {"__builtin_clzl", BUILTIN_CLZ},
    {"__builtin_clzll", BUILTIN_CLZ},
    {"__builtin_ctz", BUILTIN_CTZ},
    {"__builtin_ctzl", BUILTIN_CTZ},
    {"__builtin_ctzll", BUILTIN_CTZ},
    {"__builtin_popcount", BUILTIN_POPCOUNT},
    {"__builtin_popcountl", BUILTIN_POPCOUNT},
    {"__builtin_popcountll", BUILTIN_POPCOUNT},
    {"__builtin_parity", BUILTIN_PARITY},
    {"__builtin_parityl", BUILTIN_PARITY},
    {"__builtin_parityll", BUILTIN_PARITY},
    {"__builtin_ffs", BUILTIN_FFS},
    {"__builtin_ffsl", BUILTIN_FFS},
    {"__builtin_ffsll", BUILTIN_FFS},
    {"__builtin_clrsb", BUILTIN_CLRSB},
    {"__builtin_clrsbl", BUILTIN_CLRSB},
    {"__builtin_clrsbll", BUILTIN_CLRSB},
    {"__builtin_eh_return_data_regno", BUILTIN_EH_RETURN_DATA_REGNO},
    {"__builtin_bswap16", BUILTIN_BSWAP},
    {"__builtin_bswap32", BUILTIN_BSWAP},
    {"__builtin_bswap64", BUILTIN_BSWAP},
    {"__builtin_fabs", BUILTIN_FABS},
    {"__builtin_fabsf", BUILTIN_FABS},
    {"__builtin_fabsl", BUILTIN_FABS},
    {"__builtin_copysign", BUILTIN_COPYSIGN},
    {"__builtin_copysignf", BUILTIN_COPYSIGN},
    {"__builtin_copysignl", BUILTIN_COPYSIGN},
    {"__builtin_fmax", BUILTIN_FMAX},
    {"__builtin_fmaxf", BUILTIN_FMAX},
    {"__builtin_fmaxl", BUILTIN_FMAX},
    {"__builtin_fmin", BUILTIN_FMIN},
    {"__builtin_fminf", BUILTIN_FMIN},
    {"__builtin_fminl", BUILTIN_FMIN},
    {"__builtin_isnan", BUILTIN_ISNAN},
    {"__builtin_isinf", BUILTIN_ISINF},
    {"__builtin_isfinite", BUILTIN_ISFINITE},
    {"__builtin_isnormal", BUILTIN_ISNORMAL},
    {"__builtin_isinf_sign", BUILTIN_ISINF_SIGN},
    {"__builtin_fpclassify", BUILTIN_FPCLASSIFY},
    {"__builtin_isfpclass", BUILTIN_FP_TEST},
    {"__builtin_issignaling", BUILTIN_FP_TEST},
    {"__builtin_issubnormal", BUILTIN_FP_TEST},
    {"__builtin_iszero", BUILTIN_FP_TEST},
    {"__builtin_signbit", BUILTIN_FP_TEST},
    {"__builtin_strcmp", BUILTIN_STRCMP},
    {"__builtin_strncmp", BUILTIN_STRNCMP},
    {"__builtin_memcmp", BUILTIN_MEMCMP},
    {"__builtin_va_start", BUILTIN_VA_START},
    {"__builtin_stdarg_start", BUILTIN_VA_START},
};

BuiltinId Sema_builtinId(const Decl *d) {
  return d->kind == DECL_FUNCTION && d->implicit ? (BuiltinId)Decl_extra(d)->builtinId
                                                 : BUILTIN_NONE;
}

bool Sema_isConstantPChoice(const Expr *e) {
  if (e->u.conditional.omitted)
    return false;
  const Expr *cond = Expr_ignoreParensAndSelections(e->u.conditional.cond);
  while (cond->kind == EXPR_CAST || cond->kind == EXPR_IMPLICIT_CAST)
    cond = Expr_ignoreParensAndSelections(cond->u.cast.operand);
  const Decl *callee = Expr_builtinCallee(cond);
  return callee && Sema_builtinId(callee) == BUILTIN_CONSTANT_P;
}

BuiltinId Sema_specialBuiltin(const char *name) {
  for (size_t i = 0; i < sizeof(kSpecial) / sizeof(kSpecial[0]); ++i) {
    if (strcmp(kSpecial[i].name, name) == 0)
      return kSpecial[i].id;
  }
  return BUILTIN_NONE;
}

bool Sema_isCustomBuiltin(BuiltinId id) {
  return id == BUILTIN_CONSTANT_P || id == BUILTIN_CLASSIFY_TYPE;
}

bool Sema_checkCustomBuiltinCall(
    Sema *s,
    BuiltinId id,
    const Expr *callee,
    Expr **args,
    unsigned count,
    SMLoc rparenLoc) {
  (void)callee;
  if (count == 0) {
    SourceMgr_reportError(
        s->sm, rparenLoc, "too few arguments to function call, expected 1, have 0");
    return false;
  }
  if (count > 1) {
    SourceMgr_reportError(
        s->sm,
        args[1]->range.start,
        "too many arguments to function call, expected 1, have %u",
        count);
    return false;
  }
  // `__builtin_classify_type` takes its operand as it is.
  if (id == BUILTIN_CLASSIFY_TYPE)
    return true;
  args[0] = Sema_defaultConversion(s, args[0]);
  return args[0] != NULL;
}

VariadicPassing Sema_variadicPassing(const Decl *fn) {
  switch (fn ? Sema_builtinId(fn) : BUILTIN_NONE) {
  case BUILTIN_ISNAN:
  case BUILTIN_ISINF:
  case BUILTIN_ISFINITE:
  case BUILTIN_ISNORMAL:
  case BUILTIN_ISINF_SIGN:
  case BUILTIN_FPCLASSIFY:
  case BUILTIN_FP_TEST:
    return PASS_CONVERTED;
  case BUILTIN_VA_START:
    return PASS_AS_WRITTEN;
  default:
    return PASS_PROMOTED;
  }
}

/// \param t The type of the operand of `__builtin_classify_type`, not converted.
/// \return GCC's class of the type; of an atomic type, the class of the type it holds.
static int classifyType(QualType t) {
  switch (QualType_kind(QualType_valueType(t))) {
  case TY_VOID:
    return 0;
  case TY_BOOL:
    return 4;
  case TY_POINTER:
  case TY_ARRAY:
  case TY_FUNCTION:
    return 5;
  case TY_FLOAT16:
  case TY_FLOAT:
  case TY_DOUBLE:
  case TY_LDOUBLE:
    return 8;
  case TY_BLOCK_POINTER:
    // Clang's no_type_class.
    return -1;
  case TY_COMPLEX:
    return 9;
  case TY_STRUCT:
    return 12;
  case TY_UNION:
    return 13;
  default:
    return 1;
  }
}

/// \param e An expression.
/// \return the string literal it is, under parentheses and implicit conversions (a decay),
///   or NULL.
static const Expr *stringLiteralOf(const Expr *e) {
  e = Expr_ignoreParenImpCasts(e);
  return e->kind == EXPR_STRING_LITERAL ? e : NULL;
}

/// Read the payload of `__builtin_nan` as Clang's StringRef::getAsInteger() with radix 0 does:
/// decimal, `0x` hexadecimal, `0b` binary or `0` octal digits, the empty string being 0.
///
/// \param str The string literal.
/// \param out Receives the value, its low 128 bits.
/// \return false if the string is not such a number.
static bool parsePayload(const Expr *str, Int128 *out) {
  const char *p = str->u.string.data;
  size_t n = str->u.string.length;
  *out = Int128_fromU64(0);
  if (n == 0)
    return true;
  unsigned radix = 10;
  size_t i = 0;
  if (n >= 2 && p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
    radix = 16;
    i = 2;
  } else if (n >= 2 && p[0] == '0' && (p[1] == 'b' || p[1] == 'B')) {
    radix = 2;
    i = 2;
  } else if (n >= 2 && p[0] == '0') {
    radix = 8;
    i = 1;
  }
  if (i == n)
    return false;
  Int128 v = Int128_fromU64(0);
  for (; i < n; ++i) {
    char c = p[i];
    unsigned d;
    if (c >= '0' && c <= '9')
      d = (unsigned)(c - '0');
    else if (c >= 'a' && c <= 'z')
      d = (unsigned)(c - 'a' + 10);
    else if (c >= 'A' && c <= 'Z')
      d = (unsigned)(c - 'A' + 10);
    else
      return false;
    if (d >= radix)
      return false;
    v = Int128_add(Int128_mul(v, Int128_fromU64(radix)), Int128_fromU64(d));
  }
  *out = v;
  return true;
}

/// Fold `__builtin_align_up`, `__builtin_align_down` or `__builtin_is_aligned` of an integer, as
/// Clang does, in the operand's width: `(x + (a - 1)) & ~(a - 1)`, `x & ~(a - 1)`, `(x & (a - 1))
/// == 0`.
///
/// \param tt The table.
/// \param e The call.
/// \param id Its builtin.
/// \param args The values of the operand and of the alignment, checked by sema.
/// \param out Receives the value.
/// \return whether it folds: not for a pointer, nor for an alignment that is not a power of 2.
static bool
foldAlign(TypeTable *tt, const Expr *e, BuiltinId id, const ConstValue *args, ConstValue *out) {
  QualType src = ConstValue_type(&args[0]);
  if (!QualType_isIntegerType(src) || !ConstValue_isKnown(&args[0]))
    return false;
  Int128 a = ConstValue_int(&args[1]);
  Int128 mask = Int128_sub(a, Int128_fromU64(1));
  if (Int128_isZero(a) || !Int128_isZero(Int128_and(a, mask)))
    return false;
  Int128 x = ConstValue_int(&args[0]);
  switch (id) {
  case BUILTIN_ALIGN_UP:
    ConstValue_initInt(out, tt, e->type, Int128_and(Int128_add(x, mask), Int128_not(mask)));
    break;
  case BUILTIN_ALIGN_DOWN:
    ConstValue_initInt(out, tt, e->type, Int128_and(x, Int128_not(mask)));
    break;
  default:
    ConstValue_initInt(out, tt, e->type, Int128_fromU64(Int128_isZero(Int128_and(x, mask))));
    break;
  }
  return true;
}

bool Sema_foldBuiltinCall(
    Sema *s,
    const Expr *e,
    BuiltinId id,
    bool operandFolds,
    const ConstValue *args,
    ConstValue *out) {
  TypeTable *tt = s->types;
  const Expr *arg = e->u.call.argCount ? e->u.call.args[0] : NULL;
  ConstFloat f;
  memset(&f, 0, sizeof(f));
  switch (id) {
  case BUILTIN_CONSTANT_P:
    ConstValue_initInt(
        out, tt, e->type, Int128_fromU64(operandFolds || (arg && stringLiteralOf(arg))));
    return true;
  case BUILTIN_CLASSIFY_TYPE:
    ConstValue_initInt(out, tt, e->type, Int128_fromS64(classifyType(arg->type)));
    return true;
  case BUILTIN_ALIGN_UP:
  case BUILTIN_ALIGN_DOWN:
  case BUILTIN_IS_ALIGNED:
    return args && foldAlign(tt, e, id, args, out);
  case BUILTIN_STRLEN: {
    const Expr *str = arg ? stringLiteralOf(arg) : NULL;
    if (!str || str->u.string.encoding != LITERAL_ENCODING_ORDINARY)
      return false;
    const char *nul = memchr(str->u.string.data, 0, str->u.string.length);
    size_t len = nul ? (size_t)(nul - str->u.string.data) : str->u.string.length;
    ConstValue_initInt(out, tt, e->type, Int128_fromU64(len));
    return true;
  }
  case BUILTIN_HUGE_VAL:
  case BUILTIN_HUGE_VALF:
  case BUILTIN_HUGE_VALL:
  case BUILTIN_INF:
  case BUILTIN_INFF:
  case BUILTIN_INFL:
    f.format = ConstValue_floatFormat(tt, e->type);
    f.cls = CONST_FLOAT_INF;
    ConstValue_initFloat(out, tt, e->type, &f);
    return true;
  case BUILTIN_NAN:
  case BUILTIN_NANF:
  case BUILTIN_NANL:
  case BUILTIN_NANS:
  case BUILTIN_NANSF:
  case BUILTIN_NANSL: {
    const Expr *str = arg ? stringLiteralOf(arg) : NULL;
    Int128 payload;
    if (!str || str->u.string.encoding != LITERAL_ENCODING_ORDINARY || !parsePayload(str, &payload))
      return false;
    f.format = ConstValue_floatFormat(tt, e->type);
    f.cls = CONST_FLOAT_NAN;
    f.quiet = id == BUILTIN_NAN || id == BUILTIN_NANF || id == BUILTIN_NANL;
    // The payload keeps the bits below the quiet bit; a signaling NaN needs one of them set.
    unsigned bits = ConstFloat_precision(f.format) - 2;
    Int128 mask = Int128_sub(Int128_shl(Int128_fromU64(1), bits), Int128_fromU64(1));
    f.payload = Int128_and(payload, mask);
    if (!f.quiet && Int128_isZero(f.payload))
      f.payload = Int128_shl(Int128_fromU64(1), bits - 1);
    ConstValue_initFloat(out, tt, e->type, &f);
    return true;
  }
  default:
    return false;
  }
}

// ---------------------------------------------------------------------------------------------
// _Generic

/// The later associations of a generic selection each association is compared with, by the
/// hashes of their types (see QualType_compatibilityHashes()); the number of associations where
/// there is none.
typedef struct {
  /// Whether the type of each association is a wildcard.
  bool *wildcard;
  /// Of an association that is not a wildcard, the next one that is not either, of the same
  /// full hash.
  unsigned *nextFull;
  /// The next association of the same reduced hash.
  unsigned *nextReduced;
  /// The next wildcard association of the same reduced hash.
  unsigned *nextWildcard;
} AssocLinks;

/// \param hash A hash.
/// \return a key of \p hash for a UintptrVoidTable: neither 0 nor all ones, the keys it reserves.
static uintptr_t hashKey(uint64_t hash) {
  return ((uintptr_t)hash >> 1) | 1;
}

/// \param table Maps the keys of hashes to the earliest association seen so far.
/// \param hash A hash.
/// \param none The index that stands for no association.
/// \return the association of \p hash in \p table, or \p none.
static unsigned linkedAssoc(UintptrVoidTable *table, uint64_t hash, unsigned none) {
  UintptrVoidTableEntry *entry = UintptrVoidTable_find(table, hashKey(hash));
  return entry ? (unsigned)(uintptr_t)entry->value : none;
}

/// Link the associations, from the last one to the first.
///
/// \param links Receives the links; free them with freeAssocLinks().
/// \param assocs The associations.
/// \param count Their number.
static void linkAssocs(AssocLinks *links, const GenericAssoc *assocs, unsigned count) {
  size_t n = count ? count : 1;
  links->wildcard = xcalloc(n, sizeof(bool));
  links->nextFull = xmalloc(n * sizeof(unsigned));
  links->nextReduced = xmalloc(n * sizeof(unsigned));
  links->nextWildcard = xmalloc(n * sizeof(unsigned));
  UintptrVoidTable full, reduced, wildcards;
  UintptrVoidTable_init(&full);
  UintptrVoidTable_init(&reduced);
  UintptrVoidTable_init(&wildcards);
  for (unsigned i = count; i-- > 0;) {
    links->nextFull[i] = links->nextReduced[i] = links->nextWildcard[i] = count;
    if (!assocs[i].type.type || QualType_hasError(assocs[i].type))
      continue;
    uint64_t f, r;
    bool wildcard = QualType_compatibilityHashes(assocs[i].type, &f, &r);
    links->wildcard[i] = wildcard;
    links->nextReduced[i] = linkedAssoc(&reduced, r, count);
    UintptrVoidTable_set(&reduced, hashKey(r), (void *)(uintptr_t)i);
    links->nextWildcard[i] = linkedAssoc(&wildcards, r, count);
    if (wildcard) {
      UintptrVoidTable_set(&wildcards, hashKey(r), (void *)(uintptr_t)i);
    } else {
      links->nextFull[i] = linkedAssoc(&full, f, count);
      UintptrVoidTable_set(&full, hashKey(f), (void *)(uintptr_t)i);
    }
  }
  UintptrVoidTable_done(&full);
  UintptrVoidTable_done(&reduced);
  UintptrVoidTable_done(&wildcards);
}

/// \param links Links made by linkAssocs().
static void freeAssocLinks(AssocLinks *links) {
  free(links->wildcard);
  free(links->nextFull);
  free(links->nextReduced);
  free(links->nextWildcard);
}

/// Check the type names of the associations of a generic selection, as Clang does: with a
/// controlling expression, an incomplete type is `type 'T' in generic association incomplete`,
/// a function type `... not an object type`, an array or qualified type (which the controlling
/// expression's conversions never give) the warning `due to lvalue conversion of the controlling
/// expression, association of type 'T' will never be selected because it is qualified` (`... of
/// array type`); a variably modified type is `... is a variably modified type`; a type compatible
/// with an earlier association's is `type 'T' in generic association compatible with previously
/// specified type 'U'` with the note `compatible type 'U' specified here`, for each such pair in
/// the order of the associations. Only types that share a hash are compared (see AssocLinks): a
/// wildcard with every later type of its reduced hash, another type with the later types of its
/// full hash that are not wildcards and the later wildcards of its reduced hash. Without
/// wildcards the cost is linear in the number of associations of incompatible types; W
/// wildcards add at most W comparisons per association. A type with an error in it is neither
/// checked nor compared.
///
/// \param s The state.
/// \param hasControl Whether there is a controlling expression rather than a type name.
/// \param assocs The associations.
/// \param count Their number.
/// \return false after an error.
static bool
checkAssociations(Sema *s, bool hasControl, const GenericAssoc *assocs, unsigned count) {
  AssocLinks links;
  linkAssocs(&links, assocs, count);
  bool ok = true;
  for (unsigned i = 0; i < count; ++i) {
    QualType t = assocs[i].type;
    if (!t.type || QualType_hasError(t))
      continue;
    SMLoc loc = assocs[i].typeRange.start;
    TypeKind k = QualType_kind(t);
    if (hasControl && (k == TY_VOID || (k != TY_FUNCTION && !QualType_isComplete(t)))) {
      Sema_error(s, loc, "type %T in generic association incomplete", t);
      ok = false;
    } else if (hasControl && k == TY_FUNCTION) {
      Sema_error(s, loc, "type %T in generic association not an object type", t);
      ok = false;
    } else if (QualType_isVariablyModified(t)) {
      Sema_error(s, loc, "type %T in generic association is a variably modified type", t);
      ok = false;
    } else if (hasControl && (k == TY_ARRAY || QualType_quals(t))) {
      Sema_warning(
          s,
          loc,
          WARN_UNREACHABLE_GENERIC_ASSOC,
          "due to lvalue conversion of the controlling expression, association of type %T will "
          "never be selected because it is %s",
          t,
          k == TY_ARRAY ? "of array type" : "qualified");
    }
    // Two chains of later associations, merged in order: of a wildcard, its reduced hash's; of
    // another type, its full hash's and its reduced hash's wildcards.
    bool wildcard = links.wildcard[i];
    unsigned a = wildcard ? links.nextReduced[i] : links.nextFull[i];
    unsigned b = wildcard ? count : links.nextWildcard[i];
    while (a < count || b < count) {
      unsigned j;
      if (a < b) {
        j = a;
        a = wildcard ? links.nextReduced[a] : links.nextFull[a];
      } else {
        j = b;
        b = links.nextWildcard[b];
      }
      ++s->genericPairsCompared;
      if (QualType_compatible(t, assocs[j].type)) {
        Sema_error(
            s,
            assocs[j].typeRange.start,
            "type %T in generic association compatible with previously specified type %T",
            assocs[j].type,
            t);
        Sema_note(s, loc, "compatible type %T specified here", t);
        ok = false;
      }
    }
  }
  freeAssocLinks(&links);
  return ok;
}

Expr *Sema_actOnGeneric(
    Sema *s,
    SMLoc kwLoc,
    Expr *control,
    QualType controlType,
    SMLoc controlLoc,
    GenericAssoc *assocs,
    unsigned count,
    SMLoc end) {
  QualType matched = controlType;
  bool unchecked = !control && QualType_hasError(controlType);
  if (control) {
    // The controlling expression takes its lvalue conversion; it is not evaluated.
    const Expr *written = control;
    control = Sema_defaultConversion(s, control);
    if (!control)
      return NULL;
    matched = control->type;
    unchecked = Expr_isUnchecked(control);
    // At the start of what an implicit conversion converts (Clang's getExprLoc() of one).
    bool isCast = control->kind == EXPR_IMPLICIT_CAST;
    if (!unchecked)
      Sema_warnUnevaluatedSideEffects(
          s, written, isCast ? written->range.start : Sema_exprLoc(written));
  }
  if (!checkAssociations(s, control != NULL, assocs, count))
    return NULL;
  // Whether a type with an error in it is that of the controlling expression is not known.
  for (unsigned i = 0; i < count; ++i)
    unchecked = unchecked || (assocs[i].type.type && QualType_hasError(assocs[i].type));
  // What a type that is not known selects is not known: no association is looked for.
  unsigned selected = unchecked ? 0 : count;
  unsigned dflt = count, matching = 0;
  for (unsigned i = 0; i < count && !unchecked; ++i) {
    if (!assocs[i].type.type) {
      dflt = i;
    } else if (QualType_compatible(assocs[i].type, matched)) {
      if (!matching++)
        selected = i;
    }
  }
  // Types that are not compatible with each other may both be with the array types of unknown or
  // variable length and the functions without a prototype.
  if (matching > 1) {
    Sema_error(
        s,
        controlLoc,
        "controlling expression type %T compatible with %u generic association types",
        matched,
        matching);
    for (unsigned i = selected; i < count; ++i) {
      if (assocs[i].type.type && QualType_compatible(assocs[i].type, matched))
        Sema_note(
            s, assocs[i].typeRange.start, "compatible type %T specified here", assocs[i].type);
    }
    return NULL;
  }
  if (selected == count)
    selected = dflt;
  if (selected == count) {
    Sema_error(
        s,
        controlLoc,
        "controlling expression type %T not compatible with any generic association type",
        matched);
    return NULL;
  }
  const Expr *result = assocs[selected].expr;
  SMRange range = {kwLoc, end};
  QualType type = unchecked ? TypeTable_unknown(s->types) : result->type;
  Expr *e = Expr_create(s->cur, EXPR_GENERIC, type, range, kwLoc);
  e->category = unchecked ? VALUE_RVALUE : result->category;
  e->u.generic.control = control;
  e->u.generic.controlType = matched;
  e->u.generic.assocs = BumpAlloc_alloc(s->cur, count * sizeof(GenericAssoc));
  memcpy(e->u.generic.assocs, assocs, count * sizeof(GenericAssoc));
  e->u.generic.assocCount = count;
  e->u.generic.selected = selected;
  return Sema_finishExpr(e);
}

// ---------------------------------------------------------------------------------------------
// GNU builtins that are not functions

Expr *Sema_actOnChooseExpr(Sema *s, SMLoc kwLoc, Expr *cond, Expr *lhs, Expr *rhs, SMLoc end) {
  if (!cond || !lhs || !rhs)
    return NULL;
  bool truth = false;
  QualType type = TypeTable_unknown(s->types);
  ValueCategory category = VALUE_RVALUE;
  // Which one a condition without a value chooses is not known.
  if (!Expr_hasFlag(cond, EXPR_FLAG_VALUE_UNKNOWN)) {
    ConstValue v;
    ConstDetail d;
    if (Sema_checkConstant(s, cond, CONST_CHOOSE_EXPR, &v) != CONST_STATUS_ICE)
      return NULL;
    ConstValue_isTrue(&v, &truth, &d);
    const Expr *chosen = truth ? lhs : rhs;
    type = chosen->type;
    category = chosen->category;
  }
  SMRange range = {kwLoc, end};
  Expr *e = Expr_create(s->cur, EXPR_CHOOSE, type, range, kwLoc);
  e->category = category;
  e->u.choose.cond = cond;
  e->u.choose.lhs = lhs;
  e->u.choose.rhs = rhs;
  e->u.choose.chooseLhs = truth;
  return Sema_finishExpr(e);
}

Expr *Sema_actOnTypesCompatible(Sema *s, SMLoc kwLoc, QualType a, QualType b, SMLoc end) {
  SMRange range = {kwLoc, end};
  Expr *e = Expr_create(s->cur, EXPR_TYPES_COMPATIBLE, Sema_builtinType(s, TY_INT), range, kwLoc);
  e->u.typesCompatible.a = a;
  e->u.typesCompatible.b = b;
  e->u.typesCompatible.value = QualType_compatibleUnqualified(a, b);
  return Sema_finishExpr(e);
}

/// Check the type of a `va_arg` as Clang's BuildVAArgExpr() does (see Sema_actOnVaArg()).
///
/// \param s The state.
/// \param list The list, converted.
/// \param type The type name.
/// \param loc Where its type specifier is.
/// \return false if the type is incomplete, after the error.
static bool checkVaArgType(Sema *s, const Expr *list, QualType type, SMLoc loc) {
  if (QualType_kind(type) != TY_FUNCTION && !QualType_isComplete(type)) {
    Sema_errorIncomplete(
        s, loc, type, "second argument to 'va_arg' is of incomplete type %T", type);
    return false;
  }
  if (QualType_hasError(type))
    return true;
  QualType element = type;
  while (QualType_kind(element) == TY_ARRAY)
    element = ArrayType_element(element);
  TypeKind k = QualType_kind(element);
  if (k == TY_FUNCTION || k == TY_ATOMIC) {
    // GCC accepts an atomic type, but no argument has one: the value of an atomic object has the
    // wrapped type (C11 6.3.2.1p2).
    Sema_warning(
        s, loc, WARN_NON_POD_VARARGS, "second argument to 'va_arg' is of non-POD type %T", type);
    return true;
  }
  if (!Sema_mayRun(s))
    return true;
  QualType promoted = type;
  if (QualType_kind(type) == TY_FLOAT) {
    promoted = Sema_builtinType(s, TY_DOUBLE);
  } else if (QualType_isIntegerType(type)) {
    promoted = TypeTable_promote(s->types, type);
    // An enumeration of the rank of `int` or above becomes its compatible type, which is no
    // change for `va_arg`.
    if (QualType_kind(type) == TY_ENUM && QualType_isSame(promoted, EnumType_compatibleType(type)))
      promoted = type;
  }
  if (!QualType_isSame(promoted, type)) {
    Sema_warnWhenRun(
        s,
        list,
        loc,
        WARN_VARARGS,
        "second argument to 'va_arg' is of promotable type %T; this va_arg has undefined behavior "
        "because arguments will be promoted to %T",
        type,
        promoted);
  }
  return true;
}

/// Check the list of a `va_arg` (see Sema_actOnVaArg()).
///
/// \param s The state.
/// \param kwLoc The keyword.
/// \param list The list.
/// \return the list, converted; NULL after an error.
static Expr *checkVaList(Sema *s, SMLoc kwLoc, Expr *list) {
  // A `va_list` of array type is used through the pointer it decays to; another is an lvalue.
  QualType vaList = TypeTable_vaList(s->types);
  QualType written = list->type;
  if (QualType_kind(vaList) == TY_ARRAY) {
    vaList = Sema_pointerTo(s, ArrayType_element(vaList));
    list = Sema_usualUnaryConversion(s, list);
    if (!list)
      return NULL;
  } else if (!Expr_isUnchecked(list) && !Sema_checkModifiableLvalue(s, list, kwLoc)) {
    // `va_arg` modifies it.
    return NULL;
  }
  if (!Expr_isUnchecked(list) && !QualType_isSame(vaList, list->type)) {
    Sema_error(
        s,
        list->range.start,
        "first argument to 'va_arg' is of type %T and not 'va_list'",
        written);
    return NULL;
  }
  return list;
}

Expr *Sema_actOnVaArg(Sema *s, SMLoc kwLoc, Expr *list, QualType type, SMLoc typeLoc, SMLoc end) {
  if (!list)
    return NULL;
  list = checkVaList(s, kwLoc, list);
  if (!list)
    return NULL;
  if (!checkVaArgType(s, list, type, typeLoc))
    return NULL;
  SMRange range = {kwLoc, end};
  // A value, which has no atomic type.
  Expr *e = Expr_create(s->cur, EXPR_VA_ARG, QualType_valueType(type), range, kwLoc);
  if (QualType_kind(type) == TY_FUNCTION)
    e->category = VALUE_FUNCTION;
  e->u.vaArg.list = list;
  return Sema_finishExpr(e);
}

/// Append the name of a structure or union as Clang's diagnostics about `__builtin_offsetof` spell
/// it (its declaration's name): the tag without its keyword, or for an anonymous one `struct
/// (unnamed at t.c:1:8)`.
///
/// \param t A structure or union type.
/// \param out Receives the name.
static void appendRecordName(QualType t, StringBuffer *out) {
  const UniqString *tag = TagType_tag(t);
  if (tag) {
    StringBuffer_append(out, tag->data);
    return;
  }
  QualType_printCanonical(QualType_unqualified(t), out);
}

Expr *Sema_actOnOffsetOf(
    Sema *s,
    SMLoc kwLoc,
    QualType type,
    const OffsetOfDesignator *parts,
    unsigned count,
    SMLoc end) {
  TypeKind k = QualType_kind(type);
  // Of a type with an error in it the members are not known: only the indexes are checked.
  bool known = !QualType_hasError(type);
  if (known && k != TY_STRUCT && k != TY_UNION) {
    Sema_error(s, kwLoc, "offsetof requires struct, union, or class type, %T invalid", type);
    return NULL;
  }
  if (known && !QualType_isComplete(type)) {
    Sema_errorIncomplete(s, kwLoc, type, "offsetof of incomplete type %T", type);
    return NULL;
  }
  GrowableBuffer comps;
  GrowableBuffer_init(&comps, 4 * sizeof(OffsetOfComponent));
  QualType cur = type;
  Expr *result = NULL;
  for (unsigned i = 0; i < count; ++i) {
    const OffsetOfDesignator *part = &parts[i];
    OffsetOfComponent c;
    memset(&c, 0, sizeof(c));
    c.range = part->range;
    if (!part->isField) {
      if (known && QualType_kind(cur) != TY_ARRAY) {
        Sema_error(s, part->endLoc, "offsetof requires array type, %T invalid", cur);
        goto done;
      }
      Expr *index = Sema_defaultConversion(s, part->index);
      if (!index)
        goto done;
      if (!Expr_hasFlag(index, EXPR_FLAG_VALUE_UNKNOWN) && !QualType_isIntegerType(index->type)) {
        SourceMgr_reportError(s->sm, index->range.start, "array subscript is not an integer");
        goto done;
      }
      c.kind = OFFSETOF_ARRAY;
      c.index = index;
      GrowableBuffer_append(&comps, &c, sizeof(c));
      if (known)
        cur = ArrayType_element(cur);
      continue;
    }
    if (!known) {
      c.kind = OFFSETOF_FIELD;
      c.name = part->name->name;
      GrowableBuffer_append(&comps, &c, sizeof(c));
      continue;
    }
    TypeKind ck = QualType_kind(cur);
    // A flexible array member, or a member whose type was reported at its declaration.
    if (ck != TY_FUNCTION && !QualType_isComplete(cur)) {
      Sema_errorIncomplete(s, part->startLoc, cur, "offsetof of incomplete type %T", cur);
      goto done;
    }
    if (ck != TY_STRUCT && ck != TY_UNION) {
      Sema_error(
          s, part->endLoc, "offsetof requires struct, union, or class type, %T invalid", cur);
      goto done;
    }
    size_t path[260];
    size_t depth = 0;
    uint64_t bits = 0;
    if (!RecordType_findMember(cur, part->name->name, path, 260, &depth, &bits)) {
      StringBuffer name;
      StringBuffer_init(&name);
      appendRecordName(cur, &name);
      SourceMgr_reportError(
          s->sm, kwLoc, "no member named '%s' in '%s'", part->name->name->str.data, name.data);
      StringBuffer_done(&name);
      goto done;
    }
    for (size_t j = 0; j < depth; ++j) {
      const RecordMember *m = RecordType_member(cur, path[j]);
      if (j + 1 == depth && m->bitWidth >= 0) {
        SourceMgr_reportError(
            s->sm,
            part->endLoc,
            "cannot compute offset of bit-field '%s'",
            part->name->name->str.data);
        if (m->decl)
          SourceMgr_reportNote(s->sm, m->decl->nameRange.start, "bit-field is declared here");
        goto done;
      }
      c.kind = OFFSETOF_FIELD;
      c.record = cur;
      c.memberIndex = path[j];
      c.name = j + 1 == depth ? part->name->name : NULL;
      GrowableBuffer_append(&comps, &c, sizeof(c));
      cur = m->type;
    }
  }
  {
    SMRange range = {kwLoc, end};
    QualType size = Sema_targetIntType(s, TypeTable_target(s->types)->sizeType);
    result = Expr_create(s->cur, EXPR_OFFSETOF, size, range, kwLoc);
    result->u.offsetOf.type = type;
    result->u.offsetOf.count = (unsigned)(comps.used / sizeof(OffsetOfComponent));
    result->u.offsetOf.comps = BumpAlloc_alloc(s->cur, comps.used ? comps.used : 1);
    memcpy(result->u.offsetOf.comps, comps.data, comps.used);
    Sema_finishExpr(result);
  }
done:
  GrowableBuffer_done(&comps);
  return result;
}

void Sema_reportStatementExpression(Sema *s, SMLoc lparenLoc, SMLoc lbraceLoc) {
  SourceMgr_reportWarning(
      s->sm, lbraceLoc, WARN_GNU_STATEMENT_EXPRESSION, "use of GNU statement expression extension");
  SourceMgr_reportError(
      s->sm,
      lparenLoc,
      s->function ? "statement expressions are not supported yet"
                  : "statement expression not allowed at file scope");
}

// ---------------------------------------------------------------------------------------------
// __typeof__

QualType Sema_actOnTypeofExpr(Sema *s, Expr *e, SMLoc lparenLoc) {
  QualType none = {NULL, 0};
  if (!e)
    return none;
  if (Expr_refersToBitField(e)) {
    SourceMgr_reportError(s->sm, lparenLoc, "invalid application of 'typeof' to bit-field");
    return none;
  }
  if (Expr_isUnchecked(e))
    return none;
  const Expr *ovl = Sema_overloadPlaceholder(e);
  if (ovl) {
    Sema_reportUnresolvedOverload(s, ovl, lparenLoc);
    return none;
  }
  const Expr *ref = Expr_ignoreParensAndSelections(e);
  if (ref->kind == EXPR_DECL_REF && Sema_builtinMustBeCalled(ref->u.declRef.decl)) {
    SourceMgr_reportError(s->sm, lparenLoc, "builtin functions must be directly called");
    return none;
  }
  StringBuffer text;
  StringBuffer_init(&text);
  Expr_print(e, s->types, false, &text);
  char *copy = BumpAlloc_alloc(s->alloc, text.length + 1);
  memcpy(copy, text.data, text.length + 1);
  StringBuffer_done(&text);
  return TypeTable_typeofExpr(
      s->types, e->type, copy, QualType_isVariablyModified(e->type) ? e : NULL);
}
