# TemplateValidation.cmake
# CMake module for validating template files using the templ tool

# Function to validate a template file against its generated output
# This creates a custom target that runs `templ --check` every time it's built
# Note: With #import directives, we cannot cache validation results as imported files may change
#
# Parameters:
#   INPUT_FILE - Path to the template file (.templ)
#   OUTPUT_FILE - Path to the generated file to validate
#   SUBSTITUTIONS - List of substitution arguments (e.g., "-DNAME=VALUE")
#   EXTRA_FLAGS - Optional list of additional flags to pass to templ (e.g., "--no-line-directive")
#   TARGET_NAME - Optional custom name for the validation target
#
# Example:
#   validate_template_file(
#     INPUT_FILE "${PROJECT_SOURCE_DIR}/src/vector.templ.h"
#     OUTPUT_FILE "${PROJECT_SOURCE_DIR}/src/VoidVector.h"
#     SUBSTITUTIONS "-DELEMENT_TYPE=void*" "-DVoidVector=VoidVector"
#     TARGET_NAME validate_void_vector
#   )
#   add_dependencies(my_target ${TARGET_NAME})

function(validate_template_file)
    # Parse arguments
    set(options "")
    set(oneValueArgs INPUT_FILE OUTPUT_FILE TARGET_NAME)
    set(multiValueArgs SUBSTITUTIONS EXTRA_FLAGS)

    cmake_parse_arguments(VALIDATE_TEMPL "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    # Validate required arguments
    if(NOT VALIDATE_TEMPL_INPUT_FILE)
        message(FATAL_ERROR "validate_template_file: INPUT_FILE is required")
    endif()

    if(NOT VALIDATE_TEMPL_OUTPUT_FILE)
        message(FATAL_ERROR "validate_template_file: OUTPUT_FILE is required")
    endif()

    # Convert relative paths to absolute paths
    if(NOT IS_ABSOLUTE "${VALIDATE_TEMPL_INPUT_FILE}")
        set(VALIDATE_TEMPL_INPUT_FILE "${CMAKE_CURRENT_SOURCE_DIR}/${VALIDATE_TEMPL_INPUT_FILE}")
    endif()

    if(NOT IS_ABSOLUTE "${VALIDATE_TEMPL_OUTPUT_FILE}")
        set(VALIDATE_TEMPL_OUTPUT_FILE "${CMAKE_CURRENT_SOURCE_DIR}/${VALIDATE_TEMPL_OUTPUT_FILE}")
    endif()

    # Generate target name if not provided
    if(NOT VALIDATE_TEMPL_TARGET_NAME)
        # Create target name from output file name (including extension) to ensure uniqueness
        get_filename_component(OUTPUT_NAME "${VALIDATE_TEMPL_OUTPUT_FILE}" NAME)
        set(VALIDATE_TEMPL_TARGET_NAME "${OUTPUT_NAME}-target")
    endif()

    # Get the directory of the output file
    get_filename_component(OUTPUT_DIR "${VALIDATE_TEMPL_OUTPUT_FILE}" DIRECTORY)

    # Make input file path relative to output directory
    file(RELATIVE_PATH INPUT_FILE_REL "${OUTPUT_DIR}" "${VALIDATE_TEMPL_INPUT_FILE}")

    # Get just the filename for the output file (since we're running from its directory)
    get_filename_component(OUTPUT_FILE_NAME "${VALIDATE_TEMPL_OUTPUT_FILE}" NAME)

    # Build the templ command using Python script
    set(TEMPL_COMMAND
        ${CMAKE_COMMAND} -E env python3 "${PROJECT_SOURCE_DIR}/utils/templ.py"
        --check
        -v
        ${VALIDATE_TEMPL_EXTRA_FLAGS}
        ${VALIDATE_TEMPL_SUBSTITUTIONS}
        "${INPUT_FILE_REL}"
        "${OUTPUT_FILE_NAME}"
    )

    # Create custom target that always runs validation
    # Note: We use ALL to ensure it runs with default build, but this is optional
    add_custom_target(${VALIDATE_TEMPL_TARGET_NAME}
        COMMAND ${TEMPL_COMMAND}
        WORKING_DIRECTORY "${OUTPUT_DIR}"
        COMMENT "Validating template ${OUTPUT_FILE_NAME}"
        VERBATIM
    )

    # Set output variable for the caller
    set(VALIDATION_TARGET "${VALIDATE_TEMPL_TARGET_NAME}" PARENT_SCOPE)

endfunction()

# Convenience function to add template validation as a dependency to an existing target
# Also creates regeneration targets for the template
# Note: Validation will run every time the dependent target is built
#
# Parameters:
#   TARGET - The target to add the validation dependency to
#   INPUT_FILE - Path to the template file (.templ)
#   OUTPUT_FILE - Path to the generated file to validate
#   SUBSTITUTIONS - List of substitution arguments (e.g., "-DNAME=VALUE")
#   EXTRA_FLAGS - Optional list of additional flags to pass to templ (e.g., "--no-line-directive")
#   REGENERATION_TARGET - The shared regeneration target to add individual regeneration to
#
# Example:
#   add_template_validation_dependency(my_library
#     INPUT_FILE "src/vector.templ.h"
#     OUTPUT_FILE "src/VoidVector.h"
#     SUBSTITUTIONS "-DELEMENT_TYPE=void*" "-DVoidVector=VoidVector"
#     REGENERATION_TARGET regenerate-templates
#   )

function(add_template_validation_dependency TARGET)
    # Parse arguments
    set(options "")
    set(oneValueArgs INPUT_FILE OUTPUT_FILE REGENERATION_TARGET)
    set(multiValueArgs SUBSTITUTIONS EXTRA_FLAGS)

    cmake_parse_arguments(ADD_VALIDATION "${options}" "${oneValueArgs}" "${multiValueArgs}" ${ARGN})

    # Validate required arguments
    if(NOT ADD_VALIDATION_REGENERATION_TARGET)
        message(FATAL_ERROR "add_template_validation_dependency: REGENERATION_TARGET is required")
    endif()

    # Call validate_template_file
    validate_template_file(
        INPUT_FILE "${ADD_VALIDATION_INPUT_FILE}"
        OUTPUT_FILE "${ADD_VALIDATION_OUTPUT_FILE}"
        SUBSTITUTIONS ${ADD_VALIDATION_SUBSTITUTIONS}
        EXTRA_FLAGS ${ADD_VALIDATION_EXTRA_FLAGS}
    )

    # Add validation dependency to the target
    add_dependencies(${TARGET} ${VALIDATION_TARGET})

    # Create regeneration target for this template
    # Get the directory of the output file
    get_filename_component(OUTPUT_DIR "${ADD_VALIDATION_OUTPUT_FILE}" DIRECTORY)
    if(NOT IS_ABSOLUTE "${OUTPUT_DIR}")
        set(OUTPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/${OUTPUT_DIR}")
    endif()

    # Make input file path relative to output directory
    if(NOT IS_ABSOLUTE "${ADD_VALIDATION_INPUT_FILE}")
        set(INPUT_FILE_ABS "${CMAKE_CURRENT_SOURCE_DIR}/${ADD_VALIDATION_INPUT_FILE}")
    else()
        set(INPUT_FILE_ABS "${ADD_VALIDATION_INPUT_FILE}")
    endif()
    file(RELATIVE_PATH INPUT_FILE_REL "${OUTPUT_DIR}" "${INPUT_FILE_ABS}")

    # Get just the filename for the output file (since we're running from its directory)
    get_filename_component(OUTPUT_FILE_NAME "${ADD_VALIDATION_OUTPUT_FILE}" NAME)

    # Create regeneration target name
    set(REGENERATION_TARGET_NAME "regenerate-${OUTPUT_FILE_NAME}")

    # Build the regeneration command (without --check flag) using Python script
    set(REGEN_COMMAND
        ${CMAKE_COMMAND} -E env python3 "${PROJECT_SOURCE_DIR}/utils/templ.py"
        ${ADD_VALIDATION_EXTRA_FLAGS}
        ${ADD_VALIDATION_SUBSTITUTIONS}
        "${INPUT_FILE_REL}"
        "${OUTPUT_FILE_NAME}"
    )

    # Create individual regeneration target
    add_custom_target(${REGENERATION_TARGET_NAME}
        COMMAND ${REGEN_COMMAND}
        WORKING_DIRECTORY "${OUTPUT_DIR}"
        DEPENDS "${PROJECT_SOURCE_DIR}/utils/templ.py"
        COMMENT "Regenerating ${OUTPUT_FILE_NAME}"
        VERBATIM
    )

    # Add this regeneration target to the shared regeneration target
    add_dependencies(${ADD_VALIDATION_REGENERATION_TARGET} ${REGENERATION_TARGET_NAME})

endfunction()
