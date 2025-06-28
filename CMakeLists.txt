cmake_minimum_required(VERSION 3.27.7)
project(c99)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Enable all warnings for different compilers
if(MSVC)
  add_compile_options(/W4)
else()
  add_compile_options(-Wall -Wextra)
endif()

add_subdirectory(src)

enable_testing()
add_subdirectory(tests)
