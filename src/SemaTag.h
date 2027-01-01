#ifndef SEMATAG_H
#define SEMATAG_H

/// \file SemaTag.h
/// Structures, unions and enumerations, as sema takes them (SemaTag.c, SemaField.c, SemaEnum.c):
/// their tags (C11 6.7.2.3), the members of structures and unions and their layout at the closing
/// brace, the constants of enumerations and their types, with Clang 18's diagnostics and recovery.
///
/// A tag is declared in the innermost scope that is not a structure or union: C has no scope for
/// the members, so a structure defined in a member's type, and the constants of an enumeration
/// defined there, are declared where the outermost structure is. The definitions being parsed
/// nest; sema keeps their members (and the names of their anonymous members' members, which
/// join the enclosing record's) on stacks of its own until each closing brace.

#include "SemaAttr.h"

/// Initialize sema's state of definitions (Sema::tags_), with none being parsed.
///
/// \param s The state (must not be NULL).
void Sema_initTags(Sema *s);

/// Free sema's state of definitions.
///
/// \param s The state (must not be NULL).
void Sema_doneTags(Sema *s);

/// Add a structure, union or enumeration specifier (TST_STRUCT, TST_UNION or TST_ENUM): after
/// another type specifier it is reported as Sema_declSpecKeyword() does and dropped.
///
/// \param s The state (must not be NULL).
/// \param ds The specifiers (must not be NULL).
/// \param tst TST_STRUCT, TST_UNION or TST_ENUM.
/// \param tag The declaration of the tag (must not be NULL).
/// \param range From the keyword to the end of the specifier.
/// \param nameLoc Where the tag is, the keyword if there is none (DeclSpec::usedLoc).
/// \param braceEnd For a specifier with a body, the end of its closing brace (DeclSpec::tagEnd);
///   NULL for one without.
void Sema_declSpecTag(
    Sema *s,
    DeclSpec *ds,
    TypeSpecType tst,
    Decl *tag,
    SMRange range,
    SMLoc nameLoc,
    SMLoc braceEnd);

/// Forget the type specifier, keeping the others, as Clang's DeclSpec::ClearTypeSpecType():
/// after a structure definition that a missing `;` leaves among the specifiers of the next
/// declaration.
///
/// \param ds The specifiers (must not be NULL).
void DeclSpec_clearTypeSpec(DeclSpec *ds);

/// How a structure, union or enumeration specifier uses its tag (Clang's TagUseKind).
typedef enum TagUse {
  /// `struct S x;`: the tag visible in any scope, else a new incomplete one in this scope.
  TAG_REFERENCE,
  /// `struct S;` alone (C11 6.7.2.3p7): the tag of this scope, else a new incomplete one.
  TAG_DECLARATION,
  /// `struct S {`: the incomplete tag of this scope, else a new one, being defined.
  TAG_DEFINITION,
} TagUse;

/// The head of a structure, union or enumeration specifier, parsed.
typedef struct TagHead {
  /// KW_struct, KW_union or KW_enum.
  Keyword keyword;
  /// Where the keyword is.
  SMLoc kwLoc;
  /// The tag; NULL for an anonymous one.
  Ident *name;
  /// The range of the tag; for an anonymous one, an empty range at the keyword.
  SMRange nameRange;
  /// How the specifier uses its tag.
  TagUse use;
  /// Whether an enumeration has a fixed underlying type (`enum E : T`).
  bool fixed;
  /// The fixed underlying type as written (`int` after an error in it), which Sema_actOnTag()
  /// checks.
  QualType fixedType;
  /// Where the fixed underlying type is (see DeclSpec_typeLoc()).
  SMLoc fixedLoc;
  /// The GNU attributes after the keyword.
  AttrList attrs;
} TagHead;

/// Act on the tag of a structure, union or enumeration specifier, as Clang's ActOnTag() does
/// in C. A reference finds the tag visible in any scope; a declaration or a definition finds
/// that of the current scope; a reference to a tag not declared, a declaration and a definition
/// declare a new one otherwise, a reference or a declaration of an enumeration with Clang's
/// extension `ISO C forbids forward references to 'enum' types` (`redeclaration of
/// already-defined enum 'E' is a GNU extension` with the note `previous definition is here` after
/// a definition), unless it has a fixed underlying type. A tag declared in the parameters of a
/// function declarator is Clang's `declaration of 'struct S' will not be visible outside of this
/// function`.
///
/// A fixed underlying type that is not an integer type is first `non-integral type 'T' is an
/// invalid underlying type` at it, and `int` is taken.
///
/// Errors, each with its note, as Clang recovers from them:
/// - a tag of another kind: `use of 'S' with tag type that does not match previous declaration`
///   at the keyword, `previous use is here` at it; between a structure and a union, the earlier
///   kind is kept; with an enumeration, a new anonymous tag is made, invalid;
/// - a definition of a defined tag: `redefinition of 'S'` with `previous definition is here`;
///   of a tag being defined: `nested redefinition of 'S'` with the same note; a new anonymous
///   tag is then defined, invalid, so that the earlier definition stays in force;
/// - an enumeration with a fixed underlying type redeclared with another one: `enumeration
///   redeclared with different underlying type 'T' (was 'U')`, or fixed against not fixed:
///   `enumeration previously declared with (non)fixed underlying type`, with `previous declaration
///   is here`; a declaration then gives the earlier tag, a definition nothing.
///
/// The attributes after the keyword are taken (see Sema_processTagAttrs()); those of a definition
/// apply at its closing brace. Those of a declaration of, or a reference to, a structure, union or
/// enumeration (without a fixed underlying type) not defined yet apply at its definition on the
/// macOS targets, as in Clang: `packed`, and the largest `aligned`; GCC drops them, and so do the
/// Linux targets. A reference to an enumeration declared already ignores them, as in Clang.
///
/// \param s The state (must not be NULL).
/// \param head The head (must not be NULL).
/// \return the tag's declaration (DECL_TAG), whose type is the structure, union or enumeration
///   type; NULL for the definition of an enumeration redeclared with another underlying type.
Decl *Sema_actOnTag(Sema *s, const TagHead *head);

/// Start the definition of a structure or union whose `{` was just consumed, recording the
/// `#pragma pack` value at it.
///
/// \param s The state (must not be NULL).
/// \param tag What Sema_actOnTag() gave for a TAG_DEFINITION of a structure or union (must not
///   be NULL).
/// \param head The head of the specifier (must not be NULL); its attributes must stay valid until
///   Sema_finishRecord().
void Sema_startRecord(Sema *s, Decl *tag, const TagHead *head);

/// A member declarator of the structure or union being defined, as Clang's HandleField() and
/// CheckFieldDecl() take it, in their order: the type of the declarator (an error, as for an
/// unknown type name, makes the member invalid, and one that the type is written with makes it an
/// `int` too); an incomplete type (`field has incomplete type 'T'`, with the note of
/// Sema_noteIncompleteType()); a variably modified type, folded as at file scope or `fields must
/// have a constant size: 'variable length array in structure' extension will never be supported`;
/// the bit-field (its type must be an integer type, `bit-field 'x' has non-integral type 'T'`; its
/// width an integer constant expression, see CONST_BIT_WIDTH, not 0 with a name, not negative, at
/// most the width of its type, with Clang's texts); a name already a member's (`duplicate member
/// 'a'` with `previous declaration is here`); then its attributes (`_Alignas` on a bit-field is
/// `'_Alignas' attribute cannot be applied to a bit-field`). A member that is invalid is no
/// bit-field, and its type is not looked at for a variable length array; its `_Alignas` is checked
/// against its type all the same. An invalid member makes the record invalid, and so does,
/// silently, a member of an invalid record type.
///
/// \param s The state, a structure or union being defined (must not be NULL).
/// \param ds The specifiers, checked as a specifier-qualifier list (must not be NULL).
/// \param d The declarator, perhaps abstract or invalid (must not be NULL).
/// \param bitWidth The width of a bit-field; NULL for none, or if an error leaves nothing of it.
///   One with an error in it, even one with a value, makes the member invalid, and no bit-field.
/// \return the member's declaration (DECL_FIELD).
Decl *Sema_actOnField(Sema *s, const DeclSpec *ds, Declarator *d, Expr *bitWidth);

/// A member declaration of the structure or union being defined with specifiers and no
/// declarator, as Clang's ParsedFreeStandingDeclSpec() takes it in a record: the definition of an
/// anonymous structure or union is an anonymous member (C11 6.7.2.1p13), whose members' names
/// join the record's (`member of anonymous struct redeclares 'a'` with `previous declaration is
/// here` for one that is already a member's: the member is then invalid); anything else but an
/// enumeration is `declaration does not declare anything`.
///
/// \param s The state, a structure or union being defined (must not be NULL).
/// \param ds The specifiers, checked as a specifier-qualifier list (must not be NULL).
/// \return what it declares, the anonymous member or the enumeration; NULL if nothing.
Decl *Sema_actOnMemberNoDeclarators(Sema *s, const DeclSpec *ds);

/// Complete the structure or union being defined at its closing brace, as Clang's ActOnFields()
/// does: in each valid member, in order, a function type (`field 'f' declared as a function`), a
/// flexible array member not last (`flexible array member 'f' with type 'int[]' is not at the end
/// of struct`, with the note `next field declaration is here`), in a union (`flexible array member
/// 'f' in a union is not allowed`) or alone (`flexible array member 'f' not allowed in otherwise
/// empty struct`), a structure ending in one not last (`field 'x' with variable sized type 'struct
/// F' not at the end of a struct or class is a GNU extension`) or last (`'x' may not be nested in
/// a struct due to flexible array member`); then the attributes after the brace; then the
/// layout (TypeTable_completeRecord(), with the attributes after the keyword and after the
/// brace, the `#pragma pack` value at the opening brace and now), or for a record that an error
/// made invalid size 1 and alignment 1, as Clang gives it (TypeTable_completeInvalidRecord());
/// then an empty record or one
/// without named members (`empty struct is a GNU extension`, `struct without named members is a
/// GNU extension`, at the keyword).
///
/// \param s The state, a structure or union being defined (must not be NULL).
/// \param tag The record's tag (must not be NULL).
/// \param attrs The GNU attributes after the closing brace (must not be NULL).
void Sema_finishRecord(Sema *s, Decl *tag, const AttrList *attrs);

/// Start the definition of an enumeration whose `{` was just consumed, taking the attributes
/// after its keyword: on one with a fixed underlying type `aligned` applies at once (see
/// TypeTable_alignFixedEnum()); `mode` completes one without at once, as in Clang, its constants
/// with a value then checked against the mode's type and converted to it, as for a fixed type.
///
/// \param s The state (must not be NULL).
/// \param tag What Sema_actOnTag() gave for a TAG_DEFINITION of an enumeration (must not be
///   NULL).
/// \param head The head of the specifier (must not be NULL); its attributes must stay valid until
///   Sema_finishEnum().
void Sema_startEnum(Sema *s, Decl *tag, const TagHead *head);

/// An enumeration constant of the enumeration being defined, as Clang's ActOnEnumConstant() and
/// CheckEnumConstant() take it, declared at once with its type and value (C11 6.7.2.2): with an
/// integer constant expression (CONST_ENUMERATOR), in an enumeration with a fixed underlying
/// type, that type (a value it cannot represent is `enumerator value is not representable in the
/// underlying type 'T'`), else `int` if the value fits, or the type of the expression (the
/// extension `ISO C restricts enumerator values to range of 'int' (N is too large)`); with an
/// expression that has an error in it, even one with a value, 0, and until the end of the
/// enumeration nothing is known of a reference to it; without one, or if it is not a constant, 0
/// for the first, else the one before plus 1 in that one's type, or in the next larger type when it
/// does not fit (`overflow in enumeration value`), wrapping when none is larger (`incremented
/// enumerator value N is not representable in the largest integer type`) or the type is fixed
/// (`enumerator value N is not representable in the underlying type 'T'`). A name declared in the
/// scope is `redefinition of enumerator 'A'` (or `redefinition of 'A'`) with `previous definition
/// is here`: the constant is dropped, and the next one starts again from 0.
///
/// \param s The state, an enumeration being defined (must not be NULL).
/// \param id The name (must not be NULL).
/// \param range Where it is written.
/// \param value Its value expression; NULL for none, or if an error leaves nothing of it.
/// \param attrs The GNU attributes after its name (must not be NULL).
/// \return the constant; NULL if it is dropped.
Decl *Sema_actOnEnumerator(Sema *s, Ident *id, SMRange range, Expr *value, const AttrList *attrs);

/// Complete the enumeration being defined at its closing brace, as Clang's ActOnEnumBody() does:
/// take the attributes after the brace (`aligned` on a fixed underlying type, see
/// TypeTable_alignFixedEnum()), give the enumeration its compatible type (see
/// TypeTable_completeEnum(); one with `mode` gets the mode's type, one with a fixed underlying
/// type has it already) and the constants their final types and values, which their declarations
/// get (an expression that named one keeps what it had); `enumeration values exceed range of
/// largest integer` at the tag when Clang reports it. With `flag_enum`, `enumeration value 'A' is
/// out of range of flags in enumeration type 'E'` for each constant that has a bit which none with
/// one bit has, and is not the complement of such a combination either.
///
/// \param s The state, an enumeration being defined (must not be NULL).
/// \param tag The enumeration's tag (must not be NULL).
/// \param attrs The GNU attributes after the closing brace (must not be NULL).
void Sema_finishEnum(Sema *s, Decl *tag, const AttrList *attrs);

/// \param s The state (must not be NULL).
/// \param t An integer type or a complete enumeration type.
/// \return its width in bits (1 for `_Bool`).
unsigned Sema_integerWidth(const Sema *s, QualType t);

/// \param tag The declaration that defines an enumeration, complete (must not be NULL).
/// \return whether its values are the sets of the bits of its constants (Clang's isClosedFlag()):
///   it has `flag_enum`, and not `enum_extensibility(open)`.
bool Sema_isFlagEnum(const Decl *tag);

/// \param s The state (must not be NULL).
/// \param tag The declaration that defines an enumeration, complete (must not be NULL).
/// \return the bits of its constants that have one bit. Clang 18 forgets those above bit 31 after a
///   constant of fewer bits.
Int128 Sema_flagEnumBits(const Sema *s, const Decl *tag);

/// Record \p d among the children of the innermost structure or union being defined (see
/// Decl::u.tag.children): a member, a tag declared in a member's type, a `_Static_assert`.
/// Nothing when no structure or union is the innermost definition being parsed.
///
/// \param s The state (must not be NULL).
/// \param d The declaration (must not be NULL).
/// \return whether there is one.
bool Sema_addTagChild(Sema *s, Decl *d);

/// \param s The state (must not be NULL).
/// \param t An incomplete type.
/// \return whether Clang reports no error about its being incomplete: it is a structure or union
///   being defined that an invalid member has made invalid, or a tag that is invalid itself
///   (`enum S x;` where `S` is a structure); or the atomic type of one, or an array.
bool Sema_isIncompleteReported(Sema *s, QualType t);

/// After an error about the incomplete type \p t (or its atomic type, or an array), Clang's note on
/// its tag: `definition of 'struct S' is not complete until the closing '}'` for a structure, union
/// or enumeration being defined, else `forward declaration of 'struct S'`; nothing for any other
/// type.
///
/// \param s The state (must not be NULL).
/// \param t The incomplete type.
void Sema_noteIncompleteType(Sema *s, QualType t);

/// Make the note of Sema_noteIncompleteType() without reporting it, to attach it to a warning
/// (see DiagnosticInfo_addNote()), which drops it with itself.
///
/// \param s The state (must not be NULL).
/// \param t The incomplete type.
/// \param text Receives the text of the note (must not be NULL); it must outlive \p note.
/// \param note Receives the note (must not be NULL).
/// \return whether \p t has such a note.
bool Sema_makeIncompleteTypeNote(Sema *s, QualType t, StringBuffer *text, DiagnosticInfo *note);

/// \param t A type.
/// \return whether it is a structure or union that has a flexible array member, or a member of
///   such a type (Clang's hasFlexibleArrayMember()). The atomic type of one is not, as in Clang.
bool Sema_hasFlexibleArray(QualType t);

#endif // SEMATAG_H
