cmake_minimum_required(VERSION 3.15)
project(metrics_demo C)

enable_testing()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# ── Original recursive-stack coroutine backend ────────────────────────────
add_library(sp_coroutine STATIC third_party/sp_coroutine/sp_coroutine.c)
target_include_directories(sp_coroutine PUBLIC ${CMAKE_SOURCE_DIR}/third_party/sp_coroutine)

# ── plc_utils: shared time/timer helpers ────────────────────────────────────
add_library(plc_utils common/plc_utils.c)
target_include_directories(plc_utils PUBLIC ${CMAKE_SOURCE_DIR}/common)

# ── Coroutine variant toggle ────────────────────────────────────────────────
# USE_COROUTINE=OFF (default): step-chain case00_blinker.c
# USE_COROUTINE=ON:             coroutine case00_blinker_cr.c
option(USE_COROUTINE "Build the coroutine variant of the blinker" OFF)

if(USE_COROUTINE)
    add_library(blinker STATIC case00_blinker_cr.c common/cr.c)
    target_link_libraries(blinker PUBLIC plc_utils sp_coroutine)
    target_compile_definitions(blinker PRIVATE USE_COROUTINE)
else()
    add_library(blinker STATIC case00_blinker.c)
    target_link_libraries(blinker PUBLIC plc_utils)
endif()
target_include_directories(blinker PUBLIC ${CMAKE_SOURCE_DIR})

# ── Demo driver ─────────────────────────────────────────────────────────────
add_executable(blinker_demo main.c)

add_test(NAME blinker_demo COMMAND blinker_demo)
set_tests_properties(blinker_demo PROPERTIES TIMEOUT 30)
target_link_libraries(blinker_demo PRIVATE blinker)
# main.c includes case00_blinker.h -> cr.h; it must see the same cr_t
# layout as the blinker library, so mirror the USE_COROUTINE definition.
if(USE_COROUTINE)
    target_compile_definitions(blinker_demo PRIVATE USE_COROUTINE)
endif()

if(MSVC)
    add_compile_options("/utf-8")
else()
    add_compile_options(-Wall -Wextra)
endif()
