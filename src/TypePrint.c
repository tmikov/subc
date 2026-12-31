/// \file TypePrint.c
/// Printing types as Clang prints them in diagnostics.

#include "TypeInternal.h"

#include <assert.h>
#include <string.h>

/// The spelling of each built-in kind.
static const char *const kBuiltinNames[TY_LDOUBLE + 1] = {
    [TY_VOID] = "void",
    [TY_BOOL] = "_Bool",
    [TY_CHAR] = "char",
    [TY_SCHAR] = "signed char",
    [TY_UCHAR] = "unsigned char",
    [TY_SHORT] = "short",
    [TY_USHORT] = "unsigned short",
    [TY_INT] = "int",
    [TY_UINT] = "unsigned int",
    [TY_LONG] = "long",
    [TY_ULONG] = "unsigned long",
    [TY_LLONG] = "long long",
    [TY_ULLONG] = "unsigned long long",
    [TY_INT128] = "__int128",
    [TY_UINT128] = "unsigned __int128",
    [TY_FLOAT16] = "_Float16",
    [TY_FLOAT] = "float",
    [TY_DOUBLE] = "double",
    [TY_LDOUBLE] = "long double",
};

/// The state of printing one type.
typedef struct Printer {
  /// Whether to print the typedefs as the types they stand for, as Clang does after "aka".
  bool desugar;
  /// Set when a typedef was printed as the type it stands for.
  bool lookedThrough;
  /// To print a type name of C (see QualType_printTypeName()), tells whether a tag can be named;
  /// NULL to print as Clang does.
  TagNameTest isNamed;
  /// Set when something was printed that is no part of a type name of C: a structure, union or
  /// enumeration that cannot be named, which only \c isNamed tells, or the attribute `noreturn` of
  /// a function type, with or without \c isNamed.
  bool notC;
  /// What to print in the brackets of the next array, before its bound: qualifiers and `static`,
  /// each with a space after it; NULL for nothing.
  const char *inBrackets;
} Printer;

/// \param p The printer.
/// \param t A typedef.
/// \return whether \p p prints \p t as the type it stands for.
static bool looksThrough(const Printer *p, const Type *t) {
  if (!p->desugar || t->u.typedef_.isBuiltinVaList)
    return false;
  // Clang keeps the typedef that names an anonymous record or enumeration.
  QualType u = t->u.typedef_.underlying;
  bool isTag = u.type->kind == TY_STRUCT || u.type->kind == TY_UNION || u.type->kind == TY_ENUM;
  return !(
      isTag && !u.type->u.tag.tag && u.type->u.tag.typedefName == t->u.typedef_.name &&
      u.quals == 0);
}

/// \param p The printer.
/// \param t A type.
/// \param record Whether to record in \p p that sugar was looked through.
/// \return \p t without what \p p does not show: a TY_ALIGNED type, the mark of an error (see
///   TypeTable_withError()), and the typedefs and typeofs \p p prints as what they stand for.
static QualType printedType(Printer *p, QualType t, bool record) {
  for (;;) {
    if (t.type->kind == TY_ALIGNED) {
      t = (QualType){t.type->u.aligned.underlying, t.quals};
    } else if (
        (t.type->kind == TY_TYPEDEF && looksThrough(p, t.type)) ||
        (t.type->kind == TY_TYPEOF &&
         (p->desugar || p->isNamed || t.type->u.typeof_.isErrorMark))) {
      if (record)
        p->lookedThrough = true;
      QualType u = Type_namedType(t.type);
      t = (QualType){u.type, u.quals | t.quals};
    } else {
      return t;
    }
  }
}

/// Append the qualifiers \p quals, separated by spaces.
///
/// \param quals Qualifier bits.
/// \param out Receives the text.
static void printQuals(unsigned quals, StringBuffer *out) {
  static const char *const names[3] = {"const", "volatile", "restrict"};
  bool first = true;
  for (unsigned i = 0; i < 3; ++i) {
    if (!(quals & (1u << i)))
      continue;
    if (!first)
      StringBuffer_pushBack(out, ' ');
    StringBuffer_append(out, names[i]);
    first = false;
  }
}

static void printWith(Printer *p, QualType t, StringBuffer *out);

/// Append the name of a structure, union or enumeration type for a type name of C. If there is
/// none, set Printer::notC and append `struct (unnamed)`, or the tag that cannot be used.
///
/// \param p The printer, with \c isNamed.
/// \param t The type.
/// \param out Receives the text.
static void printTagName(Printer *p, const Type *t, StringBuffer *out) {
  const UniqString *tag = t->u.tag.tag;
  if (tag && !t->u.tag.decl) {
    // The structure of the target's __builtin_va_list, whose tag no declaration made: that type,
    // or the element of that array.
    bool isElement = strcmp(tag->data, "__va_list_tag") == 0;
    StringBuffer_append(
        out, isElement ? "__typeof__((*(__builtin_va_list *)0)[0])" : "__builtin_va_list");
  } else {
    if (!tag || !p->isNamed(t->u.tag.decl))
      p->notC = true;
    StringBuffer_appendSprintf(
        out, "%s %s", TypeKind_tagKeyword(t->kind), tag ? tag->data : "(unnamed)");
  }
}

/// Append the name of a type that is not built from another by a declarator: a built-in,
/// complex, tag, typedef or typeof type.
///
/// \param p The printer.
/// \param t The type.
/// \param out Receives the text.
static void printName(Printer *p, const Type *t, StringBuffer *out) {
  switch (t->kind) {
  case TY_COMPLEX:
    StringBuffer_append(out, "_Complex ");
    StringBuffer_append(out, kBuiltinNames[t->u.complex.elem->kind]);
    return;
  case TY_STRUCT:
  case TY_UNION:
  case TY_ENUM: {
    if (p->isNamed) {
      printTagName(p, t, out);
      return;
    }
    const char *keyword = TypeKind_tagKeyword(t->kind);
    // Named by a typedef: `struct T` as written, `T` as Clang prints the canonical type.
    if (!t->u.tag.tag && t->u.tag.typedefName && p->desugar) {
      StringBuffer_append(out, t->u.tag.typedefName->data);
      return;
    }
    StringBuffer_append(out, keyword);
    StringBuffer_pushBack(out, ' ');
    if (!t->u.tag.tag && t->u.tag.typedefName) {
      StringBuffer_append(out, t->u.tag.typedefName->data);
    } else if (t->u.tag.tag) {
      StringBuffer_append(out, t->u.tag.tag->data);
    } else {
      // As written, Clang names the kind twice.
      StringBuffer_append(out, "(unnamed");
      if (!p->desugar || !t->u.tag.where) {
        StringBuffer_pushBack(out, ' ');
        StringBuffer_append(out, keyword);
      }
      if (t->u.tag.where) {
        StringBuffer_append(out, " at ");
        StringBuffer_append(out, t->u.tag.where);
      }
      StringBuffer_pushBack(out, ')');
    }
    return;
  }
  case TY_TYPEDEF:
    StringBuffer_append(out, t->u.typedef_.name->data);
    return;
  case TY_TYPEOF:
    if (t->u.typeof_.exprText) {
      StringBuffer_append(out, "typeof ");
      StringBuffer_append(out, t->u.typeof_.exprText);
      return;
    }
    StringBuffer_append(out, "typeof(");
    printWith(p, t->u.typeof_.underlying, out);
    StringBuffer_pushBack(out, ')');
    return;
  case TY_UNKNOWN:
    StringBuffer_append(out, "<dependent type>");
    return;
  default:
    assert(t->kind <= TY_LDOUBLE && "not a named type");
    StringBuffer_append(out, kBuiltinNames[t->kind]);
    return;
  }
}

/// Append \p t to \p out as the type of the declarator \p decl, inside out: a pointer (`*`) or a
/// block pointer (`^`) adds to the front of the declarator, an array or a function to its end,
/// until a named type ends it. An atomic type is a name, `_Atomic(T)`, whose T is printed in the
/// same way with a declarator of its own, as written also where Printer::desugar is set.
///
/// \param p The printer.
/// \param t The type.
/// \param decl The declarator so far (empty for an abstract one); changed.
/// \param out Receives the text.
static void printType(Printer *p, QualType t, StringBuffer *decl, StringBuffer *out);

/// Append to \p decl the parameter list of the function type \p f, and its attribute.
///
/// \param p The printer.
/// \param f A function type.
/// \param decl The declarator being built.
static void printParams(Printer *p, const Type *f, StringBuffer *decl) {
  StringBuffer_pushBack(decl, '(');
  for (size_t i = 0; i < f->u.function.count; ++i) {
    if (i)
      StringBuffer_append(decl, ", ");
    StringBuffer paramDecl;
    StringBuffer_init(&paramDecl);
    printType(p, f->u.function.params[i], &paramDecl, decl);
    StringBuffer_done(&paramDecl);
  }
  if (f->u.function.variadic)
    StringBuffer_append(decl, f->u.function.count ? ", ..." : "...");
  else if (f->u.function.prototyped && f->u.function.count == 0)
    StringBuffer_append(decl, "void");
  StringBuffer_pushBack(decl, ')');
  if (f->u.function.noReturn) {
    StringBuffer_append(decl, " __attribute__((noreturn))");
    p->notC = true;
  }
}

/// Append the brackets of a `[*]` array or one with a size expression to \p decl: `[*]`, `[]` for
/// a bound with an error that is not written, or the size expression as the table's printer spells
/// it (see TypeTable_setSizeExprPrinter()), but not in a type name of C, where the parameters that
/// the expression may use are not declared: there a constant bound is its value.
///
/// \param p The printer.
/// \param a An array type whose bound is not unknown, and has a size expression if it is constant.
/// \param before What is written before the bound (see Printer::inBrackets), not NULL.
/// \param decl Receives the text.
static void
printVariableBound(const Printer *p, const Type *a, const char *before, StringBuffer *decl) {
  const TypeTable *tt = a->u.array.table;
  if (a->u.array.bound == ARRAY_BOUND_ERROR && !a->u.array.sizeExpr) {
    StringBuffer_append(decl, "[]");
    return;
  }
  if (p->isNamed && a->u.array.bound == ARRAY_BOUND_CONSTANT) {
    StringBuffer_appendSprintf(decl, "[%s%llu]", before, (unsigned long long)a->u.array.size);
    return;
  }
  if (p->isNamed || !a->u.array.sizeExpr || !tt->sizeExprPrinter_) {
    StringBuffer_appendSprintf(decl, "[%s*]", before);
    return;
  }
  StringBuffer_appendSprintf(decl, "[%s", before);
  tt->sizeExprPrinter_(a->u.array.sizeExpr, tt->sizeExprPrinterCtx_, decl);
  StringBuffer_pushBack(decl, ']');
}

/// Append the declarator \p decl to \p out, after the name of a type.
///
/// \param decl The declarator; empty for none.
/// \param out Receives the text.
static void printDeclarator(const StringBuffer *decl, StringBuffer *out) {
  if (!decl->length)
    return;
  if (decl->data[0] != '[')
    StringBuffer_pushBack(out, ' ');
  StringBuffer_appendStringBuffer(out, decl);
}

static void printType(Printer *p, QualType t, StringBuffer *decl, StringBuffer *out) {
  // What follows the types wrapped by the atomic types met so far, the innermost's first, held
  // backwards: each atomic type adds to the end, so a deep type takes linear time here, and no
  // recursion.
  StringBuffer rest;
  StringBuffer_init(&rest);
  bool desugar = p->desugar;
  for (;;) {
    t = printedType(p, t, true);
    switch (t.type->kind) {
    case TY_POINTER:
    case TY_BLOCK_POINTER: {
      StringBuffer prefix;
      StringBuffer_initFromCString(&prefix, t.type->kind == TY_POINTER ? "*" : "^");
      printQuals(t.quals, &prefix);
      if (t.quals && decl->length)
        StringBuffer_pushBack(&prefix, ' ');
      StringBuffer_prepend(decl, prefix.data);
      StringBuffer_done(&prefix);
      QualType pointee = t.type->u.pointer.pointee;
      TypeKind shown = printedType(p, pointee, false).type->kind;
      if (shown == TY_ARRAY || shown == TY_FUNCTION) {
        StringBuffer_prepend(decl, "(");
        StringBuffer_pushBack(decl, ')');
      }
      t = pointee;
      continue;
    }
    case TY_ARRAY: {
      const Type *a = t.type;
      const char *before = p->inBrackets ? p->inBrackets : "";
      p->inBrackets = NULL;
      if (a->u.array.bound == ARRAY_BOUND_CONSTANT && !a->u.array.sizeExpr)
        StringBuffer_appendSprintf(decl, "[%s%llu]", before, (unsigned long long)a->u.array.size);
      else if (a->u.array.bound == ARRAY_BOUND_UNKNOWN)
        StringBuffer_append(decl, "[]");
      else
        printVariableBound(p, a, before, decl);
      // A qualifier of an array type (from a typedef) belongs to the element.
      t = (QualType){a->u.array.elem.type, a->u.array.elem.quals | t.quals};
      continue;
    }
    case TY_FUNCTION:
      printParams(p, t.type, decl);
      t = t.type->u.function.ret;
      continue;
    case TY_ATOMIC: {
      if (t.quals) {
        printQuals(t.quals, out);
        StringBuffer_pushBack(out, ' ');
      }
      StringBuffer_append(out, "_Atomic(");
      StringBuffer after;
      StringBuffer_initFromCString(&after, ")");
      printDeclarator(decl, &after);
      for (size_t i = after.length; i-- > 0;)
        StringBuffer_pushBack(&rest, after.data[i]);
      StringBuffer_done(&after);
      StringBuffer_clear(decl);
      p->desugar = false;
      t = t.type->u.atomic.value;
      continue;
    }
    default:
      if (t.quals) {
        printQuals(t.quals, out);
        StringBuffer_pushBack(out, ' ');
      }
      printName(p, t.type, out);
      printDeclarator(decl, out);
      for (size_t i = rest.length; i-- > 0;)
        StringBuffer_pushBack(out, rest.data[i]);
      StringBuffer_done(&rest);
      p->desugar = desugar;
      return;
    }
  }
}

/// Append \p t to \p out.
///
/// \param p The printer.
/// \param t The type.
/// \param out Receives the text.
static void printWith(Printer *p, QualType t, StringBuffer *out) {
  StringBuffer decl;
  StringBuffer_init(&decl);
  printType(p, t, &decl, out);
  StringBuffer_done(&decl);
}

const char *TypeKind_tagKeyword(TypeKind kind) {
  assert((kind == TY_STRUCT || kind == TY_UNION || kind == TY_ENUM) && "not a tag kind");
  return kind == TY_STRUCT ? "struct" : kind == TY_UNION ? "union" : "enum";
}

void QualType_print(QualType t, StringBuffer *out) {
  Printer p = {.desugar = false};
  printWith(&p, t, out);
}

void QualType_printCanonical(QualType t, StringBuffer *out) {
  Printer p = {.desugar = true};
  printWith(&p, QualType_canonical(t), out);
}

void QualType_printDesugared(QualType type, StringBuffer *out) {
  QualType t = QualType_desugarTop(type);
  while (t.type->kind == TY_ALIGNED)
    t = QualType_desugarTop((QualType){t.type->u.aligned.underlying, t.quals});
  // An unnamed structure, union or enumeration is spelled as in what a diagnostic says after
  // "aka"; what another type is made of is spelled as written.
  bool isTag = t.type->kind == TY_STRUCT || t.type->kind == TY_UNION || t.type->kind == TY_ENUM;
  Printer p = {.desugar = isTag};
  printWith(&p, t, out);
}

void QualType_printDeclaration(QualType t, const char *declarator, StringBuffer *out) {
  Printer p = {.desugar = false};
  StringBuffer decl;
  StringBuffer_initFromCString(&decl, declarator);
  printType(&p, t, &decl, out);
  StringBuffer_done(&decl);
}

bool QualType_printTypeName(QualType t, TagNameTest isNamed, StringBuffer *out) {
  Printer p = {.isNamed = isNamed};
  printWith(&p, t, out);
  return !p.notC;
}

/// Append \p t to \p out in single quotes, and what it stands for after "aka".
///
/// \param t The type.
/// \param inBrackets See Printer::inBrackets.
/// \param out Receives the text.
static void printQuoted(QualType t, const char *inBrackets, StringBuffer *out) {
  StringBuffer plain, desugared;
  StringBuffer_init(&plain);
  StringBuffer_init(&desugared);
  Printer p = {.desugar = false, .inBrackets = inBrackets};
  printWith(&p, t, &plain);
  Printer d = {.desugar = true, .inBrackets = inBrackets};
  printWith(&d, t, &desugared);
  StringBuffer_pushBack(out, '\'');
  StringBuffer_appendStringBuffer(out, &plain);
  StringBuffer_pushBack(out, '\'');
  if (d.lookedThrough && !StringBuffer_equals(&plain, &desugared)) {
    StringBuffer_append(out, " (aka '");
    StringBuffer_appendStringBuffer(out, &desugared);
    StringBuffer_append(out, "')");
  }
  StringBuffer_done(&plain);
  StringBuffer_done(&desugared);
}

void QualType_printQuoted(QualType t, StringBuffer *out) {
  printQuoted(t, NULL, out);
}

void QualType_printQuotedParam(QualType t, unsigned quals, bool isStatic, StringBuffer *out) {
  assert(QualType_kind(t) == TY_ARRAY && "only an array has brackets");
  StringBuffer inBrackets;
  StringBuffer_init(&inBrackets);
  if (quals) {
    printQuals(quals, &inBrackets);
    StringBuffer_pushBack(&inBrackets, ' ');
  }
  if (isStatic)
    StringBuffer_append(&inBrackets, "static ");
  printQuoted(t, inBrackets.data, out);
  StringBuffer_done(&inBrackets);
}
