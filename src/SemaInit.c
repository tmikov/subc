/// \file SemaInit.c
/// The initializers of objects (Clang's AddInitializerToDecl() and InitializationSequence in C):
/// an expression converted to a scalar, structure or union; a string literal into an array of
/// characters; (GNU) an array from a compound literal of its type; a brace-enclosed list, checked
/// by SemaInitList.c. Then the checks of the complete initializer (Clang's warnings about
/// conversions, overflows) and, for an object with static storage duration, the constant
/// initializer. Also compound literals (Clang's BuildCompoundLiteralExpr()) and the indexes of
/// array designators.

#include "SemaInitInternal.h"

#include "SemaBuiltinInternal.h"
#include "SemaTagInternal.h"

#include <string.h>

// ---------------------------------------------------------------------------------------------
// Leaves

Init *Sema_exprInit(Sema *s, Expr *e, QualType type) {
  Init *init = Init_create(s->cur, INIT_EXPR, type, e->range);
  init->u.expr = e;
  return init;
}

/// \param t A type.
/// \return whether it is a character type: `char`, `signed char`, `unsigned char`.
static bool isCharType(QualType t) {
  TypeKind k = QualType_kind(t);
  return k == TY_CHAR || k == TY_SCHAR || k == TY_UCHAR;
}

/// \param s The state.
/// \param t A type.
/// \param which A character type of the target (its wchar_t, char16_t or char32_t).
/// \return whether \p t is compatible with it, qualifiers aside.
static bool isCompatibleWith(Sema *s, QualType t, TargetIntType which) {
  return QualType_compatible(QualType_unqualified(t), Sema_targetIntType(s, which));
}

/// \param s The state.
/// \param t A type.
/// \return whether it is compatible with the target's wchar_t, char16_t or char32_t (Clang's
///   IsWideCharCompatible() in C11).
static bool isWideCharCompatible(Sema *s, QualType t) {
  const Target *target = TypeTable_target(s->types);
  return isCompatibleWith(s, t, target->wcharType) || isCompatibleWith(s, t, target->char16Type) ||
      isCompatibleWith(s, t, target->char32Type);
}

StringInitKind Sema_isStringInit(Sema *s, const Expr *init, QualType type) {
  if (QualType_kind(type) != TY_ARRAY)
    return STRING_INIT_OTHER;
  ArrayBound bound = ArrayType_bound(type);
  if (bound != ARRAY_BOUND_CONSTANT && bound != ARRAY_BOUND_UNKNOWN)
    return STRING_INIT_OTHER;
  const Expr *str = Expr_ignoreParens(init);
  if (str->kind != EXPR_STRING_LITERAL)
    return STRING_INIT_OTHER;
  const Target *target = TypeTable_target(s->types);
  QualType elem = ArrayType_element(type);
  TargetIntType wide = target->wcharType;
  switch (str->u.string.encoding) {
  case LITERAL_ENCODING_ORDINARY:
  case LITERAL_ENCODING_UTF8:
    if (isCharType(elem))
      return STRING_INIT_OK;
    return isWideCharCompatible(s, elem) ? STRING_INIT_NARROW_INTO_WIDE : STRING_INIT_OTHER;
  case LITERAL_ENCODING_UTF16:
    wide = target->char16Type;
    break;
  case LITERAL_ENCODING_UTF32:
    wide = target->char32Type;
    break;
  case LITERAL_ENCODING_WIDE:
    break;
  }
  if (isCompatibleWith(s, elem, wide))
    return STRING_INIT_OK;
  if (isCharType(elem))
    return STRING_INIT_WIDE_INTO_CHAR;
  return isWideCharCompatible(s, elem) ? STRING_INIT_INCOMPATIBLE_WIDE : STRING_INIT_OTHER;
}

Init *Sema_stringInit(Sema *s, Expr *literal, QualType *type) {
  const Expr *str = Expr_ignoreParens(literal);
  uint64_t length = str->u.string.length;
  uint64_t copied = length + 1;
  if (ArrayType_bound(*type) == ARRAY_BOUND_UNKNOWN) {
    *type = TypeTable_array(
        s->types, ArrayType_elementAsWritten(*type), ARRAY_BOUND_CONSTANT, length + 1, NULL);
  } else {
    uint64_t size = ArrayType_size(*type);
    if (length > size) {
      SourceMgr_reportWarning(
          s->sm,
          literal->range.start,
          WARN_EXCESS_INITIALIZERS,
          "initializer-string for char array is too long");
    }
    if (copied > size)
      copied = size;
  }
  Init *init = Init_create(s->cur, INIT_STRING, *type, literal->range);
  init->u.string.literal = literal;
  init->u.string.length = copied;
  return init;
}

// ---------------------------------------------------------------------------------------------
// Side effects

bool Sema_exprHasSideEffects(const Expr *e) {
  // A stack of the nodes still to look at, off the machine stack.
  GrowableBuffer work;
  GrowableBuffer_init(&work, 16 * sizeof(const Expr *));
  GrowableBuffer_append(&work, &e, sizeof(e));
  bool found = false;
  while (work.used && !found) {
    work.used -= sizeof(const Expr *);
    memcpy(&e, work.data + work.used, sizeof(e));
    const Expr *kids[3] = {NULL, NULL, NULL};
    switch (e->kind) {
    case EXPR_ASSIGN:
    case EXPR_VA_ARG:
    case EXPR_RECOVERY:
      found = true;
      continue;
    case EXPR_CALL: {
      // Clang's table marks none of the atomic builtins `const` or `pure`, not even the lock-free
      // ones.
      const Decl *b = Expr_builtinCallee(e);
      if (!b || Sema_isAtomicBuiltin(b)) {
        found = true;
        continue;
      }
      for (unsigned i = 0; i < e->u.call.argCount; ++i)
        GrowableBuffer_append(&work, &e->u.call.args[i], sizeof(const Expr *));
      continue;
    }
    case EXPR_UNARY:
      if (e->u.unary.op >= EXPR_OP_PRE_INC && e->u.unary.op <= EXPR_OP_POST_DEC) {
        found = true;
        continue;
      }
      kids[0] = e->u.unary.operand;
      break;
    case EXPR_IMPLICIT_CAST:
    case EXPR_CAST:
      if (e->u.cast.castKind == CAST_LVALUE_TO_RVALUE &&
          (QualType_quals(e->u.cast.operand->type) & QUAL_VOLATILE)) {
        found = true;
        continue;
      }
      kids[0] = e->u.cast.operand;
      break;
    case EXPR_PAREN:
      kids[0] = e->u.paren.sub;
      break;
    case EXPR_BINARY:
      kids[0] = e->u.binary.lhs;
      kids[1] = e->u.binary.rhs;
      break;
    case EXPR_CONDITIONAL:
      kids[0] = e->u.conditional.cond;
      kids[1] = e->u.conditional.lhs;
      kids[2] = e->u.conditional.rhs;
      break;
    case EXPR_SUBSCRIPT:
      kids[0] = e->u.subscript.lhs;
      kids[1] = e->u.subscript.rhs;
      break;
    case EXPR_MEMBER:
      kids[0] = e->u.member.base;
      break;
    case EXPR_GENERIC:
      kids[0] = e->u.generic.assocs[e->u.generic.selected].expr;
      break;
    case EXPR_CHOOSE:
      kids[0] = e->u.choose.chooseLhs ? e->u.choose.lhs : e->u.choose.rhs;
      break;
    default:
      continue;
    }
    for (int i = 0; i < 3; ++i) {
      if (kids[i])
        GrowableBuffer_append(&work, &kids[i], sizeof(const Expr *));
    }
  }
  GrowableBuffer_done(&work);
  return found;
}

bool Sema_initHasSideEffects(Sema *s, const Init *init) {
  (void)s;
  // Off the machine stack; a node held by several places looked at once.
  GrowableBuffer work;
  GrowableBuffer_init(&work, 16 * sizeof(const Init *));
  GrowableBuffer_append(&work, &init, sizeof(init));
  UintptrVoidTable seen;
  UintptrVoidTable_initWithCapacity(&seen, 8);
  bool effects = false;
  while (work.used && !effects) {
    const Init *cur;
    work.used -= sizeof(cur);
    memcpy(&cur, work.data + work.used, sizeof(cur));
    if (Init_isShared(cur)) {
      bool inserted;
      UintptrVoidTable_insertKey(&seen, (uintptr_t)cur, &inserted);
      if (!inserted)
        continue;
    }
    switch (cur->kind) {
    case INIT_EXPR:
      effects = Sema_exprHasSideEffects(cur->u.expr);
      break;
    case INIT_STRING:
      break;
    case INIT_UPDATE:
      if (!cur->u.update.elided)
        GrowableBuffer_append(&work, &cur->u.update.base, sizeof(const Init *));
      GrowableBuffer_append(&work, &cur->u.update.updater, sizeof(const Init *));
      break;
    case INIT_ATOMIC:
      GrowableBuffer_append(&work, &cur->u.atomic.value, sizeof(const Init *));
      break;
    case INIT_LIST:
      if (cur->u.list.overridden)
        GrowableBuffer_append(&work, &cur->u.list.overridden, sizeof(const Init *));
      for (uint64_t i = 0; i < Init_entryCount(cur); ++i) {
        const Init *slot = Init_entry(cur, i, NULL, NULL);
        if (slot)
          GrowableBuffer_append(&work, &slot, sizeof(slot));
      }
      break;
    }
  }
  GrowableBuffer_done(&work);
  UintptrVoidTable_done(&seen);
  return effects;
}

// ---------------------------------------------------------------------------------------------
// Designators and compound literals

bool Sema_checkDesignatorIndex(Sema *s, Expr *index, uint64_t *value) {
  *value = 0;
  // Its list is not checked (see Sema_finishInitList()).
  if (Expr_hasFlag(index, EXPR_FLAG_VALUE_UNKNOWN))
    return true;
  ConstValue v;
  // Clang's VerifyIntegerConstantExpression() with folding, whose texts an enumerator's has.
  ConstStatus status = Sema_checkConstant(s, index, CONST_ENUMERATOR, &v);
  if (status != CONST_STATUS_ICE && status != CONST_STATUS_FOLDED)
    return false;
  Int128 x = ConstValue_int(&v);
  if (TypeTable_isSignedInteger(s->types, index->type) && Int128_isNegative(x)) {
    char text[INT128_DECIMAL_SIZE];
    Int128_toDecimal(x, true, text);
    SourceMgr_reportError(
        s->sm, index->range.start, "array designator value '%s' is negative", text);
    return false;
  }
  *value = Int128_ucmp(x, Int128_fromU64(UINT64_MAX)) > 0 ? UINT64_MAX : x.lo;
  return true;
}

void Sema_replayRepeats(Sema *s, const DiagRecord *diags, uint64_t times) {
  Sema_replayDiags(s, diags, times < SEMA_REPEAT_MAX ? times : SEMA_REPEAT_MAX);
}

Decl *Sema_setInitOwner(Sema *s, Decl *decl) {
  Decl *old = s->initOwner;
  s->initOwner = decl;
  return old;
}

/// The tree of the initializer of a compound literal.
///
/// \param s The state.
/// \param lparen The `(`, where the errors about the type go.
/// \param list The list; its marks say whether it is checked (see InitList::errorMarks), and it is
///   not if \p type has an error in it.
/// \param type The type; an array of unknown bound is completed.
/// \return the tree, or NULL after an error.
static Init *compoundInitializer(Sema *s, SMLoc lparen, InitList *list, QualType *type) {
  if ((list->errorMarks & EXPR_FLAG_UNCHECKED) || QualType_hasError(*type))
    return Sema_exprInit(s, Sema_uncheckedInitList(s, list), *type);
  if (!Sema_isAggregateType(*type) && Sema_hasDesignatedInit(list)) {
    Sema_error(
        s,
        lparen,
        "initialization of non-aggregate type %T with a designated initializer list",
        *type);
    return NULL;
  }
  InitEntity entity = {INIT_ENTITY_COMPOUND_LITERAL, NULL, NULL};
  return Sema_checkInitList(s, &entity, list, type, 0, NULL);
}

Expr *Sema_actOnCompoundLiteral(Sema *s, SMLoc lparen, QualType type, InitList *list) {
  if (!type.type)
    return Sema_uncheckedInitList(s, list);
  TypeKind k = QualType_kind(type);
  if (k == TY_ARRAY) {
    // C11 6.5.2.5p1; as in Clang, `{}` is allowed.
    if (QualType_isVariableArray(type) && list->count &&
        !Sema_foldOrReport(s, lparen, &type, "variable-sized object may not be initialized"))
      return NULL;
  } else if (k != TY_FUNCTION && !QualType_isComplete(type)) {
    Sema_errorIncomplete(s, lparen, type, "variable has incomplete type %T", type);
    return NULL;
  }
  QualType t = type;
  Init *init = compoundInitializer(s, lparen, list, &t);
  if (!init)
    return NULL;
  SMRange range = {lparen, list->rbrace};
  Expr *e = Expr_create(s->cur, EXPR_COMPOUND_LITERAL, t, range, lparen);
  // Of a function type only if its list is not checked.
  e->category = k == TY_FUNCTION ? VALUE_FUNCTION : VALUE_LVALUE;
  e->u.compound.writtenType = type;
  e->u.compound.syntax = list;
  e->u.compound.init = init;
  ConstCompoundLiteral *object = BumpAlloc_alloc(s->cur, sizeof(ConstCompoundLiteral));
  object->expr = e;
  object->type = t;
  // C11 6.5.2.5p5; a structure or enumeration defined in a function is a scope of its own for
  // Clang, outside of the function.
  object->isStatic = !s->function || s->tags_.frames_.used;
  object->owner = object->isStatic || s->initOwner ? s->initOwner : s->function->fn;
  if (s->context.kind == EVAL_UNEVALUATED)
    object->owner = NULL;
  object->updateLoc = Sema_firstUpdate(init);
  object->problem = NULL;
  e->u.compound.object = object;
  Sema_finishExpr(e);
  if (Expr_hasFlag(e, EXPR_FLAG_VALUE_UNKNOWN))
    return e;
  // C11 6.5.2.5p3: at file scope, a constant initializer; the values a constant expression may
  // read are kept.
  bool readable = QualType_kind(t) != TY_ARRAY || QualType_hasElementQual(t, QUAL_CONST);
  if (!object->isStatic)
    object->problem = Sema_evaluateAutomaticInit(s, init, readable);
  else if (!Sema_checkStaticInit(s, init, readable))
    return NULL;
  return e;
}

// ---------------------------------------------------------------------------------------------
// The initializers of declarations

/// The initializer of an array that is not brace-enclosed, as Clang's InitializationSequence
/// takes it: nothing for an array of variable length (C11 6.7.9p3), `variable-sized object may not
/// be initialized` at the name; a string literal (see Sema_isStringInit(), Sema_stringInit()), with
/// Clang's errors at the name for one of another encoding; (GNU) a compound literal of the array
/// type (of a known bound for an array of unknown bound, which it completes), Clang's extension
/// `initialization of an array of type 'int[]' from a compound literal of type 'int[2]' is a GNU
/// extension` at the name, or `cannot initialize array of type 'T' with array of type 'U'` for
/// another type, `... with non-constant array of type 'U'` for one with an error in it that may
/// have side effects; anything else `array initializer must be an initializer list` (`... or string
/// literal` for a character element, `... or wide string literal` for one compatible with a wide
/// character type and without qualifiers).
///
/// \param s The state.
/// \param decl The object, of array type; completed.
/// \param init The initializer.
/// \return its node, or NULL after an error.
static Init *arrayInitializer(Sema *s, Decl *decl, Expr *init) {
  QualType type = decl->type;
  SMLoc loc = decl->nameRange.start;
  const char *error = NULL;
  if (QualType_isVariableArray(type)) {
    SourceMgr_reportError(s->sm, loc, "variable-sized object may not be initialized");
    return NULL;
  }
  switch (Sema_isStringInit(s, init, type)) {
  case STRING_INIT_OK: {
    Init *str = Sema_stringInit(s, init, &type);
    decl->type = type;
    return str;
  }
  case STRING_INIT_NARROW_INTO_WIDE:
    error = "initializing wide char array with non-wide string literal";
    break;
  case STRING_INIT_WIDE_INTO_CHAR:
    error = "initializing char array with wide string literal";
    break;
  case STRING_INIT_INCOMPATIBLE_WIDE:
    error = "initializing wide char array with incompatible wide string literal";
    break;
  case STRING_INIT_OTHER:
    break;
  }
  const Expr *literal = Expr_ignoreParens(init);
  ArrayBound bound = ArrayType_bound(type);
  if (!error && literal->kind == EXPR_COMPOUND_LITERAL && QualType_kind(init->type) == TY_ARRAY) {
    QualType from = init->type;
    bool compatible = QualType_isSame(type, from) ||
        (QualType_isSame(ArrayType_element(type), ArrayType_element(from)) &&
         ArrayType_bound(from) == ARRAY_BOUND_CONSTANT && bound == ARRAY_BOUND_UNKNOWN);
    if (!compatible) {
      Sema_error(s, loc, "cannot initialize array of type %T with array of type %T", type, from);
      return NULL;
    }
    // Every other literal here is a constant (see Sema_actOnCompoundLiteral()).
    if (Expr_hasFlag(literal, EXPR_FLAG_VALUE_UNKNOWN) &&
        Sema_initHasSideEffects(s, literal->u.compound.init)) {
      Sema_error(
          s,
          loc,
          "cannot initialize array of type %T with non-constant array of type %T",
          type,
          from);
      return NULL;
    }
    Sema_warning(
        s,
        loc,
        WARN_GNU_COMPOUND_LITERAL_INIT,
        "initialization of an array of type %T from a compound literal of type %T is a GNU "
        "extension",
        type,
        from);
    if (bound == ARRAY_BOUND_UNKNOWN) {
      // Unlike the bound an initializer list gives, this one is for GCC as good as written.
      decl->type = TypeTable_declaredArray(
          s->types,
          ArrayType_elementAsWritten(type),
          ARRAY_BOUND_CONSTANT,
          ArrayType_size(from),
          NULL);
    }
    return Sema_exprInit(s, init, decl->type);
  }
  if (!error) {
    QualType elem = ArrayType_element(type);
    error = isCharType(elem) ? "array initializer must be an initializer list or string literal"
        : !QualType_quals(elem) && isWideCharCompatible(s, elem)
        ? "array initializer must be an initializer list or wide string literal"
        : "array initializer must be an initializer list";
  }
  SourceMgr_reportError(s->sm, loc, "%s", error);
  return NULL;
}

/// Clang's warning about an initializer of an object declared `extern`, at its name.
///
/// \param s The state.
/// \param decl The object.
static void warnExtern(Sema *s, const Decl *decl) {
  if (!(decl->storage & SC_EXTERN))
    return;
  SourceMgr_reportWarning(
      s->sm,
      decl->nameRange.start,
      WARN_EXTERN_INITIALIZER,
      "'extern' variable has an initializer");
}

void Sema_actOnInitializer(Sema *s, Decl *decl, Expr *init, InitList *list) {
  // As Clang's AddInitializerToDecl(): an invalid declaration ignores it.
  if (decl->invalid)
    return;
  if (decl->kind != DECL_VAR) {
    SourceMgr_reportError(
        s->sm, decl->nameRange.start, "illegal initializer (only variables can be initialized)");
    decl->invalid = true;
    return;
  }
  if (decl->inBlock && (decl->storage & SC_EXTERN)) {
    // C11 6.7.9p5.
    SourceMgr_reportError(
        s->sm,
        decl->nameRange.start,
        "declaration of block scope identifier with linkage cannot have an initializer");
    decl->invalid = true;
    return;
  }
  // A definition has a complete type, but an array of unknown bound its initializer completes.
  QualType base = decl->type;
  if (QualType_kind(base) == TY_ARRAY && ArrayType_bound(base) == ARRAY_BOUND_UNKNOWN)
    base = ArrayType_element(base);
  if (!QualType_isComplete(base)) {
    Sema_errorIncomplete(s, decl->nameRange.start, base, "variable has incomplete type %T", base);
    decl->invalid = true;
    return;
  }
  // The latest earlier definition of the object, an invalid one included; that of a block is one
  // already.
  const Decl *p = Decl_defs(decl)->last;
  if (p && p != decl) {
    SourceMgr_reportError(s->sm, decl->nameRange.start, "redefinition of '%s'", Decl_name(decl));
    SourceMgr_reportNote(s->sm, p->nameRange.start, "previous definition is here");
    // As in Clang, without its initializer it is no definition of any kind.
    decl->invalid = true;
    decl->definition = DEF_NONE;
    return;
  }
  Init *result = NULL;
  unsigned marks = list ? list->errorMarks : init->flags & EXPR_ERROR_MARKS;
  bool typeHasError = QualType_hasError(decl->type);
  if (typeHasError) {
    warnExtern(s, decl);
    result = Sema_exprInit(s, Sema_unconvertedInit(s, decl, init, list), decl->type);
  } else if (marks & EXPR_FLAG_UNCHECKED) {
    if (list && QualType_kind(decl->type) == TY_ARRAY &&
        ArrayType_bound(decl->type) == ARRAY_BOUND_UNKNOWN) {
      // The bound the list would give depends on the error.
      QualType elem = ArrayType_elementAsWritten(decl->type);
      decl->type = TypeTable_declaredArray(s->types, elem, ARRAY_BOUND_ERROR, 0, NULL);
    }
    result = Sema_exprInit(s, list ? Sema_uncheckedInitList(s, list) : init, decl->type);
  } else if (list) {
    if (!Sema_isAggregateType(decl->type) && Sema_hasDesignatedInit(list)) {
      Sema_error(
          s,
          decl->nameRange.start,
          "initialization of non-aggregate type %T with a designated initializer list",
          decl->type);
    } else {
      InitEntity entity = {
          decl->duration == STORAGE_AUTOMATIC ? INIT_ENTITY_AUTOMATIC : INIT_ENTITY_VARIABLE,
          NULL,
          NULL};
      QualType t = decl->type;
      result = Sema_checkInitList(s, &entity, list, &t, 0, NULL);
      if (result) {
        decl->type = t;
        marks = list->errorMarks;
        // Clang's checks of the complete initializer.
        if (!(marks & EXPR_FLAG_VALUE_UNKNOWN))
          Sema_checkCompletedInit(s, result, list->lbrace);
      }
    }
  } else if (QualType_kind(decl->type) == TY_ARRAY) {
    result = arrayInitializer(s, decl, init);
    if (result && result->kind == INIT_EXPR)
      Sema_checkCompletedExpr(s, init, decl->nameRange.start);
  } else {
    // The assignment conversion, its diagnostics at the name.
    AssignSite site = {ASSIGN_INITIALIZING, decl->nameRange.start, NULL, NULL};
    Expr *converted = Sema_checkInitializer(s, decl->type, init, &site);
    if (converted)
      result = Sema_exprInit(s, converted, decl->type);
  }
  // As Clang: not for an initializer that could not be converted.
  if (result && !typeHasError)
    warnExtern(s, decl);
  // After an error, the object stays a valid definition. The initializer of an object that lives as
  // long as the program or a thread must be a constant (C11 6.7.9p4). One without a value because
  // of an error is neither said not to be one nor read.
  bool hasValue = result && !(marks & EXPR_FLAG_VALUE_UNKNOWN) && !typeHasError;
  decl->initHasError = !result || (marks & EXPR_FLAG_HAS_ERROR);
  if (!result) {
    Expr *left = list ? Sema_uncheckedInitList(s, list) : Sema_recoveryOver(s, &init, 1);
    result = Sema_exprInit(s, left, decl->type);
  }
  bool isConst = QualType_hasElementQual(decl->type, QUAL_CONST);
  if (hasValue && decl->duration != STORAGE_AUTOMATIC)
    Sema_checkStaticInit(s, result, isConst);
  else if (hasValue && isConst)
    Sema_evaluateConstInit(s, result);
  decl->definition = DEF_FULL;
  decl->u.var.init = result;
  if (decl->duration == STORAGE_AUTOMATIC && !isConst)
    GrowableBuffer_append(&s->bodyInits_, &decl, sizeof(decl));
  Decl_recordDefinition(decl);
  if (hasValue)
    Sema_cacheConstantObject(s, decl);
  else if (!typeHasError)
    decl->u.var.constStatus = VAR_CONST_UNKNOWN;
}
