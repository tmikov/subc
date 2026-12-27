/// \file SemaType.c
/// Declaration specifiers and declarators to types: the combination of the specifiers as
/// Clang's DeclSpec checks it, the type they give (Clang's ConvertDeclSpecToType()), and the
/// derivations of a declarator (Clang's GetFullTypeForDeclarator()), with Clang 18's
/// diagnostics and recovery.

#include "SemaExprInternal.h"
#include "SemaQual.h"
#include "SemaTag.h"

#include "StringBuffer.h"
#include "xmalloc.h"

#include <assert.h>
#include <stdlib.h>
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
    SMLoc braceEnd) {
  assert((tst == TST_STRUCT || tst == TST_UNION || tst == TST_ENUM) && "a tag specifier");
  extendRange(ds, range);
  if (!setTypeSpec(s, ds, tst, range.start))
    return;
  ds->typeName = tag->type;
  ds->tagDecl = tag;
  ds->tagDefinition = braceEnd != NULL;
  ds->tagEnd = braceEnd;
}

void DeclSpec_clearTypeSpec(DeclSpec *ds) {
  ds->type = TST_UNSPECIFIED;
  ds->typeLoc = NULL;
  ds->typeName = (QualType){NULL, 0};
  ds->tagDecl = NULL;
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
  a->argCount = 1;
  a->beforeTypeSpec = !DeclSpec_hasTypeSpecifier(ds);
  a->u.align.expr = expr;
  a->u.align.isType = isType;
  a->u.align.typeAlign = typeAlign;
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

QualType Sema_declSpecToType(Sema *s, const DeclSpec *ds, SMLoc declLoc, bool *invalid) {
  if (ds->typeHasError)
    *invalid = true;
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

// ---------------------------------------------------------------------------------------------
// Declarators

/// Append the name of the entity of \p d for a diagnostic, as Clang's
/// getPrintableNameForEntity() does: its name, or `type name` for an abstract declarator.
///
/// \param d The declarator.
/// \param out Receives the text.
static void appendEntityName(const Declarator *d, StringBuffer *out) {
  if (d->ident)
    StringBuffer_append(out, d->ident->name->str.data);
  else
    StringBuffer_append(out, "type name");
}

/// The type of an array derivation of \p elem, as Clang's BuildArrayType() checks it.
///
/// \param s The state.
/// \param d The declarator, made invalid by an error.
/// \param c The array derivation.
/// \param elem The element type.
/// \param star Whether the bound is `[*]` (where it is allowed).
/// \return the array type, ARRAY_BOUND_ERROR if an error leaves the value of the bound unknown;
///   `int` after an error here.
static QualType arrayType(Sema *s, Declarator *d, const DeclChunk *c, QualType elem, bool star) {
  TypeTable *tt = s->types;
  if (QualType_kind(elem) == TY_FUNCTION) {
    StringBuffer sb;
    StringBuffer_init(&sb);
    StringBuffer_pushBack(&sb, '\'');
    appendEntityName(d, &sb);
    StringBuffer_append(&sb, "' declared as array of functions of type ");
    QualType_printQuoted(elem, &sb);
    SourceMgr_reportError(s->sm, c->loc, "%s", sb.data);
    StringBuffer_done(&sb);
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  }
  if (!QualType_isComplete(elem)) {
    Sema_errorIncomplete(s, c->loc, elem, "array has incomplete element type %T", elem);
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  }
  if (Sema_hasFlexibleArray(elem)) {
    Sema_warning(
        s,
        c->loc,
        WARN_FLEXIBLE_ARRAY_EXTENSION,
        "%T may not be used as an array element due to flexible array member",
        elem);
  }
  // Clang's checkArrayElementAlignment(): only an `aligned` typedef can make the size of an
  // element no multiple of its alignment (see QualType_elementAlignOf() for an atomic one). An
  // element that is an array passed it when it was made (its own innermost element is this one's),
  // so only a non-array element is checked.
  if (QualType_kind(elem) != TY_ARRAY && QualType_hasConstantSize(elem) &&
      !QualType_isTooLarge(elem) && QualType_sizeOf(elem) % QualType_elementAlignOf(elem) != 0) {
    Sema_error(
        s,
        c->loc,
        "size of array element of type %T (%llu bytes) isn't a multiple of its alignment "
        "(%u bytes)",
        elem,
        (unsigned long long)QualType_sizeOf(elem),
        QualType_elementAlignOf(elem));
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  }
  if (star)
    return TypeTable_declaredArray(tt, elem, ARRAY_BOUND_STAR, 0, NULL);
  Expr *size = c->u.array.size;
  if (!size)
    return TypeTable_declaredArray(tt, elem, ARRAY_BOUND_UNKNOWN, 0, NULL);
  size = Sema_readIfAtomic(s, size);
  ConstValue v;
  switch (Sema_checkConstant(s, size, CONST_ARRAY_SIZE_FILE, &v)) {
  case CONST_STATUS_ICE:
    break;
  case CONST_STATUS_UNKNOWN:
    return TypeTable_declaredArray(tt, elem, ARRAY_BOUND_ERROR, 0, size);
  case CONST_STATUS_INVALID:
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  default:
    // Not an integer constant expression: a declaration that cannot have a variable length
    // array folds it (see Sema_foldVariablyModified()).
    return TypeTable_declaredArray(tt, elem, ARRAY_BOUND_VARIABLE, 0, size);
  }
  Int128 n = ConstValue_int(&v);
  if (TypeTable_isSignedInteger(tt, v.type) && Int128_isNegative(n)) {
    if (d->ident) {
      SourceMgr_reportError(
          s->sm,
          size->range.start,
          "'%s' declared as an array with a negative size",
          d->ident->name->str.data);
    } else {
      SourceMgr_reportError(s->sm, size->range.start, "array size is negative");
    }
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  }
  if (Int128_isZero(n)) {
    SourceMgr_reportWarning(
        s->sm, size->range.start, WARN_ZERO_LENGTH_ARRAY, "zero size arrays are an extension");
  }
  // A bound beyond 64 bits makes an array too large anyway, unless its element has no size. An
  // element that is a record too large to have a size (see QualType_isTooLarge()) makes any array
  // too large; Clang, which wraps the size of such a record modulo 2^64 bits, may accept the
  // array (silently, with the wrapped size): a deviation, as that size is meaningless.
  QualType t =
      TypeTable_declaredArray(tt, elem, ARRAY_BOUND_CONSTANT, n.hi ? UINT64_MAX : n.lo, NULL);
  if (QualType_isTooLarge(t)) {
    StringBuffer sb;
    StringBuffer_init(&sb);
    ConstValue_format(tt, &v, &sb);
    SourceMgr_reportError(s->sm, size->range.start, "array is too large (%s elements)", sb.data);
    StringBuffer_done(&sb);
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  }
  return t;
}

/// Check the parameters of type `void` of a function derivation with a prototype (C11
/// 6.7.6.3p10), as Clang does: one among others, or before `...`, is `'void' must be the first
/// and only parameter if specified` at its name (or where its name would be), and one alone with
/// a name `argument may not have 'void' type`; each such parameter becomes an `int`. A lone
/// unnamed one is `(void)`; qualified, it is `'void' as parameter must not have type qualifiers`
/// at the `(`; so is an atomic one, as in GCC.
///
/// \param s The state.
/// \param c The function derivation.
static void checkVoidParams(Sema *s, const DeclChunk *c) {
  size_t n = c->u.function.paramCount;
  for (size_t i = 0; i < n; ++i) {
    Decl *p = c->u.function.params[i];
    if (!Sema_isVoidObject(p->type))
      continue;
    const char *problem = NULL;
    if (n != 1 || c->u.function.variadic) {
      problem = "'void' must be the first and only parameter if specified";
    } else if (p->ident) {
      problem = "argument may not have 'void' type";
    } else {
      if (QualType_quals(p->type) || QualType_kind(p->type) == TY_ATOMIC)
        SourceMgr_reportError(s->sm, c->loc, "'void' as parameter must not have type qualifiers");
      return;
    }
    SourceMgr_reportError(s->sm, p->nameRange.start, "%s", problem);
    p->type = p->u.param.writtenType = TypeTable_builtin(s->types, TY_INT);
  }
}

/// The type of a function derivation returning \p ret, as Clang's GetFullTypeForDeclarator()
/// checks it.
///
/// \param s The state.
/// \param d The declarator, made invalid by an error.
/// \param c The function derivation.
/// \param ret The return type.
/// \return the function type.
static QualType functionType(Sema *s, Declarator *d, const DeclChunk *c, QualType ret) {
  TypeTable *tt = s->types;
  TypeKind rk = QualType_kind(ret);
  if (rk == TY_FUNCTION || rk == TY_ARRAY) {
    // Nothing is reported of an array whose specifiers have an error, but the type is not known
    // then, also under a typedef name.
    bool unknown = d->invalid && QualType_hasError(ret);
    if (!d->invalid) {
      Sema_error(
          s,
          c->loc,
          rk == TY_FUNCTION ? "function cannot return function type %T"
                            : "function cannot return array type %T",
          ret);
    }
    d->invalid = true;
    ret = TypeTable_builtin(tt, TY_INT);
    if (unknown)
      ret = TypeTable_withError(tt, ret, TYPE_ERROR_LASTING);
  }
  // C11 6.9.1p3: a definition does not return a qualified void, nor an atomic one.
  if (Sema_isVoidObject(ret) && (rk == TY_ATOMIC || QualType_quals(ret)) && d->isDefinition) {
    Sema_warning(
        s,
        c->loc,
        WARN_QUALIFIED_VOID_RETURN,
        "function cannot return qualified void type %T",
        ret);
  }
  // Clang allows `...` alone on an `overloadable` function.
  if (c->u.function.variadic && c->u.function.paramCount == 0 && !d->overloadable) {
    SourceMgr_reportError(
        s->sm, c->u.function.ellipsisLoc, "ISO C requires a named parameter before '...'");
  }
  // An identifier list is allowed only in the declarator of a function definition (C11
  // 6.7.6.3p3), where its identifiers are declared by the declaration list.
  if (c->u.function.identList && !(d->isDefinition && c == &d->chunks[0])) {
    SourceMgr_reportError(
        s->sm,
        c->u.function.identLoc,
        "a parameter list without types is only allowed in a function definition");
    d->invalid = true;
  }
  if (!c->u.function.prototyped)
    return TypeTable_function(tt, ret, NULL, 0, false, false);
  checkVoidParams(s, c);
  size_t count = DeclChunk_paramCount(c);
  QualType small[8];
  QualType *params = count <= 8 ? small : xmallocArray(count, sizeof(QualType));
  // The parameters' own types keep the qualifiers written on them and in their brackets, which
  // the function type keeps as sugar (see TypeTable_function()).
  for (size_t i = 0; i < count; ++i) {
    const Decl *p = c->u.function.params[i];
    params[i] = p->type;
    // An error in a bound that its pointer does not show, or that shows only when the bound is
    // evaluated.
    TypeError error = QualType_error(p->u.param.writtenType);
    if (error == TYPE_ERROR_NONE && Sema_writtenTypeHasError(p->u.param.writtenType))
      error = TYPE_ERROR_CONTAINED;
    if (error > QualType_error(p->type))
      params[i] = TypeTable_withError(tt, p->type, error);
  }
  QualType t = TypeTable_function(tt, ret, params, count, c->u.function.variadic, true);
  if (params != small)
    free(params);
  return t;
}

size_t DeclChunk_paramCount(const DeclChunk *c) {
  assert(c->kind == CHUNK_FUNCTION && "a function derivation");
  if (c->u.function.paramCount == 1 && !c->u.function.variadic) {
    const Decl *p = c->u.function.params[0];
    if (!p->ident && Sema_isVoidObject(p->u.param.writtenType))
      return 0;
  }
  return c->u.function.paramCount;
}

/// \param d A declarator.
/// \param i The index of one of its derivations.
/// \return whether a pointer or an array derivation applies after it (Clang's
///   hasOuterPointerLikeChunk()): one written closer to the name.
static bool hasOuterPointerLike(const Declarator *d, size_t i) {
  while (i-- > 0) {
    if (d->chunks[i].kind != CHUNK_FUNCTION)
      return true;
  }
  return false;
}

/// The type of the array derivation \p i of \p d, as Clang's GetFullTypeForDeclarator() checks
/// it before BuildArrayType(): `[*]` outside a prototype (`star modifier used outside of function
/// prototype`, the bound unknown), then `static` or qualifiers outside a prototype (`'static'
/// used in array declarator outside of function prototype`, `type qualifier ...`) and in a
/// derivation that is not the outermost (`... used in non-outermost array type derivation`), each
/// making the declarator invalid.
///
/// \param s The state.
/// \param d The declarator.
/// \param i The index of the derivation.
/// \param elem The element type.
/// \return the array type, or `int` after an error that drops it.
static QualType arrayChunkType(Sema *s, Declarator *d, size_t i, QualType elem) {
  const DeclChunk *c = &d->chunks[i];
  bool prototype = d->context == DECLARATOR_PARAM;
  bool star = c->u.array.isStar;
  bool isStatic = c->u.array.isStatic;
  if (star && !prototype) {
    SourceMgr_reportError(s->sm, c->loc, "star modifier used outside of function prototype");
    star = false;
    d->invalid = true;
  }
  if (isStatic || c->u.array.quals || c->u.array.atomic) {
    if (!prototype) {
      SourceMgr_reportError(
          s->sm,
          c->loc,
          "%s used in array declarator outside of function prototype",
          isStatic ? "'static'" : "type qualifier");
      // Dropped: the next check names a qualifier, as Clang's does.
      isStatic = false;
      d->invalid = true;
    }
    if (hasOuterPointerLike(d, i)) {
      SourceMgr_reportError(
          s->sm,
          c->loc,
          "%s used in non-outermost array type derivation",
          isStatic ? "'static'" : "type qualifier");
      d->invalid = true;
    }
  }
  return arrayType(s, d, c, elem, star);
}

/// Add the qualifiers after the `*` or `^` of a derivation, which are all reported at it.
///
/// \param s The state.
/// \param d The declarator.
/// \param c The derivation.
/// \param t The type of the pointer or block pointer.
/// \param pointee See Sema_qualifiedType().
/// \return the qualified type.
static QualType
pointerChunkType(Sema *s, Declarator *d, const DeclChunk *c, QualType t, const QualType *pointee) {
  WrittenQuals w = {c->u.pointer.quals, c->u.pointer.atomic, c->loc, c->loc, c->loc};
  return Sema_qualifiedType(s, t, &w, pointee, &d->invalid);
}

/// The type of a block pointer derivation to \p pointee, as Clang's GetFullTypeForDeclarator()
/// and BuildBlockPointerType() check it. On a target without Blocks (see Target::blocks) the `^`
/// is Clang's error `blocks support disabled - compile with -fblocks or pick a deployment target
/// that supports them`, and the type is made all the same. A pointee that is not a function
/// type is `block pointer to non-function type is invalid` at the declarator's name (or where
/// it would be): the declarator is invalid, the derivation's qualifiers are dropped unchecked,
/// and the derivations outside it apply to `int`.
///
/// \param s The state.
/// \param d The declarator.
/// \param c The block pointer derivation.
/// \param pointee The type it points to.
/// \return the block pointer type, qualified, or `int` after an error.
static QualType blockPointerType(Sema *s, Declarator *d, const DeclChunk *c, QualType pointee) {
  TypeTable *tt = s->types;
  Sema_checkBlocks(s, c->loc);
  if (QualType_kind(pointee) != TY_FUNCTION) {
    SourceMgr_reportError(
        s->sm, d->nameRange.start, "block pointer to non-function type is invalid");
    d->invalid = true;
    return TypeTable_builtin(tt, TY_INT);
  }
  return pointerChunkType(s, d, c, TypeTable_blockPointer(tt, pointee), NULL);
}

/// Clang's -Wstrict-prototypes, at the end of the type of a declarator: each function derivation
/// without parameters, a prototype nor an identifier list is the extension `a function
/// declaration without a prototype is deprecated in all versions of C` at its `(`; `a block
/// declaration without a prototype is deprecated ` (the trailing space is Clang's) when a block
/// pointer derivation is written between it and the previous function derivation (or the name).
///
/// \param s The state.
/// \param d The declarator.
static void warnStrictPrototypes(Sema *s, const Declarator *d) {
  bool block = false;
  for (size_t i = 0; i < d->chunkCount; ++i) {
    const DeclChunk *c = &d->chunks[i];
    if (c->kind == CHUNK_POINTER && c->u.pointer.block)
      block = true;
    if (c->kind != CHUNK_FUNCTION)
      continue;
    if (!c->u.function.prototyped && !c->u.function.identList) {
      SourceMgr_reportWarning(
          s->sm,
          c->loc,
          WARN_STRICT_PROTOTYPES,
          "a %s declaration without a prototype is deprecated %s",
          block ? "block" : "function",
          block ? "" : "in all versions of C");
    }
    block = false;
  }
}

QualType Sema_typeForDeclarator(Sema *s, QualType base, Declarator *d) {
  QualType t = base;
  for (size_t i = d->chunkCount; i-- > 0;) {
    const DeclChunk *c = &d->chunks[i];
    switch (c->kind) {
    case CHUNK_POINTER: {
      if (c->u.pointer.block) {
        t = blockPointerType(s, d, c, t);
        break;
      }
      QualType pointee = t;
      t = pointerChunkType(s, d, c, TypeTable_pointer(s->types, t), &pointee);
      break;
    }
    case CHUNK_ARRAY:
      t = arrayChunkType(s, d, i, t);
      break;
    case CHUNK_FUNCTION:
      t = functionType(s, d, c, t);
      break;
    }
  }
  warnStrictPrototypes(s, d);
  return t;
}
