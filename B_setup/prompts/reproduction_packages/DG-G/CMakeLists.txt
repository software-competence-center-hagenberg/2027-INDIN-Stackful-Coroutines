cmake_minimum_required(VERSION 3.15)
project(plc_examples C)

enable_testing()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

option(USE_COROUTINE "Build coroutine implementations" OFF)
if(USE_COROUTINE)
    add_subdirectory(third_party/sp_coroutine)
endif()
add_subdirectory(examples)

# Collect test sources with CONFIGURE_DEPENDS (re-configures on file changes)
file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS tests/*.c)
list(FILTER TEST_SOURCES EXCLUDE REGEX "tests/case01_main\\.c$")

# Exclude coroutine-specific test files — they have their own test runner
list(FILTER TEST_SOURCES EXCLUDE REGEX "tests/cr_common\\.c$")
list(FILTER TEST_SOURCES EXCLUDE REGEX "tests/test_cr_.*\\.c$")
# Exclude stubs — all cases now have real test files
list(FILTER TEST_SOURCES EXCLUDE REGEX "tests/test_stubs\\.c$")

add_executable(plc_test_runner ${TEST_SOURCES})

add_test(NAME functional COMMAND plc_test_runner)
set_tests_properties(functional PROPERTIES TIMEOUT 30)

target_link_libraries(plc_test_runner PRIVATE plc_utils plc_examples)

target_include_directories(plc_test_runner PRIVATE
    ${CMAKE_SOURCE_DIR}/tests
    ${CMAKE_SOURCE_DIR}/examples
)

# When building the coroutine variants, the test files use the real cr_t
# (with on_scan, cr_run_scheduler, cr_destroy). Propagate the define so the
# test runner sees the same cr.h as the plc_examples library.
if(USE_COROUTINE)
    target_compile_definitions(plc_test_runner PRIVATE USE_COROUTINE)
    target_include_directories(plc_test_runner PRIVATE
        ${CMAKE_SOURCE_DIR}/third_party/sp_coroutine
    )
endif()

# A focused runner keeps Case 1 buildable while the remaining cases are added.
add_executable(plc_case01_runner tests/case01_main.c tests/test_case01.c
    tests/test_common.c)
target_link_libraries(plc_case01_runner PRIVATE plc_utils plc_examples)
target_include_directories(plc_case01_runner PRIVATE
    ${CMAKE_SOURCE_DIR}/tests ${CMAKE_SOURCE_DIR}/examples)
if(USE_COROUTINE)
    target_compile_definitions(plc_case01_runner PRIVATE USE_COROUTINE)
    target_include_directories(plc_case01_runner PRIVATE
        ${CMAKE_SOURCE_DIR}/third_party/sp_coroutine)
endif()

# ── Coroutine-specific test suite ─────────────────────────────────────────
# Builds a separate test runner targeting coroutine-unique behaviors
# (persistent pool, timer edge cases, pool reset, full cycles, reactivity).
# Requires USE_COROUTINE=ON so the _cr.c implementations are linked.
option(BUILD_CORO_TESTS "Build coroutine-specific test suite" OFF)

if(BUILD_CORO_TESTS)
    if(NOT USE_COROUTINE)
        message(WARNING "BUILD_CORO_TESTS is ON but USE_COROUTINE is OFF. "
                        "Coroutine tests require the _cr.c implementations.")
    endif()

    file(GLOB_RECURSE CR_TEST_SOURCES CONFIGURE_DEPENDS tests/cr_*.c tests/test_cr_*.c)

    # test_common.c provides mock_time_provider, set_mock_time, etc.
    if(CR_TEST_SOURCES)
        add_executable(plc_cr_test_runner ${CR_TEST_SOURCES} tests/test_common.c)
        target_link_libraries(plc_cr_test_runner PRIVATE plc_utils plc_examples)
        target_include_directories(plc_cr_test_runner PRIVATE
            ${CMAKE_SOURCE_DIR}/tests
            ${CMAKE_SOURCE_DIR}/examples
            ${CMAKE_SOURCE_DIR}/third_party/sp_coroutine
        )
    endif()
endif()

# ── Compiler-specific flags ──────────────────────────────────────────────
if(MSVC)
    # UTF-8 source/execution charset for MSVC
    add_compile_options("/utf-8")
elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    # Enable common warnings for GCC/Clang
    add_compile_options(-Wall -Wextra)
endif()
