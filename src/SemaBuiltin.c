/// \file SemaBuiltin.c
/// The builtin functions and the GNU and C11 primary expressions that are not calls: the
/// builtin functions sema declares when their name is first used (`__builtin_expect`,
/// `__builtin_strlen`, the floating constants...) and their folding, `_Generic`,
/// `__builtin_choose_expr`, `__builtin_types_compatible_p`, `__builtin_offsetof`,
/// `__builtin_va_arg`, the GNU statement expression at file scope, and the type of `__typeof__`
/// of an expression, with Clang 18's diagnostics.

#include "SemaExprInternal.h"
#include "SemaTag.h"

#include <assert.h>
#include <string.h>

_Static_assert(BUILTIN_COUNT <= SEMA_MAX_BUILTINS, "room for the builtins' declarations");

/// A builtin function: its name and type.
typedef struct BuiltinInfo {
  /// Its id.
  BuiltinId id;
  /// Its name.
  const char *name;
  /// Its return type: a TY_* kind, or TY_ULONG for size_t (the target's).
  TypeKind ret;
  /// What its parameters are: 0 none, 1 `const char *`, 2 `(long, long)`, 3 no prototype (its
  /// arguments are checked apart).
  unsigned params;
} BuiltinInfo;

/// The builtin functions sema knows, by id.
static const BuiltinInfo kBuiltins[BUILTIN_COUNT] = {
    {BUILTIN_NONE, "", TY_VOID, 0},
    {BUILTIN_CONSTANT_P, "__builtin_constant_p", TY_INT, 3},
    {BUILTIN_CLASSIFY_TYPE, "__builtin_classify_type", TY_INT, 3},
    {BUILTIN_EXPECT, "__builtin_expect", TY_LONG, 2},
    {BUILTIN_STRLEN, "__builtin_strlen", TY_ULONG, 1},
    {BUILTIN_HUGE_VAL, "__builtin_huge_val", TY_DOUBLE, 0},
    {BUILTIN_HUGE_VALF, "__builtin_huge_valf", TY_FLOAT, 0},
    {BUILTIN_HUGE_VALL, "__builtin_huge_vall", TY_LDOUBLE, 0},
    {BUILTIN_INF, "__builtin_inf", TY_DOUBLE, 0},
    {BUILTIN_INFF, "__builtin_inff", TY_FLOAT, 0},
    {BUILTIN_INFL, "__builtin_infl", TY_LDOUBLE, 0},
    {BUILTIN_NAN, "__builtin_nan", TY_DOUBLE, 1},
    {BUILTIN_NANF, "__builtin_nanf", TY_FLOAT, 1},
    {BUILTIN_NANL, "__builtin_nanl", TY_LDOUBLE, 1},
    {BUILTIN_NANS, "__builtin_nans", TY_DOUBLE, 1},
    {BUILTIN_NANSF, "__builtin_nansf", TY_FLOAT, 1},
    {BUILTIN_NANSL, "__builtin_nansl", TY_LDOUBLE, 1},
};

BuiltinId Sema_builtinId(const Decl *d) {
  return d->kind == DECL_FUNCTION && d->implicit ? (BuiltinId)Decl_extra(d)->builtinId
                                                 : BUILTIN_NONE;
}

/// \param s The state.
/// \param info A builtin.
/// \return its function type.
static QualType builtinType(Sema *s, const BuiltinInfo *info) {
  TypeTable *tt = s->types;
  QualType ret = info->ret == TY_ULONG ? Sema_targetIntType(s, TypeTable_target(tt)->sizeType)
                                       : Sema_builtinType(s, info->ret);
  QualType params[2];
  switch (info->params) {
  case 1:
    params[0] = Sema_pointerTo(s, QualType_withQuals(Sema_builtinType(s, TY_CHAR), QUAL_CONST));
    return TypeTable_function(tt, ret, params, 1, false, true);
  case 2:
    params[0] = params[1] = Sema_builtinType(s, TY_LONG);
    return TypeTable_function(tt, ret, params, 2, false, true);
  case 3:
    return TypeTable_function(tt, ret, NULL, 0, false, false);
  default:
    return TypeTable_function(tt, ret, NULL, 0, false, true);
  }
}

Decl *Sema_lookupBuiltin(Sema *s, const Ident *id) {
  const char *name = id->name->str.data;
  if (strncmp(name, "__builtin_", 10) != 0)
    return NULL;
  for (unsigned i = 1; i < BUILTIN_COUNT; ++i) {
    if (strcmp(kBuiltins[i].name, name) != 0)
      continue;
    if (s->builtins_[i])
      return s->builtins_[i];
    SMRange none = {NULL, NULL};
    Decl *d = Decl_create(
        s->alloc, DECL_FUNCTION, (Ident *)id, none, none, builtinType(s, &kBuiltins[i]));
    d->storage = SC_EXTERN;
    d->linkage = LINKAGE_EXTERNAL;
    d->implicit = true;
    Decl_extraForWrite(d, s->alloc)->builtinId = kBuiltins[i].id;
    s->builtins_[i] = d;
    return d;
  }
  return NULL;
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

/// \param t The type of the operand of `__builtin_classify_type`, converted.
/// \return GCC's class of the type.
static int classifyType(QualType t) {
  switch (QualType_kind(t)) {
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

bool Sema_foldBuiltinCall(
    Sema *s,
    const Expr *e,
    BuiltinId id,
    bool operandFolds,
    const ConstValue *first,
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
  case BUILTIN_EXPECT:
    if (!first)
      return false;
    ConstDetail d;
    return ConstValue_convert(tt, first, e->type, out, &d) == CONST_PROBLEM_NONE;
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

Expr *Sema_actOnGeneric(
    Sema *s,
    SMLoc kwLoc,
    Expr *control,
    QualType controlType,
    SMLoc controlLoc,
    GenericAssoc *assocs,
    unsigned count,
    SMLoc end) {
  bool ok = control || controlType.type;
  for (unsigned i = 0; i < count; ++i)
    ok = ok && assocs[i].expr;
  if (!ok)
    return NULL;
  QualType matched = controlType;
  if (control) {
    // The controlling expression takes its lvalue conversion; it is not evaluated.
    Expr *converted = Sema_defaultConversion(s, control);
    if (!converted)
      return NULL;
    matched = converted->type;
  }
  unsigned selected = count;
  unsigned dflt = count;
  for (unsigned i = 0; i < count && selected == count; ++i) {
    if (!assocs[i].type.type)
      dflt = i;
    else if (QualType_compatible(assocs[i].type, matched))
      selected = i;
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
  Expr *e = Expr_create(s->alloc, EXPR_GENERIC, result->type, range, kwLoc);
  e->category = result->category;
  e->u.generic.control = control;
  e->u.generic.controlType = matched;
  e->u.generic.assocs = BumpAlloc_alloc(s->alloc, count * sizeof(GenericAssoc));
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
  ConstValue v;
  bool truth = false;
  ConstDetail d;
  if (!QualType_isIntegerType(cond->type) || !Sema_isIntegerConstantExpr(s, cond, &v) ||
      !ConstValue_isKnown(&v) || ConstValue_isTrue(&v, &truth, &d) != CONST_PROBLEM_NONE) {
    SourceMgr_reportError(
        s->sm, cond->range.start, "'__builtin_choose_expr' requires a constant expression");
    return NULL;
  }
  const Expr *chosen = truth ? lhs : rhs;
  SMRange range = {kwLoc, end};
  Expr *e = Expr_create(s->alloc, EXPR_CHOOSE, chosen->type, range, kwLoc);
  e->category = chosen->category;
  e->u.choose.cond = cond;
  e->u.choose.lhs = lhs;
  e->u.choose.rhs = rhs;
  e->u.choose.chooseLhs = truth;
  return Sema_finishExpr(e);
}

Expr *Sema_actOnTypesCompatible(Sema *s, SMLoc kwLoc, QualType a, QualType b, SMLoc end) {
  SMRange range = {kwLoc, end};
  Expr *e = Expr_create(s->alloc, EXPR_TYPES_COMPATIBLE, Sema_builtinType(s, TY_INT), range, kwLoc);
  e->u.typesCompatible.a = a;
  e->u.typesCompatible.b = b;
  e->u.typesCompatible.value =
      QualType_compatible(QualType_unqualified(a), QualType_unqualified(b));
  return Sema_finishExpr(e);
}

Expr *Sema_actOnVaArg(Sema *s, SMLoc kwLoc, Expr *list, QualType type, SMLoc end) {
  if (!list)
    return NULL;
  // A `va_list` of array type is used through the pointer it decays to; another is an lvalue.
  QualType vaList = TypeTable_vaList(s->types);
  QualType written = list->type;
  if (QualType_kind(vaList) == TY_ARRAY) {
    vaList = Sema_pointerTo(s, ArrayType_element(vaList));
    list = Sema_defaultConversion(s, list);
    if (!list)
      return NULL;
  } else if (list->category != VALUE_LVALUE) {
    // `va_arg` modifies it.
    SourceMgr_reportError(s->sm, kwLoc, "expression is not assignable");
    return NULL;
  }
  if (!QualType_isSame(vaList, list->type)) {
    Sema_error(
        s,
        list->range.start,
        "first argument to 'va_arg' is of type %T and not 'va_list'",
        written);
    return NULL;
  }
  SMRange range = {kwLoc, end};
  Expr *e = Expr_create(s->alloc, EXPR_VA_ARG, QualType_unqualified(type), range, kwLoc);
  e->u.vaArg.list = list;
  return Sema_finishExpr(e);
}

/// \param t A structure or union type.
/// \return its name as Clang's diagnostics about `__builtin_offsetof` spell it: the tag without
///   its keyword.
static const char *recordName(QualType t) {
  const UniqString *tag = TagType_tag(t);
  return tag ? tag->data : "";
}

Expr *Sema_actOnOffsetOf(
    Sema *s,
    SMLoc kwLoc,
    QualType type,
    const OffsetOfDesignator *parts,
    unsigned count,
    SMLoc end) {
  TypeKind k = QualType_kind(type);
  if (k != TY_STRUCT && k != TY_UNION) {
    Sema_error(s, kwLoc, "offsetof requires struct, union, or class type, %T invalid", type);
    return NULL;
  }
  if (!QualType_isComplete(type)) {
    Sema_error(s, kwLoc, "offsetof of incomplete type %T", type);
    Sema_noteIncompleteType(s, type);
    return NULL;
  }
  for (unsigned i = 0; i < count; ++i) {
    if (!parts[i].isField && !parts[i].index)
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
      if (QualType_kind(cur) != TY_ARRAY) {
        Sema_error(s, part->endLoc, "offsetof requires array type, %T invalid", cur);
        goto done;
      }
      Expr *index = Sema_defaultConversion(s, part->index);
      if (!index)
        goto done;
      if (!QualType_isIntegerType(index->type)) {
        SourceMgr_reportError(s->sm, index->range.start, "array subscript is not an integer");
        goto done;
      }
      c.kind = OFFSETOF_ARRAY;
      c.index = index;
      GrowableBuffer_append(&comps, &c, sizeof(c));
      cur = ArrayType_element(cur);
      continue;
    }
    TypeKind ck = QualType_kind(cur);
    if (ck != TY_STRUCT && ck != TY_UNION) {
      Sema_error(
          s, part->endLoc, "offsetof requires struct, union, or class type, %T invalid", cur);
      goto done;
    }
    size_t path[260];
    size_t depth = 0;
    uint64_t bits = 0;
    if (!RecordType_findMember(cur, part->name->name, path, 260, &depth, &bits)) {
      SourceMgr_reportError(
          s->sm,
          kwLoc,
          "no member named '%s' in '%s'",
          part->name->name->str.data,
          recordName(cur));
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
    result = Expr_create(s->alloc, EXPR_OFFSETOF, size, range, kwLoc);
    result->u.offsetOf.type = type;
    result->u.offsetOf.count = (unsigned)(comps.used / sizeof(OffsetOfComponent));
    result->u.offsetOf.comps = BumpAlloc_alloc(s->alloc, comps.used ? comps.used : 1);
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
  SourceMgr_reportError(s->sm, lparenLoc, "statement expression not allowed at file scope");
}

// ---------------------------------------------------------------------------------------------
// __typeof__

QualType Sema_actOnTypeofExpr(Sema *s, Expr *e, SMLoc lparenLoc) {
  QualType none = {NULL, 0};
  if (!e)
    return none;
  const Expr *ovl = Sema_overloadPlaceholder(e);
  if (ovl) {
    Sema_reportUnresolvedOverload(s, ovl, lparenLoc);
    return none;
  }
  const Expr *ref = Expr_ignoreParens(e);
  if (ref->kind == EXPR_DECL_REF && Sema_builtinId(ref->u.declRef.decl) != BUILTIN_NONE) {
    SourceMgr_reportError(s->sm, lparenLoc, "builtin functions must be directly called");
    return none;
  }
  if (Expr_bitField(e)) {
    SourceMgr_reportError(s->sm, lparenLoc, "invalid application of 'typeof' to bit-field");
    return none;
  }
  StringBuffer text;
  StringBuffer_init(&text);
  Expr_print(e, s->types, false, &text);
  char *copy = BumpAlloc_alloc(s->alloc, text.length + 1);
  memcpy(copy, text.data, text.length + 1);
  StringBuffer_done(&text);
  return TypeTable_typeofExpr(s->types, e->type, copy);
}
