# Create static library with all core modules
add_library(c99core STATIC
    Algo.c
    BufferZ.c
    BumpAlloc.c
    FixedSizePool.c
    GrowableBuffer.c
    FileReader.c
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
    PPBuffers.c
    PPExpr.c
    PPCond.c
    PPInclude.c
    PPPragma.c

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
    IncludeSearch.c
)
target_link_libraries(incsearch PUBLIC c99core)

# Main executable links against the libraries
add_executable(subc subc.c DriverOptions.c PrintPreprocessed.c)
target_link_libraries(subc incsearch c99core)

# Template tool is now implemented in Python (utils/templ.py)
