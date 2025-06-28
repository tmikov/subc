include_directories(${EXTERNAL_DIR}/md5-c)

# Create static library with all core modules
add_library(c99core STATIC
    BufferZ.c
    GrowableBuffer.c
    FileReader.c
    StringBuffer.c
    StringRef.c
    UintptrTable.c
    VoidVector.c
    xmalloc.c
    ${EXTERNAL_DIR}/md5-c/md5-c/md5.c
)

add_library(templDummy STATIC vector.templ.c vector.templ.h)

# Main executable links against the library
add_executable(c99 c99.c)
target_link_libraries(c99 c99core)

# Template tool executable
add_executable(templ templ.c)
target_link_libraries(templ c99core)
