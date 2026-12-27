cmake_minimum_required(VERSION 3.20)

project(FLC LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_library(flib STATIC
    src/fio.c
    src/ffile.c
    src/fmemory.c
)

target_include_directories(flib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(flib PRIVATE
    -Wall -Wextra -Wpedantic
)

add_executable(fcp src/utils/fcp.c)
target_link_libraries(fcp PRIVATE flib)

add_executable(fgrep src/utils/fgrep.c)
target_link_libraries(fgrep PRIVATE flib)

add_executable(fcat src/utils/fcat.c)
target_link_libraries(fcat PRIVATE flib)

target_compile_options(common PRIVATE -Wall -Wextra)
