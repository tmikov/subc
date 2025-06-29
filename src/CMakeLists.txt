# Create static library with all core modules
add_library(c99core STATIC
    BufferZ.c
    BumpAlloc.c
    GrowableBuffer.c
    FileReader.c
    StringBuffer.c
    StringRef.c
    UintptrVoidTable.c
    VoidVector.c
    xmalloc.c
)

add_library(templDummy STATIC
        vector.templ.c vector.templ.h
        UintptrTable.templ.c UintptrTable.templ.h
)

# Main executable links against the library
add_executable(c99 c99.c)
target_link_libraries(c99 c99core)

# Template tool is now implemented in Python (templ.py)
