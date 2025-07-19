include_directories(${EXTERNAL_DIR}/hashmap)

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
    StringRefVector.c
    StringRefVoidTable.c
    StringTable.c
    Terminal.c
    TestSourceMgr.c
    UintptrVoidTable.c
    VarSizeFifo.c
    VarSizeVector.c
    VoidVector.c VoidVector.h
    SmallVoidVector.c SmallVoidVector.h
    xmalloc.c

    vector.templ.c
    small_vector.templ.c
    HashTable.templ.c
    StringRefVoidTable.c

    PPLex.c
    ParseHostInt.c
    ParseHostFloat.c
    ParseString.c
    PP.c PP.h

)

# Main executable links against the library
add_executable(subc subc.c)
target_link_libraries(subc c99core)

# SourceMgr demo executable
add_executable(sourcemgr_demo sourcemgr_demo.c)
target_link_libraries(sourcemgr_demo c99core)

# Template tool is now implemented in Python (utils/templ.py)
