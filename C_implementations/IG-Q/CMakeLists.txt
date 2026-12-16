cmake_minimum_required(VERSION 3.15)
project(plc_examples C)

enable_testing()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

add_subdirectory(third_party/sp_coroutine)
add_subdirectory(examples)

# Collect test sources with CONFIGURE_DEPENDS (re-configures on file changes)
file(GLOB_RECURSE TEST_SOURCES CONFIGURE_DEPENDS tests/*.c)

# Exclude coroutine-specific test files — they have their own test runner
list(FILTER TEST_SOURCES EXCLUDE REGEX "tests/cr_common\\.c$")
list(FILTER TEST_SOURCES EXCLUDE REGEX "tests/test_cr_.*\\.c$")

add_executable(plc_test_runner ${TEST_SOURCES})

target_link_libraries(plc_test_runner PRIVATE plc_utils plc_examples)

target_include_directories(plc_test_runner PRIVATE
    ${CMAKE_SOURCE_DIR}/tests
    ${CMAKE_SOURCE_DIR}/examples
)

if(USE_COROUTINE)
    target_compile_definitions(plc_test_runner PRIVATE USE_COROUTINE)
endif()

# Isolate each case so a non-yielding controller cannot hide later failures.
foreach(case_number RANGE 1 25)
    add_test(NAME case${case_number} COMMAND plc_test_runner --case ${case_number})
    set_tests_properties(case${case_number} PROPERTIES TIMEOUT 5)
endforeach()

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
    add_executable(plc_cr_test_runner ${CR_TEST_SOURCES} tests/test_common.c)
    target_link_libraries(plc_cr_test_runner PRIVATE plc_utils plc_examples)
    if(USE_COROUTINE)
        target_compile_definitions(plc_cr_test_runner PRIVATE USE_COROUTINE)
    endif()
    target_include_directories(plc_cr_test_runner PRIVATE
        ${CMAKE_SOURCE_DIR}/tests
        ${CMAKE_SOURCE_DIR}/examples
        ${CMAKE_SOURCE_DIR}/third_party/sp_coroutine
    )
    add_test(NAME coroutine_specific COMMAND plc_cr_test_runner)
    set_tests_properties(coroutine_specific PROPERTIES TIMEOUT 15)
endif()

# ── Compiler-specific flags ──────────────────────────────────────────────
if(MSVC)
    # UTF-8 source/execution charset for MSVC
    add_compile_options("/utf-8")
elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    # Enable common warnings for GCC/Clang
    add_compile_options(-Wall -Wextra)
endif()
