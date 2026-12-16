cmake_minimum_required(VERSION 3.15)

project(sp_coroutine
    VERSION 0.1.0
    DESCRIPTION "Asymmetric coroutine library using recursive stack frames"
    LANGUAGES C
)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

function(sp_co_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W3)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endfunction()

# Library
add_library(sp_coroutine STATIC sp_coroutine.c sp_coroutine.h)
target_include_directories(sp_coroutine PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
)
sp_co_set_warnings(sp_coroutine)
