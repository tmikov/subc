/// \file TypeBuiltin.c
/// The built-in typedefs of a type table: `__builtin_va_list`, of the target's shape, and
/// `__int128_t` and `__uint128_t`, made when first asked for.

#include "Type.h"

#include "TypeInternal.h"

#include <assert.h>
#include <string.h>

/// \param tt The table.
/// \param text A NUL-terminated name.
/// \return a UniqString of \p text in the table's arena, which is in no StringTable.
static const UniqString *makeName(TypeTable *tt, const char *text) {
  size_t len = strlen(text);
  UniqStringM *s = BumpAlloc_alloc(tt->alloc_, sizeof(UniqStringM) + len + 1);
  memcpy(s->data, text, len + 1);
  s->str = StringRef_fromData(s->data, len);
  for (unsigned i = 0; i < STRING_TABLE_USER_SLOTS; ++i)
    s->userData[i] = NULL;
  return s;
}

/// \param tt The table.
/// \param text The name.
/// \param underlying The type it stands for.
/// \param isVaList Whether it is __builtin_va_list.
/// \return a new built-in typedef, whose name is in no StringTable.
static QualType
makeBuiltinTypedef(TypeTable *tt, const char *text, QualType underlying, bool isVaList) {
  Type *t = TypeTable_allocType(tt, TY_TYPEDEF);
  t->u.typedef_.name = makeName(tt, text);
  t->u.typedef_.underlying = underlying;
  t->u.typedef_.isBuiltinVaList = isVaList;
  t->canon = QualType_canonical(underlying);
  return (QualType){t, 0};
}

/// Complete a built-in structure, whose members' names are identifiers of the table's
/// StringTable.
///
/// \param tt The table.
/// \param rec The structure, incomplete.
/// \param names The members' names.
/// \param types The members' types, complete and of constant size.
/// \param count The number of members, at most 5.
static void completeBuiltinStruct(
    TypeTable *tt,
    QualType rec,
    const char *const *names,
    const QualType *types,
    size_t count) {
  RecordMember members[5];
  assert(count <= sizeof(members) / sizeof(members[0]) && "too many members");
  for (size_t i = 0; i < count; ++i) {
    memset(&members[i], 0, sizeof(members[i]));
    members[i].name = StringTable_getString(tt->strings_, StringRef_fromCString(names[i]));
    members[i].type = types[i];
    members[i].bitWidth = -1;
  }
  const RecordAttrs attrs = {false, 0, 0, 0};
  TypeTable_completeRecord(tt, rec, members, count, &attrs);
}

QualType TypeTable_vaList(TypeTable *tt) {
  if (tt->vaList_.type)
    return tt->vaList_;
  QualType voidPtr = TypeTable_pointer(tt, TypeTable_builtin(tt, TY_VOID));
  QualType underlying;
  switch (tt->target_->vaListKind) {
  case TARGET_VA_LIST_X86_64_SYSV: {
    static const char *const names[4] = {
        "gp_offset", "fp_offset", "overflow_arg_area", "reg_save_area"};
    QualType uint = TypeTable_builtin(tt, TY_UINT);
    const QualType types[4] = {uint, uint, voidPtr, voidPtr};
    QualType rec = TypeTable_newRecord(tt, false, makeName(tt, "__va_list_tag"));
    completeBuiltinStruct(tt, rec, names, types, 4);
    underlying = TypeTable_array(tt, rec, ARRAY_BOUND_CONSTANT, 1, NULL);
    break;
  }
  case TARGET_VA_LIST_AAPCS64: {
    static const char *const names[5] = {
        "__stack", "__gr_top", "__vr_top", "__gr_offs", "__vr_offs"};
    QualType intT = TypeTable_builtin(tt, TY_INT);
    const QualType types[5] = {voidPtr, voidPtr, voidPtr, intT, intT};
    underlying = TypeTable_newRecord(tt, false, makeName(tt, "__va_list"));
    completeBuiltinStruct(tt, underlying, names, types, 5);
    break;
  }
  case TARGET_VA_LIST_CHAR_PTR:
  default:
    underlying = TypeTable_pointer(tt, TypeTable_builtin(tt, TY_CHAR));
    break;
  }
  tt->vaList_ = makeBuiltinTypedef(tt, "__builtin_va_list", underlying, true);
  return tt->vaList_;
}

QualType TypeTable_int128Typedef(TypeTable *tt, bool isUnsigned) {
  QualType *slot = isUnsigned ? &tt->uint128T_ : &tt->int128T_;
  if (!slot->type) {
    *slot = makeBuiltinTypedef(
        tt,
        isUnsigned ? "__uint128_t" : "__int128_t",
        TypeTable_builtin(tt, isUnsigned ? TY_UINT128 : TY_INT128),
        false);
  }
  return *slot;
}
