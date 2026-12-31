/// \file SemaDeclSpec.c
/// Declaration specifiers: their combination as Clang's DeclSpec checks it, and the type they give
/// (Clang's ConvertDeclSpecToType()), with Clang 18's diagnostics and recovery. The types of
/// declarators are SemaType.c's.

#include "SemaAvailability.h"
#include "SemaExprInternal.h"
#include "SemaQual.h"
#include "SemaTag.h"

#include <assert.h>
#include <string.h>

void DeclSpec_init(DeclSpec *ds, SMLoc start) {
  memset(ds, 0, sizeof(*ds));
  ds->range.start = start;
  ds->range.end = start;
  ds->typeName = (QualType){NULL, 0};
}

bool DeclSpec_hasTypeSpecifier(const DeclSpec *ds) {
  return ds->type != TST_UNSPECIFIED || ds->width != TSW_NONE || ds->sign != TSS_NONE ||
      ds->complex != TSC_NONE;
}

SMLoc DeclSpec_typeSpecStart(const DeclSpec *ds) {
  const SMLoc locs[] = {ds->typeLoc, ds->widthLoc, ds->signLoc, ds->complexLoc};
  SMLoc first = NULL;
  for (size_t i = 0; i < sizeof(locs) / sizeof(locs[0]); ++i) {
    if (locs[i] && (!first || locs[i] < first))
      first = locs[i];
  }
  return first;
}

SMLoc DeclSpec_typeLoc(const DeclSpec *ds) {
  SMLoc loc = ds->type == TST_ATOMIC ? ds->valueLoc : DeclSpec_typeSpecStart(ds);
  return loc ? loc : ds->range.start;
}

/// Extend the range of \p ds, which starts at the first token (see DeclSpec_init()), to cover a
/// specifier written at \p range.
///
/// \param ds The specifiers.
/// \param range The specifier.
static void extendRange(DeclSpec *ds, SMRange range) {
  ds->any = true;
  ds->range.end = range.end;
}

const char *TypeSpecType_name(TypeSpecType tst) {
  switch (tst) {
  case TST_UNSPECIFIED:
    return "unspecified";
  case TST_VOID:
    return "void";
  case TST_CHAR:
    return "char";
  case TST_INT:
    return "int";
  case TST_INT128:
    return "__int128";
  case TST_FLOAT16:
    return "_Float16";
  case TST_FLOAT:
    return "float";
  case TST_DOUBLE:
    return "double";
  case TST_BOOL:
    return "_Bool";
  case TST_TYPENAME:
    return "type-name";
  case TST_TYPEOF:
    return "typeof";
  case TST_ATOMIC:
    return "_Atomic";
  case TST_STRUCT:
    return "struct";
  case TST_UNION:
    return "union";
  case TST_ENUM:
    return "enum";
  case TST_ERROR:
    return "(error)";
  }
  return "?";
}

/// \param w A width.
/// \return its name in Clang's diagnostics.
static const char *widthName(TypeSpecWidth w) {
  switch (w) {
  case TSW_NONE:
    return "";
  case TSW_SHORT:
    return "short";
  case TSW_LONG:
    return "long";
  case TSW_LONG_LONG:
    return "long long";
  }
  return "?";
}

/// \param sc A storage class (SC_*), not SC_NONE nor SC_THREAD_LOCAL.
/// \return its name in Clang's diagnostics.
static const char *storageName(unsigned sc) {
  switch (sc) {
  case SC_EXTERN:
    return "extern";
  case SC_STATIC:
    return "static";
  case SC_AUTO:
    return "auto";
  case SC_REGISTER:
    return "register";
  case SC_TYPEDEF:
    return "typedef";
  default:
    return "?";
  }
}

/// Report a specifier that cannot be combined with an earlier one, as Clang's BadSpecifier()
/// does: the same one twice is `duplicate 'X' declaration specifier`, else `cannot combine
/// with previous 'X' declaration specifier`, X being the earlier one.
///
/// \param s The state.
/// \param loc The later specifier.
/// \param prev The name of the earlier one.
/// \param duplicate Whether it is the same one.
/// \param warning For a duplicate, whether it is a plain warning (C11 allows it: a qualifier,
///   `inline`, `_Noreturn`) rather than an extension warning on by default.
static void badSpecifier(Sema *s, SMLoc loc, const char *prev, bool duplicate, bool warning) {
  if (!duplicate) {
    SourceMgr_reportError(
        s->sm, loc, "cannot combine with previous '%s' declaration specifier", prev);
    return;
  }
  SourceMgr_reportWarning(
      s->sm,
      loc,
      warning ? WARN_DUPLICATE_DECL_SPEC : WARN_DUPLICATE_DECL_SPEC_EXT,
      "duplicate '%s' declaration specifier",
      prev);
}

/// Set the type specifier keyword or name, as Clang's DeclSpec::SetTypeSpecType(): after
/// another one it is an error and dropped (also the same one twice); after an error nothing
/// is reported.
///
/// \param s The state.
/// \param ds The specifiers.
/// \param tst The type specifier.
/// \param loc Where it is written.
/// \return whether it was set.
static bool setTypeSpec(Sema *s, DeclSpec *ds, TypeSpecType tst, SMLoc loc) {
  if (ds->type == TST_ERROR)
    return false;
  if (ds->type != TST_UNSPECIFIED) {
    badSpecifier(s, loc, TypeSpecType_name(ds->type), false, false);
    return false;
  }
  ds->type = tst;
  ds->typeLoc = loc;
  return true;
}

/// Add `short` or `long`, as Clang's parser and DeclSpec::SetTypeSpecWidth() do: `long` after
/// `long` makes `long long`; anything else after a width is reported and dropped.
///
/// \param s The state.
/// \param ds The specifiers.
/// \param w TSW_SHORT or TSW_LONG.
/// \param loc Where it is written.
static void setWidth(Sema *s, DeclSpec *ds, TypeSpecWidth w, SMLoc loc) {
  if (w == TSW_LONG && ds->width == TSW_LONG)
    w = TSW_LONG_LONG;
  if (ds->width == TSW_NONE) {
    ds->widthLoc = loc;
  } else if (w != TSW_LONG_LONG || ds->width != TSW_LONG) {
    badSpecifier(s, loc, widthName(ds->width), w == ds->width, false);
    return;
  }
  ds->width = w;
}

/// Add a qualifier: twice is the warning `duplicate 'X' declaration specifier`.
///
/// \param s The state.
/// \param ds The specifiers.
/// \param qual The qualifier (QUAL_*).
/// \param name Its name.
/// \param loc Where it is written.
/// \param firstLoc Where the first of its kind is written: set if it is the first.
static void
addQual(Sema *s, DeclSpec *ds, unsigned qual, const char *name, SMLoc loc, SMLoc *firstLoc) {
  if (ds->quals & qual)
    badSpecifier(s, loc, name, true, true);
  else
    *firstLoc = loc;
  ds->quals |= qual;
}

/// Set the storage class, as Clang's DeclSpec::SetStorageClassSpec(): a second one is reported
/// and dropped.
///
/// \param s The state.
/// \param ds The specifiers.
/// \param sc The storage class (SC_*).
/// \param loc Where it is written.
static void setStorage(Sema *s, DeclSpec *ds, unsigned sc, SMLoc loc) {
  if (ds->storageClass != SC_NONE) {
    badSpecifier(s, loc, storageName(ds->storageClass), sc == ds->storageClass, false);
    return;
  }
  ds->storageClass = sc;
  ds->storageLoc = loc;
}

void Sema_declSpecKeyword(Sema *s, DeclSpec *ds, Keyword kw, SMRange range) {
  SMLoc loc = range.start;
  extendRange(ds, range);
  switch (kw) {
  case KW_typedef:
    setStorage(s, ds, SC_TYPEDEF, loc);
    break;
  case KW_extern:
    setStorage(s, ds, SC_EXTERN, loc);
    break;
  case KW_static:
    setStorage(s, ds, SC_STATIC, loc);
    break;
  case KW_auto:
    setStorage(s, ds, SC_AUTO, loc);
    break;
  case KW_register:
    setStorage(s, ds, SC_REGISTER, loc);
    break;
  case KW__Thread_local:
    if (ds->threadLocal) {
      badSpecifier(s, loc, "_Thread_local", true, false);
      break;
    }
    ds->threadLocal = true;
    ds->threadLoc = loc;
    break;
  case KW___thread:
    SourceMgr_reportError(s->sm, loc, "'__thread' is not supported yet");
    ds->gnuThread = true;
    break;
  case KW_const:
    addQual(s, ds, QUAL_CONST, "const", loc, &ds->constLoc);
    break;
  case KW_volatile:
    addQual(s, ds, QUAL_VOLATILE, "volatile", loc, &ds->volatileLoc);
    break;
  case KW_restrict:
    addQual(s, ds, QUAL_RESTRICT, "restrict", loc, &ds->restrictLoc);
    break;
  case KW__Atomic:
    if (ds->isAtomic)
      badSpecifier(s, loc, "_Atomic", true, true);
    else
      ds->atomicLoc = loc;
    ds->isAtomic = true;
    break;
  case KW_inline:
    if (ds->isInline)
      badSpecifier(s, loc, "inline", true, true);
    else
      ds->inlineLoc = loc;
    ds->isInline = true;
    break;
  case KW__Noreturn:
    if (ds->isNoreturn)
      badSpecifier(s, loc, "_Noreturn", true, true);
    else
      ds->noreturnLoc = loc;
    ds->isNoreturn = true;
    break;
  case KW_short:
    setWidth(s, ds, TSW_SHORT, loc);
    break;
  case KW_long:
    setWidth(s, ds, TSW_LONG, loc);
    break;
  case KW_signed:
  case KW_unsigned: {
    TypeSpecSign sign = kw == KW_signed ? TSS_SIGNED : TSS_UNSIGNED;
    if (ds->sign != TSS_NONE) {
      badSpecifier(s, loc, ds->sign == TSS_SIGNED ? "signed" : "unsigned", sign == ds->sign, false);
      break;
    }
    ds->sign = sign;
    ds->signLoc = loc;
    break;
  }
  case KW__Complex:
  case KW__Imaginary: {
    TypeSpecComplex c = kw == KW__Complex ? TSC_COMPLEX : TSC_IMAGINARY;
    if (ds->complex != TSC_NONE) {
      badSpecifier(
          s, loc, ds->complex == TSC_COMPLEX ? "complex" : "imaginary", c == ds->complex, false);
      break;
    }
    ds->complex = c;
    ds->complexLoc = loc;
    break;
  }
  case KW_void:
    setTypeSpec(s, ds, TST_VOID, loc);
    break;
  case KW_char:
    setTypeSpec(s, ds, TST_CHAR, loc);
    break;
  case KW_int:
    setTypeSpec(s, ds, TST_INT, loc);
    break;
  case KW___int128:
    setTypeSpec(s, ds, TST_INT128, loc);
    break;
  case KW__Float16:
    setTypeSpec(s, ds, TST_FLOAT16, loc);
    break;
  case KW_float:
    setTypeSpec(s, ds, TST_FLOAT, loc);
    break;
  case KW_double:
    setTypeSpec(s, ds, TST_DOUBLE, loc);
    break;
  case KW__Bool:
    setTypeSpec(s, ds, TST_BOOL, loc);
    break;
  case KW___auto_type:
    SourceMgr_reportError(s->sm, loc, "'__auto_type' is not supported yet");
    ds->typeHasError = ds->typeIsDependent = ds->isAutoType = true;
    Sema_declSpecType(s, ds, TST_ERROR, (QualType){NULL, 0}, range);
    break;
  default:
    assert(false && "not a declaration specifier keyword");
    break;
  }
}

void Sema_declSpecType(Sema *s, DeclSpec *ds, TypeSpecType tst, QualType type, SMRange range) {
  assert(
      (tst == TST_TYPENAME || tst == TST_TYPEOF || tst == TST_ATOMIC || tst == TST_ERROR) &&
      "a type specifier that is not a keyword");
  extendRange(ds, range);
  if (tst == TST_ERROR) {
    // Clang's DeclSpec::SetTypeSpecError(): whatever was there.
    ds->type = TST_ERROR;
    ds->typeLoc = range.start;
    ds->invalid = true;
    return;
  }
  if (setTypeSpec(s, ds, tst, range.start))
    ds->typeName = type;
}

void Sema_declSpecTag(
    Sema *s,
    DeclSpec *ds,
    TypeSpecType tst,
    Decl *tag,
    SMRange range,
    SMLoc nameLoc,
    SMLoc braceEnd) {
  assert((tst == TST_STRUCT || tst == TST_UNION || tst == TST_ENUM) && "a tag specifier");
  extendRange(ds, range);
  if (!setTypeSpec(s, ds, tst, range.start))
    return;
  ds->typeName = tag->type;
  ds->usedLoc = nameLoc;
  ds->tagDecl = tag;
  ds->tagIsNew = tag->range.start == range.start;
  ds->tagDefinition = braceEnd != NULL;
  ds->tagEnd = braceEnd;
}

void DeclSpec_clearTypeSpec(DeclSpec *ds) {
  ds->type = TST_UNSPECIFIED;
  ds->typeLoc = NULL;
  ds->typeName = (QualType){NULL, 0};
  ds->tagDecl = NULL;
  ds->tagIsNew = false;
  ds->tagDefinition = false;
  ds->tagEnd = NULL;
}

void Sema_declSpecAlignAs(
    Sema *s,
    DeclSpec *ds,
    Expr *expr,
    bool isType,
    unsigned typeAlign,
    SMRange range) {
  extendRange(ds, range);
  Attr *a = BumpAlloc_alloc(s->alloc, sizeof(*a));
  memset(a, 0, sizeof(*a));
  a->kind = ATTR_ALIGNAS;
  a->loc = range.start;
  AttrArg *arg = BumpAlloc_alloc(s->alloc, sizeof(*arg));
  memset(arg, 0, sizeof(*arg));
  arg->expr = expr;
  a->args = arg;
  a->argCount = 1;
  a->beforeTypeSpec = !DeclSpec_hasTypeSpecifier(ds);
  a->isType = isType;
  a->typeAlign = typeAlign;
  AttrList_append(&ds->attrs, a);
}

void DeclSpec_addAttributes(DeclSpec *ds, AttrList *attrs, SMRange range) {
  if (!ds->any && !ds->attrs.first)
    ds->range.start = range.start;
  ds->range.end = range.end;
  bool before = !DeclSpec_hasTypeSpecifier(ds);
  for (Attr *a = attrs->first; a; a = a->next)
    a->beforeTypeSpec = before;
  AttrList_appendList(&ds->attrs, attrs);
}

void Sema_finishDeclSpec(Sema *s, DeclSpec *ds) {
  if (ds->type == TST_ERROR)
    return;

  // signed and unsigned are only valid with char, int and __int128.
  if (ds->sign != TSS_NONE) {
    if (ds->type == TST_UNSPECIFIED) {
      ds->type = TST_INT;
    } else if (ds->type != TST_INT && ds->type != TST_INT128 && ds->type != TST_CHAR) {
      SourceMgr_reportError(
          s->sm, ds->signLoc, "'%s' cannot be signed or unsigned", TypeSpecType_name(ds->type));
      ds->sign = TSS_NONE;
    }
  }

  // The width.
  switch (ds->width) {
  case TSW_NONE:
    break;
  case TSW_SHORT:
  case TSW_LONG_LONG:
    if (ds->type == TST_UNSPECIFIED) {
      ds->type = TST_INT;
    } else if (ds->type != TST_INT) {
      SourceMgr_reportError(
          s->sm,
          ds->widthLoc,
          "'%s %s' is invalid",
          widthName(ds->width),
          TypeSpecType_name(ds->type));
      ds->type = TST_INT;
    }
    break;
  case TSW_LONG:
    if (ds->type == TST_UNSPECIFIED) {
      ds->type = TST_INT;
    } else if (ds->type != TST_INT && ds->type != TST_DOUBLE) {
      SourceMgr_reportError(
          s->sm, ds->widthLoc, "'long %s' is invalid", TypeSpecType_name(ds->type));
      ds->type = TST_INT;
    }
    break;
  }

  // _Complex: alone it is _Complex double; with an integer type a GNU extension.
  if (ds->complex != TSC_NONE) {
    if (ds->type == TST_UNSPECIFIED) {
      SourceMgr_reportWarning(
          s->sm,
          ds->complexLoc,
          WARN_PLAIN_COMPLEX,
          "plain '_Complex' requires a type specifier; assuming '_Complex double'");
      ds->type = TST_DOUBLE;
    } else if (ds->type == TST_INT || ds->type == TST_CHAR) {
      // Clang reports it at the type keyword, `int` or `char`. When the type is the int that
      // `unsigned`, `long` or `short` implies, no keyword is written: the warning has no
      // location, and so a system header does not silence it.
      SourceMgr_reportDiagnostic(
          s->sm,
          &(DiagnosticInfo){
              .kind = DIAG_KIND_WARNING,
              .warningId = WARN_COMPLEX_INTEGER,
              .message = "complex integer types are a GNU extension",
              .primaryLoc = ds->typeLoc,
              .noLocationPrefix = true});
    } else if (ds->type != TST_FLOAT16 && ds->type != TST_FLOAT && ds->type != TST_DOUBLE) {
      SourceMgr_reportError(
          s->sm, ds->complexLoc, "'_Complex %s' is invalid", TypeSpecType_name(ds->type));
      ds->complex = TSC_NONE;
    }
  }

  // _Thread_local goes only with static and extern (C11 6.7.1p3).
  if (ds->threadLocal && ds->storageClass != SC_NONE && ds->storageClass != SC_EXTERN &&
      ds->storageClass != SC_STATIC) {
    if (ds->threadLoc < ds->storageLoc) {
      SourceMgr_reportError(
          s->sm,
          ds->storageLoc,
          "cannot combine with previous '_Thread_local' declaration specifier");
    } else {
      SourceMgr_reportError(
          s->sm,
          ds->threadLoc,
          "cannot combine with previous '%s' declaration specifier",
          storageName(ds->storageClass));
    }
    ds->threadLocal = false;
  }
}

void Sema_checkTypeNameSpecifiers(Sema *s, DeclSpec *ds) {
  if (ds->storageClass != SC_NONE || ds->threadLocal) {
    SourceMgr_reportError(
        s->sm,
        ds->storageClass != SC_NONE ? ds->storageLoc : ds->threadLoc,
        "type name does not allow storage class to be specified");
    ds->storageClass = SC_NONE;
    ds->threadLocal = false;
  }
  if (ds->isInline || ds->isNoreturn) {
    if (ds->isInline) {
      SourceMgr_reportError(
          s->sm, ds->inlineLoc, "type name does not allow function specifier to be specified");
    }
    if (ds->isNoreturn) {
      SourceMgr_reportError(
          s->sm, ds->noreturnLoc, "type name does not allow function specifier to be specified");
    }
    ds->isInline = false;
    ds->isNoreturn = false;
  }
}

/// Report a qualifier on a function type (Clang's warning, at the qualifier).
///
/// \param s The state.
/// \param loc The qualifier.
/// \param name Its name.
/// \param t The function type.
static void functionQualifierWarning(Sema *s, SMLoc loc, const char *name, QualType t) {
  Sema_warning(
      s,
      loc,
      WARN_FUNCTION_QUALIFIERS,
      "'%s' qualifier on function type %T has unspecified behavior",
      name,
      t);
}

Decl *Sema_specifiedTag(const Sema *s, const DeclSpec *ds) {
  if (ds->type == TST_STRUCT || ds->type == TST_UNION || ds->type == TST_ENUM)
    return ds->tagDecl;
  return ds->type == TST_TYPEOF ? Sema_tagOfType(s, ds->typeName) : NULL;
}

QualType Sema_declSpecToType(Sema *s, const DeclSpec *ds, SMLoc declLoc, bool *invalid) {
  if (ds->typeHasError)
    *invalid = true;
  Decl *tag = ds->isUsedLater ? NULL : Sema_specifiedTag(s, ds);
  if (tag) {
    Sema_checkAvailability(s, tag, ds->usedLoc);
    if (ds->isTypeofExpr && s->context.again != EVAL_AGAIN_NEVER && Sema_isUseReported(s, tag))
      Sema_pushUse(s, tag, ds->usedLoc);
  }
  TypeTable *tt = s->types;
  bool isUnsigned = ds->sign == TSS_UNSIGNED;
  QualType t;
  TypeKind kind = TY_INT;
  switch (ds->type) {
  case TST_UNSPECIFIED:
    if (!DeclSpec_hasTypeSpecifier(ds)) {
      SourceMgr_reportWarning(
          s->sm,
          declLoc,
          WARN_IMPLICIT_INT,
          "type specifier missing, defaults to 'int'; ISO C99 and later do not support "
          "implicit int");
    }
    kind = TY_INT;
    break;
  case TST_ERROR:
    kind = TY_INT;
    break;
  case TST_VOID:
    kind = TY_VOID;
    break;
  case TST_BOOL:
    kind = TY_BOOL;
    break;
  case TST_CHAR:
    kind = ds->sign == TSS_NONE ? TY_CHAR : isUnsigned ? TY_UCHAR : TY_SCHAR;
    break;
  case TST_INT:
    switch (ds->width) {
    case TSW_NONE:
      kind = isUnsigned ? TY_UINT : TY_INT;
      break;
    case TSW_SHORT:
      kind = isUnsigned ? TY_USHORT : TY_SHORT;
      break;
    case TSW_LONG:
      kind = isUnsigned ? TY_ULONG : TY_LONG;
      break;
    case TSW_LONG_LONG:
      kind = isUnsigned ? TY_ULLONG : TY_LLONG;
      break;
    }
    break;
  case TST_INT128:
    kind = isUnsigned ? TY_UINT128 : TY_INT128;
    break;
  case TST_FLOAT16:
    kind = TY_FLOAT16;
    break;
  case TST_FLOAT:
    kind = TY_FLOAT;
    break;
  case TST_DOUBLE:
    kind = ds->width == TSW_LONG ? TY_LDOUBLE : TY_DOUBLE;
    break;
  case TST_TYPENAME:
  case TST_TYPEOF:
  case TST_ATOMIC:
  case TST_STRUCT:
  case TST_UNION:
  case TST_ENUM:
    break;
  }
  if (ds->type == TST_TYPENAME || ds->type == TST_TYPEOF || ds->type == TST_STRUCT ||
      ds->type == TST_UNION || ds->type == TST_ENUM)
    t = ds->typeName;
  else if (ds->type == TST_ATOMIC && QualType_hasError(ds->typeName))
    t = ds->typeName;
  else if (ds->type == TST_ATOMIC)
    t = Sema_atomicType(s, ds->typeName, ds->typeLoc, invalid);
  else if (ds->complex == TSC_COMPLEX && kind != TY_VOID && kind != TY_BOOL)
    t = TypeTable_complex(tt, kind);
  else
    t = TypeTable_builtin(tt, kind);
  // A typedef of a type that is not known is not known; one of `__typeof__((int)undeclared)` is
  // an `int`.
  if (ds->typeHasError) {
    TypeError error = !ds->typeIsDependent ? TYPE_ERROR_CONTAINED
        : ds->type == TST_ERROR            ? TYPE_ERROR_LASTING
                                           : TYPE_ERROR_WRITTEN;
    t = TypeTable_withError(tt, t, error);
  }
  if (Sema_writtenTypeHasError(t))
    *invalid = true;
  if (ds->complex == TSC_IMAGINARY)
    SourceMgr_reportError(s->sm, ds->complexLoc, "imaginary types are not supported");
  unsigned quals = ds->quals;
  if (QualType_kind(t) == TY_FUNCTION) {
    // C11 6.7.3p9: the behavior is undefined; Clang warns and drops them, `const` first.
    if (quals & QUAL_CONST)
      functionQualifierWarning(s, ds->constLoc, "const", t);
    if (quals & QUAL_VOLATILE)
      functionQualifierWarning(s, ds->volatileLoc, "volatile", t);
    quals &= ~(unsigned)(QUAL_CONST | QUAL_VOLATILE);
  }
  WrittenQuals w = {quals, ds->isAtomic, ds->atomicLoc, ds->restrictLoc, declLoc};
  return Sema_qualifiedType(s, t, &w, NULL, invalid);
}

Decl *Sema_lookupTypedef(Sema *s, const Ident *id) {
  (void)s;
  Decl *d = Scope_lookup(id, NS_ORDINARY);
  return d && d->kind == DECL_TYPEDEF ? d : NULL;
}
