# SyncDestination.cmake
# The check of the directory that SyncFiles.cmake empties of all that it does not know. It is in a
# file of its own, which defines one function and touches nothing, so that it can be tested with the
# paths that the script must never be run with.

# Set the variable result to the directory that path leads to, a path without symbolic links, "."
# and "..", some of whose last directories need not exist. It is a fatal error if path is not
# absolute, if it leads to a root of the file system, or if it or the directory has a backslash:
# the commands of CMake take it for a slash, and would work on another directory.
function(resolve_sync_destination path result)
    # if(IS_ABSOLUTE) would take a path that starts with "~".
    cmake_path(IS_ABSOLUTE path absolute)
    if(NOT absolute)
        message(FATAL_ERROR "SyncFiles.cmake: DEST_DIR is not an absolute path: '${path}'")
    endif()
    if(path MATCHES "\\\\")
        message(FATAL_ERROR "SyncFiles.cmake: DEST_DIR has a backslash: '${path}'")
    endif()
    cmake_path(GET path ROOT_PATH root)
    cmake_path(GET path RELATIVE_PART rest)
    # One component at a time, as the system does: the parent of a link is that of the directory it
    # leads to. file(REAL_PATH) of a path with ".." takes that of the link, unless the policy
    # CMP0152, which CMake 3.27 does not have, is NEW.
    set(dir "${root}")
    while(NOT rest STREQUAL "")
        string(REGEX MATCH "^([^/]*)/*(.*)$" matched "${rest}")
        set(name "${CMAKE_MATCH_1}")
        set(rest "${CMAKE_MATCH_2}")
        if(name STREQUAL "..")
            cmake_path(GET dir PARENT_PATH dir)
        elseif(NOT name STREQUAL ".")
            cmake_path(APPEND dir "${name}")
            # What does not exist, a link to it too, is its own path; CMake 4 warns if it is asked.
            # if(EXISTS) does not find a directory that cannot be read.
            if(EXISTS "${dir}" OR IS_DIRECTORY "${dir}")
                file(REAL_PATH "${dir}" dir)
            endif()
            if(dir MATCHES "\\\\")
                message(FATAL_ERROR
                    "SyncFiles.cmake: DEST_DIR leads to a name with a backslash: '${dir}'")
            endif()
        endif()
    endwhile()
    if(dir STREQUAL root)
        message(FATAL_ERROR "SyncFiles.cmake: DEST_DIR is a root of the file system: '${path}'")
    endif()
    set(${result} "${dir}" PARENT_SCOPE)
endfunction()
