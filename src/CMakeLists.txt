# Create static library with all core modules
add_library(c99core STATIC
    Algo.c
    BufferZ.c
    BumpAlloc.c
    DiagRecorder.c
    FixedSizePool.c
    GrowableBuffer.c
    FileReader.c
    IdentTable.c
    RBTree.c
    SourceBuffer.c
    SourceMgr.c
    SourceMgrExpansion.c
    StringBuffer.c
    StringRef.c
    StringRefKey.c
    StringRefVector.c
    StringRefVoidTable.c
    StringTable.c
    Target.c
    Terminal.c
    UintptrVoidTable.c
    VarSizeFifo.c
    VarSizeVector.c
    VoidVector.c VoidVector.h
    SmallVoidVector.c SmallVoidVector.h
    xmalloc.c

    PPLex.c
    ParseHostInt.c
    ParseHostFloat.c
    ParseString.c
    PP.c
    PPDirective.c
    PPDump.c
    PPExpand.c
    PPFeatureTest.c
    PPBuffers.c
    PPExpr.c
    PPCond.c
    PPInclude.c
    PPPragma.c
    PragmaPack.c
    Int128.c
    ConstAddress.c
    ConstComplex.c
    ConstFloat.c
    ConstFormat.c
    ConstValue.c
    FloatEnv.c
    TokenStream.c
    RecordLayout.c
    Type.c
    TypeArith.c
    TypeAtomic.c
    TypeBuiltin.c
    TypeCompat.c
    TypeNoReturn.c
    TypePrint.c
    TypeSize.c
    Attr.c
    Decl.c
    DeclDump.c
    LayoutAssert.c
    Scope.c
    Sema.c
    SemaAttr.c
    SemaAttrCall.c
    SemaAttrCheck.c
    SemaAttrEntity.c
    SemaAttrStmt.c
    SemaAttrTag.c
    SemaAvailability.c
    SemaBlockDecl.c
    SemaBuiltin.c
    SemaBuiltinTable.c
    SemaBuiltinAtomic.c
    SemaCallWarn.c
    SemaConst.c
    SemaConstAddress.c
    SemaConstRead.c
    SemaConstBuiltin.c
    SemaConstUnknown.c
    SemaConstCheck.c
    SemaConstStatic.c
    SemaConstInit.c
    SemaConstMemo.c
    SemaConstObjectSize.c
    SemaConstType.c
    SemaConvert.c
    SemaExpr.c
    SemaExprAssign.c
    SemaExprBinary.c
    SemaExprCall.c
    SemaExprCond.c
    SemaExprConv.c
    SemaExprLvalue.c
    SemaExprRef.c
    SemaExprTrait.c
    SemaExprWarn.c
    SemaSideEffects.c
    SemaField.c
    SemaFallthrough.c
    FlowPoints.c
    SemaFlow.c
    SemaFlowCond.c
    SemaFunction.c
    SemaDecl.c
    SemaDeclSpec.c
    SemaInit.c
    SemaInitList.c
    SemaInitDesig.c
    SemaInitUnion.c
    SemaOverload.c
    SemaEnum.c
    SemaStaticAssert.c
    SemaStmt.c
    SemaStmtWarn.c
    SemaCompareWarn.c
    SemaSwitch.c
    SemaLabel.c
    SemaJump.c
    SemaTag.c
    SemaQual.c
    SemaRecovery.c
    SemaSequence.c
    SemaRedecl.c
    SemaRedeclFunction.c
    SemaReturnAddress.c
    SemaTypo.c
    SemaUse.c
    SemaUnused.c
    SemaWaiting.c
    SemaType.c
    Expr.c
    Stmt.c
    Tree.c
    StmtDump.c
    TreeDump.c
    TreeDumpDecl.c
    TreeDumpExpr.c
    ExprPrint.c
    Init.c
    InitDump.c
    Parser.c
    ParseAttr.c
    ParseDecl.c
    ParseDeclaration.c
    ParseDeclarationList.c
    ParseDeclarator.c
    ParseExternal.c
    ParseExpr.c
    ParseInit.c
    ParsePostfix.c
    ParseBody.c
    ParseStmt.c
    ParseStmtDecl.c
    ParseLabel.c
    ParseTag.c

)
# ParseHostFloat uses <fenv.h>, which lives in libm.
if(UNIX)
    target_link_libraries(c99core PUBLIC m)
endif()
# ParseHostFloat changes the floating-point environment; GCC needs this instead of
# "#pragma STDC FENV_ACCESS ON", which it does not implement.
if(CMAKE_C_COMPILER_ID STREQUAL "GNU")
    set_source_files_properties(ParseHostFloat.c PROPERTIES COMPILE_OPTIONS -frounding-math)
endif()

# ConstFloatHost.c folds floating constants with the host's arithmetic, which must give the
# results Clang's APFloat gives in the environment FloatEnv sets: no contraction into fused
# multiply-adds (-ffp-contract=off, for every compiler), no assumption of the default rounding
# mode (-frounding-math for GCC, which ignores "#pragma STDC FENV_ACCESS ON"), and no
# interprocedural optimization: inlined into the code that switches the environment, GCC moves a
# division past the switch back. So it is an object library of its own, never optimized across
# translation units even if the project enables it.
add_library(c99core_float_host OBJECT ConstFloatHost.c)
set_target_properties(c99core_float_host PROPERTIES INTERPROCEDURAL_OPTIMIZATION OFF)
target_compile_options(c99core_float_host PRIVATE
    -ffp-contract=off -fno-lto $<$<C_COMPILER_ID:GNU>:-frounding-math>)
target_sources(c99core PRIVATE $<TARGET_OBJECTS:c99core_float_host>)

# The templates are compiled on their own so that errors in them show up even before the
# generated files are regenerated, but they are not part of the library: only the template unit
# tests link their placeholder symbols.
add_library(template_check OBJECT
    vector.templ.c
    small_vector.templ.c
    HashTable.templ.c
)

# Only the StringRef hash uses external/hashmap; keep it out of the public headers.
set_source_files_properties(StringRefKey.c PROPERTIES INCLUDE_DIRECTORIES ${EXTERNAL_DIR}/hashmap)

# The include-search library: finding and reading the files named by #include, on top of
# c99core. c99core does not depend on it.
add_library(incsearch STATIC
    HostFileAccess.c
    IncludeDefaults.c
    IncludeSearch.c
)
target_link_libraries(incsearch PUBLIC c99core)

# Main executable links against the libraries
add_executable(subc
    subc.c DeploymentTarget.c DriverOptions.c MacosSdk.c PrintPreprocessed.c ResourceDir.c)
target_link_libraries(subc incsearch c99core)

# subc's own standard headers are copied to ../lib/subc/include relative to the directory of
# the executable, as in an installation. A new header must be added to this list, with its
# directory if it is in one.
set(SUBC_OWN_HEADERS
    float.h
    iso646.h
    stdalign.h
    stdarg.h
    stdatomic.h
    stdbool.h
    stddef.h
    stdnoreturn.h
    sys/cdefs.h
)
# The list, one name per line, for the script that copies the headers.
set(SUBC_OWN_HEADERS_LIST ${CMAKE_CURRENT_BINARY_DIR}/subc_own_headers.list)
string(JOIN "\n" SUBC_OWN_HEADERS_LINES ${SUBC_OWN_HEADERS})
file(CONFIGURE OUTPUT ${SUBC_OWN_HEADERS_LIST} CONTENT "${SUBC_OWN_HEADERS_LINES}\n")
# The copy runs on every build, so that a copy that was deleted or changed comes back; it
# writes only the headers whose contents differ, and removes every other file in the
# directory.
add_custom_target(subc_own_headers
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_DIR=${PROJECT_SOURCE_DIR}/lib/include
        -DDEST_DIR=$<TARGET_FILE_DIR:subc>/../lib/subc/include
        -DLIST_FILE=${SUBC_OWN_HEADERS_LIST}
        -P ${PROJECT_SOURCE_DIR}/cmake/SyncFiles.cmake
    COMMENT "Copying subc's own headers"
    VERBATIM
)
add_dependencies(subc subc_own_headers)

install(TARGETS subc RUNTIME DESTINATION bin)
foreach(header IN LISTS SUBC_OWN_HEADERS)
    get_filename_component(dir ${header} DIRECTORY)
    install(FILES ${PROJECT_SOURCE_DIR}/lib/include/${header}
        DESTINATION lib/subc/include/${dir})
endforeach()

# Template tool is now implemented in Python (utils/templ.py)
