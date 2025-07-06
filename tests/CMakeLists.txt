# Test configuration for c99 project

# Include the src directory for headers
include_directories(${CMAKE_SOURCE_DIR}/src)
# Include external directories
include_directories(${CMAKE_SOURCE_DIR}/external/hashmap)

# Consolidated test executable
add_executable(all_tests
    consolidated_tests.c
    test_algo.c
    test_bufferz.c
    test_bumpallocator.c
    test_file_reader.c
    test_growable_buffer.c
    test_hello.c
    test_parsehostfloat.c
    test_parsehostint.c
    test_parsestring.c
    test_small_vector.c
    test_sourcebuffer.c
    test_sourcemgr.c
    test_string_table.c
    test_stringbuffer.c
    test_stringref.c
    test_stringref_void_table.c
    test_terminal.c
    test_typed_ptr_vector.c
    test_uintptr_table.c
    test_varsizevector.c
    test_void_vector.c
    test_xmalloc.c
)
    target_link_libraries(all_tests c99core)

# Add test for running all tests
add_test(NAME all_tests COMMAND all_tests)

# Add individual test entries that use pattern matching
add_test(NAME bufferz COMMAND all_tests bufferz)
add_test(NAME stringref COMMAND all_tests stringref)
add_test(NAME growable_buffer COMMAND all_tests growable_buffer)
add_test(NAME file_reader COMMAND all_tests file_reader)
add_test(NAME sourcebuffer COMMAND all_tests sourcebuffer)
add_test(NAME sourcemgr COMMAND all_tests sourcemgr)
add_test(NAME xmalloc COMMAND all_tests xmalloc)
add_test(NAME uintptr_table COMMAND all_tests uintptr_table)
add_test(NAME stringbuffer COMMAND all_tests stringbuffer)
add_test(NAME void_vector COMMAND all_tests void_vector)
add_test(NAME varsizevector COMMAND all_tests varsizevector)
add_test(NAME typed_ptr_vector COMMAND all_tests typed_ptr_vector)
add_test(NAME algo COMMAND all_tests algo)
add_test(NAME bumpallocator COMMAND all_tests bumpallocator)
add_test(NAME terminal COMMAND all_tests terminal)
add_test(NAME string_table COMMAND all_tests string_table)
add_test(NAME stringref_void_table COMMAND all_tests stringref_void_table)
add_test(NAME parsestring COMMAND all_tests parsestring)
add_test(NAME parsehostfloat COMMAND all_tests parsehostfloat)
add_test(NAME parsehostint COMMAND all_tests parsehostint)
add_test(NAME small_vector COMMAND all_tests small_vector)
add_test(NAME hello COMMAND all_tests hello)
# Add template validation as a test
add_test(NAME template_validation
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target validate-templates
)

# FileCheck tests
if(EXISTS ${CMAKE_SOURCE_DIR}/tests/filecheck)
    # Find Python3
    find_package(Python3 REQUIRED COMPONENTS Interpreter)

    # Add test for all FileCheck tests
    add_test(
        NAME filecheck_all
        COMMAND ${Python3_EXECUTABLE}
                ${CMAKE_SOURCE_DIR}/utils/run-filecheck-tests.py
                --build-dir ${CMAKE_BINARY_DIR}
                --source-dir ${CMAKE_SOURCE_DIR}
                ${CMAKE_SOURCE_DIR}/tests/filecheck
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

    # Set timeout for the entire suite (5 minutes)
    set_tests_properties(filecheck_all PROPERTIES TIMEOUT 300)

    # Add separate test entries for major categories
    foreach(category diagnostics codegen)
        if(EXISTS ${CMAKE_SOURCE_DIR}/tests/filecheck/${category})
            add_test(
                NAME filecheck_${category}
                COMMAND ${Python3_EXECUTABLE}
                        ${CMAKE_SOURCE_DIR}/utils/run-filecheck-tests.py
                        --build-dir ${CMAKE_BINARY_DIR}
                        --source-dir ${CMAKE_SOURCE_DIR}
                        ${CMAKE_SOURCE_DIR}/tests/filecheck/${category}
                WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        )
            set_tests_properties(filecheck_${category} PROPERTIES TIMEOUT 120)
        endif()
    endforeach()
endif()
