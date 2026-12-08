cmake_minimum_required(VERSION 3.27.7)
project(c99)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Enable all warnings for different compilers
if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra -Wno-unused-parameter)
  add_compile_options(-Werror)
endif()

set(EXTERNAL_DIR "${PROJECT_SOURCE_DIR}/external")

# Add cmake module path and include template validation functions
list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
include(TemplateValidation)

add_subdirectory(src)

# Create phony targets for template operations
add_custom_target(validate-templates
    COMMENT "Running all template validations"
)

add_custom_target(gen-templates
    COMMENT "Regenerating all template files"
)

# Add template validation dependencies using the convenience function
add_template_validation_dependency(validate-templates
    INPUT_FILE "src/vector.templ.h"
    OUTPUT_FILE "src/VoidVector.h"
    SUBSTITUTIONS "-DELEMENT_TYPE_DECL=" "-DVectorTempl=VoidVector" "-DELEMENT_TYPE=void *"
        "-DVECTOR_TEMPL=VOID_VECTOR"
    REGENERATION_TARGET gen-templates
)
add_template_validation_dependency(validate-templates
    INPUT_FILE "src/vector.templ.c"
    OUTPUT_FILE "src/VoidVector.c"
    SUBSTITUTIONS "-DELEMENT_TYPE_DECL=" "-DVectorTempl=VoidVector" "-DELEMENT_TYPE=void *" "-Dvector.templ.h=VoidVector.h"
    REGENERATION_TARGET gen-templates
)

add_template_validation_dependency(validate-templates
        INPUT_FILE "src/small_vector.templ.h"
        OUTPUT_FILE "src/StringRefVector.h"
        SUBSTITUTIONS
            "-DELEMENT_TYPE_DECL=#include \"StringRef.h\""
            "-DSmallVectorTempl=StringRefVector"
            "-DELEMENT_TYPE=StringRef"
            "-DSMALL_VECTOR_TEMPL=STRINGREF_VECTOR"
            "-Dsmall_vector.templ.h=StringRefVector.h"
        REGENERATION_TARGET gen-templates
)
add_template_validation_dependency(validate-templates
        INPUT_FILE "src/small_vector.templ.c"
        OUTPUT_FILE "src/StringRefVector.c"
        SUBSTITUTIONS
            "-DELEMENT_TYPE_DECL=#include \"StringRef.h\""
            "-DSmallVectorTempl=StringRefVector"
            "-DELEMENT_TYPE=StringRef"
            "-DSMALL_VECTOR_TEMPL=STRINGREF_VECTOR"
            "-Dsmall_vector.templ.h=StringRefVector.h"
        REGENERATION_TARGET gen-templates
)

add_template_validation_dependency(validate-templates
        INPUT_FILE "src/small_vector.templ.h"
        OUTPUT_FILE "src/SmallVoidVector.h"
        SUBSTITUTIONS
        "-DELEMENT_TYPE_DECL="
        "-DSmallVectorTempl=SmallVoidVector"
        "-DELEMENT_TYPE=void *"
        "-DSMALL_VECTOR_TEMPL=SMALL_VOID_VECTOR"
        "-Dsmall_vector.templ.h=SmallVoidVector.h"
        REGENERATION_TARGET gen-templates
)
add_template_validation_dependency(validate-templates
        INPUT_FILE "src/small_vector.templ.c"
        OUTPUT_FILE "src/SmallVoidVector.c"
        SUBSTITUTIONS
        "-DELEMENT_TYPE_DECL="
        "-DSmallVectorTempl=SmallVoidVector"
        "-DELEMENT_TYPE=void *"
        "-DSMALL_VECTOR_TEMPL=SMALL_VOID_VECTOR"
        "-Dsmall_vector.templ.h=SmallVoidVector.h"
        REGENERATION_TARGET gen-templates
)

add_template_validation_dependency(validate-templates
        INPUT_FILE "src/HashTable.templ.h"
        OUTPUT_FILE "src/UintptrVoidTable.h"
        SUBSTITUTIONS
            "-DHASHTABLE_TEMPL_SIMPLE_KEY=1"
            "-DHASHTABLE_TEMPL_SIMPLE_VALUE=1"
            "-DHASHTABLE_TEMPL=UINTPTR_VOID_TABLE"
            "-DHashTable.templ.h=UintptrVoidTable.h"
            "-DELEMENT_TYPE_DECL="
            "-DKEY_TYPE=uintptr_t"
            "-DVALUE_TYPE=void *"
            "-DHashTableTempl=UintptrVoidTable"
        #EXTRA_FLAGS "--no-line-directive"
        REGENERATION_TARGET gen-templates
)
add_template_validation_dependency(validate-templates
        INPUT_FILE "src/HashTable.templ.c"
        OUTPUT_FILE "src/UintptrVoidTable.c"
        SUBSTITUTIONS
            "-DHASHTABLE_TEMPL_SIMPLE_KEY=1"
            "-DHASHTABLE_TEMPL_SIMPLE_VALUE=1"
            "-DHASHTABLE_TEMPL=UINTPTR_VOID_TABLE"
            "-DHashTable.templ.h=UintptrVoidTable.h"
            "-DELEMENT_TYPE_DECL="
            "-DKEY_TYPE=uintptr_t"
            "-DVALUE_TYPE=void *"
            "-DHashTableTempl=UintptrVoidTable"
        #EXTRA_FLAGS "--no-line-directive"
        REGENERATION_TARGET gen-templates
)
add_template_validation_dependency(validate-templates
        INPUT_FILE "src/HashTable.templ.h"
        OUTPUT_FILE "src/StringRefVoidTable.h"
        SUBSTITUTIONS
        "-DHASHTABLE_TEMPL_SIMPLE_KEY=0"
        "-DHASHTABLE_TEMPL_SIMPLE_VALUE=1"
        "-DHASHTABLE_TEMPL=STRINGREF_VOID_TABLE"
        "-DHashTable.templ.h=StringRefVoidTable.h"
        "-DELEMENT_TYPE_DECL=#import <StringRefKey.templ.inc>"
        "-DKEY_TYPE=StringRef"
        "-DVALUE_TYPE=void *"
        "-DHashTableTempl=StringRefVoidTable"
        #EXTRA_FLAGS "--no-line-directive"
        REGENERATION_TARGET gen-templates
)
add_template_validation_dependency(validate-templates
        INPUT_FILE "src/HashTable.templ.c"
        OUTPUT_FILE "src/StringRefVoidTable.c"
        SUBSTITUTIONS
        "-DHASHTABLE_TEMPL_SIMPLE_KEY=0"
        "-DHASHTABLE_TEMPL_SIMPLE_VALUE=1"
        "-DHASHTABLE_TEMPL=STRINGREF_VOID_TABLE"
        "-DHashTable.templ.h=StringRefVoidTable.h"
        "-DELEMENT_TYPE_DECL="
        "-DKEY_TYPE=StringRef"
        "-DVALUE_TYPE=void *"
        "-DHashTableTempl=StringRefVoidTable"
        #EXTRA_FLAGS "--no-line-directive"
        REGENERATION_TARGET gen-templates
)

enable_testing()
add_subdirectory(tests)

# Create check target that runs validation + tests
add_custom_target(check
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target validate-templates
    COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}
    COMMAND ${CMAKE_CTEST_COMMAND}
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    COMMENT "Running template validation and tests"
)
