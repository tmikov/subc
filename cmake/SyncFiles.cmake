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
# listed file too. DEST_DIR is created if needed; it must be an absolute path, and every listed file
# must exist, or nothing is touched.

cmake_minimum_required(VERSION 3.27.7)

foreach(var SOURCE_DIR DEST_DIR LIST_FILE)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "SyncFiles.cmake: ${var} is not set")
    endif()
endforeach()
# An empty DEST_DIR would make the removal below start at the root of the file system.
if(NOT IS_ABSOLUTE "${DEST_DIR}")
    message(FATAL_ERROR "SyncFiles.cmake: DEST_DIR is not an absolute path: '${DEST_DIR}'")
endif()

file(STRINGS "${LIST_FILE}" names)
foreach(name IN LISTS names)
    if(NOT EXISTS "${SOURCE_DIR}/${name}" OR IS_DIRECTORY "${SOURCE_DIR}/${name}")
        message(FATAL_ERROR "SyncFiles.cmake: ${SOURCE_DIR}/${name} is not a file")
    endif()
endforeach()

# The directories of the listed files, relative to DEST_DIR.
set(dirs)
foreach(name IN LISTS names)
    get_filename_component(dir "${name}" DIRECTORY)
    while(NOT dir STREQUAL "")
        list(APPEND dirs "${dir}")
        get_filename_component(dir "${dir}" DIRECTORY)
    endwhile()
endforeach()

# Remove what is not listed from the directory ${prefix} of DEST_DIR, which is "" or ends with a
# "/". It comes before the copy, so that a file is out of the way of a directory of that name, and
# the reverse. A symbolic link is never one of the directories.
function(remove_others prefix)
    # Hidden names are matched by their own pattern; CMake never returns "." or "..".
    file(GLOB present RELATIVE "${DEST_DIR}" LIST_DIRECTORIES true
        "${DEST_DIR}/${prefix}*" "${DEST_DIR}/${prefix}.*")
    foreach(name IN LISTS present)
        set(path "${DEST_DIR}/${name}")
        if(IS_DIRECTORY "${path}" AND NOT IS_SYMLINK "${path}")
            if(name IN_LIST dirs)
                remove_others("${name}/")
                continue()
            endif()
        elseif(name IN_LIST names)
            continue()
        endif()
        file(REMOVE_RECURSE "${path}")
    endforeach()
endfunction()

remove_others("")

file(MAKE_DIRECTORY "${DEST_DIR}")
foreach(dir IN LISTS dirs)
    file(MAKE_DIRECTORY "${DEST_DIR}/${dir}")
endforeach()
foreach(name IN LISTS names)
    file(COPY_FILE "${SOURCE_DIR}/${name}" "${DEST_DIR}/${name}" ONLY_IF_DIFFERENT)
endforeach()
