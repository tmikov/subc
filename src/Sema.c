/// \file Sema.c
/// Sema's state, the built-in typedefs, and the declarations of ordinary identifiers at file
/// scope: linkage (C11 6.2.2), composite types (6.2.7), definitions (6.9) and the diagnostics
/// Clang 18 gives for redeclarations.

#include "Sema.h"

#include "StringBuffer.h"

#include <assert.h>

/// Declare an implicit typedef at file scope.
///
/// \param s The state.
/// \param name Its name.
/// \param type Its typedef type.
static void declareBuiltinTypedef(Sema *s, const char *name, QualType type) {
  const UniqString *str = StringTable_getString(s->strings, StringRef_fromCString(name));
  SMRange none = {NULL, NULL};
  Decl *d = Decl_create(s->alloc, DECL_TYPEDEF, IdentTable_get(s->idents, str), none, none, type);
  d->implicit = true;
  Scope_declare(&s->scopes, d, NS_ORDINARY);
}

void Sema_init(
    Sema *s,
    SourceMgr *sm,
    TypeTable *types,
    IdentTable *idents,
    StringTable *strings,
    BumpAlloc *alloc) {
  s->sm = sm;
  s->types = types;
  s->idents = idents;
  s->strings = strings;
  s->alloc = alloc;
  Scopes_init(&s->scopes);
  Scope_push(&s->scopes, SCOPE_FILE);
  // Clang declares these first, in this order (`-ast-dump`).
  declareBuiltinTypedef(s, "__int128_t", TypeTable_int128Typedef(types, false));
  declareBuiltinTypedef(s, "__uint128_t", TypeTable_int128Typedef(types, true));
  declareBuiltinTypedef(s, "__builtin_va_list", TypeTable_vaList(types));
}

void Sema_done(Sema *s) {
  Scopes_done(&s->scopes);
}

// ---------------------------------------------------------------------------------------------
// Diagnostics

/// Report the note Clang attaches to an error about a redeclaration, at the earlier
/// declaration's name: `previous definition is here` or `previous declaration is here`. An
/// implicit declaration has no location and gets none, as in Clang.
///
/// \param s The state.
/// \param old The earlier declaration.
/// \param asDefinition Whether to say `definition`.
static void notePrevious(Sema *s, const Decl *old, bool asDefinition) {
  if (old->implicit)
    return;
  SourceMgr_reportNote(
      s->sm,
      old->nameRange.start,
      asDefinition ? "previous definition is here" : "previous declaration is here");
}

/// Report the usual note at an earlier declaration (Clang's getNoteDiagForInvalidRedeclaration):
/// `definition` if it is a definition or a tentative definition.
///
/// \param s The state.
/// \param old The earlier declaration.
static void notePreviousDecl(Sema *s, const Decl *old) {
  notePrevious(s, old, old->definition != DEF_NONE);
}

/// Report an error at \p d's name, naming \p d.
///
/// \param s The state.
/// \param d The declaration.
/// \param format A format with one `%s`, which receives the name.
static void errorNamed(Sema *s, const Decl *d, const char *format) {
  SourceMgr_reportError(s->sm, d->nameRange.start, format, Decl_name(d));
}

/// Report an error at \p d's name whose text names it and two types, each quoted as Clang
/// quotes types (see QualType_printQuoted()).
///
/// \param s The state.
/// \param d The declaration.
/// \param prefix The text before the types, a format with at most one `%s`, which receives the
///   name; without one the name is not printed.
/// \param a The first type.
/// \param between The text between the types.
/// \param b The second type.
/// \param suffix The text after them.
static void errorWithTypes(
    Sema *s,
    const Decl *d,
    const char *prefix,
    QualType a,
    const char *between,
    QualType b,
    const char *suffix) {
  StringBuffer msg;
  StringBuffer_init(&msg);
  StringBuffer_appendSprintf(&msg, prefix, Decl_name(d));
  QualType_printQuoted(a, &msg);
  StringBuffer_append(&msg, between);
  QualType_printQuoted(b, &msg);
  StringBuffer_append(&msg, suffix);
  SourceMgr_reportError(s->sm, d->nameRange.start, "%s", msg.data);
  StringBuffer_done(&msg);
}

// ---------------------------------------------------------------------------------------------
// Declaring

/// \param d An object or function declaration at file scope, alone.
/// \return its linkage (C11 6.2.2p3-5): internal with `static`, external otherwise.
static Linkage ownLinkage(const Decl *d) {
  if (d->kind != DECL_VAR && d->kind != DECL_FUNCTION)
    return LINKAGE_NONE;
  return d->storage & SC_STATIC ? LINKAGE_INTERNAL : LINKAGE_EXTERNAL;
}

/// Keep \p d, which conflicts with an earlier declaration, invalid and out of sight.
///
/// \param s The state.
/// \param d The declaration.
static void keepConflicting(Sema *s, Decl *d) {
  d->invalid = true;
  Scope_recordHidden(&s->scopes, d);
}

/// Link \p d to \p old, whose redeclaration it is, give it the composite type \p type and
/// \p old's linkage, make it the visible declaration, and report a second definition.
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The visible declaration of the same entity.
/// \param type The type to give \p d.
static void linkRedeclaration(Sema *s, Decl *d, Decl *old, QualType type) {
  d->prev = old;
  d->first = old->first;
  d->type = type;
  d->linkage = old->linkage;
  if (d->definition == DEF_FULL) {
    for (const Decl *p = old; p; p = p->prev) {
      // An invalid definition (an earlier redefinition) does not count, as in Clang.
      if (p->definition != DEF_FULL || p->invalid)
        continue;
      // Clang links a redefinition but marks it invalid.
      errorNamed(s, d, "redefinition of '%s'");
      notePrevious(s, p, true);
      d->invalid = true;
      break;
    }
  }
  Scope_declare(&s->scopes, d, NS_ORDINARY);
}

/// Redeclare a typedef name (Clang's MergeTypedefNameDecl): C11 allows it with the same type.
///
/// \param s The state.
/// \param d The new typedef.
/// \param old The visible typedef of the same name.
static void redeclareTypedef(Sema *s, Decl *d, Decl *old) {
  if (old->invalid) {
    keepConflicting(s, d);
    return;
  }
  QualType oldType = TypedefType_underlying(old->type);
  QualType newType = TypedefType_underlying(d->type);
  if (!QualType_isSameIgnoringAlignment(oldType, newType)) {
    errorWithTypes(
        s, d, "typedef redefinition with different types (", newType, " vs ", oldType, ")");
    notePrevious(s, old, true);
    keepConflicting(s, d);
    return;
  }
  linkRedeclaration(s, d, old, d->type);
}

/// Redeclare an object (Clang's MergeVarDecl).
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The visible declaration of the same object.
static void redeclareVar(Sema *s, Decl *d, Decl *old) {
  QualType type = d->type;
  // Clang compares no type with an invalid declaration's, and keeps the new one's.
  if (!old->invalid) {
    if (!QualType_compatible(old->type, d->type)) {
      errorWithTypes(
          s,
          d,
          d->definition != DEF_NONE ? "redefinition of '%s' with a different type: "
                                    : "redeclaration of '%s' with a different type: ",
          d->type,
          " vs ",
          old->type,
          "");
      notePreviousDecl(s, old);
      keepConflicting(s, d);
      return;
    }
    // Objects: the later declaration's type is preferred.
    type = TypeTable_composite(s->types, old->type, d->type);
  }
  if ((d->storage & SC_STATIC) && old->linkage == LINKAGE_EXTERNAL) {
    errorNamed(s, d, "static declaration of '%s' follows non-static declaration");
    notePreviousDecl(s, old);
    keepConflicting(s, d);
    return;
  }
  // `extern` takes the linkage of the earlier declaration (C11 6.2.2p4); without `extern` or
  // `static` an object has external linkage (6.2.2p5), which conflicts with a first `static`.
  if (!(d->storage & (SC_EXTERN | SC_STATIC)) && (old->first->storage & SC_STATIC)) {
    errorNamed(s, d, "non-static declaration of '%s' follows static declaration");
    notePreviousDecl(s, old);
    keepConflicting(s, d);
    return;
  }
  bool newTls = (d->storage & SC_THREAD_LOCAL) != 0;
  if (newTls != ((old->storage & SC_THREAD_LOCAL) != 0)) {
    // An error, but Clang links the two all the same.
    errorNamed(
        s,
        d,
        newTls ? "thread-local declaration of '%s' follows non-thread-local declaration"
               : "non-thread-local declaration of '%s' follows thread-local declaration");
    notePreviousDecl(s, old);
  }
  linkRedeclaration(s, d, old, type);
}

/// \param fn A function declaration.
/// \return whether its type has a prototype, written or taken from an earlier declaration.
static bool typeHasPrototype(const Decl *fn) {
  return FunctionType_isPrototyped(fn->type);
}

/// Redeclare a function (Clang's MergeFunctionDecl, for C).
///
/// \param s The state.
/// \param d The new declaration.
/// \param old The visible declaration of the same function.
static void redeclareFunction(Sema *s, Decl *d, Decl *old) {
  // Clang gives up after an invalid declaration, silently: the new one is invalid too.
  if (old->invalid) {
    keepConflicting(s, d);
    return;
  }
  if ((d->storage & SC_STATIC) && old->linkage == LINKAGE_EXTERNAL) {
    errorNamed(s, d, "static declaration of '%s' follows non-static declaration");
    notePreviousDecl(s, old);
    keepConflicting(s, d);
    return;
  }
  bool newProto = d->u.function.hasPrototype;
  bool oldProto = old->u.function.hasPrototype;
  // A definition without a parameter type list must have as many parameters as an earlier
  // prototype (C11 6.7.6.3p15); the note goes to the declaration that wrote the prototype.
  if (typeHasPrototype(old) && !newProto && d->definition == DEF_FULL &&
      FunctionType_paramCount(old->type) != FunctionType_paramCount(d->type)) {
    errorNamed(s, d, "conflicting types for '%s'");
    notePreviousDecl(s, oldProto ? old : old->first);
    keepConflicting(s, d);
    return;
  }
  if (newProto != oldProto) {
    const Decl *withProto = newProto ? d : old;
    const Decl *withoutProto = newProto ? old : d;
    if (FunctionType_paramCount(withProto->type) != 0) {
      // As in Clang, only the new declaration is called a definition.
      bool withoutIsDef = withoutProto == d && d->definition == DEF_FULL;
      bool withIsDef = withProto == d && d->definition == DEF_FULL;
      if (FunctionType_paramCount(withoutProto->type) != 0) {
        // Its type has parameters, which a declaration without a prototype cannot have in C23.
        SourceMgr_reportWarning(
            s->sm,
            withoutProto->nameRange.start,
            WARN_DEPRECATED_NON_PROTOTYPE,
            "a function %s without a prototype is deprecated in all versions of C and is not "
            "supported in C23",
            withoutIsDef ? "definition" : "declaration");
      } else {
        // C23 gives `()` the meaning `(void)`, which conflicts with the other declaration.
        SourceMgr_reportWarning(
            s->sm,
            withoutProto->nameRange.start,
            WARN_DEPRECATED_NON_PROTOTYPE,
            "a function %s without a prototype is deprecated in all versions of C and is "
            "treated as a zero-parameter prototype in C23, conflicting with a %s %s",
            withoutIsDef ? "definition" : "declaration",
            withoutProto == old ? "subsequent" : "previous",
            withIsDef ? "definition" : "declaration");
      }
      // A new definition without a prototype is not changed by the earlier prototype: no note.
      if (!withoutIsDef)
        SourceMgr_reportNote(s->sm, withProto->nameRange.start, "conflicting prototype is here");
    }
  }
  if (!QualType_compatible(old->type, d->type)) {
    errorNamed(s, d, "conflicting types for '%s'");
    notePreviousDecl(s, old);
    keepConflicting(s, d);
    return;
  }
  // Functions: the earlier declaration's type is preferred.
  linkRedeclaration(s, d, old, TypeTable_composite(s->types, d->type, old->type));
}

bool Sema_declare(Sema *s, Decl *d) {
  assert(Scope_currentKind(&s->scopes) == SCOPE_FILE && "only the file scope is open");
  assert(d->ident && "an unnamed declaration");
  assert(
      (d->kind == DECL_VAR || d->kind == DECL_FUNCTION || d->kind == DECL_TYPEDEF ||
       d->kind == DECL_ENUM_CONST) &&
      "not an ordinary identifier");
  assert(
      (d->kind != DECL_FUNCTION || d->invalid ||
       d->u.function.hasPrototype == FunctionType_isPrototyped(d->type)) &&
      "a function's type has a prototype iff it has a parameter type list");
  if (d->kind == DECL_VAR && d->definition == DEF_NONE && !(d->storage & SC_EXTERN))
    d->definition = DEF_TENTATIVE;
  d->linkage = ownLinkage(d);

  Decl *old = Scope_lookupCurrent(&s->scopes, d->ident, NS_ORDINARY);
  if (!old) {
    Scope_declare(&s->scopes, d, NS_ORDINARY);
    return true;
  }
  if (d->kind == DECL_ENUM_CONST) {
    // Clang reports it and leaves the constant out (ActOnEnumConstant).
    errorNamed(
        s,
        d,
        old->kind == DECL_ENUM_CONST ? "redefinition of enumerator '%s'" : "redefinition of '%s'");
    notePrevious(s, old, true);
    d->invalid = true;
    return false;
  }
  if (d->invalid) {
    // Not checked; the earlier declaration stays in force.
    Scope_recordHidden(&s->scopes, d);
    return true;
  }
  if (old->kind != d->kind) {
    errorNamed(s, d, "redefinition of '%s' as different kind of symbol");
    notePrevious(s, old, true);
    keepConflicting(s, d);
    return true;
  }
  switch (d->kind) {
  case DECL_TYPEDEF:
    redeclareTypedef(s, d, old);
    break;
  case DECL_VAR:
    redeclareVar(s, d, old);
    break;
  case DECL_FUNCTION:
    redeclareFunction(s, d, old);
    break;
  default:
    assert(false && "not reached");
    break;
  }
  return true;
}
