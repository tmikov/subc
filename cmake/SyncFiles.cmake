# SyncFiles.cmake
# A script, run with `cmake -P`, that makes a directory hold exactly a list of files copied from
# another directory:
#
#   cmake -DSOURCE_DIR=<dir> -DDEST_DIR=<dir> -DLIST_FILE=<file> -P SyncFiles.cmake
#
# LIST_FILE names the files, one per line, relative to SOURCE_DIR; a name may have directories in
# front, which the copy keeps. A listed file is copied to DEST_DIR only if it is missing there or
# its contents differ, so that when everything is in place nothing is written and nothing that
# depends on the copies is rebuilt. Everything else in DEST_DIR is removed, directories without a
# listed file too. DEST_DIR is created if needed. Nothing is touched unless DEST_DIR is an absolute
# path that leads to another directory than a root of the file system, and every listed file exists
# and its name is a relative path without ".." and backslashes. It is an error too if DEST_DIR has a
# file whose name CMake takes for a path, as one with a backslash: another one would be removed.

cmake_minimum_required(VERSION 3.27.7)

foreach(var SOURCE_DIR DEST_DIR LIST_FILE)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "SyncFiles.cmake: ${var} is not set")
    endif()
endforeach()
# The removal below starts at the directory that has been checked, not at another path to it.
include("${CMAKE_CURRENT_LIST_DIR}/SyncDestination.cmake")
resolve_sync_destination("${DEST_DIR}" dest)

file(STRINGS "${LIST_FILE}" names)
foreach(name IN LISTS names)
    # Such a name would lead out of the directory.
    if(IS_ABSOLUTE "${name}" OR name MATCHES "(^|/)\\.\\.(/|$)|\\\\")
        message(FATAL_ERROR "SyncFiles.cmake: '${name}' is absolute or has a '..' or a backslash")
    endif()
    if(NOT EXISTS "${SOURCE_DIR}/${name}" OR IS_DIRECTORY "${SOURCE_DIR}/${name}")
        message(FATAL_ERROR "SyncFiles.cmake: ${SOURCE_DIR}/${name} is not a file")
    endif()
endforeach()

# The directories of the listed files, relative to ${dest}.
set(dirs)
foreach(name IN LISTS names)
    get_filename_component(dir "${name}" DIRECTORY)
    while(NOT dir STREQUAL "")
        list(APPEND dirs "${dir}")
        get_filename_component(dir "${dir}" DIRECTORY)
    endwhile()
endforeach()

# Append to the global property OTHERS the names, relative to ${dest}, of what is not listed in its
# directory ${prefix}, which is "" or ends with a "/". A symbolic link is never one of the
# directories.
function(find_others prefix)
    # In a pattern a "[", "*" or "?" of the path itself is written as a set of one character: the
    # pattern would match in other directories.
    string(REGEX REPLACE "([[*?])" "[\\1]" pattern "${dest}/${prefix}")
    # Hidden names are matched by their own pattern; CMake never returns "." or "..".
    file(GLOB present RELATIVE "${dest}" LIST_DIRECTORIES true "${pattern}*" "${pattern}.*")
    # A backslash in a name is a slash here, and a ";" ends one, so that "x;.." has a "..".
    foreach(name IN LISTS present)
        string(REGEX MATCH "[^/]*$" last "${name}")
        if(NOT name STREQUAL "${prefix}${last}" OR last MATCHES "^\\.?\\.?$|\\\\")
            message(FATAL_ERROR "SyncFiles.cmake: '${name}' is not a name in ${dest}/${prefix}")
        endif()
    endforeach()
    foreach(name IN LISTS present)
        set(path "${dest}/${name}")
        if(IS_DIRECTORY "${path}" AND NOT IS_SYMLINK "${path}")
            if(name IN_LIST dirs)
                find_others("${name}/")
                continue()
            endif()
        elseif(name IN_LIST names)
            continue()
        endif()
        set_property(GLOBAL APPEND PROPERTY OTHERS "${name}")
    endforeach()
endfunction()

# Before the copy, so that a file is out of the way of a directory of that name, and the reverse.
find_others("")
get_property(others GLOBAL PROPERTY OTHERS)
foreach(name IN LISTS others)
    file(REMOVE_RECURSE "${dest}/${name}")
endforeach()

file(MAKE_DIRECTORY "${dest}")
foreach(dir IN LISTS dirs)
    file(MAKE_DIRECTORY "${dest}/${dir}")
endforeach()
foreach(name IN LISTS names)
    file(COPY_FILE "${SOURCE_DIR}/${name}" "${dest}/${name}" ONLY_IF_DIFFERENT)
endforeach()
