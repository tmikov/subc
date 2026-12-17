# SyncFiles.cmake
# A script, run with `cmake -P`, that makes a directory hold exactly a list of files copied from
# another directory:
#
#   cmake -DSOURCE_DIR=<dir> -DDEST_DIR=<dir> -DLIST_FILE=<file> -P SyncFiles.cmake
#
# LIST_FILE names the files, one per line, relative to SOURCE_DIR. A listed file is copied to
# DEST_DIR only if it is missing there or its contents differ, so that when everything is in
# place nothing is written and nothing that depends on the copies is rebuilt. Everything else
# in DEST_DIR is removed. DEST_DIR is created if needed.

cmake_minimum_required(VERSION 3.27.7)

foreach(var SOURCE_DIR DEST_DIR LIST_FILE)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "SyncFiles.cmake: ${var} is not set")
    endif()
endforeach()

file(STRINGS "${LIST_FILE}" names)
file(MAKE_DIRECTORY "${DEST_DIR}")

foreach(name IN LISTS names)
    file(COPY_FILE "${SOURCE_DIR}/${name}" "${DEST_DIR}/${name}" ONLY_IF_DIFFERENT)
endforeach()

# Hidden names are matched by their own pattern; CMake never returns "." or "..".
file(GLOB present RELATIVE "${DEST_DIR}" LIST_DIRECTORIES true
    "${DEST_DIR}/*" "${DEST_DIR}/.*")
foreach(name IN LISTS present)
    if(NOT name IN_LIST names)
        file(REMOVE_RECURSE "${DEST_DIR}/${name}")
    endif()
endforeach()
