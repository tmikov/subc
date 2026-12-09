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
    StringBuffer.c
    StringRef.c
    StringRefKey.c
    StringRefVector.c
    StringRefVoidTable.c
    StringTable.c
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
    PPExpand.c

)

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

# Main executable links against the library
add_executable(subc subc.c)
target_link_libraries(subc c99core)

# Template tool is now implemented in Python (utils/templ.py)
