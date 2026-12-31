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
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)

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

    # Set timeout for the entire suite (15 minutes), far above that of one test
    set_tests_properties(filecheck_all PROPERTIES TIMEOUT 900)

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

# The tests of utils/run-filecheck-tests.py, on tests of their own
if(EXISTS ${PROJECT_SOURCE_DIR}/tests/runner/test_filecheck_runner.py)
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    add_test(
        NAME filecheck_runner_script
        COMMAND ${Python3_EXECUTABLE} -B
                ${PROJECT_SOURCE_DIR}/tests/runner/test_filecheck_runner.py
    )
    set_tests_properties(filecheck_runner_script PROPERTIES TIMEOUT 300)
endif()

# The tests of utils/sweep-system-headers.py, with fake compilers
if(EXISTS ${PROJECT_SOURCE_DIR}/tests/sweep/test_sweep.py)
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    add_test(
        NAME sweep_script
        COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/tests/sweep/test_sweep.py
    )
    set_tests_properties(sweep_script PROPERTIES TIMEOUT 300)
endif()

# The tests of the --parse mode of utils/sweep-system-headers.py, with fake compilers
if(EXISTS ${PROJECT_SOURCE_DIR}/tests/sweep/test_sweep_parse.py)
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    add_test(
        NAME sweep_parse_script
        COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/tests/sweep/test_sweep_parse.py
    )
    set_tests_properties(sweep_parse_script PROPERTIES TIMEOUT 600)
endif()

# The tests of what that mode wants from subc's output
if(EXISTS ${PROJECT_SOURCE_DIR}/tests/sweep/test_sweep_inventory.py)
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    add_test(
        NAME sweep_inventory_script
        COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/tests/sweep/test_sweep_inventory.py
    )
    set_tests_properties(sweep_inventory_script PROPERTIES TIMEOUT 600)
endif()

# The tests of utils/measure-layout.py, with a fake compiler
if(EXISTS ${PROJECT_SOURCE_DIR}/tests/measure/test_measure.py)
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    add_test(
        NAME measure_script
        COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/tests/measure/test_measure.py
    )
    set_tests_properties(measure_script PROPERTIES TIMEOUT 300)
endif()

# The measured layout fixtures through subc's parser: `_Static_assert`s on the size and alignment
# of each fixture's types, on each target
if(EXISTS ${PROJECT_SOURCE_DIR}/tests/layout/check_parser_layouts.py)
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    add_test(
        NAME layout_fixtures_parsed
        COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/tests/layout/check_parser_layouts.py
                --subc $<TARGET_FILE:subc>
    )
    set_tests_properties(layout_fixtures_parsed PROPERTIES TIMEOUT 300)
endif()

# subc's layout assertions of the layout fixtures and of the FileCheck tests' inputs, compiled
# by the reference compilers of each target the host has (GCC and Clang on Linux, Clang on a
# Mac), chosen by what they are
if(EXISTS ${PROJECT_SOURCE_DIR}/tests/layout/check_layout_assertions.py
        AND ((CMAKE_SYSTEM_NAME STREQUAL "Linux"
                AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|aarch64)$")
            OR CMAKE_SYSTEM_NAME STREQUAL "Darwin"))
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    add_test(
        NAME layout_assertions_compiled
        COMMAND ${Python3_EXECUTABLE} -B
                ${PROJECT_SOURCE_DIR}/tests/layout/check_layout_assertions.py
                --subc $<TARGET_FILE:subc>
    )
    set_tests_properties(layout_assertions_compiled PROPERTIES TIMEOUT 600)
endif()

# The tests of tests/layout/check_layout_assertions.py, with fake compilers and a fake subc
if(EXISTS ${PROJECT_SOURCE_DIR}/tests/layout/test_check_layout_assertions.py)
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    add_test(
        NAME layout_assertions_script
        COMMAND ${Python3_EXECUTABLE} -B
                ${PROJECT_SOURCE_DIR}/tests/layout/test_check_layout_assertions.py
    )
    set_tests_properties(layout_assertions_script PROPERTIES TIMEOUT 300)
endif()

# The tests of utils/measure-consteval.py, with a fake compiler
if(EXISTS ${PROJECT_SOURCE_DIR}/tests/measure/test_measure_consteval.py)
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    add_test(
        NAME measure_consteval_script
        COMMAND ${Python3_EXECUTABLE} -B
                ${PROJECT_SOURCE_DIR}/tests/measure/test_measure_consteval.py
    )
    set_tests_properties(measure_consteval_script PROPERTIES TIMEOUT 300)
endif()

# The tests of utils/compare-trees.py, with a fake Clang and a fake subc that write captured trees
if(EXISTS ${PROJECT_SOURCE_DIR}/tests/trees/test_compare_trees.py)
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    add_test(
        NAME compare_trees_script
        COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/tests/trees/test_compare_trees.py
    )
    set_tests_properties(compare_trees_script PROPERTIES TIMEOUT 900)
endif()

# The trees that subc makes of the inputs of tests/trees/inputs.txt, compared with Clang's, and
# whether those have each kind of node. They are for each version of Clang among these whose
# differences from subc are known, and are skipped without one. On a Mac that is Apple's, `cc`, for
# the two targets of macOS: of what is recorded only the lines of the compilers and targets that run
# are judged, and one without a line fails. On Linux subc gets an SDK for these targets that is
# there, though the inputs include nothing.
if(EXISTS ${PROJECT_SOURCE_DIR}/tests/trees/inputs.txt)
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    if(APPLE)
        set(TREES_CC --cc cc)
        set(TREES_TARGETS "")
        set(TREES_ENVIRONMENT "")
    else()
        set(TREES_CC --cc clang-18 --cc clang --cc clang-23)
        set(TREES_TARGETS --target x86_64-linux-gnu --target aarch64-linux-gnu)
        set(TREES_ENVIRONMENT SDKROOT=${PROJECT_SOURCE_DIR}/tests/filecheck/Inputs/macos-bare-sdk)
    endif()
    list(APPEND TREES_TARGETS --target arm64-apple-macos --target x86_64-apple-macos)
    add_test(
        NAME trees_inputs
        COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/utils/compare-trees.py
                --subc $<TARGET_FILE:subc> ${TREES_CC} --every-cc ${TREES_TARGETS} -j 4
                --list ${PROJECT_SOURCE_DIR}/tests/trees/inputs.txt
                --expected ${PROJECT_SOURCE_DIR}/tests/trees/expected.txt
    )
    set_tests_properties(trees_inputs PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 600 PROCESSORS 4
                         ENVIRONMENT "${TREES_ENVIRONMENT}")
    add_test(
        NAME trees_kinds
        COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/tests/trees/test_tree_kinds.py
                --subc $<TARGET_FILE:subc>
    )
    set_tests_properties(trees_kinds PROPERTIES TIMEOUT 300)
endif()

# subc's own headers compiled by the compiler that builds subc, which must agree with them on
# every type and value. Only where that compiler is GCC or Clang on a target subc describes.
if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$" AND CMAKE_SYSTEM_NAME STREQUAL "Linux"
        AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|aarch64)$")
    add_test(
        NAME own_headers_compile
        COMMAND ${CMAKE_C_COMPILER} -std=c11 -fsyntax-only -nostdinc
                -isystem ${PROJECT_SOURCE_DIR}/lib/include
                ${PROJECT_SOURCE_DIR}/tests/headers/probe.c
    )
elseif(CMAKE_C_COMPILER_ID MATCHES "^(AppleClang|Clang)$" AND CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    # Clang checks the syntax for either architecture on any Mac.
    foreach(arch arm64 x86_64)
        add_test(
            NAME own_headers_compile_${arch}
            COMMAND ${CMAKE_C_COMPILER} -arch ${arch} -std=c11 -fsyntax-only -nostdinc
                    -isystem ${PROJECT_SOURCE_DIR}/lib/include
                    ${PROJECT_SOURCE_DIR}/tests/headers/probe.c
        )
    endforeach()
endif()

# subc's sys/cdefs.h, which includes the C library's, on the headers of the host: the attributes in
# them and after them are there, for subc and for the compiler that builds it. On Linux the compiler
# is told not to say what it is, so that glibc defines __attribute__ as nothing.
add_test(
    NAME own_cdefs_parse
    COMMAND subc -fsyntax-only ${PROJECT_SOURCE_DIR}/tests/headers/probe_cdefs.c
)
# An attribute that is lost there may be no more than a warning.
set_tests_properties(own_cdefs_parse PROPERTIES FAIL_REGULAR_EXPRESSION ".")
if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang)$" AND CMAKE_SYSTEM_NAME STREQUAL "Linux"
        AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|aarch64)$")
    add_test(
        NAME own_cdefs_compile
        COMMAND ${CMAKE_C_COMPILER} -std=c11 -fsyntax-only -Wall -Wextra -Werror
                -U__GNUC__ -U__clang__ -isystem ${PROJECT_SOURCE_DIR}/lib/include
                ${PROJECT_SOURCE_DIR}/tests/headers/probe_cdefs.c
    )
elseif(CMAKE_C_COMPILER_ID MATCHES "^(AppleClang|Clang)$" AND CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    foreach(arch arm64 x86_64)
        add_test(
            NAME own_cdefs_compile_${arch}
            COMMAND /usr/bin/cc -arch ${arch} -std=c11 -fsyntax-only -Wall -Wextra -Werror
                    -isystem ${PROJECT_SOURCE_DIR}/lib/include
                    ${PROJECT_SOURCE_DIR}/tests/headers/probe_cdefs.c
        )
    endforeach()
endif()

# The copies of subc's own headers: how the build makes them, and an installation
find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
add_test(
    NAME own_headers_copied
    COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/tests/headers/test_header_copies.py
            --cmake ${CMAKE_COMMAND} --source ${PROJECT_SOURCE_DIR} --build ${CMAKE_BINARY_DIR}
            --config $<CONFIG>
)
set_tests_properties(own_headers_copied PROPERTIES TIMEOUT 300)

# subc's stdatomic.h, which needs the builtins of Clang: the text `subc -E` makes of
# tests/headers/probe_atomic.c compiled by the host's Clang, `clang` on Linux, if there is one, and
# `cc` on a Mac.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|aarch64)$")
    find_program(SUBC_HOST_CLANG clang)
    if(SUBC_HOST_CLANG)
        find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
        add_test(
            NAME own_stdatomic_compiled
            COMMAND ${Python3_EXECUTABLE} -B
                    ${PROJECT_SOURCE_DIR}/tests/headers/check_probe_atomic.py
                    --subc $<TARGET_FILE:subc> --cc ${SUBC_HOST_CLANG}
        )
    endif()
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    foreach(arch arm64 x86_64)
        add_test(
            NAME own_stdatomic_compiled_${arch}
            COMMAND ${Python3_EXECUTABLE} -B
                    ${PROJECT_SOURCE_DIR}/tests/headers/check_probe_atomic.py
                    --subc $<TARGET_FILE:subc> --target ${arch}-apple-macos --cc "cc -arch ${arch}"
        )
    endforeach()
endif()

# subc's own sources through its parser, with the directories the build searches for them
if(EXISTS ${PROJECT_SOURCE_DIR}/tests/own_sources.py)
    find_package(Python3 3.8 REQUIRED COMPONENTS Interpreter)
    # The headers of the macOS SDK have `asm` in inline functions for x86-64
    # (libkern/i386/_OSByteOrder.h), and those for arm64 have none.
    include(CheckCSourceCompiles)
    check_c_source_compiles(
        "#if !defined __APPLE__ || !defined __x86_64__
         #error
         #endif
         int main(void) { return 0; }"
        SUBC_HOST_IS_MACOS_X86_64
    )
    set(OWN_SOURCES_KNOWN "")
    if(SUBC_HOST_IS_MACOS_X86_64)
        set(OWN_SOURCES_KNOWN --unsupported-outside ${PROJECT_SOURCE_DIR})
    endif()
    add_test(
        NAME own_sources_parse
        COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/tests/own_sources.py
                --subc $<TARGET_FILE:subc> --dir ${PROJECT_SOURCE_DIR}/src
                -I ${EXTERNAL_DIR}/hashmap ${OWN_SOURCES_KNOWN}
    )
    set_tests_properties(own_sources_parse PROPERTIES TIMEOUT 300)

    # The trees that subc makes of its own sources, compared with those of the first Clang of
    # trees_inputs that is known; what is in the host's headers is not judged. Not on x86-64 macOS:
    # a file with an error has no trees, and there each has one, the `asm` in those headers.
    if(NOT SUBC_HOST_IS_MACOS_X86_64)
        add_test(
            NAME trees_own_sources
            COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/utils/compare-trees.py
                    --subc $<TARGET_FILE:subc> ${TREES_CC} -I ${EXTERNAL_DIR}/hashmap -j 4
                    --own ${PROJECT_SOURCE_DIR}/src
                    --floor ${PROJECT_SOURCE_DIR}/tests/trees/own.txt
                    --exclude "${PROJECT_SOURCE_DIR}/src/*.templ.c" "${PROJECT_SOURCE_DIR}/src/*.c"
        )
        set_tests_properties(trees_own_sources PROPERTIES SKIP_RETURN_CODE 77 TIMEOUT 600
                             PROCESSORS 4)
    endif()

    # The tests of that script, with a fake subc
    add_test(
        NAME own_sources_script
        COMMAND ${Python3_EXECUTABLE} -B ${PROJECT_SOURCE_DIR}/tests/test_own_sources.py
    )
    set_tests_properties(own_sources_script PROPERTIES TIMEOUT 300)
endif()
