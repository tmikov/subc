"""
tree_nearest.py - for tests/trees/test_compare_trees.py: for each rule of utils/tree_rules.py,
differences that are like the one it is for and are none of its. Each must be reported.
"""

import re
from typing import List

# {rule: [(the capture, Clang's version, the side, the declaration, what is changed in it, into
# what, what is reported)]}: differences that are like the one of the rule, and are none of its.
NEAREST = {
    "unnamed-tag": [
        ("types", 18, "subc", "unnamed struct", "types.c:3:10)", "types.c:3:11)",
         "FieldDecl: type"),
        ("types", 18, "subc", "unnamed struct", "type=struct (", "type=union (",
         "FieldDecl: type"),
        ("types", 18, "clang", "unnamed_tag", "struct (unnamed struct at",
         "struct (unnamed union at", "unnamed_tag: VarDecl: type")],
    "pointer-bracket": [
        ("types", 18, "clang", "pointer_bracket", "*const[2]", "*const[3]", "VarDecl: type"),
        ("types", 18, "clang", "pointer_bracket", "*const[2]", "*volatile[2]", "VarDecl: type")],
    "size-names": [
        ("types", 23, "clang", "size_names", "__size_t", "__ptrdiff_t", "TraitExpr: type"),
        ("types", 23, "clang", "size_names", '"desugaredQualType": "unsigned long"',
         '"desugaredQualType": "unsigned int"', "TraitExpr: type")],
    "folded-bound": [
        # Another number, element or place of the bound.
        ("vla_folded", "apple-21", "clang", "folded_types", "int[3]", "int[4]",
         "VarDecl: type: int[4] | int[k]"),
        ("vla_folded", "apple-21", "clang", "folded_types", '"int (*)[3]"', '"int (*)[4]"',
         "ParenExpr/UnaryOperator/ImplicitCastExpr: type: int (*)[4] | int (*)[k]"),
        ("vla_folded", "apple-21", "clang", "folded_types", '"int[2]"', '"int[1]"',
         "VarDecl: type: int[1] | int[(1 , 2)]"),
        ("vla_folded", "apple-21", "clang", "folded_types", "int[2][4]", "int[2][5]",
         "VarDecl: type: int[2][5] | int[2][k + ONE]"),
        ("vla_folded", "apple-21", "clang", "folded_types", "int[2][4]", "int[4][2]",
         "VarDecl: type: int[4][2] | int[2][k + ONE]"),
        ("vla_folded", "apple-21", "clang", "folded_types", "int[3]", "long[3]",
         "VarDecl: type: long[3] | int[k]"),
        ("vla_folded", "apple-21", "clang", "folded_types", "int *const[3]", "int *volatile[3]",
         "VarDecl: type: int *volatile[3] | int *const [k]"),
        ("vla_folded", "apple-21", "clang", "taken", "int (*)[5]", "int (*)[6]",
         "ParmVarDecl: type: "),
        ("vla_folded", "apple-21", "subc", "folded_types", "value=3", "value=4",
         "VarDecl: type: int[3] | int[k]"),
        ("vla_folded", "apple-21", "subc", "folded_types", "(1 , 2)", "(2 , 1)",
         "VarDecl: type: int[2] | int[(2 , 1)]"),
        # What is not constant, in Apple's too.
        ("vla_folded", "apple-21", "clang", "not_folded", "int[n][3]", "int[4][3]",
         "VarDecl: type: int[4][3] | int[n][k]"),
        # The type without its sugar, and the other keys.
        ("vla_folded", "apple-21", "clang", "folded_nodes", '"desugaredQualType": "int[3]"',
         '"desugaredQualType": "int[4]"', "VarDecl: type: T (aka int[4]) | T (aka int[k])"),
        ("vla_folded", "apple-21", "subc", "folded_types", "decltype=int (*)[k]",
         "decltype=int (*)[2]", "DeclRefExpr: decltype: int (*)[3] | int (*)[2]"),
        ("vla_folded", "apple-21", "subc", "folded_types", "compute=int (*)[k]",
         "compute=long (*)[k]", "CompoundAssignOperator: compute: int (*)[3] | long (*)[k]"),
        ("vla_folded", "apple-21", "subc", "folded_nodes", "argtype=int[k]", "argtype=long[k]",
         "UnaryExprOrTypeTraitExpr: argtype: int[3] | long[k]"),
        # The nodes of a bound that is not folded, and a conversion that is one.
        ("vla_folded", "apple-21", "clang", "folded_nodes", '"qualType": "int[3]"',
         '"qualType": "int[k]"', "UnaryExprOrTypeTraitExpr: children: none | ImplicitCastExpr"),
        ("vla_folded", "apple-21", "subc", "folded_conversions", "cast=BitCast", "cast=NoOp",
         "VarDecl/ImplicitCastExpr: kind: UnaryOperator | ImplicitCastExpr"),
        ("vla_folded", "apple-21", "clang", "folded_conversions", '"castKind": "NoOp"',
         '"castKind": "PointerToIntegral"', "CStyleCastExpr: cast: PointerToIntegral | BitCast"),
        ("vla_folded", "apple-21", "subc", "folded_conversions",
         "ImplicitCastExpr\ttype=int (*)[k]\tcategory=prvalue\tcast=BitCast",
         "ImplicitCastExpr\ttype=long (*)[k]\tcategory=prvalue\tcast=BitCast",
         "UnaryOperator | ImplicitCastExpr"),
        # LLVM's Clang folds none.
        ("vla_folded", 18, "clang", "folded_types", "int[k]", "int[3]",
         "VarDecl: type: int[3] | int[k]"),
        ("vla_folded", 23, "clang", "folded_types", "int[k]", "int[3]",
         "VarDecl: type: int[3] | int[k]"),
        ("vla_folded", 23, "clang", "folded_conversions", '"int (*)[k]"', '"int (*)[3]"',
         "VarDecl: type: int (*)[3] | int (*)[k]")],
    "string-initializer": [
        ("strings", 18, "clang", "string_initializer", "char[6]", "char[5]", "type"),
        ("strings", 18, "clang", "string_initializer", '"prvalue"', '"lvalue"', "category"),
        ("strings", 18, "subc", "string_initializer", "init=char[6]", "init=char[5]", "type"),
        ("strings", 18, "subc", "string_initializer", "units=61 62 63", "units=61 62 64",
         "StringLiteral: units: 61 62 63 | 61 62 64"),
        ("strings", 18, "subc", "string_initializer", "\tinit=char[6]", "", "ParenExpr: type"),
        ("strings", 18, "subc", "string_selected", "op=__extension__", "op=+",
         "UnaryOperator: op: __extension__ | +"),
        ("strings", 18, "subc", "string_typeof", 'init=typeof ("abc")', "init=char *", "type"),
        ("strings", 18, "clang", "string_typeof", '"desugaredQualType": "char[4]"',
         '"desugaredQualType": "char"', "StringLiteral: type"),
        ("strings", 18, "clang", "string_const", '"Character[4]"', '"Six"', "StringLiteral: type"),
        ("strings", 18, "clang", "string_const_typeof", '"const char[4]"', '"const char *"',
         "StringLiteral: type"),
        ("strings", 18, "subc", "string_of_typeof", "init=typeof(char)[4]", "init=typeof(char)[5]",
         "StringLiteral: type")],
    "builtin-declaration": [
        ("builtins", 18, "clang", "builtin_declaration",
         "void *(void *, const void *, unsigned long)",
         "void *(void *, const void *, unsigned int)", "DeclRefExpr: type"),
        ("builtins", 18, "clang", "builtin_declaration", '"castKind": "BitCast"',
         '"castKind": "NoOp"',
         "ImplicitCastExpr: cast"),
        ("builtins", 18, "subc", "builtin_declaration", "desugared=unsigned long",
         "desugared=unsigned int", "ImplicitCastExpr: type"),
        ("va_list", 18, "subc", "vprintf", "List)", "Holder)", "vprintf: FunctionDecl: type"),
        ("builtins", 18, "subc", "memcpy", "size_t", "Callback", "memcpy: FunctionDecl: type"),
        ("builtins", 18, "subc", "builtin_result", "compute=size_t", "compute=int",
         "CompoundAssignOperator: compute: unsigned long | int"),
        ("builtins", 18, "clang", "strlen", '"previousDecl"', '"mangledName"',
         "builtin_result: CompoundStmt/CompoundAssignOperator: compute: unsigned long | size_t")],
    "wide-enumeration": [
        ("operands", 18, "clang", "Wide", '"int"', '"long"', "EnumConstantDecl: type: long | uns"),
        ("operands", 18, "clang", "Wide", '"unsigned int"', '"int"',
         "EnumConstantDecl: type: int |"),
        ("operands", 18, "subc", "Enumerator_tag", "name=NEXT\ttype=int",
         "name=NEXT\ttype=unsigned int", "EnumConstantDecl: type: int | unsigned int"),
        ("operands", 18, "clang", "wide_enumeration", '"castKind": "IntegralCast"',
         '"castKind": "NoOp"', "wide_enumeration: ")],
    "atomic-cast": [
        ("types", 18, "clang", "atomic_cast", "_Atomic(int)", "_Atomic(long)", "CastExpr: type"),
        ("types", 18, "clang", "atomic_cast", "_Atomic(int)", "const int", "CastExpr: type"),
        ("types", 18, "clang", "atomic_cast", '"qualType": "_Atomic(int)"',
         '"desugaredQualType": "_Atomic(int)", "qualType": "_Atomic(long)"', "CastExpr: type")],
    "knr-typedef": [
        ("types", 18, "clang", "knr_typedef", "Callback *(int)", "Tagged *(int)", "type"),
        ("types", 18, "subc", "knr_typedef", "type=Callback *()", "type=Callback *(long)",
         "DeclRefExpr: type"),
        ("types", 18, "both", "knr_typedef", "Callback", "Tagged", "DeclRefExpr: type")],
    "knr-prototype": [
        ("types", 18, "clang", "knr_prototype", '"qualType": "long ()"', '"qualType": "int ()"',
         "DeclRefExpr: type: int () | long (int, Offset)"),
        ("types", 18, "clang", "knr_prototype", '"qualType": "long (*)()"',
         '"qualType": "long (*)(int)"', "ImplicitCastExpr: type: long (*)(int) | long (*)(int, Of"),
        ("types", 18, "subc", "knr_prototype", "type=long (int, Offset)", "type=long (int, long)",
         "DeclRefExpr: type: long () | long (int, long)"),
        ("types", 18, "subc", "knr_prototype", "\ttype=long (*)(int, Offset)",
         "\ttype=long (*)(int)", "ImplicitCastExpr: type: ")],
    "typedef-tag": [
        ("types", 23, "clang", "typedef_tag", "struct Tagged", "struct Other", "ParmVarDecl: type"),
        ("types", 23, "subc", "typedef_tag", "\ttype=Tagged", "\ttype=Tagged\tdesugared=int",
         "ParmVarDecl: type")],
    "constant-expr": [
        ("operands", 18, "clang", "constant_expr", '"kind": "ConstantExpr",',
         '"kind": "ConstantExpr", "value": "4",', "CaseStmt: constant: 4 | 3"),
        ("operands", 18, "clang", "constant_expr", '"value": "2"', '"value": "3"',
         "CaseStmt/BinaryOperator/IntegerLiteral: value: 3 | 2")],
    "opaque-value": [
        ("operands", 18, "clang", "opaque_value", '"kind": "OpaqueValueExpr"',
         '"kind": "ParenExpr"',
         "ParenExpr where the value of the first operand is")],
    "atomic-call": [
        ("atomics", 18, "clang", "atomic_call", "exchange_weak", "exchange_strong",
         "kind: AtomicExpr | CallExpr"),
        ("atomics", 18, "clang", "atomic_call", '"value": "2"', '"value": "3"',
         "CallExpr/IntegerLiteral: value: 3 | 2"),
        ("atomics", 18, "subc", "atomic_call", "cast=BuiltinFnToFnPtr", "cast=NoOp",
         "kind: AtomicExpr | CallExpr"),
        # What is not selected is not called.
        ("atomics", 18, "subc", "atomic_selected", "chosen=1", "chosen=2",
         "kind: AtomicExpr | CallExpr"),
        ("atomics", 18, "subc", "atomic_selected", "name=__atomic_fetch_add",
         "name=__atomic_fetch_sub", "kind: AtomicExpr | CallExpr")],
    "atomic-flag": [
        ("atomics", 23, "clang", "atomic_flag", '"castKind": "BitCast"',
         '"castKind": "IntegralToPointer"', "ImplicitCastExpr"),
        ("atomics", 23, "clang", "atomic_flag", '"qualType": "char *"', '"qualType": "int *"',
         "type")],
    "atomic-float-argument": [
        ("atomics", 18, "subc", "atomic_float_argument", "type=double\tcategory=prvalue\tcast",
         "type=long double\tcategory=prvalue\tcast", "cast: AtomicToNonAtomic | FloatingCast"),
        ("atomics", 18, "clang", "atomic_float_argument", '"castKind": "FloatingCast"',
         '"castKind": "NoOp"', "cast: NoOp | FloatingCast"),
        ("atomics", 18, "both", "atomic_float_argument", "float", "_Float16",
         "cast: AtomicToNonAtomic | FloatingCast")],
    "elided-update": [
        ("lists", 18, "subc", "elided_update", "\telided=1", "",
         "kind: InitListExpr | DesignatedInitUpdateExpr"),
        ("lists", 18, "subc", "elided_update", "value=1", "value=5", "value: 1 | 5"),
        ("lists", 18, "subc", "elided_update", "\tNoInitExpr", "\tNullStmt",
         "kind: ImplicitValueInitExpr | NullStmt")],
    "union-update": [
        ("lists", 18, "subc", "union_update", "\toverridden=1", "",
         "kind: DesignatedInitUpdateExpr | InitListExpr"),
        ("lists", 18, "subc", "union_update", "value=3", "value=4", "IntegerLiteral: value: 3 | 4"),
        ("lists", 18, "clang", "union_update", '"name": "other"', '"name": "inner"',
         "InitListExpr: field: inner | other")],
    "implicit-parameter": [
        ("types", 18, "clang", "implicit_parameter", '"qualType": "char *"', '"qualType": "int *"',
         "the types of implicit parameters: (int, int * | Function"),
        ("types", 18, "clang", "implicit_parameter", '"isImplicit": true', '"isUsed": true',
         "implicit_parameter: FunctionDecl: children: ParmVarDecl ParmVarDecl null | null"),
        ("types", 18, "both", "implicit_parameter", "char *, ...)", "char *, int)",
         "the types of implicit parameters: (int, char * | Function"),
        # Those of the function that the result points to.
        ("types", 18, "clang", "implicit_parameter_signal", '"qualType": "void (*)(int)"\n',
         '"qualType": "int"\n', "the types of implicit parameters: (int, int | typeof (signal)"),
        ("types", 18, "both", "implicit_parameter_signal", "(int, void (*)(int))", "(int, long)",
         "the types of implicit parameters: (int, void (*)(int) | typeof (signal)"),
        ("types", 18, "clang", "implicit_parameter_rows", '"qualType": "long"', '"qualType": "int"',
         "the types of implicit parameters: (int | Rows")],
    "enumerator-tag": [
        ("operands", 18, "clang", "Enumerator_tag", '"name": "Hidden",', '"name": "Shown",',
         "Shown: RecordDecl: declaration: there | -"),
        ("operands", 18, "clang", "Enumerator_tag", '"kind": "RecordDecl"', '"kind": "VarDecl"',
         "VarDecl in it")],
    "struct-value-member": [
        ("lists", 23, "clang", "struct_value_member", '"name": "z"', '"name": "a"',
         "MemberExpr: "),
        ("lists", 23, "clang", "struct_value_member", '"valueCategory": "xvalue",\n',
         '"valueCategory": "lvalue",\n', "MemberExpr"),
        ("operands", 23, "clang", "opaque_value", '"kind": "BinaryConditionalOperator"',
         '"kind": "ExprWithCleanups"', "unknown"),
        ("lists", 23, "clang", "struct_value_unused", '"castKind": "ArrayToPointerDecay"',
         '"castKind": "BitCast"', "MemberExpr: kind: ImplicitCastExpr | MemberExpr"),
        ("lists", 23, "clang", "struct_value_unused", '"qualType": "int *"',
         '"qualType": "int **"', "ParenExpr: kind: ImplicitCastExpr | ParenExpr"),
        ("lists", 23, "clang", "struct_value_unused", '"valueCategory": "xvalue",\n',
         '"valueCategory": "lvalue",\n', "ParenExpr: kind: ImplicitCastExpr | ParenExpr")],
    "compute-qualifiers": [
        ("types", 18, "clang", "compute_qualifiers", '"computeLHSType": {\n'
         '                "qualType": "int *volatile"', '"computeLHSType": {\n'
         '                "qualType": "int *const"', "CompoundAssignOperator: compute: "),
        ("types", 18, "subc", "compute_qualifiers", "compute=int *", "compute=long *",
         "CompoundAssignOperator: compute: int *volatile | long *"),
        ("types", 18, "subc", "compute_qualifiers", "compute=int *", "compute=int *const",
         "CompoundAssignOperator: compute: int *volatile | int *const"),
        ("types", 18, "subc", "compute_qualifiers_inside", "compute=int (*)[3]",
         "compute=int (*)[4]", "CompoundAssignOperator: compute: int (*volatile)[3] | int (*)[4]"),
        ("types", 18, "subc", "compute_qualifiers_inside", "compute=Pointer", "compute=Callback *",
         "CompoundAssignOperator: compute: volatile Pointer | Callback *"),
        ("types", 18, "subc", "compute_qualifiers_inside", "compute=int *", "compute=int *const",
         "CompoundAssignOperator: compute: Qualified | int *const")],
    "builtin-fn-type": [
        ("builtins", 18, "clang", "builtin_fn_type", "<builtin fn type>", "<other fn type>",
         "DeclRefExpr: type: <other fn type> | double (double)"),
        ("builtins", 18, "clang", "builtin_fn_type", '"castKind": "BuiltinFnToFnPtr"',
         '"castKind": "NoOp"', "DeclRefExpr: type: <builtin fn type> | double (double)"),
        ("builtins", 18, "subc", "builtin_fn_type", "\ttype=double (double)",
         "\ttype=double (float)", "DeclRefExpr: type: <builtin fn type> | double (float)"),
        ("builtins", 18, "subc", "builtin_fn_type", "decltype=double (double)",
         "decltype=double (float)", "DeclRefExpr: decltype: double (double) | double (float)"),
        ("builtins", 18, "subc", "builtin_selected", "UnaryOperator\ttype=double (double)",
         "UnaryOperator\ttype=double (float)",
         "UnaryOperator: type: <builtin fn type> | double (float)"),
        ("builtins", 18, "clang", "builtin_selected", '"castKind": "BuiltinFnToFnPtr"',
         '"castKind": "NoOp"', "UnaryOperator: type: <builtin fn type> | double (double)"),
        ("builtins", 18, "subc", "builtin_not_chosen", "\ttype=long (long)", "\ttype=long (int)",
         "Association/ParenExpr: type: <builtin fn type> | long (int)"),
        ("builtins", 18, "subc", "builtin_not_chosen", "decltype=long (long)",
         "decltype=long (int)", "DeclRefExpr: decltype: long (long) | long (int)"),
        ("builtins", 18, "subc", "builtin_not_chosen", "name=__builtin_labs",
         "name=__builtin_llabs", "DeclRefExpr: name: __builtin_labs | __builtin_llabs"),
        # The arm that is chosen is converted.
        ("builtins", 18, "clang", "builtin_not_chosen", '"castKind": "BuiltinFnToFnPtr"',
         '"castKind": "NoOp"', "Association/DeclRefExpr: type: <builtin fn type> | int (int)"),
        ("builtins", 18, "clang", "builtin_not_chosen", '"castKind": "BuiltinFnToFnPtr"',
         '"castKind": "NoOp"', "ChooseExpr/DeclRefExpr: type: <builtin fn type> | int (int)")],
    "builtin-nonnull": [
        ("builtins", 23, "clang", "printf", "_Nonnull _Nonnull", "_Nonnull", "ParmVarDecl: type"),
        ("builtins", 23, "clang", "printf", "_Nonnull _Nonnull", "_Nullable _Nullable",
         "ParmVarDecl: type"),
        ("builtins", 23, "clang", "printf", '"desugaredQualType": "const char *restrict"',
         '"desugaredQualType": "const char *"', "ParmVarDecl: type"),
        ("builtins", 23, "clang", "printf", "const char *restrict _Nonnull",
         "const int *restrict _Nonnull", "ParmVarDecl: type"),
        ("builtins", 23, "clang", "printf", '"previousDecl"', '"mangledName"',
         "ParmVarDecl: type")],
    "va-list-reference": [
        ("va_list", 18, "clang", "va_list_reference", "__builtin_va_list &", "__builtin_va_list *",
         "DeclRefExpr: decltype: "),
        ("va_list", 18, "clang", "va_list_reference", "&, __builtin_va_list &", "&, int",
         "DeclRefExpr: decltype: "),
        # An argument that is taken by value is read.
        ("va_list", 18, "clang", "va_list_reference", "&, __builtin_va_list &",
         "&, __builtin_va_list", "ImplicitCastExpr: kind: "),
        ("va_list", 18, "both", "va_list_reference", "__builtin_va_end", "__builtin_va_ends",
         "ImplicitCastExpr: type: "),
        ("va_list", 18, "subc", "va_list_reference", "cast=LValueToRValue", "cast=NoOp",
         "ImplicitCastExpr"),
        ("va_list", 18, "both", "va_list_selected", "__builtin_va_copy", "__builtin_va_copies",
         "ImplicitCastExpr: type: "),
        ("va_list", 18, "both", "va_list_selected", "__builtin_va_end", "__builtin_va_ends",
         "ImplicitCastExpr: kind: ")],
    "array-literal": [
        ("strings", 18, "clang", "pointer_literal", '"lvalue"', '"prvalue"',
         "ImplicitCastExpr/CompoundLiteralExpr: category: prvalue | lvalue"),
        ("strings", 18, "subc", "array_literal", "category=lvalue", "category=xvalue",
         "category: prvalue | xvalue"),
        ("strings", 18, "both", "array_literal", "int[2]", "int", "category: prvalue | lvalue"),
        ("strings", 18, "both", "array_selected", "__extension__", "&",
         "ChooseExpr/UnaryOperator/CompoundLiteralExpr: category: prvalue | lvalue"),
        ("strings", 18, "clang", "array_selected", '"value": "1"', '"value": "0"',
         "ChooseExpr: chosen: 2 | 1")],
    "dropped-attribute": [
        ("attributes", 18, "clang", "dropped_attribute", '"AnnotateAttr"', '"AlignedAttr"',
         "FieldDecl: attribute: aligned | -"),
        ("attributes", 18, "subc", "dropped_attribute", "name=packed", "name=annotate",
         "FieldDecl: attribute: packed | -"),
        ("attributes", 18, "subc", "dropped_and_kept", "name=pure", "name=hot",
         "FunctionDecl: attribute: pure | -"),
        # What subc keeps where it is, and drops elsewhere.
        ("attributes", 18, "subc", "dropped_and_kept", "name=hot", "name=pure",
         "FunctionDecl: attribute: hot | -"),
        ("attributes", 23, "subc", "kept_object", "name=annotate", "name=common",
         "VarDecl: attribute: annotate | -"),
        ("attributes", 18, "subc", "dropped_parameter", "name=annotate", "name=common",
         "VarDecl: attribute: annotate | -"),
        ("attributes", 18, "subc", "dropped_parameter", "name=suppress", "name=fallthrough",
         "AttributedStmt: attribute: suppress | -")],
    "string-braces": [
        ("strings", 18, "subc", "string_braces", "units=61 62 63", "units=61 62 64",
         "StringLiteral: units"),
        ("strings", 18, "clang", "string_braces", "char[4]", "char[5]", "string_braces: "),
        ("strings", 18, "clang", "string_braces", '"kind": "VarDecl"', '"kind": "FieldDecl"', ""),
        ("strings", 18, "subc", "string_braces", "\tinit=char[4]", "",
         "kind: InitListExpr | StringLiteral"),
        ("strings", 18, "clang", "string_braces", '"prvalue"', '"lvalue"', "string_braces: ")],
    "loop-hint": [
        ("attributes", 18, "clang", "loop_hint", '"LoopHintAttr"', '"UnusedAttr"',
         "kind: AttributedStmt | WhileStmt"),
        ("attributes", 18, "clang", "loop_hint",
         '"LoopHintAttr",\n                  "implicit": true,', '"UnusedAttr",',
         "kind: AttributedStmt | WhileStmt"),
        ("attributes", 18, "both", "loop_hint", "WhileStmt", "CompoundStmt",
         "kind: AttributedStmt | CompoundStmt")],
    "empty-declaration": [
        ("attributes", 18, "clang", "EmptyDecl", '"kind": "EmptyDecl"',
         '"kind": "EmptyDecl",\n      "name": "x"', "EmptyDecl"),
        ("attributes", 18, "clang", "EmptyDecl", '"kind": "EmptyDecl"',
         '"kind": "FileScopeAsmDecl"', "FileScopeAsmDecl")],
    "complex-operand": [
        ("operands", 23, "both", "complex_assignment", "-=", "<<=", "ImplicitCastExpr: "),
        ("operands", 23, "subc", "complex_operand", "cast=FloatingRealToComplex",
         "cast=IntegralRealToComplex", "ImplicitCastExpr: "),
        ("operands", 23, "both", "complex_operand", "*", ",", "ImplicitCastExpr: ")],
    "type-trait-types": [
        ("operands", 23, "clang", "type_trait_types", '"kind": "BuiltinType"',
         '"kind": "IntegerLiteral"', "unknown form (ValueError: children)")],
    "label-attribute": [
        ("attributes", 18, "subc", "label_attribute", "\tAttr\tname=unused", "\tNullStmt",
         "LabelStmt: children"),
        ("attributes", 23, "clang", "label_attribute", '"UnusedAttr"', '"DeprecatedAttr"',
         "LabelStmt: attribute: deprecated | -"),
        ("attributes", 23, "clang", "label_attribute", '"kind": "UnusedAttr"', '"kind": "NullStmt"',
         "LabelStmt: children")],
    "classify-type": [
        ("builtins", 23, "both", "classify_type", "__builtin_classify_type", "__builtin_other",
         "CallExpr/DeclRefExpr: kind: ImplicitCastExpr | DeclRefExpr"),
        ("builtins", 23, "clang", "classify_decayed", '"int *"', '"char *"',
         "CallExpr/DeclRefExpr: kind: ImplicitCastExpr | DeclRefExpr"),
        ("builtins", 23, "clang", "classify_decayed", '"int (*)(void)"', '"int (void)"',
         "CallExpr/DeclRefExpr: kind: ImplicitCastExpr | DeclRefExpr"),
        ("builtins", 23, "clang", "classify_decayed", '"castKind": "FunctionToPointerDecay"',
         '"castKind": "BitCast"', "CallExpr/DeclRefExpr: kind: ImplicitCastExpr | DeclRefExpr"),
        ("builtins", 23, "subc", "classify_selected", "chosen=1", "chosen=2",
         "CallExpr/DeclRefExpr: kind: ImplicitCastExpr | DeclRefExpr"),
        ("builtins", 23, "both", "classify_selected", "__builtin_classify_type", "__builtin_other",
         "CallExpr/DeclRefExpr: kind: ImplicitCastExpr | DeclRefExpr")],
}


def change_in(text: str, side: str, name: str, old: str, new: str) -> str:
    """Change a text in the declaration name of the file scope, everywhere in it; a name with
    `unnamed` stands for the first declaration without one, and in Clang's a kind for a name."""
    if side == "clang":
        key = "kind" if name.endswith("Decl") else "name"
        start = r"(?m)^    \{\n(?:(?!^    \}).*\n)*?^      \"" + key + r'": "' + name + \
            r'",?\n(?:(?!^    \}).*\n)*^    \}'
        found = [m for m in re.finditer(start, text)
                 if '\n      "isImplicit": true' not in m.group(0)]
    else:
        what = f"name={name}" if not name.startswith("unnamed") else r"file=[\w.]+"
        found = list(re.finditer(rf"(?m)^0\t\w+\t{what}\t.*\n(?:[1-9].*\n)*", text))
    m = found[0]
    if old not in m.group(0):
        return text
    if side == "clang" and old == "*":
        return text[:m.start()] + m.group(0).replace('"*"', f'"{new}"') + text[m.end():]
    if side == "subc" and old == "*":
        old, new = "op=*", f"op={new}"
    return text[:m.start()] + m.group(0).replace(old, new) + text[m.end():]


def lifted(trees: str, name: str, outer: str, inner: str) -> List[str]:
    """What becomes of subc's trees if, in the declaration name, each node whose line has the text
    outer in turn is replaced by the first node in it whose line has the text inner."""
    lines, res = trees.splitlines(), []
    start = next(i for i, line in enumerate(lines) if f"\tname={name}\t" in line)

    def depth(i):
        return int(lines[i].split("\t")[0]) if lines[i][0].isdigit() else -1

    def end_of(i):
        return next(e for e in range(i + 1, len(lines)) if depth(e) <= depth(i))

    for i in range(start, end_of(start)):
        if outer not in lines[i]:
            continue
        j = next(k for k in range(i + 1, end_of(i)) if inner in lines[k])
        up = depth(j) - depth(i)
        new = [f"{int(d) - up}\t{rest}" for d, _, rest in
               (line.partition("\t") for line in lines[j:end_of(j)])]
        changed = lines[:i] + new + lines[end_of(i):]
        changed[-1] = re.sub(r"nodes=\d+", f"nodes={len(changed) - 2}", changed[-1])
        res.append("\n".join(changed) + "\n")
    return res
