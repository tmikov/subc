# Test configuration for c99 project

# Add unit tests subdirectory
add_subdirectory(unit)

# Add template validation as a test
add_test(NAME template_validation
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target validate-templates
)

# FileCheck tests
if(EXISTS ${PROJECT_SOURCE_DIR}/tests/filecheck)
    # Find Python3
    find_package(Python3 REQUIRED COMPONENTS Interpreter)

    # Add test for all FileCheck tests
    add_test(
        NAME filecheck_all
        COMMAND ${Python3_EXECUTABLE}
                ${PROJECT_SOURCE_DIR}/utils/run-filecheck-tests.py
                --build-dir ${CMAKE_BINARY_DIR}
                --source-dir ${PROJECT_SOURCE_DIR}
                ${PROJECT_SOURCE_DIR}/tests/filecheck
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    )

    # Set timeout for the entire suite (5 minutes)
    set_tests_properties(filecheck_all PROPERTIES TIMEOUT 300)

    # Add separate test entries for major categories
    foreach(category diagnostics codegen)
        if(EXISTS ${PROJECT_SOURCE_DIR}/tests/filecheck/${category})
            add_test(
                NAME filecheck_${category}
                COMMAND ${Python3_EXECUTABLE}
                        ${PROJECT_SOURCE_DIR}/utils/run-filecheck-tests.py
                        --build-dir ${CMAKE_BINARY_DIR}
                        --source-dir ${PROJECT_SOURCE_DIR}
                        ${PROJECT_SOURCE_DIR}/tests/filecheck/${category}
                WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
            )
            set_tests_properties(filecheck_${category} PROPERTIES TIMEOUT 120)
        endif()
    endforeach()
endif()
