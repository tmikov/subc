include_directories(${EXTERNAL_DIR}/hashmap)

# Create static library with all core modules
add_library(c99core STATIC
    Algo.c
    BufferZ.c
    BumpAlloc.c
    GrowableBuffer.c
    FileReader.c
    SourceBuffer.c
    SourceMgr.c
    StringBuffer.c
    StringRef.c
    StringRefVector.c
    StringRefVoidTable.c
    StringTable.c
    Terminal.c
    TestSourceMgr.c
    UintptrVoidTable.c
    VarSizeVector.c
    VoidVector.c VoidVector.h
    SmallVoidVector.c SmallVoidVector.h
    xmalloc.c

    vector.templ.c vector.templ.h
    small_vector.templ.c small_vector.templ.h
    HashTable.templ.c HashTable.templ.h
    StringRefVoidTable.c StringRefVoidTable.h

    PPLex.c PPLex.h
    ParseHostInt.c ParseHostInt.h
    ParseHostFloat.c ParseHostFloat.h
    ParseString.c ParseString.h
    PP.c PP.h

)

# Main executable links against the library
add_executable(c99 c99.c)
target_link_libraries(c99 c99core)

# SourceMgr demo executable
add_executable(sourcemgr_demo sourcemgr_demo.c)
target_link_libraries(sourcemgr_demo c99core)

# Template tool is now implemented in Python (templ.py)
