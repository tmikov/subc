# Create static library with all core modules
add_library(c99core STATIC
    bufferz.c
    growable_buffer.c
    file_reader.c
    uintptr_table.c
    void_vector.c
    xmalloc.c)

# Main executable links against the library
add_executable(c99 c99.c)
target_link_libraries(c99 c99core)

# Template tool executable
add_executable(templ templ.c)
target_link_libraries(templ c99core)
