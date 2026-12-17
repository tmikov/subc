/// \file PPDump.c
/// The list of the defined macros and the formatting of their definitions in the form
/// `clang -dM` prints them.

#include "PPInternal.h"

void PP_getMacroNames(PP *pp, SmallVoidVector *names) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(names != NULL && "names cannot be NULL");
  UintptrVoidTableIterator it;
  UintptrVoidTable_createIterator(&pp->macros_, &it);
  for (UintptrVoidTableEntry *entry; (entry = UintptrVoidTable_iteratorNext(&it)) != NULL;)
    SmallVoidVector_pushBack(names, (void *)((PPMacro *)entry->value)->name);
}

/// Append the name of the parameter \p index of \p macro to \p out.
///
/// \param pp The preprocessor.
/// \param macro A function-like macro.
/// \param index The index of a named parameter, or of the named variable parameter.
/// \param out Receives the name.
static void appendParamName(PP *pp, const PPMacro *macro, size_t index, StringBuffer *out) {
  UniqString *param = *(UniqString **)VarSizeVector_at(&pp->paramNames_, macro->paramStart + index);
  StringBuffer_appendSequence(out, param->str.data, param->str.data + param->str.length);
}

bool PP_formatMacroDefinition(PP *pp, UniqString *name, StringBuffer *out) {
  assert(pp != NULL && "pp cannot be NULL");
  assert(name != NULL && "name cannot be NULL");
  assert(out != NULL && "out cannot be NULL");
  const PPMacro *macro = PP_findMacro(pp, name);
  if (!macro)
    return false;
  // The value of a predefined constant; NULL for the other predefined macros.
  const char *predefinedText = NULL;
  if (macro->predefined) {
    predefinedText = PP_predefinedConstText(macro);
    if (!predefinedText)
      return false;
  }

  StringBuffer_appendSequence(out, name->str.data, name->str.data + name->str.length);
  if (predefinedText) {
    StringBuffer_pushBack(out, ' ');
    StringBuffer_append(out, predefinedText);
    return true;
  }
  if (macro->funcLike) {
    StringBuffer_pushBack(out, '(');
    for (size_t i = 0; i != macro->paramCount; ++i) {
      if (i)
        StringBuffer_pushBack(out, ',');
      appendParamName(pp, macro, i, out);
    }
    if (macro->variadic) {
      if (macro->paramCount)
        StringBuffer_pushBack(out, ',');
      if (macro->namedVariadic)
        appendParamName(pp, macro, macro->paramCount, out);
      StringBuffer_append(out, "...");
    }
    StringBuffer_pushBack(out, ')');
  }
  StringBuffer_pushBack(out, ' ');

  // Every token, a parameter included, is spelled as written; white space is one space.
  for (size_t i = macro->replStart; i != macro->replEnd; ++i) {
    const Token *tok = VarSizeVector_at(&pp->replacements_, i);
    if (tok->kind == TOK_WHITESPACE)
      StringBuffer_pushBack(out, ' ');
    else
      StringBuffer_appendSequence(out, tok->range.start, tok->range.end);
  }
  return true;
}
