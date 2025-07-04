# Test configuration for c99 project

# Include the src directory for headers
include_directories(${CMAKE_SOURCE_DIR}/src)
# Include external directories
include_directories(${CMAKE_SOURCE_DIR}/external/hashmap)

# BufferZ test executable
add_executable(test_bufferz test_bufferz.c)
target_link_libraries(test_bufferz c99core)
add_test(NAME bufferz COMMAND test_bufferz)

# BumpAlloc test executable
add_executable(test_bumpallocator test_bumpallocator.c)
target_link_libraries(test_bumpallocator c99core)
add_test(NAME bumpallocator COMMAND test_bumpallocator)

# File reader test executable
add_executable(test_file_reader test_file_reader.c)
target_link_libraries(test_file_reader c99core)
add_test(NAME file_reader COMMAND test_file_reader)

# GrowableBuffer test executable
add_executable(test_growable_buffer test_growable_buffer.c)
target_link_libraries(test_growable_buffer c99core)
add_test(NAME growable_buffer COMMAND test_growable_buffer)

# xmalloc test executable
add_executable(test_xmalloc test_xmalloc.c)
target_link_libraries(test_xmalloc c99core)
add_test(NAME xmalloc COMMAND test_xmalloc)

# UintptrVoidTable test executable
add_executable(test_uintptr_table test_uintptr_table.c)
target_link_libraries(test_uintptr_table c99core)
add_test(NAME uintptr_table COMMAND test_uintptr_table)

# StringBuffer test executable
add_executable(test_stringbuffer test_stringbuffer.c)
target_link_libraries(test_stringbuffer c99core)
add_test(NAME stringbuffer COMMAND test_stringbuffer)

# StringRef test executable
add_executable(test_stringref test_stringref.c)
target_link_libraries(test_stringref c99core)
add_test(NAME stringref COMMAND test_stringref)

# VoidVector test executable
add_executable(test_void_vector test_void_vector.c)
target_link_libraries(test_void_vector c99core)
add_test(NAME void_vector COMMAND test_void_vector)

# VarSizeVector test executable
add_executable(test_varsizevector test_varsizevector.c)
target_link_libraries(test_varsizevector c99core)
add_test(NAME varsizevector COMMAND test_varsizevector)

# TypedPtrVector test executable
add_executable(test_typed_ptr_vector test_typed_ptr_vector.c)
target_link_libraries(test_typed_ptr_vector c99core)
add_test(NAME typed_ptr_vector COMMAND test_typed_ptr_vector)

# StringRefVoidTable test executable
add_executable(test_stringref_void_table test_stringref_void_table.c)
target_link_libraries(test_stringref_void_table c99core)
add_test(NAME stringref_void_table COMMAND test_stringref_void_table)

# StringTable test executable
add_executable(test_string_table test_string_table.c)
target_link_libraries(test_string_table c99core)
add_test(NAME string_table COMMAND test_string_table)

# Terminal test executable
add_executable(test_terminal test_terminal.c)
target_link_libraries(test_terminal c99core)
add_test(NAME terminal COMMAND test_terminal)

# Algo test executable
add_executable(test_algo test_algo.c)
target_link_libraries(test_algo c99core)
add_test(NAME algo COMMAND test_algo)

# SourceBuffer test executable
add_executable(test_sourcebuffer test_sourcebuffer.c)
target_link_libraries(test_sourcebuffer c99core)
add_test(NAME sourcebuffer COMMAND test_sourcebuffer)

# SourceMgr test executable
add_executable(test_sourcemgr test_sourcemgr.c)
target_link_libraries(test_sourcemgr c99core)
add_test(NAME sourcemgr COMMAND test_sourcemgr)

# ParseString test executable
add_executable(test_parsestring test_parsestring.c)
target_link_libraries(test_parsestring c99core)
add_test(NAME parsestring COMMAND test_parsestring)

# ParseHostFloat test executable
add_executable(test_parsehostfloat test_parsehostfloat.c)
target_link_libraries(test_parsehostfloat c99core)
add_test(NAME parsehostfloat COMMAND test_parsehostfloat)

# ParseHostInt test executable
add_executable(test_parsehostint test_parsehostint.c)
target_link_libraries(test_parsehostint c99core)
add_test(NAME parsehostint COMMAND test_parsehostint)

# Add template validation as a test
add_test(NAME template_validation 
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target validate-templates
)

# Add more tests here as needed
# add_executable(test_name test_name.c)
# target_link_libraries(test_name c99core)
# add_test(NAME test_name COMMAND test_name)