#ifndef SEMAATTR_H
#define SEMAATTR_H

/// \file SemaAttr.h
/// The attributes of declarations, as sema takes them (SemaAttr.c, SemaAttrTag.c): what each
/// attribute subc acts on gives a declaration, with Clang 18's checks and diagnostics, and the
/// attributes of type names and of structures, unions and enumerations.

#include "RecordLayout.h"
#include "SemaExpr.h"

/// What the attributes of one declaration give it (see Sema_processDeclAttrs()).
typedef struct DeclAttrs {
  /// 0, or the largest value of its `_Alignas` specifiers without an error in them.
  unsigned alignAs;
  /// Whether it has `_Alignas` (even `_Alignas(0)`).
  bool hasAlignAs;
  /// The last `_Alignas` written.
  SMLoc alignAsLoc;
  /// 0, or the alignment its `aligned` attributes give: for a typedef as the target combines
  /// them (see TypeTable_typeAligned()), for anything else the largest; one with an error in it is
  /// left out.
  unsigned alignedAttr;
  /// Whether one of these alignments has an error in it: it is checked if it has a value, never
  /// applied.
  bool alignHasError;
  /// Whether one of them has no value because of an error.
  bool alignUnknown;
  /// 0, or the largest value of those with an error in them, for
  /// Sema_checkAlignasUnderalignment().
  unsigned errorAlign;
  /// The first `deprecated`; NULL for none.
  const Attr *deprecated;
  /// The first `unavailable`; NULL for none.
  const Attr *unavailable;
  /// Whether it has `unused`.
  bool unused;
  /// Whether it has `may_alias`.
  bool mayAlias;
  /// Whether a typedef of a union has `transparent_union`.
  bool transparentUnion;
  /// Whether an `inline` function has `gnu_inline`.
  bool gnuInline;
  /// Whether a function has `overloadable`.
  bool overloadable;
  /// The function of the first `cleanup` attribute of an automatic object, the one Clang calls;
  /// NULL for none.
  Decl *cleanup;
  /// The first `section`, `alias` (or `ifunc`) and `weakref` that stay; NULL for none. A `weakref`
  /// with the name of its target is an `alias` too, as in Clang.
  const Attr *section;
  /// See \c section.
  const Attr *alias;
  /// See \c section.
  const Attr *weakref;
  /// Whether an `alias` or `ifunc` was on the definition of a function, an error that makes the
  /// definition invalid.
  bool aliasOnDefinition;
  /// Whether it has `pure`.
  bool isPure;
  /// Whether it has `const`.
  bool isConst;
  /// Whether it has `warn_unused_result`.
  bool warnUnusedResult;
  /// Whether it has `alloc_size`.
  bool allocSize;
  /// The last `nonnull` (see DeclExtra::nonNull); NULL for none.
  const NonNullAttr *nonNull;
  /// The first `sentinel`; NULL for none.
  const SentinelAttr *sentinel;
  /// The first `returns_nonnull`; NULL for none.
  SMLoc returnsNonNullLoc;
  /// Whether a structure, union, enumeration or member has `packed`.
  bool packed;
  /// The `mode` attribute of an enumeration, which its code applies; NULL for none.
  const Attr *mode;
  /// Whether an enumeration has `flag_enum`.
  bool flagEnum;
  /// Whether an enumeration has `enum_extensibility`.
  bool enumExtensibility;
  /// Whether the first `enum_extensibility` is `open`.
  bool enumOpen;
  /// Whether an attribute subc rejects (ATTR_REJECT, a mode it does not support) makes the
  /// declaration invalid.
  bool invalid;
  /// The attributes Clang keeps on the declaration (see DeclExtra::attrs), in the compilation's
  /// arena; NULL if none.
  const Attr **kept;
  /// The number of \c kept.
  size_t keptCount;
} DeclAttrs;

/// \param kind The kind of a declaration.
/// \param type Its type; for a typedef, the type it stands for.
/// \return what it is for its attributes (ATTR_ON_* bits), but for what its type does not say: the
///   storage duration of an object, `inline` and whether a member is a bit-field.
unsigned Sema_attrOn(DeclKind kind, QualType type);

/// Take the attributes of one declaration, as Clang's ProcessDeclAttributes() does, in its
/// order: those of the specifiers (`_Alignas` among them) as written, those among the
/// derivations, then those after the declarator (each `__attribute__` list in turn, the last
/// one first); those of function types, type attributes in Clang, before all the others. Each is
/// checked for the declaration that has it, as Clang checks it, and one with an error has no
/// effect:
/// - an attribute that cannot be on the declaration, or with the wrong number of arguments, is
///   reported as Clang reports it (see attrs.def and Sema_checkAttr()); one of ATTR_REJECT
///   (reported by the parser) makes the declaration invalid; one subc drops is kept on a function
///   or an object if Clang keeps it there (ATTR_FLAG_KEPT_FUNCTION, ATTR_FLAG_KEPT_OBJECT);
/// - `_Alignas`, unless the declaration cannot have it (DeclSpec::alignAsDropped): its operand
///   (see Sema_checkAlignment());
/// - `aligned`: its operand must be an integer constant, see Sema_checkAlignment(); without one,
///   the target's default; one whose value is not known because of an error, on a typedef of a
///   type that is known, is `requested alignment is dependent but declaration is not dependent`;
/// - `packed` is `'packed' attribute ignored` but on a member;
/// - `noreturn` and the calling conventions on what has no function type under pointers and arrays
///   are `'noreturn' only applies to function types; type here is 'T'`; a calling convention the
///   target does not have is `'fastcall' calling convention is not supported for this target`;
/// - `gnu_inline` on a function not declared `inline` is `'gnu_inline' attribute requires function
///   to be marked 'inline', attribute ignored`;
/// - `transparent_union` on what is not a typedef of a union is `'transparent_union' attribute
///   only applies to unions`; on a typedef of a union not defined `transparent_union attribute can
///   only be applied to a union definition; attribute ignored`; a union defined is checked (see
///   Sema_checkTransparentUnion()) and becomes transparent (see RecordType_setTransparentUnion());
/// - `mode` must have an identifier (`'mode' attribute requires an identifier`); an integer mode
///   (`QI`, `HI`, `SI`, `DI`, `TI`, `word`, `byte`, `pointer`, `unwind_word`, spelled with or
///   without `__`) gives the integer type of its width
///   (of its signedness for an integer type, else unsigned), after Clang's `type of machine mode
///   does not match type of base type` for a floating or `void` type and `mode attribute only
///   supported for integer and floating-point types` for any other non-integer type; a mode
///   Clang does not know is `unknown machine mode 'X'`, `XI` `unsupported machine mode 'XI'`;
///   the other modes Clang knows (floating, complex, vector) are subc's error `machine mode 'X'
///   is not supported yet`, which makes the declaration invalid.
///
/// \param s The state (must not be NULL).
/// \param kind The kind of the declaration: DECL_VAR, DECL_FUNCTION, DECL_TYPEDEF, DECL_PARAM
///   or DECL_FIELD (a member: `packed` applies, DeclAttrs::packed).
/// \param ds Its specifiers, as the checks of its kind left them (must not be NULL).
/// \param d Its declarator (must not be NULL).
/// \param on What the declaration is (see Sema_attrOn()).
/// \param type Its type (for a typedef, the type it stands for), replaced by the one `mode`
///   gives (must not be NULL).
/// \param out Receives what the attributes give (must not be NULL).
void Sema_processDeclAttrs(
    Sema *s,
    DeclKind kind,
    const DeclSpec *ds,
    const Declarator *d,
    unsigned on,
    QualType *type,
    DeclAttrs *out);

/// Record on \p decl what its attributes give, and its asm label (on an object or a function).
///
/// \param s The state, whose arena takes the rarer data (see DeclExtra) (must not be NULL).
/// \param decl The declaration (must not be NULL).
/// \param a What Sema_processDeclAttrs() gave (must not be NULL).
/// \param d Its declarator (must not be NULL).
void Sema_applyDeclAttrs(Sema *s, Decl *decl, const DeclAttrs *a, const Declarator *d);

/// Give a declaration the `deprecated` and `unavailable` of the earlier declaration of its entity
/// (Decl::deprecated, Decl::unavailable), each unless it has one of its own.
///
/// \param s The state (must not be NULL).
/// \param decl The new declaration (must not be NULL).
/// \param old The earlier one (must not be NULL).
void Sema_inheritAvailability(Sema *s, Decl *decl, const Decl *old);

/// Record on a function which of its parameters have `nonnull` (DeclExtra::nonNullParams).
///
/// \param s The state (must not be NULL).
/// \param fn The function, its parameters set (must not be NULL).
void Sema_takeParamAttrs(Sema *s, Decl *fn);

/// Give a declaration the `nonnull`, `sentinel` and `returns_nonnull` of the earlier declaration of
/// its entity: every `nonnull`, before its own, and those of the parameters that have none of their
/// own; each of the other two unless it has one of its own.
///
/// \param s The state (must not be NULL).
/// \param decl The new declaration (must not be NULL).
/// \param old The earlier one (must not be NULL).
void Sema_inheritArgumentAttrs(Sema *s, Decl *decl, const Decl *old);

/// \param d A declaration (must not be NULL).
/// \param kind A kind of attribute.
/// \return the first attribute of that kind Clang keeps on it, written on it or inherited from an
///   earlier declaration (see DeclExtra::attrs); NULL for none. `alias` and `ifunc` are not
///   inherited.
const Attr *Decl_findAttr(const Decl *d, AttrKind kind);

/// Check the `pure` and `const` attributes written on a function, before it is merged with its
/// earlier declarations (Clang's CheckConstPureAttributesUsage()): with both, `'const' attribute
/// imposes more restrictions; 'pure' attribute ignored`; on one that returns `void`, `'pure'
/// attribute on function returning 'void'; attribute ignored`, both at its name.
///
/// \param s The state (must not be NULL).
/// \param fn The function, valid, its attributes applied (must not be NULL).
void Sema_checkPureUsage(Sema *s, Decl *fn);

/// Check the attributes of an object or a function that depend on its earlier declarations or on
/// its initializer, once it has both, and drop those with an error:
/// - `weak declaration cannot have internal linkage`, also of an object without linkage;
/// - `weakref declaration must have internal linkage`; one with a name is then no definition;
/// - `definition 'x' cannot also be an alias` of an object with an initializer, or of
///   a function definition with `weakref("name")`, which is then invalid;
/// - `'used' attribute ignored on a non-definition declaration` (and `retain`) of an object.
///
/// \param s The state (must not be NULL).
/// \param d The declaration, declared (must not be NULL).
/// \param hasBody Whether it is a function definition.
void Sema_checkMergedAttrs(Sema *s, Decl *d, bool hasBody);

/// Put an object that is defined in the section of its `section` attribute, if it has one, which
/// what is there already may conflict with: `'x' causes a section type conflict with 'y'`.
///
/// \param s The state (must not be NULL).
/// \param d The object, complete (must not be NULL).
void Sema_enterObjectSection(Sema *s, const Decl *d);

/// Compare the `section` attribute written on a declaration with that of the earlier ones:
/// `section does not match previous declaration` if they differ; the new one stays. On an object
/// that has none, one that is no definition gets `section attribute is specified on redeclared
/// variable`.
///
/// \param s The state (must not be NULL).
/// \param d The new declaration (must not be NULL).
/// \param old The earlier one (must not be NULL).
void Sema_checkMergedSection(Sema *s, const Decl *d, const Decl *old);

/// The check of Clang's CheckAlignasUnderalignment() on an object with `_Alignas` and a complete
/// type: the largest of its `_Alignas` and `aligned` values, unless 0, must not be less than the
/// alignment of its type, else `requested alignment is less than minimum alignment of N for
/// type 'T'` at its last `_Alignas`. The value of one with an error in it counts; one without a
/// value, and nothing is checked.
///
/// \param s The state (must not be NULL).
/// \param a What Sema_processDeclAttrs() gave the object (must not be NULL).
/// \param type Its type.
void Sema_checkAlignasUnderalignment(Sema *s, const DeclAttrs *a, QualType type);

/// The attributes of a type name, which no declaration takes (Clang's
/// checkUnusedDeclAttributes()): an unknown one is `unknown attribute 'x' ignored`, any other
/// known one that Clang does not take as a type attribute (see ATTR_FLAG_TYPE) `'x' attribute
/// ignored when parsing type`, those of the specifiers first; `noreturn` on a type that is no
/// function type under pointers and arrays is `'noreturn' only applies to function types; type
/// here is 'T'`.
///
/// \param s The state (must not be NULL).
/// \param ds The specifiers (must not be NULL).
/// \param d The abstract declarator (must not be NULL).
/// \param type The type of the type name.
void Sema_checkTypeNameAttrs(Sema *s, const DeclSpec *ds, const Declarator *d, QualType type);

/// Take the attributes of a structure, union or enumeration (after its keyword, then after its
/// closing brace, in one list in that order), each checked as Clang checks it on a tag
/// declaration, with the diagnostics of Sema_processDeclAttrs() but where a tag differs:
/// `packed` (DeclAttrs::packed); `aligned` combined as the target combines them (see
/// TypeTable_typeAligned()); `transparent_union` on a union; `deprecated`, `unavailable`, `unused`,
/// `may_alias`; `mode` on an enumeration recorded (DeclAttrs::mode), on a record Clang's error;
/// `noreturn` is `'noreturn' attribute only applies to functions and methods`; `ms_struct` on a
/// structure or union is subc's error `'ms_struct' attribute is not supported` (invalid), on an
/// enumeration Clang's warning; unknown and other-language attributes as on a declaration.
///
/// `transparent_union` on a union is taken as after the keyword of its definition (see
/// Sema_processTagAttrsAt()).
///
/// \param s The state (must not be NULL).
/// \param attrs The attributes, in the order written (must not be NULL).
/// \param tag The structure, union or enumeration type.
/// \param out Receives what they give (must not be NULL); DeclAttrs::kept has `deprecated` and
///   `unavailable` alone (see Sema_applyTagAttrs()).
void Sema_processTagAttrs(Sema *s, const AttrList *attrs, QualType tag, DeclAttrs *out);

/// Where the attributes of a structure, union or enumeration are written.
typedef enum TagAttrPlace {
  /// After the keyword of a definition.
  TAG_ATTRS_HEAD,
  /// After the keyword of a declaration or a reference, which is not a definition.
  TAG_ATTRS_DECLARATION,
  /// After the closing brace of a definition, its members known.
  TAG_ATTRS_AFTER_BRACE,
} TagAttrPlace;

/// Take the attributes of a structure, union or enumeration as Sema_processTagAttrs() does,
/// `transparent_union` on a union as Clang's handleTransparentUnionAttr() takes it where it is
/// written: after the keyword of a definition it is recorded (DeclAttrs::transparentUnion) and
/// checked at the closing brace (see Sema_recheckTransparentUnion()); on a declaration that is
/// not a definition it is `transparent_union attribute can only be applied to a union definition;
/// attribute ignored`; after the closing brace the union is checked (see
/// Sema_checkTransparentUnion()).
///
/// \param s The state (must not be NULL).
/// \param attrs The attributes, in the order written (must not be NULL).
/// \param tag The structure, union or enumeration type.
/// \param place Where they are written.
/// \param members For TAG_ATTRS_AFTER_BRACE, the members of the record; NULL otherwise.
/// \param count The number of \p members.
/// \param out Receives what they give (must not be NULL); DeclAttrs::kept as in
///   Sema_processTagAttrs().
void Sema_processTagAttrsAt(
    Sema *s,
    const AttrList *attrs,
    QualType tag,
    TagAttrPlace place,
    const RecordMember *members,
    size_t count,
    DeclAttrs *out);

/// Check that a union can be transparent, as Clang's handleTransparentUnionAttr() does, each
/// failure a warning that ends in `transparent_union attribute ignored`: at least one member
/// (`transparent union definition must contain at least one field; ...` at \p a); a first member
/// not of a floating type (`first field of a transparent union cannot have floating point type
/// 'T'; ...` at it); then, if the first member's type is complete, every other member of a
/// complete type of the same size and of an alignment no larger (`size of field 'c' (8 bits) does
/// not match the size of the first field in transparent union; ...`, `alignment of field ...`,
/// with the note `size of first field is 32 bits` at the first member).
///
/// \param s The state (must not be NULL).
/// \param a The attribute (must not be NULL).
/// \param members The members of the union, with their declarations.
/// \param count Their number.
/// \return whether the union can be transparent: no failure, and a first member of complete type.
bool Sema_checkTransparentUnion(Sema *s, const Attr *a, const RecordMember *members, size_t count);

/// Clang takes the first `transparent_union` after the keyword of a structure or union a second
/// time, without its arguments: at the end of the declaration, or for a definition at the end of
/// its closing brace (after the record's own warnings). On a structure it is `'transparent_union'
/// attribute only applies to unions` again; on a union declared without a definition
/// `transparent_union attribute can only be applied to a union definition; attribute ignored`
/// again; a union defined is checked (see Sema_checkTransparentUnion()) and made transparent (see
/// RecordType_setTransparentUnion()).
///
/// \param s The state (must not be NULL).
/// \param a The attribute (must not be NULL).
/// \param tag The structure or union type, complete for a definition.
/// \param definition Whether the declaration is a definition.
/// \param members For a definition, its members; NULL otherwise.
/// \param count The number of \p members.
void Sema_recheckTransparentUnion(
    Sema *s,
    const Attr *a,
    QualType tag,
    bool definition,
    const RecordMember *members,
    size_t count);

/// The type the `mode` attribute of an enumeration gives it, as Clang's AddModeAttr() does for
/// an enumeration without a fixed underlying type: the integer type of the mode's width, signed
/// as `int` is, with the diagnostics of Sema_processDeclAttrs() for a mode that gives none.
///
/// \param s The state (must not be NULL).
/// \param mode The attribute, of kind ATTR_MODE (must not be NULL).
/// \param type Receives the type (must not be NULL).
/// \return false after an error: the enumeration keeps the type it would have without it.
bool Sema_enumModeType(Sema *s, const Attr *mode, QualType *type);

/// The attributes of a tag that a declaration after its definition reports if the definition
/// does not have them (Decl::u.tag.attrBits).
enum {
  /// `packed`.
  TAG_ATTR_PACKED = 1,
  /// `aligned`.
  TAG_ATTR_ALIGNED = 2,
  /// `deprecated`.
  TAG_ATTR_DEPRECATED = 4,
  /// `unused`.
  TAG_ATTR_UNUSED = 8,
  /// `may_alias`.
  TAG_ATTR_MAY_ALIAS = 16,
  /// `mode` on an enumeration.
  TAG_ATTR_MODE = 32,
  /// `ms_struct` on a structure or union.
  TAG_ATTR_MS_STRUCT = 64,
  /// `warn_unused_result`.
  TAG_ATTR_WARN_UNUSED_RESULT = 128,
  /// `unavailable`, which such a declaration loses without a word.
  TAG_ATTR_UNAVAILABLE = 256,
  /// `flag_enum`.
  TAG_ATTR_FLAG_ENUM = 512,
  /// `enum_extensibility` (see Decl::u.tag.isOpenEnum).
  TAG_ATTR_ENUM_EXTENSIBILITY = 1024,
};

/// Record on the first declaration of a tag the attributes that its definition has: their
/// TAG_ATTR_* bits (Decl::u.tag.attrBits), Decl::warnUnusedResult and Decl::u.tag.isOpenEnum.
///
/// \param first The declaration (must not be NULL).
/// \param a What the attributes of a declaration of the tag give (must not be NULL).
void Sema_recordTagAttrs(Decl *first, const DeclAttrs *a);

/// Take the attributes after the keyword of a declaration of, or a reference to, a structure,
/// union or enumeration that is not a definition (see Sema_processTagAttrsAt()), then, on a
/// structure or union, the first `transparent_union` again, as Clang does (see
/// Sema_recheckTransparentUnion()). For one not defined yet, on the macOS targets, where the
/// definition takes them as Clang has it, `packed` and the largest `aligned` are recorded on the
/// first declaration of the tag (see Sema_takeForwardAttrs()); GCC drops them, and so do the
/// Linux targets. Each kept attribute is recorded on the first declaration (Decl::u.tag.attrBits).
///
/// After the definition, the attributes cannot change the tag: each that Clang keeps on a tag
/// (TAG_ATTR_*), once its own checks pass, is the warning `attribute declaration must precede
/// definition` with the note `previous definition is here`, unless the definition has it (as
/// in Clang, `ms_struct` then is not subc's error); the others give their own diagnostics.
///
/// \param s The state (must not be NULL).
/// \param attrs The attributes after the keyword (must not be NULL).
/// \param type The tag's type.
/// \param forward Whether the tag is not defined yet (and the declaration valid).
/// \param out Receives, in DeclAttrs::kept, what the declaration keeps (see Sema_applyTagAttrs());
///   nothing else of it is to be read (must not be NULL).
void Sema_processTagDeclarationAttrs(
    Sema *s,
    const AttrList *attrs,
    QualType type,
    bool forward,
    DeclAttrs *out);

/// Record on a declaration of a tag the attributes `deprecated` and `unavailable` written on it
/// (DeclExtra::attrs). The first one of each counts for its uses (Decl::deprecated,
/// Decl::unavailable), but one that the declaration has already, from an earlier call or inherited
/// (see Sema_inheritAvailability()), stays: as in Clang one after the brace of a definition comes
/// after those inherited, one after the keyword before them.
///
/// \param s The state (must not be NULL).
/// \param tag The declaration (must not be NULL).
/// \param a What its attributes give (must not be NULL).
void Sema_applyTagAttrs(Sema *s, Decl *tag, const DeclAttrs *a);

/// Add to what the attributes after the keyword of a definition give those its earlier
/// declarations recorded (see Sema_actOnTag()): `packed`, and the largest `aligned`.
///
/// \param s The state (must not be NULL).
/// \param type The type of the tag being defined.
/// \param a What the attributes after its keyword give; updated (must not be NULL).
void Sema_takeForwardAttrs(Sema *s, QualType type, DeclAttrs *a);

#endif // SEMAATTR_H
